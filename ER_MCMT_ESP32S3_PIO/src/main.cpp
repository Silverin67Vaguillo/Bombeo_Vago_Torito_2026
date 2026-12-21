#include <string.h> // Para usar memcpy
#include <stdint.h>
#include <bitset> // 👈 Necesario para usar std::bitset

#include <SPI.h>
#include <RF24.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

// Definición de colores
#define ANSI_RESET "\033[0m"
#define ANSI_RED "\033[31m"
#define ANSI_GREEN "\033[32m"
#define ANSI_YELLOW "\033[33m"
#define ANSI_BLUE "\033[34m"
#define ANSI_CYAN "\033[36m"

#define ANSI_BRIGHT_GREEN "\033[92m"  // Verde vivo ✨
#define ANSI_BRIGHT_YELLOW "\033[93m" // Amarillo vivo ✨
#define ANSI_BRIGHT_RED "\033[91m"    // Rojo vivo
#define ANSI_BRIGHT_BLUE "\033[94m"   // Azul vivo
#define ANSI_BRIGHT_CYAN "\033[96m"   // Cian vivo
#define ANSI_BRIGHT_WHITE "\033[97m"  // Blanco brillante

//---------------------------------------BLE-------------------------------------------
// Define UUIDs para el servicio y las características
#define SERVICE_UUID "5278be9b-290b-4d9a-b37b-a73f8d1ddd00"
#define CHAR_READ_UUID "5278be9b-290b-4d9a-b37b-a73f8d1ddd01"   // ESP32-S3 ---> Android_pBombas (el ESP32-S3 envía/lee)
#define CHAR_WRITE_UUID "5278be9b-290b-4d9a-b37b-a73f8d1ddd02"  // Android_pBombas ---BLE_write---> ESP32-S3 (el ESP32-S3 recibe/escribe)
#define CHAR_NOTIFY_UUID "5278be9b-290b-4d9a-b37b-a73f8d1ddd03" // ESP32-S3 ---> Android_pBombas (el ESP32-S3 notifica)

// Crea BLE Server y características
BLEServer *pServer = nullptr;
BLECharacteristic *pReadCharacteristic = nullptr;
BLECharacteristic *pWriteCharacteristic = nullptr; // Característica para recibir datos desde la app Android
BLECharacteristic *pNotifyCharacteristic = nullptr;

// Buffer para datos BLE
uint8_t BLE_In[143];  // 140 + 3 bytes para datos entrantes
uint8_t BLE_Out[140]; // 140 bytes para datos salientes

uint8_t RF24_In[140];  // 140 bytes para datos entrantes
uint8_t RF24_Out[140]; // 140 bytes para datos salientes

// Variables para almacenar datos recibidos por RF24
uint32_t calculatedRxCrc;  // Variable para almacenar el CRC calculado de los datos recibidos por RF24
size_t rF24InPackSize;     // Tamaño del paquete de datos recibidos por RF24 (sin CRC)
uint8_t packInOffset;      // packInOffset para la posición en BLE_Out
bool rF24PackCopy[5] = {}; // Banderas para indicar si los paquetes RF24 han sido copiados a BLE_Out
uint8_t countCopy = 0;     // Contador de intentos de memcpy
uint8_t countCopyAux = 0;  // Contador auxiliar para memcpy
// Variables para datos ACK RF24
size_t rF24AckPackSize;  // Tamaño del paquete de datos ACK RF24 (sin CRC)
uint8_t offSetPackBLEIn; // offSetPackBLEIn para la posición en BLE_In

// Variable para indicar si hay datos nuevos en BLE_In
volatile bool newDataAvailable = false;

// --- Definiciones Generales ---
#define NUM_PACKS 5          // Número de paquetes de información RF24
#define RF24_RECEIVE_SIZE 13 // Tamaño del array uint16_t en la estructura de transmisión RF24
#define RF24_ACK_SIZE 13     // Tamaño del array uint16_t en la estructura de ACK RF24

// Configuración de pines (ESP32-S3)
#define CE_PIN 9                // GPIO9 (CE del NRF24L01+)
#define CSN_PIN 10              // GPIO10 (CSN del NRF24L01+)
#define MOSI_PIN 11             // GPIO11 (MOSI)
#define MISO_PIN 13             // GPIO13 (MISO)
#define SCK_PIN 12              // GPIO12 (SCK)
#define RF24_RX_LED 7           // GPIO7 (LED para RX OK)
#define RF24_TX_LED 15          // GPIO15 (LED para TX OK, no usado en receptor)
#define RF24_TX_RX_ERROR_LED 16 // GPIO16 (LED para errores TX/RX)
#define BLE_RX_LED 21           // GPIO21 (LED para recepción BLE)

