// Definiciones de FreeRTOS para depuración
#define configCHECK_FOR_STACK_OVERFLOW 2
#define configUSE_MALLOC_FAILED_HOOK 1

#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <ModbusRTUMaster.h>  // ModbusRTUMaster 2.0.1 by C. M. Bulliner
#include <RF24.h>
#include <SD.h>
#include <SPI.h>
#include <Wire.h>
#include <esp_timer.h>  // Necesario para esp_timer_get_time()
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>  // Necesario para Semaphores/Mutexes
#include <freertos/task.h>
#include <string.h>  // Necesario para memcpy

// Definición de colores
#define ANSI_RESET "\033[0m"
#define ANSI_RED "\033[31m"
#define ANSI_GREEN "\033[32m"
#define ANSI_YELLOW "\033[33m"
#define ANSI_BLUE "\033[34m"
#define ANSI_CYAN "\033[36m"

#define ANSI_BRIGHT_GREEN "\033[92m"   // Verde vivo ✨
#define ANSI_BRIGHT_YELLOW "\033[93m"  // Amarillo vivo ✨
#define ANSI_BRIGHT_RED "\033[91m"     // Rojo vivo
#define ANSI_BRIGHT_BLUE "\033[94m"    // Azul vivo
#define ANSI_BRIGHT_CYAN "\033[96m"    // Cian vivo
#define ANSI_BRIGHT_WHITE "\033[97m"   // Blanco brillante

/*
Muestra de como establecer colores en el monitor serial
Serial.printf(ANSI_BRIGHT_YELLOW "mBusOutTx[%d].packetId = 0x%04X]   rF24AckRx[%d].packetId = 0x%04X\n" ANSI_RESET,
              index, mBusOutTx[index].packetId, index, mBusOutTx[index].packetId);
*/

//=== Semaforos
SemaphoreHandle_t setupCompleteSemaphore = NULL;  // Global semaphore handle for setup completion
SemaphoreHandle_t SerialMutex = NULL;             // Global semaphore handle forl monitor serial
SemaphoreHandle_t modbusDataMutex = NULL;         // Global semaphore para proteger el acceso a los datos ModbusMaster
SemaphoreHandle_t xRF24DataMutex = NULL;          // Global semaphore para proteger el acceso a los datos RF24

// Definir el número de mutexes que necesitas
#define NUM_MUTEXES 5
//=== Definiciones Generales ---
#define NUM_PACKS 5

// Declarar los dos arrays de mutexes
SemaphoreHandle_t Mutex_Rf_to_Mb[NUM_MUTEXES];
SemaphoreHandle_t Mutex_Mb_to_Rf[NUM_MUTEXES];

// Semáforos por nodo separados para Rx y Tx
SemaphoreHandle_t semNodoRx[NUM_PACKS];
SemaphoreHandle_t semNodoTx[NUM_PACKS];

//=== Número de paquetes de información RF24
#define RF24_TRANS_SIZE 13  // Tamaño del array uint16_t en la estructura de transmisión
#define RF24_ACK_SIZE 13    // Tamaño del array uint16_t en la estructura de ACK

//=== Pines RF24 (ESP32-S3) ---
#define CE_PIN 9                 // GPIO9 (CE del NRF24L01+)
#define CSN_PIN 10               // GPIO10 (CSN del NRF24L01+)
#define MOSI_PIN 11              // GPIO11 (MOSI)
#define MISO_PIN 13              // GPIO13 (MISO)
#define SCK_PIN 12               // GPIO12 (SCK)
#define RF24_RX_LED 7            // GPIO7 (LED para RX OK)
#define RF24_TX_LED 15           // GPIO15 (LED para TX OK)
#define RF24_TX_RX_ERROR_LED 16  // GPIO16 (LED para errores TX/RX)

//=== miembro_longitud estructuras
#define LONGITUD 13  // Número de registros

//=== Configuración de pines I2C y OLED
#define SDA_PIN 1  // Pines personalizados para I2C en ESP32-S3
#define SCL_PIN 2
#define SCREEN_WIDTH 128  // Dimensiones de la pantalla (128x128)
#define SCREEN_HEIGHT 128
#define OLED_RESET -1   // Pin de reset del OLED, -1 si no se usa
#define OLED_ADDR 0x3C  // Dirección I2C del OLED

//=== Configuración de pines digitales
#define DIGITAL_IN_1 5    // GPIO5 para entrada digital
#define DIGITAL_IN_2 6    // GPIO6 para entrada digital
#define DIGITAL_OUT_1 14  // GPIO14 para salida digital
#define DIGITAL_OUT_2 15  // GPIO15 para salida digital

//=== Configuración Modbus RTU
#define modbusRxLed 21   // Modbus RX LED
#define modbusTxLed 35   // Modbus TX LED
#define modbusErrLed 36  // Modbus error LED
#define dePin 8

// Configuración de tiempos para el parpadeo
const TickType_t BLINK_INTERVAL = pdMS_TO_TICKS(500);  // 500 ms

// Variables globales para controlar los parpadeos (generales, no por nodo)
volatile bool blinkRxSuccess = false;  // Parpadeo para Rx OK
volatile bool blinkTxSuccess = false;  // Parpadeo para Tx OK
volatile bool blinkError = false;      // Parpadeo para Error

//=== Timeout puerto serial 3 segundo ===//
const unsigned long SERIAL_TIMEOUT_MS = 3000;

// Queues para eventos de blink: una para Rx, una para Tx
// Estructura de evento: 2 bytes (nodeId: uint8_t, status: uint8_t 0=error, 1=ok)
typedef struct {
  uint8_t packId;  // 1 bytes
  uint8_t status;  // 1 byte
} EventoBlink;

EventoBlink eventoRx;
EventoBlink eventoTx;

QueueHandle_t queueRx;
QueueHandle_t queueTx;

//=== Estructura para ModBusRTU (RX)   M <--- E ===//
typedef struct __attribute__((packed, aligned(4))) {
  uint16_t packetId;                  // 2 bytes
  uint16_t inputRegisters[LONGITUD];  // 26 bytes (13 * 2)
  uint32_t reserva;                   // 4 bytes
} mBusIn;

//=== Estructura para ModBusRTU (TX)   // M ---> E ===//
typedef struct __attribute__((packed, aligned(4))) {
  uint16_t packetId;                    // 2 bytes
  uint16_t holdingRegisters[LONGITUD];  // 26 bytes (13 * 2)
  uint32_t reserva;                     // 4 bytes
} mBusOut;

//=== Instancias de las estructuras ModBusRTU
mBusIn mBusInRx[5];  // M <--- E  (RX)
/*   Datoa recibidos desde los nodos esclavos
[0]  N1 p0
[2]  N1 p1
[1]  N2 p0
[3]  N3 p0
[4]  N4 p0
*/
mBusOut mBusOutTx[5];  // M ---> E  (TX)
/*   Datos a enviar a los nodos esclavos
[0]  N1 p0
[2]  N1 p1
[1]  N2 p0
[3]  N3 p0
[4]  N4 p0
*/

//=== Registros para reportar las operaciones ModBusRTU ===//
uint8_t mBWriteCode;
uint8_t mBReadCode;

//===  Direcciones de los pipes (deben coincidir en el transmisor y el receptor) ===//
const uint64_t pipes[2] = {0xF0F0F0F0E1LL, 0xF0F0F0F0D2LL};  // Pipe de escritura, Pipe de lectura

//=== Estructura  para RF24 (Transmitir) ===//
struct rF24Out {
  uint16_t packetId;             // 2 bytes
  uint16_t datosRf24[LONGITUD];  // 26 bytes (13 * 2)
  uint32_t crc;                  // 4 bytes
} __attribute__((packed));

//=== Estructura de RF24 (Ack)
struct rF24Ack {
  uint16_t packetId;           // 2 bytes
  uint16_t ackRf24[LONGITUD];  // 26 bytes (13 * 2)
  uint32_t crc;                // 4 bytes
} __attribute__((packed));

//=== Instancias de las estructuras RF24
static rF24Out rF24OutTx[5];
/*   Datoa recibidos desde los nodos esclavos (recibidos por el modBusRTU)
[0]  N1 p0
[2]  N1 p1
[1]  N2 p0
[3]  N3 p0
[4]  N4 p0
*/
static rF24Ack rF24AckRx[5];
/*   Datos a enviar a los nodos esclavos (enviados por el modBusRTU)
[0]  N1 p0
[2]  N1 p1
[1]  N2 p0
[3]  N3 p0
[4]  N4 p0
*/

//=== Handles para tasks
//=== Declaración global (usando 'static' si todo está en el mismo archivo para encapsulamiento)
static TaskHandle_t TaskModbusHandle = NULL;
// static TaskHandle_t bleTaskHandle = NULL;
static TaskHandle_t dataPrepTaskHandle = NULL;
static TaskHandle_t rf24CommTaskHandle = NULL;

//=== Colas FreeRTOS ---
QueueHandle_t ModBusToRf24Queue;  // Cola
QueueHandle_t Rf24ToModBusQueue;  // Cola

//=== Configuración EEPROM
#define EEPROM_ADDR 0x57
#define IMAGE_SIZE 2048   // 128x128 píxeles (2048 bytes)
#define SYMBOL_SIZE_3 72  // 24x24 píxeles (72 bytes)
#define SYMBOL_SIZE_2 32  // 16x16 píxeles (32 bytes)
#define SYMBOL_SIZE_1 8   // 8x8 píxeles (8 bytes)

//=== Direccion de simbolos tamaño 3 en EEPROM
#define SYMBOL3_01_ADDR 0X5400
#define SYMBOL3_02_ADDR 0X5448
#define SYMBOL3_03_ADDR 0X5490
#define SYMBOL3_04_ADDR 0X54D8
#define SYMBOL3_05_ADDR 0X5520
#define SYMBOL3_06_ADDR 0X5568
#define SYMBOL3_07_ADDR 0X55B0
#define SYMBOL3_08_ADDR 0X55F8
#define SYMBOL3_09_ADDR 0X5640
#define SYMBOL3_10_ADDR 0X5688
#define SYMBOL3_11_ADDR 0X56D0
#define SYMBOL3_12_ADDR 0X5718
#define SYMBOL3_13_ADDR 0X5760
#define SYMBOL3_14_ADDR 0X57A8
#define SYMBOL3_15_ADDR 0X57F0
#define SYMBOL3_16_ADDR 0X5838
#define SYMBOL3_17_ADDR 0X5880
#define SYMBOL3_18_ADDR 0X58C8
#define SYMBOL3_19_ADDR 0X5910
#define SYMBOL3_20_ADDR 0X5958