// --- Direcciones de los pipes (deben coincidir en el transmisor y el receptor) ---
const uint64_t pipes[2] = {0xF0F0F0F0E1LL, 0xF0F0F0F0D2LL}; // Pipe de escritura, Pipe de lectura

// --- Estructuras de Datos RF24---

// Estructura de datos para recepción RF24 (es la misma que la de transmisión)
struct RF24In
{
  uint16_t packId;                       // 2 bytes  (1 * 2)
  uint16_t datosRf24[RF24_RECEIVE_SIZE]; // 26 bytes (13 * 2)
  uint32_t crc;                          // 4 bytes
} __attribute__((packed));

// Estructura de datos para ACK RF24
struct RF24Ack
{
  uint16_t packId;                 // 2 bytes  (1 * 2)
  uint16_t ackRf24[RF24_ACK_SIZE]; // 26 bytes (13 * 2)
  uint32_t crc;                    // 4 bytes
} __attribute__((packed));

// Instancias de estructuras para rF24
RF24In rF24InData;
RF24Ack rF24AckData;

// --- Instancias de Datos Globales (protegidas por mutex) ---
static RF24In RF24RecepcionDatos[NUM_PACKS]; // Datos recibidos

// --- Mutexes FreeRTOS ---
SemaphoreHandle_t xRF24DataMutex; // Para proteger los datos RF24RecepcionDatos
SemaphoreHandle_t xSerialMutex;   // Para proteger el acceso al Monitor Serial
SemaphoreHandle_t xBLEInMutex;    // Para proteger el acceso al buffer BLE_In

// --- Colas FreeRTOS ---
QueueHandle_t xRxDataQueue; // Cola para enviar paquetes de datos recibidos y validados a la tarea de procesamiento/guardado

// --- Objeto RF24 ---
RF24 radio(CE_PIN, CSN_PIN);

#define BUZZER_PIN 5 // Ejemplo: GPIO17 para el buzzer
// Configuración BLE
#define BLE_DEVICE_NAME "ESP32_S3_BLE"
#define BLE_SERVICE_UUID "5278be9b-290b-4d9a-b37b-a73f8d1ddd00"
#define BLE_CHARACTERISTIC_UUID "5278be9b-290b-4d9a-b37b-a73f8d1ddd01"

// Objetos globales
bool deviceConnected = false;
bool oldDeviceConnected = false;

// Dirección RF (debe coincidir con el transmisor)
const uint8_t address[5] = {'N', 'O', 'D', 'E', '1'};

// Prototipos de las funciones
uint32_t calculateCRC32(const uint8_t *data, size_t length);
void rf24ReceiverTask(void *pvParameters);
void dataProcessingTask(void *pvParameters);
void blinkLED(int pin, int duration_ms);
void printRawData(const uint8_t *data, size_t length);

// Calcula el offset basado en el packId
uint8_t packRf24InOffset(uint16_t pkId, uint8_t Size)
{
  switch (pkId)
  {
  case 0x0100:
    return 0 * Size;
  case 0x0101:
    return 1 * Size;
  case 0x0200:
    return 2 * Size;
  case 0x0300:
    return 3 * Size;
  case 0x0400:
    return 4 * Size;
  default:
    return 0; // Valor por defecto si no coincide con ningún packId
  }
}

// Calcula el offset para el ACK RF24 basado en el countCopyAux
uint16_t calcRf24AckID(uint8_t count)
{
  switch (count)
  {
  case 0:
    return 0x0100;
  case 1:
    return 0x0101;
  case 2:
    return 0x0200;
  case 3:
    return 0x0300;
  case 4:
    return 0x0400;
  default:
    return 0; // Valor por defecto si no coincide con ningún packId
  }
}

uint8_t packRf24AckOffset(uint16_t pkId, uint8_t Size)
{
  switch (pkId)
  {
  case 0x0100:
    return 0 * Size;
  case 0x0101:
    return 1 * Size;
  case 0x0200:
    return 2 * Size;
  case 0x0300:
    return 3 * Size;
  case 0x0400:
    return 4 * Size;
  default:
    return 0; // Valor por defecto si no coincide con ningún packId
  }
}

void mostrarEnMonitorHex(uint8_t *data, uint8_t longitud, const String &label)
{
  if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
  {
    Serial.printf("\n--- ¡Contenido completo de %s %d bytes ---\n", label.c_str(), longitud);
    for (int i = 0; i < 140; i++)
    {
      if ((i + 14) % 14 == 0) // Cada 14 elementos, imprime el índice
      {
        Serial.printf("[%03d]= ", i);
      }
      Serial.printf(" 0x%02X ", data[i]);
      if ((i + 1) % 14 == 0) // Salto de línea cada 14 elementos para mejor legibilidad
      {
        Serial.println();
      }
    }
    Serial.println("------------------------------------------------------------------------------------------\n");
    xSemaphoreGive(xSerialMutex);
  }
}

void mostrarEnMonitorBin(uint8_t *data, uint8_t longitud, const String &label)
{
  if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
  {
    Serial.printf("\n--- ¡Contenido completo de %s %d bytes ---\n", label.c_str(), longitud);
    for (int i = 0; i < longitud; i++)
    {
      if ((i % 14) == 0) // Cada 14 elementos, imprime el índice
      {
        Serial.printf("[%03d]= ", i);
      }

      // Mostrar en binario (8 bits fijos con ceros a la izquierda)
      Serial.printf(" %s ", std::bitset<8>(data[i]).to_string().c_str());

      if ((i + 1) % 14 == 0) // Salto de línea cada 14 elementos para mejor legibilidad
      {
        Serial.println();
      }
    }
    Serial.println("------------------------------------------------------------------------------------------\n");
    xSemaphoreGive(xSerialMutex);
  }
}

// Función para generar tonos con el buzzer pasivo
void beep(int freq, int duration_ms)
{
  tone(BUZZER_PIN, freq, duration_ms); // Frecuencia (Hz) y duración (ms)
  delay(duration_ms);                  // Espera mientras suena
  noTone(BUZZER_PIN);                  // Detiene el sonido
}

//===================BLE srq inicio======================================
// Callbacks del Servidor BLE
class MyServerCallbacks : public BLEServerCallbacks
{
  void onConnect(BLEServer *pServer) override
  {
    Serial.println("Cliente BLE conectado");
  }

  void onDisconnect(BLEServer *pServer) override
  {
    Serial.println("Cliente BLE desconectado");
    // Reinicia la publicidad para permitir nuevas conexiones
    BLEDevice::startAdvertising();
  }
};

// Callbacks de las Características BLE
class MyCharacteristicCallbacks : public BLECharacteristicCallbacks
{
  // Función que se llama cuando la app Android escribe datos en esta característica (CHAR_WRITE_UUID)
  void onWrite(BLECharacteristic *pCharacteristic) override
  {
    std::string value = pCharacteristic->getValue(); // Obtiene la cadena de bytes recibida

    // Verifica si el tamaño de los datos recibidos excede el buffer de entrada
    if (value.length() > sizeof(BLE_In))
    {
      if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
      {
        Serial.print("Error: Datos recibidos (");
        Serial.print(value.length());
        Serial.print(" bytes) exceden el tamaño del buffer BLE_In (");
        Serial.print(sizeof(BLE_In));
        Serial.println(" bytes)");
        xSemaphoreGive(xSerialMutex);
      }
      return; // No procesar para evitar desbordamiento
    }

    // Copia los datos recibidos al buffer global BLE_In
    if (xSemaphoreTake(xBLEInMutex, portMAX_DELAY) == pdTRUE)
    {
      memcpy(BLE_In, value.data(), value.length());
      newDataAvailable = true; // Establece el flag para indicar que hay nuevos datos
      xSemaphoreGive(xBLEInMutex);

      // Hacer parpadear el LED en GPIO21 para indicar recepción de datos
      blinkLED(BLE_RX_LED, 100); // Parpadear LED en GPIO21 durante 100ms
    }
    else
    {
      if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
      {
        Serial.println("Error: No se pudo adquirir el mutex para escribir en BLE_In.");
        xSemaphoreGive(xSerialMutex);
      }
    }

    if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
    {
      Serial.print("Datos recibidos por BLE_In (");
      Serial.print(value.length());
      Serial.println(" bytes):");
      // Imprime los datos recibidos en formato hexadecimal para depuración
      for (int i = 0; i < value.length(); i++)
      {
        if ((i + 14) % 14 == 0) // Cada 14 elementos, imprime el índice
        {
          Serial.printf("[%03d]= ", i);
        }
        // Formato de impresión detallado: BLE_In[indice] = valor,
        Serial.printf(" 0x%02X ", BLE_In[i]);
        if ((i + 1) % 14 == 0) // Salto de línea cada 14 elementos para mejor legibilidad
        {
          Serial.println();
        }
      }
      Serial.println("---------------------------------------------------------------------------------------------------\n");
      xSemaphoreGive(xSerialMutex);
    }
  }

  // Función que se llama cuando la app Android intenta leer esta característica (CHAR_READ_UUID)
  void onRead(BLECharacteristic *pCharacteristic) override
  {
    Serial.println("Solicitud de lectura recibida");
    // Aquí puedes configurar los datos que deseas enviar cuando la app solicite leer.
    // pCharacteristic->setValue("Hola desde ESP32");
  }