//=== Buffers para almacenar los símbolos tamaño 3 leídos desde EEPROM
static uint8_t symbolBuffer3_01[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_03[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_04[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_05[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_06[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_08[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_09[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_11[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_12[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_13[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_14[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_15[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_16[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_17[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_18[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_19[SYMBOL_SIZE_3];
static uint8_t symbolBuffer3_20[SYMBOL_SIZE_3];

//=== Direccion de simbolos tamaño 2 en EEPROM
#define SYMBOL2_01_ADDR 0X59A0
#define SYMBOL2_02_ADDR 0X59C0
#define SYMBOL2_03_ADDR 0X59E0
#define SYMBOL2_04_ADDR 0X5A00
#define SYMBOL2_05_ADDR 0X5A20
#define SYMBOL2_06_ADDR 0X5A40
#define SYMBOL2_07_ADDR 0X5A60
#define SYMBOL2_08_ADDR 0X5A80
#define SYMBOL2_09_ADDR 0X5AA0
#define SYMBOL2_10_ADDR 0X5AC0
#define SYMBOL2_11_ADDR 0X5AE0
#define SYMBOL2_12_ADDR 0X5B00
#define SYMBOL2_13_ADDR 0X5B20
#define SYMBOL2_14_ADDR 0X5B40
#define SYMBOL2_15_ADDR 0X5B60
#define SYMBOL2_16_ADDR 0X5B80
#define SYMBOL2_17_ADDR 0X5BA0
#define SYMBOL2_18_ADDR 0X5BC0
#define SYMBOL2_19_ADDR 0X5BE0
#define SYMBOL2_20_ADDR 0X5C00

//=== Buffers para almacenar los símbolos tamaño 2 leídos desde EEPROM
static uint8_t symbolBuffer2_01[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_02[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_03[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_04[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_05[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_06[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_07[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_08[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_09[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_10[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_11[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_12[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_13[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_14[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_15[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_16[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_17[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_18[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_19[SYMBOL_SIZE_2];
static uint8_t symbolBuffer2_20[SYMBOL_SIZE_2];

//=== Direccion de simbolos tamaño 1 en EEPROM
#define SYMBOL1_01_ADDR 0X5C20  // Cuadrado solido
#define SYMBOL1_02_ADDR 0X5C28  // Espacio vacio
#define SYMBOL1_03_ADDR 0X5C30  // x
#define SYMBOL1_04_ADDR 0X5C38  // │ de 2 pixeles
#define SYMBOL1_05_ADDR 0X5C40  // ├ de 2 pixeles
#define SYMBOL1_06_ADDR 0X5C48  // ┤ de 2 pixeles
#define SYMBOL1_07_ADDR 0X5C50  // ┐de 2 pixeles
#define SYMBOL1_08_ADDR 0X5C58  // ─ de 2 pixeles
#define SYMBOL1_09_ADDR 0X5C60  // τ de 2 pixeles
#define SYMBOL1_10_ADDR 0X5C68
#define SYMBOL1_11_ADDR 0X5C70
#define SYMBOL1_12_ADDR 0X5C78
#define SYMBOL1_13_ADDR 0X5C80
#define SYMBOL1_14_ADDR 0X5C88
#define SYMBOL1_15_ADDR 0X5C90
#define SYMBOL1_16_ADDR 0X5C98
#define SYMBOL1_17_ADDR 0X5CA0
#define SYMBOL1_18_ADDR 0X5CA8
#define SYMBOL1_19_ADDR 0X5CB0
#define SYMBOL1_20_ADDR 0X5CB8

//=== Buffers para almacenar los símbolos tamaño 1 leídos desde EEPROM
static uint8_t symbolBuffer1_01[SYMBOL_SIZE_1];  // Cuadrado solido
static uint8_t symbolBuffer1_02[SYMBOL_SIZE_1];  // Espacio vacio
static uint8_t symbolBuffer1_03[SYMBOL_SIZE_1];  // x
static uint8_t symbolBuffer1_04[SYMBOL_SIZE_1];  // │ de 2 pixeles
static uint8_t symbolBuffer1_05[SYMBOL_SIZE_1];  // ├ de 2 pixeles
static uint8_t symbolBuffer1_06[SYMBOL_SIZE_1];  // ┤ de 2 pixeles
static uint8_t symbolBuffer1_07[SYMBOL_SIZE_1];  // ┐de 2 pixeles
static uint8_t symbolBuffer1_08[SYMBOL_SIZE_1];  // ─ de 2 pixeles
static uint8_t symbolBuffer1_09[SYMBOL_SIZE_1];  // τ de 2 pixeles
static uint8_t symbolBuffer1_10[SYMBOL_SIZE_1];
static uint8_t symbolBuffer1_11[SYMBOL_SIZE_1];
static uint8_t symbolBuffer1_12[SYMBOL_SIZE_1];
static uint8_t symbolBuffer1_13[SYMBOL_SIZE_1];
static uint8_t symbolBuffer1_14[SYMBOL_SIZE_1];
static uint8_t symbolBuffer1_15[SYMBOL_SIZE_1];
static uint8_t symbolBuffer1_16[SYMBOL_SIZE_1];
static uint8_t symbolBuffer1_17[SYMBOL_SIZE_1];
static uint8_t symbolBuffer1_18[SYMBOL_SIZE_1];
static uint8_t symbolBuffer1_19[SYMBOL_SIZE_1];
static uint8_t symbolBuffer1_20[SYMBOL_SIZE_1];

//=== Se crea el objeto display
Adafruit_SH1107 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

//=== Se crea el objeto modbus Serial2, DEpin GPIO8
ModbusRTUMaster modbus(Serial2, dePin);

//=== Se crea el objeto RF24
RF24 radio(CE_PIN, CSN_PIN);

//=== Prototipos de Funciones
void TaskBlinkLEDs(void *pvParameters);
uint32_t calculateCRC32(const uint8_t *data, size_t length);

void TaskRF24(void *pvParameters);

//=== Estado de comunicación de nodos ===//
bool commStatus[4] = {false, false, false, false};

void Copia_Rf_Mb_Protegida(uint8_t k) {
  uint8_t index;

  // portMAX_DELAY espera indefinidamente si no está disponible
  if (xSemaphoreTake(Mutex_Rf_to_Mb[k], portMAX_DELAY) == pdTRUE) {
    /* Sección crítica: Copia segura de rF24AckRx a mBusOutTx
       Determinar el índice correcto en mBusOutTx basado en packetId

    No se cumple precisamente que el indice en mBusOutTx coincida con el indice
    de rF24AckRx, por lo que se hace una asignación explícita para garantizar que
    los datos se copian en la posición correcta y asi los
    nodos reciban los datos que les corresponden.

    [0]  N1 p0   mBusOutTx[0]   <---  rF24AckRx[0]    |
    [2]  N1 p1   mBusOutTx[1]   <---  rF24AckRx[2]    |
    [1]  N2 p0   mBusOutTx[2]   <---  rF24AckRx[1]    |-- No se cumple  ✖
    [3]  N3 p0   mBusOutTx[3]   <---  rF24AckRx[3]    |
    [4]  N4 p0   mBusOutTx[4]   <---  rF24AckRx[4]    |

    [0]  N1 p0   mBusOutTx[0]   <---  rF24AckRx[2]    |
    [2]  N1 p1   mBusOutTx[1]   <---  rF24AckRx[3]    |
    [1]  N2 p0   mBusOutTx[2]   <---  rF24AckRx[4]    |-- Si se cumple  ✔
    [3]  N3 p0   mBusOutTx[3]   <---  rF24AckRx[0]    |
    [4]  N4 p0   mBusOutTx[4]   <---  rF24AckRx[1]    |

    */

    switch (rF24AckRx[k].packetId) {
      case 0x0100:
        index = 0;
        break;
      case 0x0101:
        index = 1;
        break;
      case 0x0200:
        index = 2;
        break;
      case 0x0300:
        index = 3;
        break;
      case 0x0400:
        index = 4;
        break;
      default:
        index = 0;
    }

    // 1. Copia del packetId
    mBusOutTx[index].packetId = rF24AckRx[k].packetId;

    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
      Serial.printf("mBusOutTx[%d].packetId = 0x%04X  rF24AckRx[%d].packetId = 0x%04X\n", index,
                    mBusOutTx[index].packetId, k, rF24AckRx[k].packetId);
      xSemaphoreGive(SerialMutex);
    }

    // 2. Copia del array de 13 elementos
    for (int i = 0; i < LONGITUD; i++) { mBusOutTx[index].holdingRegisters[i] = rF24AckRx[k].ackRf24[i]; }

    // 3. Copia de la reserva (en este caso, el crc)
    mBusOutTx[index].reserva = rF24AckRx[k].crc;

    // Liberar el mutex para que otras tareas puedan acceder
    xSemaphoreGive(Mutex_Rf_to_Mb[k]);
  }
}

void Copia_Mb_Rf_Protegida(int index) {
  if (index >= 0 && index < NUM_PACKS) {  // Usar NUM_PACKS para consistencia
    // El mutex a tomar y liberar es Mutex_Mb_to_Rf, no Mutex_Rf_to_Mb
    if (xSemaphoreTake(Mutex_Mb_to_Rf[index], portMAX_DELAY) == pdTRUE) {
      // Sección crítica: Copia segura de mBusInRx a rF24OutTx
      rF24OutTx[index].packetId = mBusInRx[index].packetId;

      if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
        Serial.printf("rF24OutTx[%d].packetId = 0x%04X]   mBusInRx[%d].packetId = 0x%04X\n", index,
                      rF24OutTx[index].packetId, index, mBusInRx[index].packetId);
        xSemaphoreGive(SerialMutex);
      }

      // Uso de memcpy para una copia más eficiente de bloques de memoria
      memcpy(rF24OutTx[index].datosRf24, mBusInRx[index].inputRegisters, sizeof(uint16_t) * LONGITUD);

      // Copia del campo de reserva
      rF24OutTx[index].crc = mBusInRx[index].reserva;

      xSemaphoreGive(Mutex_Mb_to_Rf[index]);  // Liberar el mutex correcto
    }
  }
}

//=== Función para hacer parpadear un LED ===//
void blinkLED(int pin, int duration_ms) {
  digitalWrite(pin, HIGH);
  vTaskDelay(pdMS_TO_TICKS(duration_ms));
  digitalWrite(pin, LOW);
  vTaskDelay(pdMS_TO_TICKS(duration_ms));
  digitalWrite(pin, HIGH);
  vTaskDelay(pdMS_TO_TICKS(duration_ms));
  digitalWrite(pin, LOW);
}

// Tarea para manejar el blink de los LEDs Modbus RX y Tx
void TaskBlinkLEDs(void *pvParameters) {
  TickType_t lastBlinkRxTime = 0;
  TickType_t lastBlinkTxTime = 0;
  TickType_t lastBlinkErrorTime = 0;
  bool ledRxState = false;
  bool ledTxState = false;
  bool ledErrorState = false;
  EventoBlink evento;

  while (1) {
    TickType_t currentTime = xTaskGetTickCount();

    // Leer de queueRx si hay evento disponible (no bloqueante)
    if (xQueueReceive(queueRx, &evento, 0) == pdTRUE) {
      if (evento.status == 0) {
        blinkLED(modbusRxLed, 20);
      } else {
        blinkLED(modbusErrLed, 20);
      }
      // Liberar semáforo del nodo correspondiente
      xSemaphoreGive(semNodoRx[evento.packId]);
      // Log opcional
      if (xSemaphoreTake(SerialMutex, 0) == pdTRUE) {
        Serial.printf("[TaskBlink] Evento Rx Nodo %d: %s\n", evento.packId, evento.status ? "Error" : "OK");
        xSemaphoreGive(SerialMutex);
      }
    }

    // Leer de queueTx si hay evento disponible (no bloqueante)
    if (xQueueReceive(queueTx, &evento, 0) == pdTRUE) {
      if (evento.status == 0) {
        blinkLED(modbusTxLed, 20);
      } else {
        blinkLED(modbusErrLed, 20);
      }
      // Liberar semáforo del nodo correspondiente
      xSemaphoreGive(semNodoTx[evento.packId]);
      // Log opcional
      if (xSemaphoreTake(SerialMutex, 0) == pdTRUE) {
        Serial.printf("[TaskBlink] Evento Tx Nodo %d: %s\n", evento.packId, evento.status ? "Error" : "OK");
        xSemaphoreGive(SerialMutex);
      }
    }

    vTaskDelay(pdMS_TO_TICKS(50));  // Pausa ligera para no sobrecargar CPU
  }
}

//=== Función para calcular CRC32 ===//
uint32_t calculateCRC32(const uint8_t *data, size_t length) {
  uint32_t crc = 0xFFFFFFFF;
  for (size_t i = 0; i < length; i++) {
    crc ^= data[i];
    for (uint8_t j = 0; j < 8; j++) { crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1)); }
  }
  return ~crc;
}

//=== Función para actualizar el estado de comunicación en el display ===//
void updateCommStatusDisplay() {
  // Tomar el mutex para los datos Modbus antes de leer commStatus
  // Aunque commStatus no son los registros Modbus directamente, su valor es influenciado
  // por el resultado de las operaciones Modbus, por lo que es buena práctica protegerlo.
  if (xSemaphoreTake(modbusDataMutex, portMAX_DELAY) == pdTRUE) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SH110X_WHITE);

    const int xPositions[] = {10, 44, 78, 112};

    display.drawBitmap(10, 0, symbolBuffer1_01, 8, 8, SH110X_WHITE);

    display.drawBitmap(10, 8, symbolBuffer1_05, 8, 8, SH110X_WHITE);
    display.drawBitmap(18, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(26, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(34, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(36, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(44, 8, symbolBuffer1_09, 8, 8, SH110X_WHITE);
    display.drawBitmap(52, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(60, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(68, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(70, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(78, 8, symbolBuffer1_09, 8, 8, SH110X_WHITE);
    display.drawBitmap(86, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(94, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(102, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(104, 8, symbolBuffer1_08, 8, 8, SH110X_WHITE);
    display.drawBitmap(112, 8, symbolBuffer1_09, 8, 8, SH110X_WHITE);

    int yPos = 16;
    for (int i = 0; i < 4; i++) {
      uint8_t *symbolBuffer = commStatus[i] ? symbolBuffer1_01 : symbolBuffer1_03;
      display.drawBitmap(xPositions[i], yPos, symbolBuffer, 8, 8, SH110X_WHITE);
    }

    display.display();
    xSemaphoreGive(modbusDataMutex);  // Liberar el mutex después de leer commStatus
  } else {
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
      Serial.println("[ERROR] No se pudo tomar modbusDataMutex en updateCommStatusDisplay");
      xSemaphoreGive(SerialMutex);
    }
  }
}

//=== Configurar OLED ===//
void setupDisplayOLED() {
  const unsigned long timeoutDisplay = 3000;
  unsigned long startTimeDisplay = millis();

  while (!display.begin(OLED_ADDR, true)) {
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
      Serial.println(F("No se pudo inicializar el display SH1107"));
      xSemaphoreGive(SerialMutex);
    }
    if (millis() - startTimeDisplay >= timeoutDisplay) {
      if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
        Serial.println(F("Timeout alcanzado. Continuando sin display"));
        xSemaphoreGive(SerialMutex);
      }
      return;
    }
    delay(100);
  }

  if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
    Serial.println(F("Display SH1107 inicializado correctamente."));
    xSemaphoreGive(SerialMutex);
  }
  display.clearDisplay();
  display.display();
}

//=== Modbus error message ===//
const char *getModbusErrorMessage(int code) {
  switch (code) {
    case 0:
      return "Success";
    case 1:
      return "Invalid unit ID";
    case 2:
      return "Invalid buffer";
    case 3:
      return "Invalid quantity";
    case 4:
      return "Response timeout";
    case 5:
      return "Frame error";
    case 6:
      return "CRC error";
    case 7:
      return "Unknown communication error";
    case 8:
      return "Unexpected unit ID in response";
    case 9:
      return "Exception response";
    case 10:
      return "Unexpected function code in response";
    case 11:
      return "Unexpected response length";
    case 12:
      return "Unexpected byte count in response";
    case 13:
      return "Unexpected data address in response";
    case 14:
      return "Unexpected data value in response";
    case 15:
      return "Unexpected quantity in response";
    case 16:
      return "No se mando ejecutar ---rbv---";
    default:
      return "Unknown error code";
  }
}

//=== Configurar Modbus RTU ===//
void setupMoBusRTU() {
  Serial2.begin(19200, SERIAL_8N1, 18, 17);
  modbus.begin(19200, SERIAL_8N1);
  if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
    Serial.println("Modbus RTU configurado: RX=18, TX=17, DE=8, Baud=19200");
    xSemaphoreGive(SerialMutex);
  }
  pinMode(modbusRxLed, OUTPUT);
  pinMode(modbusTxLed, OUTPUT);
  pinMode(modbusErrLed, OUTPUT);
  digitalWrite(modbusRxLed, LOW);
  digitalWrite(modbusTxLed, LOW);
  digitalWrite(modbusErrLed, LOW);
}

//===//
void BlinkRx() {
  digitalWrite(modbusRxLed, HIGH);
  vTaskDelay(5 / portTICK_PERIOD_MS);
  digitalWrite(modbusRxLed, LOW);
  vTaskDelay(5 / portTICK_PERIOD_MS);
  digitalWrite(modbusRxLed, HIGH);
  vTaskDelay(5 / portTICK_PERIOD_MS);
  digitalWrite(modbusRxLed, LOW);
}

//===//
void BlinkTx() {
  digitalWrite(modbusTxLed, HIGH);
  vTaskDelay(5 / portTICK_PERIOD_MS);
  digitalWrite(modbusTxLed, LOW);
  vTaskDelay(5 / portTICK_PERIOD_MS);
  digitalWrite(modbusTxLed, HIGH);
  vTaskDelay(5 / portTICK_PERIOD_MS);
  digitalWrite(modbusTxLed, LOW);
}

//===//
void BlinkModbusERR() {
  digitalWrite(modbusRxLed, LOW);
  digitalWrite(modbusTxLed, LOW);
  digitalWrite(modbusErrLed, HIGH);
  vTaskDelay(5 / portTICK_PERIOD_MS);
  digitalWrite(modbusErrLed, LOW);
  vTaskDelay(5 / portTICK_PERIOD_MS);
  digitalWrite(modbusErrLed, HIGH);
  vTaskDelay(5 / portTICK_PERIOD_MS);
  digitalWrite(modbusErrLed, LOW);
}

//===modbus task ===//
void TaskModbus(void *pvParameters) {
  // Esperar a que Setup esté completo
  if (xSemaphoreTake(setupCompleteSemaphore, portMAX_DELAY) == pdTRUE) {
    xSemaphoreGive(setupCompleteSemaphore);  // Liberar para otras tareas
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
      Serial.println("TaskModbus iniciado");
      xSemaphoreGive(SerialMutex);
    }
  }

  bool overallSuccess = true;
  bool mBqueueRec;
  static uint16_t mBusOutTxAuxiliar[LONGITUD + 1];  // Buffer estático

  // La comunicacion modBusRTU se realizara en este orden: N1(2 veces), N2(1 vez), N3(1 vez), N4((1 vez)
  int numNodo[] = {1, 1, 2, 3, 4};                        // Numero de nodo objetivo
  int initDirRead[] = {0, 13, 0, 0, 0};                   // Posicion inicial operacion modBus read
  int initDirWrite[] = {0, 14, 0, 0, 0};                  // Posicion inicial operacion modBus write
  int longitud[] = {14, 14, 13, 13, 13};
  int pkId[] = {0x0100, 0x0101, 0x0200, 0x0300, 0x0400};  // Paquete ID

  while (1) {
    for (int i = 0; i < NUM_PACKS; i++) {
      if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
        Serial.printf("[TaskModbus] Loopmodbus %d\n", i);
        xSemaphoreGive(SerialMutex);
      }

      // Operación de lectura Modbus
      mBReadCode = modbus.readInputRegisters(numNodo[i], initDirRead[i], mBusInRx[i].inputRegisters, LONGITUD);
      eventoRx.packId = i;

      // Verificacion de lectura
      if (mBReadCode == 0) {
        mBusInRx[i].packetId = pkId[i];  // Asignar el packetId correspondiente
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
          Serial.printf("[TaskModbus][Nodo %d] [pKId: 0x%04X] ✔     readInputRegisters: \n", numNodo[i],
                        mBusInRx[i].packetId);
          Serial.print("[TaskModbus] Datos Read: ");
          for (int j = 0; j < LONGITUD; j++) { Serial.printf("0x%04X ", mBusInRx[i].inputRegisters[j]); }
          Serial.println();
          xSemaphoreGive(SerialMutex);
        }
        eventoRx.status = 0;  // Rx ok

      } else {
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
          Serial.printf(ANSI_BRIGHT_CYAN
                        "[TaskModbus][Nodo %d] [pKId: 0x%04X] ✖ readInputRegisters - Error Code: %d (%s)\n",
                        numNodo[i], pkId[i], mBReadCode, getModbusErrorMessage(mBReadCode));
          Serial.println(ANSI_RESET);
          xSemaphoreGive(SerialMutex);
        }

        eventoRx.status = mBReadCode;  // Rx error
      }

      // Enviar a queueRx solo si el semáforo del nodo está disponible
      if (xSemaphoreTake(semNodoRx[i], 0) == pdTRUE) {
        xQueueSend(queueRx, &eventoRx, 0);
        // Nota: No liberamos aquí, TaskBlinkLEDs libera el semáforo
      }

      Copia_Rf_Mb_Protegida(i);  // Copia protegida de rF24AckRx a mBusOutTx

      // Copia packetId en la primera posición (dirección 0) del buffer auxiliar
      // y copia holdingRegisters en las posiciones siguientes
      mBusOutTxAuxiliar[0] = mBusOutTx[i].packetId;
      for (int j = 0; j < LONGITUD; j++) { mBusOutTxAuxiliar[j + 1] = mBusOutTx[i].holdingRegisters[j]; }

      // Operación de escritura Modbus
      mBWriteCode = modbus.writeMultipleHoldingRegisters(numNodo[i], initDirWrite[i], mBusOutTxAuxiliar, longitud[i]);
      eventoTx.packId = i;
      // Verificacion de escritura
      if (mBWriteCode == 0) {
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
          Serial.printf(ANSI_BRIGHT_BLUE "[TaskModbus][Nodo: %d] [pKId: 0x%04X] ✔    writeMultipleHoldingRegisters\n",
                        numNodo[i], mBusOutTx[i].packetId);
          Serial.print("[TaskModbus] Datos Write: ");
          for (int j = 0; j < LONGITUD + 1; j++) { Serial.printf("0x%04X ", mBusOutTxAuxiliar[j]); }
          Serial.println(ANSI_RESET);
          xSemaphoreGive(SerialMutex);
        }
        eventoTx.status = 0;  // Tx ok
      } else {
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
          Serial.printf(ANSI_BRIGHT_CYAN
                        "[TaskModbus][Nodo: %d] [pKId: 0x%04X] ✖ writeMultipleHoldingRegisters - Error Code: %d (%s)\n",
                        numNodo[i], mBusOutTx[i].packetId, mBWriteCode, getModbusErrorMessage(mBWriteCode));
          Serial.println(ANSI_RESET);
          xSemaphoreGive(SerialMutex);
        }
        eventoTx.status = mBWriteCode;  // Tx error
      }

      // Enviar a queueTx solo si el semáforo del nodo está disponible
      if (xSemaphoreTake(semNodoTx[i], 0) == pdTRUE) {
        xQueueSend(queueTx, &eventoTx, 0);
        // Nota: No liberamos aquí, TaskBlinkLEDs libera el semáforo
      }

      vTaskDelay(pdMS_TO_TICKS(10));
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

//===Tarea de Comunicación RF24 (Transmisor) ===//
void TaskRF24(void *pvParameters) {
  // Esperar a que Setup esté completo
  if (xSemaphoreTake(setupCompleteSemaphore, portMAX_DELAY) == pdTRUE) {
    xSemaphoreGive(setupCompleteSemaphore);  // Liberar para otras tareas
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
      Serial.println("TaskRF24 iniciado");
      xSemaphoreGive(SerialMutex);
    }
  }

  // Inicializar RF24
  if (!radio.begin()) {
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
      Serial.println("[RF24 Task] Error: nRF24L01+ no encontrado o inicialización fallida.");
      xSemaphoreGive(SerialMutex);
    }
    vTaskDelete(NULL);  // Eliminar esta tarea si no se puede inicializar el radio
  }

  radio.setPALevel(RF24_PA_HIGH);
  radio.setDataRate(RF24_2MBPS);
  radio.openWritingPipe(pipes[0]);
  radio.openReadingPipe(1, pipes[1]);
  radio.enableDynamicPayloads();
  radio.enableAckPayload();
  radio.setRetries(5, 15);

  radio.stopListening();  // El transmisor comienza enviando

  if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
    Serial.println("[RF24 Task] RF24 Transmisor listo");
    xSemaphoreGive(SerialMutex);
  }

  while (1) {
    for (int i = 0; i < NUM_PACKS; i++) {
      if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
        Serial.printf("[RF24 Task] LoopRf24 %d\n", i);
        xSemaphoreGive(SerialMutex);
      }

      Copia_Mb_Rf_Protegida(i);  // Copia protegida de mBusInRx a rF24OutTx

      if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
        Serial.printf("[RF24 Task] rF24OutTx.packetId: 0x%04X rF24OutTx.crcBasura 0x%08X\n", rF24OutTx[i].packetId,
                      rF24OutTx[i].crc);
        // Actualizar el CRC calculado
        rF24OutTx[i].crc = calculateCRC32((const uint8_t *)&rF24OutTx[i], sizeof(rF24OutTx[i]) - sizeof(uint32_t));

        Serial.printf("[RF24 Task] rF24OutTx.packetId: 0x%04X rF24OutTx.crcCalcul 0x%08X\n", rF24OutTx[i].packetId,
                      rF24OutTx[i].crc);
        Serial.print("[RF24 Task] Datos a transmitir: ");
        for (int j = 0; j < LONGITUD; j++) { Serial.printf("0x%04X ", rF24OutTx[i].datosRf24[j]); }
        Serial.println();
      }
      xSemaphoreGive(SerialMutex);

      bool ackReceived = false;
      if (radio.write(&rF24OutTx[i], sizeof(rF24OutTx[i]))) {
        blinkLED(RF24_TX_LED, 20);
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
          Serial.println("[RF24 Task] Paquete rF24OutTx enviado exitosamente. Esperando ACK...");
          xSemaphoreGive(SerialMutex);
        }

        radio.startListening();  // Cambiar a modo de recepción para el ACK
        unsigned long startedWaitingForAck = millis();
        while (!radio.available() && millis() - startedWaitingForAck < 2000) { vTaskDelay(pdMS_TO_TICKS(10)); }

        if (radio.available()) {
          blinkLED(RF24_RX_LED, 20);  // Éxito: ACK válido
          radio.read(&rF24AckRx[i], sizeof(rF24AckRx[i]));
          if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
            Serial.println("[RF24 Task] ACK recibido!");
            xSemaphoreGive(SerialMutex);
          }

          uint32_t calculatedAckCrc =
              calculateCRC32((const uint8_t *)&rF24AckRx[i], sizeof(rF24AckRx[i]) - sizeof(uint32_t));

          if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
            Serial.printf("[RF24 Task] ACK ID: 0x%04X, ACK CRC recibido: 0x%08X, ACK CRC calculado: 0x%08X\n",
                          rF24AckRx[i].packetId, rF24AckRx[i].crc, calculatedAckCrc);
            Serial.print("[RF24 Task] Datos rF24AckRx recibidos: ");
            for (int j = 0; j < LONGITUD; j++) { Serial.printf("0x%04X ", rF24AckRx[i].ackRf24[j]); }
            Serial.println();
            xSemaphoreGive(SerialMutex);
          }

          if (rF24AckRx[i].crc == calculatedAckCrc) {
            if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
              Serial.println("[RF24 Task] CRC del ACK VERIFICADO OK.");
              xSemaphoreGive(SerialMutex);
            }
            ackReceived = true;

            if (rF24AckRx[i].packetId == 0x0100 || rF24AckRx[i].packetId == 0x0101 || rF24AckRx[i].packetId == 0x0200 ||
                rF24AckRx[i].packetId == 0x0300 || rF24AckRx[i].packetId == 0x0400)
            // Código para ejecutar si cualquiera de las condiciones es verdadera
            {
              blinkLED(RF24_RX_LED, 20);
              blinkLED(RF24_TX_LED, 20);

            } else {
              if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
                Serial.printf("[RF24 Task] Advertencia: ACK Paquete ID: 0x%04X fuera de rango, desechado.\n",
                              rF24AckRx[i].packetId);
                xSemaphoreGive(SerialMutex);
              }
              blinkLED(RF24_TX_RX_ERROR_LED, 20);
            }
          } else {
            if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
              Serial.println("[RF24 Task] ERROR: CRC del ACK NO COINCIDE.");
              // Serial.println("[RF24 Task] No se recibió ACK dentro del tiempo de espera.");
              xSemaphoreGive(SerialMutex);
            }
          }
        }
        radio.stopListening();  // Volver a modo de transmisión
      } else {
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
          Serial.println("[RF24 Task] Error al enviar el paquete.");
          xSemaphoreGive(SerialMutex);
        }
        blinkLED(RF24_TX_RX_ERROR_LED, 20);
      }
      vTaskDelay(pdMS_TO_TICKS(10));  // Pequeña pausa para que otras tareas puedan ejecutarse
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

//===Setup principal (Transmisor) ===//
void setup() {
  Serial.begin(115200);
  Serial.println("RF24 Transmitter Setup (FreeRTOS)...");

#define SERIAL_TIMEOUT_MS 1000

  unsigned long startTimeSerial = millis();
  while (!Serial && (millis() - startTimeSerial) < SERIAL_TIMEOUT_MS) { delay(10); }

  // Crear los mutexes
  xRF24DataMutex = xSemaphoreCreateMutex();
  if (xRF24DataMutex == NULL) {
    Serial.println("Error al crear el mutex de datos.");
    while (1);
  }

  SerialMutex = xSemaphoreCreateMutex();  // Crear el mutex para el serial
  if (SerialMutex == NULL) {
    Serial.println("Error al crear el mutex del serial.");
    while (1);
  }

  // Ahora que SerialMutex está creado, podemos usarlo para imprimir de forma segura.
  if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
    Serial.println("✔ Mutex para Serial creado correctamente");
    xSemaphoreGive(SerialMutex);
  }

  // Crear el mutex para los datos Modbus
  modbusDataMutex = xSemaphoreCreateMutex();
  if (modbusDataMutex == NULL) {
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
      Serial.println("✖ Error: No se pudo crear modbusDataMutex");
      xSemaphoreGive(SerialMutex);
    }
    while (1);  // Detener si no se puede crear el mutex
  }
  if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
    Serial.println("✔ Mutex para datos Modbus creado correctamente");
    xSemaphoreGive(SerialMutex);
  }

  if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
    Serial.println("Iniciando ESP32-S3 Maestro...");
    xSemaphoreGive(SerialMutex);
  }

  for (int i = 0; i < NUM_MUTEXES; i++) {
    Mutex_Rf_to_Mb[i] = xSemaphoreCreateMutex();
    if (Mutex_Rf_to_Mb[i] == NULL) {
      // Manejar el error si no se pudo crear el mutex
      // Por ejemplo, aquí podrías detener el programa o mostrar un mensaje
    }
  }

  // Inicializar cada mutex en el array Mutex_Mb_to_Rf
  for (int i = 0; i < NUM_MUTEXES; i++) {
    Mutex_Mb_to_Rf[i] = xSemaphoreCreateMutex();
    if (Mutex_Mb_to_Rf[i] == NULL) {
      // Manejar el error si no se pudo crear el mutex
    }
  }

  // Inicializar setupCompleteSemaphore (siempre binario para indicar completitud)
  setupCompleteSemaphore = xSemaphoreCreateBinary();
  if (setupCompleteSemaphore == NULL) {
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
      Serial.println("✖ Error: No se pudo crear setupCompleteSemaphore");
      xSemaphoreGive(SerialMutex);
    }
    while (1);
  }

  // Inicialización de hardware y periféricos
  Wire.begin(SDA_PIN, SCL_PIN);  // Inicializa I2C con pines personalizados
  setupDisplayOLED();
  // ReadEEPROMSimbolos();  // Asegúrate de que esto no necesite mutex si solo se lee una vez en setup

  setupMoBusRTU();

  // Crear semáforos por cada pack para Rx y Tx
  for (int i = 0; i < NUM_PACKS; i++) {
    semNodoRx[i] = xSemaphoreCreateBinary();
    semNodoTx[i] = xSemaphoreCreateBinary();
    xSemaphoreGive(semNodoRx[i]);  // Disponible al inicio
    xSemaphoreGive(semNodoTx[i]);  // Disponible al inicio
  }

  // Crear queues (tamaño 5, cada item sizeo 5 bytes)
  queueRx = xQueueCreate(5, sizeof(EventoBlink));
  queueTx = xQueueCreate(5, sizeof(EventoBlink));

  // Queue para transferir datos de Modbus a RF24
  // Se llena ModBusToRf24Queue con datos de Modbus
  // Los datos en ModBusToRf24Queue  son consumidos por rf24
  ModBusToRf24Queue = xQueueCreate(NUM_PACKS, sizeof(rF24Out));
  if (ModBusToRf24Queue == NULL) {
    Serial.println("Error al crear la cola ModBusToRf24Queue");
    while (1);
  }

  // Queue para transferir datos de RF24 a Modbus
  // Se llena Rf24ToModBusQueue con datos de rf24
  // Los datos en Rf24ToModBusQueue  son consumidos por Modbus
  Rf24ToModBusQueue = xQueueCreate(NUM_PACKS, sizeof(mBusOut));
  if (Rf24ToModBusQueue == NULL) {
    Serial.println("Error al crear la cola Rf24ToModBusQueue");
    while (1);
  }

  // Configurar pines de los LEDs RF24
  pinMode(RF24_RX_LED, OUTPUT);
  pinMode(RF24_TX_LED, OUTPUT);
  pinMode(RF24_TX_RX_ERROR_LED, OUTPUT);
  digitalWrite(RF24_RX_LED, LOW);
  digitalWrite(RF24_TX_LED, LOW);
  digitalWrite(RF24_TX_RX_ERROR_LED, LOW);

  // populateDummyData();  // Rellenar los datos de prueba

  // Crear las tareas

  // Crear Tareas FreeRTOS
  // Creación de la tarea Modbus Master
  xTaskCreatePinnedToCore(TaskModbus,      // Función de la tarea
                          "ModbusMaster",  // Nombre de la tarea (visible en depuración)
                          6000,            // Tamaño de la pila en bytes (ajustar según necesidades)
                          NULL,            // Parámetros de la tarea (NULL si no se necesitan)
                          1,  // Prioridad de la tarea (0 es la más baja, configMAX_PRIORITIES-1 la más alta)
                          &TaskModbusHandle,  // Puntero donde se guardará el handle de la tarea
                          0                   // Core donde se ejecutará la tarea (0 o 1 en ESP32)
  );

  // Creación de la tarea BLE (si la usas)
  // xTaskCreatePinnedToCore(vTaskBLE,
  //                         "BLETask",
  //                         4096,
  //                         NULL,
  //                         1,
  //                         &bleTaskHandle, // Guardar el handle de la tarea BLE
  //                         0);

  // Creación de la tarea de comunicación RF24
  xTaskCreatePinnedToCore(TaskRF24,             // Función de la tarea
                          "RF24Comm",           // Nombre de la tarea
                          4096,                 // Tamaño de la pila (bytes, puede necesitar más por la librería RF24)
                          NULL,                 // Parámetros de la tarea
                          2,                    // Prioridad de la tarea (mayor prioridad para comunicación crítica)
                          &rf24CommTaskHandle,  // Puntero donde se guardará el handle de la tarea
                          1                     // Core
  );

  // Creación de la tarea para blink leds
  xTaskCreate(TaskBlinkLEDs, "TaskBlinkLEDs", 2048, NULL, 1, NULL);

  // Indicar que el setup ha completado para las tareas que lo esperan
  if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE) {
    Serial.println("Setup completo. Liberando setupCompleteSemaphore.");
    xSemaphoreGive(SerialMutex);
  }
  xSemaphoreGive(setupCompleteSemaphore);

  // Eliminar la tarea setup (esta tarea)
  vTaskDelete(NULL);
}
//===
void loop() { vTaskDelete(NULL); }