  // Función que se llama cuando se envía una notificación (CHAR_NOTIFY_UUID)
  void onNotify(BLECharacteristic *pCharacteristic) override
  {
    // Este callback no se usa para recibir, sino para acciones después de una notificación enviada.
    Serial.println("Notificación enviada");
  }
};

// Función de inicialización BLE (ahora parte de la tarea)
void setupBLE_Task()
{
  // Inicializa el dispositivo BLE con un nombre local
  BLEDevice::init("ESP32_S3_BLE");

  // Configura un MTU mayor (por ejemplo, 247 bytes)
  BLEDevice::setMTU(247);
  if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
  {
    Serial.println("MTU configurado a 143 bytes");
    xSemaphoreGive(xSerialMutex);
  }

  // Crea el servidor BLE
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Crea el servicio BLE
  BLEService *pService = pServer->createService(SERVICE_UUID);
  if (pService == nullptr)
  {
    if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
    {
      Serial.println("Error al crear el servicio BLE!");
      xSemaphoreGive(xSerialMutex);
    }
    return;
  }

  // --- Crea la característica de NOTIFICACIÓN (ESP32-S3 ---> App Android) ---
  pNotifyCharacteristic = pService->createCharacteristic(
      CHAR_NOTIFY_UUID,
      BLECharacteristic::PROPERTY_NOTIFY);

  if (pNotifyCharacteristic == nullptr)
  {
    if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
    {
      Serial.println("Error al crear la característica de notificación!");
      xSemaphoreGive(xSerialMutex);
    }
    return;
  }
  pNotifyCharacteristic->addDescriptor(new BLE2902()); // Descriptor para notificaciones

  // --- Crea la característica de ESCRITURA (App Android ---> ESP32-S3) ---
  // Esta característica permitirá a la app Android enviar datos al ESP32-S3.
  pWriteCharacteristic = pService->createCharacteristic(
      CHAR_WRITE_UUID,
      BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR); // WRITE_NR para escritura sin respuesta

  if (pWriteCharacteristic == nullptr)
  {
    if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
    {
      Serial.println("Error al crear la característica de escritura!");
      xSemaphoreGive(xSerialMutex);
    }
    return;
  }
  // Asigna el callback para manejar las escrituras en esta característica
  pWriteCharacteristic->setCallbacks(new MyCharacteristicCallbacks());

  // --- Crea la característica de LECTURA (ESP32-S3 ---> App Android) ---
  // Esta característica permitirá a la app Android leer datos del ESP32-S3.
  pReadCharacteristic = pService->createCharacteristic(
      CHAR_READ_UUID,
      BLECharacteristic::PROPERTY_READ);

  if (pReadCharacteristic == nullptr)
  {
    if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
    {
      Serial.println("Error al crear la característica de lectura!");
      xSemaphoreGive(xSerialMutex);
    }
    return;
  }
  pReadCharacteristic->setCallbacks(new MyCharacteristicCallbacks());

  // Inicia el servicio BLE
  pService->start();

  // Configura la publicidad BLE para que el ESP32-S3 sea detectable
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID); // Anuncia nuestro servicio
  pAdvertising->setScanResponse(true);        // Permite que se envíe el nombre del dispositivo en la respuesta de escaneo
  pAdvertising->setMinPreferred(0x06);        // Ayuda a la conexión rápida en algunos dispositivos Android
  pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising(); // Inicia la publicidad

  if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
  {
    Serial.println("BLE inicializado correctamente. Esperando conexiones...");
    xSemaphoreGive(xSerialMutex);
  }
}

// Tarea de FreeRTOS para manejar la comunicación BLE
void bleTask(void *pvParameters)
{
  setupBLE_Task(); // Inicializa el BLE una vez al inicio de la tarea

  unsigned long lastNotificationTime = 0;

  while (1)
  {
    unsigned long currentTime = millis();

    // Lógica para enviar notificaciones (se mantiene, es para el flujo de ESP32 a Android)
    if (currentTime - lastNotificationTime >= 500) // Envía una notificación cada 500ms
    {
      lastNotificationTime = currentTime;

      // Verifica que la característica de notificación y la conexión estén activas
      if (pNotifyCharacteristic != nullptr && pServer->getConnectedCount() > 0)
      {
        if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
        {
          Serial.println("\n--- Preparando envío BLE (Notificación) ---");
          xSemaphoreGive(xSerialMutex);
        }

        size_t dataSize = sizeof(BLE_Out);
        if (dataSize > 0)
        {
          pNotifyCharacteristic->setValue(BLE_Out, dataSize);
          pNotifyCharacteristic->notify();
          if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
          {
            Serial.println("Notificación enviada con éxito.");
            xSemaphoreGive(xSerialMutex);
          }
        }
        else
        {
          if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
          {
            Serial.println("Error: Buffer de datos BLE_Out vacío para notificación.");
            xSemaphoreGive(xSerialMutex);
          }
        }
      }
      else
      {
        if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
        {
          Serial.println("No se puede notificar - Sin clientes conectados o característica de notificación no inicializada.");
          xSemaphoreGive(xSerialMutex);
        }
      }
      if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
      {
        Serial.println("----------------------------");
        xSemaphoreGive(xSerialMutex);
      }
    }

    // Lógica para procesar datos recibidos (se ejecuta en esta tarea)
    if (newDataAvailable)
    {
      if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
      {
        Serial.println("¡Nuevos datos recibidos en BLE_In!");
        xSemaphoreGive(xSerialMutex);
      }

      // Aquí puedes añadir la lógica para procesar los datos recibidos
      // por ejemplo, si el primer byte es un comando específico:
      if (BLE_In[0] == 0x01)
      {
        if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
        {
          Serial.println("Comando 0x01 detectado en la tarea BLE.");
          xSemaphoreGive(xSerialMutex);
        }
        // Realizar acción para el comando 0x01
      }
      // Resetea el flag después de procesar los datos
      newDataAvailable = false;
    }

    // Pequeño retardo para permitir que otras tareas se ejecuten
    vTaskDelay(pdMS_TO_TICKS(10)); // Retardo de 10ms
  }
}
//===================BLE srq fin=========================================

// Función para imprimir datos crudos (debugging)
void printRawData(const uint8_t *data, size_t length)
{
  Serial.print("Raw Data (RX): ");
  for (size_t i = 0; i < length; i++)
  {
    Serial.printf("%02X ", data[i]);
  }
  Serial.println();
}

// Función CRC32
uint32_t calculateCRC32(const uint8_t *data, size_t length)
{
  uint32_t crc = 0xFFFFFFFF;
  for (size_t i = 0; i < length; i++)
  {
    crc ^= data[i];
    for (uint8_t j = 0; j < 8; j++)
    {
      crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
    }
  }
  return ~crc;
}

// Función para hacer parpadear un LED
void blinkLED(int pin, int duration_ms)
{
  digitalWrite(pin, HIGH);
  vTaskDelay(pdMS_TO_TICKS(duration_ms));
  digitalWrite(pin, LOW);
  vTaskDelay(pdMS_TO_TICKS(duration_ms));
  digitalWrite(pin, HIGH);
  vTaskDelay(pdMS_TO_TICKS(duration_ms));
  digitalWrite(pin, LOW);
}

// Setup
void setup()
{
  Serial.begin(115200);
  Serial.println("[INICIO] Receptor RF24 + FreeRTOS + BLE");

  pinMode(BUZZER_PIN, OUTPUT); // Configura el pin del buzzer
  beep(2000, 100);             // Beep de prueba al iniciar (opcional)
  Serial.println("✅ Buzzer inicializado");

  // Configurar pines de LEDs
  pinMode(RF24_RX_LED, OUTPUT);
  pinMode(RF24_TX_LED, OUTPUT);
  pinMode(RF24_TX_RX_ERROR_LED, OUTPUT);
  pinMode(BLE_RX_LED, OUTPUT); // Configura GPIO21 como salida
  digitalWrite(RF24_RX_LED, LOW);
  digitalWrite(RF24_TX_LED, LOW);
  digitalWrite(RF24_TX_RX_ERROR_LED, LOW);
  digitalWrite(BLE_RX_LED, LOW); // Inicializa GPIO21 en LOW

  // Inicializar SPI con pines personalizados
  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN);

  // Inicializar RF24
  if (!radio.begin())
  {
    Serial.println("[ERROR] No se pudo iniciar el módulo RF24");
    while (1)
      ;
  }

  // Crear los mutexes
  xRF24DataMutex = xSemaphoreCreateMutex();
  if (xRF24DataMutex == NULL)
  {
    Serial.println("Error al crear el mutex de datos.");
    while (1)
      ;
  }
  xSerialMutex = xSemaphoreCreateMutex(); // Crear el mutex para el serial
  if (xSerialMutex == NULL)
  {
    Serial.println("Error al crear el mutex del serial.");
    while (1)
      ;
  }
  xBLEInMutex = xSemaphoreCreateMutex(); // Mutex para el buffer BLE_In
  if (xBLEInMutex == NULL)
  {
    Serial.println("Error al crear el mutex para BLE_In.");
    while (1)
      ;
  }

  // Crear la cola de datos recibidos
  xRxDataQueue = xQueueCreate(NUM_PACKS, sizeof(RF24In));
  if (xRxDataQueue == NULL)
  {
    Serial.println("Error al crear la cola de recepción.");
    while (1)
      ;
  }

  // Configuración avanzada del módulo RF24
  radio.setChannel(76);
  radio.setPayloadSize(32); // 4 + 12*2 + 4 = 32 bytes
  radio.openReadingPipe(1, address);
  radio.setPALevel(RF24_PA_HIGH);
  radio.setDataRate(RF24_2MBPS);
  radio.enableDynamicPayloads();
  radio.enableAckPayload();
  radio.startListening();

  // Crear las tareas en núcleos específicos para aprovechar ambos cores
  // Núcleo 0: BLE y procesamiento de datos
  // Núcleo 1: RF24 (comunicación crítica)

  xTaskCreatePinnedToCore(
      rf24ReceiverTask, // Función de la tarea
      "RF24Recv",       // Nombre de la tarea
      4096,             // Tamaño de la pila (bytes)
      NULL,             // Parámetros de la tarea
      2,                // Prioridad de la tarea
      NULL,             // Handle de la tarea
      1                 // Núcleo 1 (comunicación crítica)
  );

  xTaskCreatePinnedToCore(
      dataProcessingTask, // Función de la tarea
      "DataProc",         // Nombre de la tarea
      2048,               // Tamaño de la pila (bytes)
      NULL,               // Parámetros de la tarea
      1,                  // Prioridad de la tarea
      NULL,               // Handle de la tarea
      0                   // Núcleo 0 (procesamiento)
  );

  xTaskCreatePinnedToCore(
      bleTask,    // Función de la tarea
      "BLE_Task", // Nombre de la tarea
      5000,       // Tamaño de la pila (bytes)
      NULL,       // Parámetros de la tarea
      1,          // Prioridad de la tarea
      NULL,       // Handle de la tarea
      0           // Núcleo 0 (BLE)
  );

  Serial.println("Tarea BLE creada.");
  Serial.println("RF24 Receiver Setup completado. Tareas iniciadas.");

  vTaskDelete(NULL);
}

// Loop vacío
void loop()
{
  vTaskDelay(pdMS_TO_TICKS(100));
}

// --- FUNCIÓN PRINCIPAL DE TAREA DEL RECEPTOR RF24 ---
void rf24ReceiverTask(void *pvParameters)
{
  // Inicializar RF24
  if (!radio.begin())
  {
    if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
    {
      Serial.println("[RF24 Receiver Task] Error: nRF24L01+ no encontrado o inicialización fallida.");
      xSemaphoreGive(xSerialMutex);
    }
    vTaskDelete(NULL); // Terminar la tarea si la inicialización falla
  }

  // Configuración del módulo RF24
  radio.setPALevel(RF24_PA_HIGH);
  radio.setDataRate(RF24_2MBPS);
  radio.openReadingPipe(1, pipes[0]); // Abre el pipe de lectura 1 con la dirección pipes[0]
  radio.openWritingPipe(pipes[1]);    // Abre el pipe de escritura con la dirección pipes[1]
  radio.enableDynamicPayloads();      // Habilita payloads dinámicos (tamaño de paquete variable)
  radio.enableAckPayload();           // Habilita ACK Payloads para enviar datos en la respuesta ACK

  radio.startListening(); // Pone el módulo en modo receptor

  if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
  {
    Serial.println("[RF24 Receiver Task] RF24 Receptor listo. Escuchando datos...");
    xSemaphoreGive(xSerialMutex);
  }

  // Variables estáticas para el seguimiento de paquetes recibidos
  static bool packetReceived[NUM_PACKS] = {false}; // Flags para cada packId
  static uint8_t receivedPacketCount = 0;          // Contador de paquetes únicos recibidos
  static uint8_t memcpyTryConut = 0;               // Contador de intentos de memcpy

  // Inicializar los arrays de datos a cero para asegurar un estado limpio
  memset(BLE_Out, 0, sizeof(BLE_Out));
  memset(RF24RecepcionDatos, 0, sizeof(RF24In) * NUM_PACKS);

  // Bucle infinito de la tarea (FreeRTOS)
  while (1)
  {
    // Verificar si hay datos disponibles en el módulo RF24
    if (radio.available())
    {
      // Leer los datos del radio al buffer  rF24InData
      radio.read(&rF24InData, sizeof(rF24InData));

      // Calcular el CRC del paquete recibido (excluyendo el propio campo CRC)
      calculatedRxCrc = calculateCRC32((const uint8_t *)&rF24InData, sizeof(RF24In) - sizeof(uint32_t));

      // Imprimir información del paquete recibido en el monitor serial
      if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
      {
        Serial.printf("\n[rf24ReceiverTask] rF24InData.crc: 0x%08X, CRC_calculado: 0x%08X\n", rF24InData.crc, calculatedRxCrc);
        Serial.printf("[rf24ReceiverTask] Paquete ID: 0x%04X Tamaño: %u bytes\n", rF24InData.packId, sizeof(rF24InData));
        Serial.print(ANSI_BRIGHT_YELLOW "[rf24ReceiverTask] Datos recibidos: ");
        for (int j = 0; j < RF24_RECEIVE_SIZE; j++)
        {
          Serial.printf("0x%04X ", rF24InData.datosRf24[j]);
        }
        Serial.println(ANSI_RESET);
        xSemaphoreGive(xSerialMutex);
      }

      // Verificar si los CRCs del paquete coinciden
      if (rF24InData.crc == calculatedRxCrc)
      {
        blinkLED(RF24_RX_LED, 20); // Indicar recepción exitosa con LED

        // Validar que el packId esté dentro del rango esperado
        if (rF24InData.packId == 0x0100 || rF24InData.packId == 0x0101 || rF24InData.packId == 0x0200 || rF24InData.packId == 0x0300 || rF24InData.packId == 0x0400)
        {
          rF24InPackSize = sizeof(RF24In) - sizeof(uint32_t);                 // Tamaño de los datos a copiar (sin CRC)
          packInOffset = packRf24InOffset(rF24InData.packId, rF24InPackSize); // Calcula el offset

          // memcpy(*destino, *fuente, tamaño)
          if (memcpy(&RF24_In[packInOffset], &rF24InData, rF24InPackSize))
          {
            switch (rF24InData.packId)
            {
            case 0x0100:
              rF24PackCopy[0] = true;
              break;
            case 0x0101:
              rF24PackCopy[1] = true;
              break;
            case 0x0200:
              rF24PackCopy[2] = true;
              break;
            case 0x0300:
              rF24PackCopy[3] = true;
              break;
            case 0x0400:
              rF24PackCopy[4] = true;
              break;
            default:
              break;
            }

            countCopy++;
            if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
            {
              Serial.printf("[rf24ReceiverTask] memcpy exitoso  packId: 0x%04X,  %d/5 \n", rF24InData.packId, countCopy);
              xSemaphoreGive(xSerialMutex);
            }
          }
          else
          {
            if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
            {
              Serial.printf("[rf24ReceiverTask] Error: memcpy fallido para packId: 0x%04X\n", rF24InData.packId);
              xSemaphoreGive(xSerialMutex);
            }
          }

          if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
          {
            Serial.printf("[rf24ReceiverTask] rF24PackCopy[0]:%s rF24PackCopy[1]:%s rF24PackCopy[2]:%s rF24PackCopy[3]:%s rF24PackCopy[4]:%s \n",
                          rF24PackCopy[0] ? "t" : "f",
                          rF24PackCopy[1] ? "t" : "f",
                          rF24PackCopy[2] ? "t" : "f",
                          rF24PackCopy[3] ? "t" : "f",
                          rF24PackCopy[4] ? "t" : "f");
            xSemaphoreGive(xSerialMutex);
          }

          countCopyAux = countCopy - 1; // Guardar el valor actual de countCopy
          // Si todos los paquetes han sido recibidos, mostrar el contenido completo de BLEOut en el monitor serial
          // y reiniciar el contador de copias

          if (rF24PackCopy[0] == true && rF24PackCopy[1] == true && rF24PackCopy[2] == true && rF24PackCopy[3] == true && rF24PackCopy[4] == true)
          {
            memcpy(BLE_Out, RF24_In, sizeof(BLE_Out)); // Copiar los datos recibidos a BLE_Out
            mostrarEnMonitorBin(RF24_In, sizeof(RF24_In), "RF24_In");
            mostrarEnMonitorHex(BLE_Out, sizeof(BLE_Out), "BLE_Out");
            countCopy = 0;           // Reiniciar contador
            rF24PackCopy[0] = false; // Reiniciar flags de copia
            rF24PackCopy[1] = false;
            rF24PackCopy[2] = false;
            rF24PackCopy[3] = false;
            rF24PackCopy[4] = false;
          }
        }
      }
      else // CRC NO COINCIDE (paquete corrupto)
      {
        blinkLED(RF24_TX_RX_ERROR_LED, 20); // Indicar error con LED
        if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
        {
          Serial.printf("[rf24ReceiverTask] Error: CRC del paquete NO COINCIDE. Descartando datos.\n");
          xSemaphoreGive(xSerialMutex);
        }
      }

      // Preparar el rf24ACK Payload
      rF24AckPackSize = sizeof(rF24AckData.packId) + sizeof(rF24AckData.ackRf24); // Tamaño del ACK Payload (2 bytes packId + 26 bytes ackRf24)
      offSetPackBLEIn = packRf24AckOffset(rF24InData.packId, rF24AckPackSize);    // Calcula el offset para BLE_In

      // Proteger el acceso a BLE_In con un mutex
      if (xSemaphoreTake(xBLEInMutex, pdMS_TO_TICKS(100)) == pdTRUE)
      {
        memcpy(&rF24AckData, &BLE_In[offSetPackBLEIn], rF24AckPackSize);
        // rF24AckData.packId = rF24InData.packId; // Asignar el  Rf24Ack,packId Igual al de entrada rF24InData.packId
        xSemaphoreGive(xBLEInMutex);

        // --- NUEVA SECCIÓN DE IMPRESIÓN PARA DEPURACIÓN ---
        if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
        {
          Serial.println("\n--- COMPARACIÓN DE BUFFERS (BLE_In vs rF24AckData) ---");
          Serial.printf("Copiando %d bytes desde BLE_In[%d] a rF24AckData\n", rF24AckPackSize, offSetPackBLEIn);
          Serial.println("---------------------------------------------------------------------------------------------------");
          Serial.printf("[rf24ReceiverTask] --Paquete ID--: 0x%04X\n", rF24AckData.packId);
          // Imprimir la sección de BLE_In
          Serial.printf("BLE_In  (Rango %d a %d): ", offSetPackBLEIn, offSetPackBLEIn + rF24AckPackSize - 1);
          for (size_t i = 0; i < rF24AckPackSize; i++)
          {
            Serial.printf("0x%02X ", BLE_In[offSetPackBLEIn + i]);
          }
          Serial.println();

          // Imprimir el contenido de rF24AckData para comparación
          Serial.printf("rF24AckData  (total %d bytes): ", sizeof(rF24AckData));
          Serial.printf("0x%04X ", rF24AckData.packId);
          for (int j = 0; j < RF24_ACK_SIZE; j++)
          {
            Serial.printf("0x%04X ", rF24AckData.ackRf24[j]);
          }
          Serial.printf("0x%08X ", rF24AckData.crc);
          Serial.println();
          Serial.println("---------------------------------------------------------------------------------------------------");

          xSemaphoreGive(xSerialMutex);
        }
      }
      else
      {
        // Si no se pudo adquirir el mutex, se sigue el plan de contingencia
        memset(&rF24AckData, 0, sizeof(rF24AckData));
        if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
        {
          Serial.println("[rf24ReceiverTask] Advertencia: no se pudo adquirir el mutex de BLE_In. ACK vacío.");
          xSemaphoreGive(xSerialMutex);
        }
      }

      // Calcular CRC para el ACK Payload
      rF24AckData.crc = calculateCRC32((const uint8_t *)&rF24AckData, sizeof(RF24Ack) - sizeof(uint32_t));

      if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
      {
        Serial.printf("[RF24 Receiver Task] Preparando ACK final para paquete ID:0x%04X. ACK CRC: 0x%08X\n", rF24AckData.packId, rF24AckData.crc);
        xSemaphoreGive(xSerialMutex);
      }

      // Enviar el ACK Payload
      radio.writeAckPayload(1, &rF24AckData, sizeof(rF24AckData));
      if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
      {
        Serial.printf("[RF24 Receiver Task] ACK enviado para el paquete ID: 0x%04X\n", rF24AckData.packId);
        xSemaphoreGive(xSerialMutex);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// --- Tarea de Procesamiento de Datos (Receptor) ---
void dataProcessingTask(void *pvParameters)
{
  RF24In receivedData;

  for (;;)
  {
    if (xQueueReceive(xRxDataQueue, &receivedData, portMAX_DELAY) == pdPASS)
    {
      if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
      {
        Serial.printf("[Data Processing Task] Recibido paquete ID %u de la cola para procesamiento.\n", receivedData.packId);
        xSemaphoreGive(xSerialMutex);
      }

      // Adquirir el mutex antes de guardar los datos recibidos
      if (xSemaphoreTake(xRF24DataMutex, portMAX_DELAY) == pdTRUE)
      {
        if (receivedData.packId > 0 && receivedData.packId <= NUM_PACKS)
        {
          RF24RecepcionDatos[receivedData.packId - 1] = receivedData;
          if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
          {
            Serial.printf("[Data Processing Task] Datos de paquete ID %u guardados en la posición %u.\n", receivedData.packId, receivedData.packId - 1);
            xSemaphoreGive(xSerialMutex);
          }
        }
        else
        {
          if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
          {
            Serial.printf("[Data Processing Task] Advertencia: packId %u fuera de rango. No se guardó en el array.\n", receivedData.packId);
            xSemaphoreGive(xSerialMutex);
          }
        }
        xSemaphoreGive(xRF24DataMutex);
      }
      else
      {
        if (xSemaphoreTake(xSerialMutex, portMAX_DELAY) == pdTRUE)
        {
          Serial.println("[Data Processing Task] Error: No se pudo adquirir el mutex para escribir en RF24RecepcionDatos.");
          xSemaphoreGive(xSerialMutex);
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}