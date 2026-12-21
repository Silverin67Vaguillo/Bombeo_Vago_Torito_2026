#include <Arduino.h>
#include <ModbusRTUSlave.h>
#include <Wire.h>
#include <HardwareSerial.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <esp_task_wdt.h>
#include <SD.h>
#include <SPI.h>
#include <Update.h>

// Cantidad de elememntos de la estructura para modbusRTU
#define HOLD_REGS 13  // E <--- M
#define INPUT_REGS 13 // E ---> M

// Prototipos de función
void ActualizarDatosModBusEntrada();
void mensajesFlash(String modoOpe, String mensaje1, String mensaje2);
bool UpdateFirmware(const String &filename);
void FlashSystem();
void showOledMessage(String msg1, String msg2, String msg3, String msg4, int delayTime1, int delayTime2, int delayTime3, int delayTime4);
void rebootWithMessage(const char *reason);
bool waitForStableHigh();
void systemInit();
void GetNodoNumero();
void mostrarNumeroNodoOLED();
void LimpiarBuffer();
void MostrarDatosEnOLED(String modoOp, String edoCalib, String edoBomba, String edoFlujo);
void MostrarNivelEscaladoEnOLED(String modoOp, String edoBomba, String edoFlujo, uint8_t nivelPorcentaje);
void InicializarOLED();
void BlinkModbusLeds();

// Prototipos de función para manejo de EEPROM (NUEVOS)
void writeEEPROM(uint16_t address, uint8_t data);
uint8_t readEEPROM(uint16_t address);
void writeEEPROM2Bytes(uint16_t address, uint16_t data);
uint16_t readEEPROM2Bytes(uint16_t address);
// funciones para calibracion sonica
void loadSonicoCalibrationFromEEPROM();
void saveSonicoCalibrationToEEPROM();
// Funciones para calibración de presión
void loadPresionCalibrationFromEEPROM();
void savePresionCalibrationToEEPROM();

void NivelSonico();
void NivelPresion();
void TaskModbusRtu(void *pvParameters);
void TaskReadDins(void *pvParameters);
void TaskMedirNivel(void *pvParameters);

HardwareSerial SenSonicSerial(1); // UART1 para A0221AU

// Variables para la EEPROM
#define EEPROM_I2C_ADDRESS 0x57
// Direcciones de memoria EEPROM para variables del sensor sonico
#define EEPROM_MAX_SONIC_VAL_ADDR 0x0000      // 2 bytes
#define EEPROM_MIN_SONIC_VAL_ADDR 0x0002      // 2 bytes
#define EEPROM_MAX_SONIC_CAL_STAT_ADDR 0x0004 // 1 byte
#define EEPROM_MIN_SONIC_CAL_STAT_ADDR 0x0005 // 1 byte
#define EEPROM_SONIC_CALIB_STATUS_ADDR 0x0006 // 1 byte
#define EEPROM_SONIC_CALIB_MODE_ADDR 0x0007   // 1 byte

// Direcciones de memoria EEPROM para variables del sensor de presión
#define EEPROM_MAX_PRESION_VAL_ADDR 0x010       // 2 bytes
#define EEPROM_MIN_PRESION_VAL_ADDR 0x0012      // 2 bytes
#define EEPROM_MAX_PRESION_CAL_STAT_ADDR 0x0014 // 1 byte
#define EEPROM_MIN_PRESION_CAL_STAT_ADDR 0x0015 // 1 byte
#define EEPROM_PRESION_CALIB_STATUS_ADDR 0x0016 // 1 byte
#define EEPROM_PRESION_CALIB_MODE_ADDR 0x0017   // 1 byte

#define NUM_LECTURAS 10 // Puedes ajustar este valor para más o menos suavizado.

uint16_t lecturasAnteriores[NUM_LECTURAS];
int indiceLectura = 0;
bool bufferLleno = false;

// Configuración del OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Parámetros de la barra de nivel
#define BAR_WIDTH 124
#define BAR_HEIGHT 10
#define BAR_X 2
#define BAR_Y (SCREEN_HEIGHT - BAR_HEIGHT - 2)

#define MODBUS_BAUDRATE 19200 // Baudrate del Modbus RTU

String modoOperacion; // Variable para almacenar el modo de operación del sistema ESP32

// Pines para modo FLASH y CS de la memoria microSD
const uint8_t flashingPin = 5; // Pin para el LED indicador de FLASHING
const uint8_t flashPin = 25;   // Pin de entrar en modo FLASH
const uint8_t msdCSPin = 33;   // Pin CS de la memoria microSD

// Modbus configuration
const uint8_t dePin = 13;
const uint8_t modbusRxLed = 26;
const uint8_t modbusTxLed = 27;

// Declaracion de las 2 entradas digitales para deteccion de niveles o flujo
const uint8_t din_A8 = 2;
const uint8_t din_A9 = 4;

// Configuración de la UART para el sensor A0221AU
const uint32_t SEN_SONIC_BAUDRATE = 9600; // Baudrate del sensor A0221AU
const uint8_t SEN_SONIC_RX = 12;          // Pin TX del sensor A0221AU_TX---ESP32_RX
const uint8_t SEN_SONIC_TX = 14;          // Pin RX del sensor A0221AU_RX---ESP32_TX No se usa, pero se define para compatibilidad

// Declaracion de 2 entradas analogicas para el sensor de presión y voltaje del numero de nodo
const uint8_t sensorPs1 = 34;         // Sensor de presión
const uint8_t nodoNumeroVoltDiv = 36; // Divisor de tension para detectar el número de nodo

// Variables para indicar el numero de nodo
int voltNodoNumero; // Variable para almacenar el voltaje del divisor de tension del número de nodo
uint8_t nodoNumero; // Variable para almacenar el número de nodo (0-7)

// Variables para el sensor depresion
volatile int minPresionValue = 4095; // Valor mínimo del ADC (inicialmente máximo) para que inicie como "No calibrado"
volatile int maxPresionValue = 0;    // Valor máximo del ADC (inicialmente mínimo) para que inicie como "No calibrado"

volatile bool calibrarPresionT = false;    // Bandera (actual T) para calibrar sensor presion
volatile bool calibrarPresionT_1 = false;  // Bandera (anterior T) para calibrar sensor presion
volatile bool med0_cal1_Presion = false;   // Bandera para modo de calibración del sensor presion (0 = medir, 1 = calibrar)
volatile bool senPresionDetectado = false; // Bandera para indicar si el sensor de presión fue detectado

volatile bool calibradoPresion = false; // Bandera calibración sensor presion  (0 = No calibrado, 1 = Si calibrado)

volatile bool maxPresionCalibrated = false; // Bandera para nivel presion máximo calibrado
volatile bool minPresionCalibrated = false; // Bandera para nivel presion minimo calibrado

String presionStatus;    // Variable para almacenar el estado de calibración
String senPresionEstado; // Variable para almacenar el estado del sensor de presión

// Variables para el sensor sonico A0221AU
volatile int minSonicoValue = 4095; // Valor mínimo del ADC (inicialmente máximo) para que inicie como "No calibrado"
volatile int maxSonicoValue = 0;    // Valor máximo del ADC (inicialmente mínimo) para que inicie como "No calibrado"

volatile bool calibrarSonicoT = false;    // Bandera (actual T) para calibrar sensor sonico
volatile bool calibrarSonicoT_1 = false;  // Bandera (anterior T) para calibrar sensor sonico
volatile bool med0_cal1_Sonico = false;   // Bandera para modo de calibración del sensor sonico (0 = medir, 1 = calibrar)
volatile bool senSonicoDetectado = false; // Bandera para indicar si el sensor sonico A0221AU está detectado

volatile bool calibradoSonico = false; // Bandera calibración sensor sonico (0 = No calibrado, 1 = Si calibrado)

volatile bool maxSonicoCalibrated = false; // Bandera para nivel sonico máximo calibrado
volatile bool minSonicoCalibrated = false; // Bandera para nivel sonico minimo calibrado

String sonicoStatus;    // Variable para almacenar el estado del sensor sonico A0221AU
String senSonicoEstado; // Variable para almacenar el estado del sensor sonico A0221AU

// Variables para estado previo de las varillas digitales
volatile bool lastNivelMax;    // Estado previo de la varilla digital de nivel maximo
volatile bool lastNivelMin;    // Estado previo de la varilla digital de nivel minimo
volatile bool currentNivelMax; // Estado actual de la varilla digital de nivel maximo
volatile bool currentNivelMin; // Estado actual de la varilla digital de nivel minimo

// PCF8574 configuration
const uint8_t PCF8574_ADDRESS = 0x21;
const uint8_t PWM_PIN = 15;
const uint32_t PWM_FREQ = 2000;
const uint8_t PWM_CHANNEL = 0;
const uint8_t PWM_RESOLUTION = 8;

uint8_t pwmActiveTimeBombeo = 10;    // Tiempo (S) activo del PWM de bombeo (para que no sea 0)
uint8_t pwmInactiveTimeBombeo = 10;  // Tiempo (S) inactivo del PWM de bombeo (para que no sea 0)
uint8_t pwmActiveTimeMonitor = 10;   // Tiempo (S) activo del PWM de monitor (para que no sea 0)
uint8_t pwmInactiveTimeMonitor = 10; // Tiempo (S) inactivo del PWM de monitor (para que no sea 0)
bool bombeo_Reposo = false;          // Variable para almacenar el estado de la(s)  bomba(s)

// Configuración de variables
bool selSonicoPresion = 0;   // Variable para seleccionar SensorSonico = 0 o SensorPresion = 1
uint16_t nivelAdcPresion;    // Variable para almacenar la conversion ADC del sensor de presión
uint16_t nivelUartSonico;    // Variable para almacenar la lectura del sensor ultra sonico A0221AU
int8_t nivelPresionEscalado; // Variable para almacenar el nivel de presión escalado (0-100)
int8_t nivelSonicoEscalado;  // Variable para almacenar el nivel sonico escalado (0-100)
int8_t nivelPresionFiltrado; // Variable para almacenar el nivel presión filtrado
int8_t nivelSonicoFiltrado;  // Variable para almacenar el nivel sonico filtrado
bool flujoDin;               // Variable para almacenar el estado del flujo (PCF8574_P5)
bool nivelMaxDin;            // Variable para almacenar el estado del nivel máximo (PCF8574_P4)
bool nivelMedioDin;          // Variable para almacenar el estado del nivel medio (PCF8574_P3)
bool nivelMinDin;            // Variable para almacenar el estado del nivel mínimo (PCF8574_P2)

bool auxiliarInputReg0[16];   // Array auxiliar para cargar datos en inputRegisters[0]
bool auxiliarInputReg1[16];   // Array auxiliar para cargar datos en inputRegisters[1]
bool auxiliarHoldingReg0[16]; // Array auxiliar para ectraer datos de holdingRegisters[0]

uint8_t bufferSonic[4];

typedef struct __attribute__((packed, aligned(4)))
{
    uint16_t holdingRegisters[HOLD_REGS]; // E <--- M
} RxData;
RxData ModbusRxData;

typedef struct __attribute__((packed, aligned(4)))
{
    uint16_t inputRegisters[INPUT_REGS]; // E ---> M
} TxData;
TxData ModbusTxData;

// Initialize ModbusRTUSlave
ModbusRTUSlave modbus(Serial2, dePin);

// Mutex para protección de datos compartidos
SemaphoreHandle_t DataMutex = NULL;
// NUEVO: Mutex para la salida serial (Serial Monitor)
SemaphoreHandle_t SerialMutex = NULL;
const TickType_t mutexCreationTimeout = pdMS_TO_TICKS(2000); // 2 segundos para crear mutex
const TickType_t errorDisplayTime = pdMS_TO_TICKS(3000);     // 3 segundos mensaje error
String mutexEstado;                                          // Variable para almacenar el estado del mutex

void PrepararDatosRx()
{
    selSonicoPresion = bitRead(ModbusRxData.holdingRegisters[0], 0); // 0 = Sonico, 1 = Presion
    if (selSonicoPresion == 0)                                       // 0 = Sonico
    {
        calibrarSonicoT = bitRead(ModbusRxData.holdingRegisters[0], 1);

        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.printf("ModbusRxData.holdingRegisters[0]): %04X\n", ModbusRxData.holdingRegisters[0]);
            Serial.printf("selSonicoPresion: %d\n", selSonicoPresion);
            Serial.printf("calibrarSonicoT: %d\n", calibrarSonicoT);
            xSemaphoreGive(SerialMutex);
        }
    }
    else if (selSonicoPresion == 1) // 1 = Presion
    {
        calibrarPresionT = bitRead(ModbusRxData.holdingRegisters[0], 1);

        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.printf("ModbusRxData.holdingRegisters[0]): %04X\n", ModbusRxData.holdingRegisters[0]);
            Serial.printf("selSonicoPresion: %d\n", selSonicoPresion);
            Serial.printf("calibrarPresionT: %d\n", calibrarPresionT);
            xSemaphoreGive(SerialMutex);
        }
    }

    switch (nodoNumero) // Determinar el nodo y preparar los datos de Modbus
    {
    case 2:
        bombeo_Reposo = bitRead(ModbusRxData.holdingRegisters[0], 7); // 0 = Reposo, 1 = Bombeo
        break;
    case 3:
        bombeo_Reposo = bitRead(ModbusRxData.holdingRegisters[0], 6); // 0 = Reposo, 1 = Bombeo
        break;
    case 4:
        bombeo_Reposo = bitRead(ModbusRxData.holdingRegisters[0], 6) || bitRead(ModbusRxData.holdingRegisters[0], 7);
        bombeo_Reposo = false; // Forzar a Reposo la bomba
        break;
    default:
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.printf("Error: El valor de N (%d) debe ser 2, 3, o 4.\n", nodoNumero);
            xSemaphoreGive(SerialMutex);
        }
        break;
    }

    pwmActiveTimeBombeo = (uint8_t)ModbusRxData.holdingRegisters[3];           // Tiempo (S) pwmActiveTimeBombeo
    pwmInactiveTimeBombeo = (uint8_t)(ModbusRxData.holdingRegisters[3] >> 8);  // Tiempo (S) pwmInactiveTimeBombeo
    pwmActiveTimeMonitor = (uint8_t)ModbusRxData.holdingRegisters[4];          // Tiempo (S) pwmActiveTimeMonitor
    pwmInactiveTimeMonitor = (uint8_t)(ModbusRxData.holdingRegisters[4] >> 8); // Tiempo (S) pwmInactiveTimeMonitor

    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.printf("pwmActiveTimeBombeo: %d\n", pwmActiveTimeBombeo);
        Serial.printf("pwmInactiveTimeBombeo: %d\n", pwmInactiveTimeBombeo);
        Serial.printf("pwmActiveTimeMonitor: %d\n", pwmActiveTimeMonitor);
        Serial.printf("pwmInactiveTimeMonitor: %d\n", pwmInactiveTimeMonitor);

        xSemaphoreGive(SerialMutex);
    }
}

uint16_t SuavizarLectura(uint16_t lecturaActual)
{
    lecturasAnteriores[indiceLectura] = lecturaActual;
    indiceLectura++;

    if (indiceLectura >= NUM_LECTURAS)
    {
        indiceLectura = 0;
        bufferLleno = true;
    }

    int lecturasTotales = bufferLleno ? NUM_LECTURAS : indiceLectura;
    uint32_t suma = 0;
    for (int i = 0; i < lecturasTotales; i++)
    {
        suma += lecturasAnteriores[i];
    }

    return suma / lecturasTotales;
}

void mensajesFlash(String modoOpe, String mensaje1, String mensaje2)
{
    // Mostrar mensajes en OLED
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(modoOpe);
    display.println(mensaje1);
    display.println(mensaje2);
    display.display();
}

bool UpdateFirmware(const String &filename)
{
    File firmwareFile = SD.open(filename);
    if (!firmwareFile)
    {
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("No se pudo abrir el archivo de firmware: " + filename);
            xSemaphoreGive(SerialMutex);
        }
        mensajesFlash(modoOperacion, "*.BIN", "ERROR");
        delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
        return false;
    }

    size_t firmwareSize = firmwareFile.size();
    if (!Update.begin(firmwareSize))
    { // Inicia la actualización
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("Error al iniciar la actualización.");
            xSemaphoreGive(SerialMutex);
        }
        mensajesFlash(modoOperacion, "FLASH INIT", "ERROR");
        delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
        firmwareFile.close();
        return false;
    }

    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println("Actualizando firmware desde: " + filename);
        xSemaphoreGive(SerialMutex);
    }
    mensajesFlash(modoOperacion, "FLASHING", filename);
    delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
    digitalWrite(flashingPin, HIGH);
    while (firmwareFile.available())
    {
        uint8_t buffer[128];
        size_t bytesRead = firmwareFile.read(buffer, sizeof(buffer));
        Update.write(buffer, bytesRead);
    }

    if (Update.end(true))
    { // Finaliza la actualización
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("Actualización completada.");
            xSemaphoreGive(SerialMutex);
        }
        mensajesFlash(modoOperacion, "FLASH OK", "");
        delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
        firmwareFile.close();
        return true;
    }
    else
    {
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("Error en la actualización: " + String(Update.getError()));
            xSemaphoreGive(SerialMutex);
        }
        mensajesFlash(modoOperacion, "FLASH", "ERROR");
        delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
        firmwareFile.close();
        return false;
    }
}

void FlashSystem()
{
    mensajesFlash(modoOperacion, "", "");
    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println("Modo Flash");
        xSemaphoreGive(SerialMutex);
    }

    // Inicializar microSD
    if (!SD.begin(msdCSPin))
    {
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("Error al inicializar la tarjeta SD.");
            xSemaphoreGive(SerialMutex);
        }
        mensajesFlash(modoOperacion, "MICROSD", "ERROR");
        delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
        return;
    }
    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println("Tarjeta SD inicializada correctamente.");
        xSemaphoreGive(SerialMutex);
    }
    mensajesFlash(modoOperacion, "MICROSD", "OK");
    delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje

    // Leer el índice del programa seleccionado
    int programIndex = nodoNumero;
    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println("Índice del programa seleccionado: " + String(programIndex));
        xSemaphoreGive(SerialMutex);
    }

    // Determinar el nombre del archivo
    String programName = "/nodo" + String(programIndex) + ".bin";
    mensajesFlash(modoOperacion, "nodo", String(programIndex) + ".bin");
    delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje

    // Intentar actualizar el firmware
    if (UpdateFirmware(programName))
    {
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("Actualización exitosa, reiniciando...");
            xSemaphoreGive(SerialMutex);
        }
        mensajesFlash(modoOperacion, "FLASH OK", "");
        delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
        mensajesFlash(modoOperacion, "BOOTTING", "...");
        delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
        ESP.restart();
    }
    else
    {
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("Error en la actualización del firmware.");
            xSemaphoreGive(SerialMutex);
        }
        mensajesFlash(modoOperacion, "FLASH", "ERROR");
        delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
    }
}

void showOledMessage(String msg1, String msg2, String msg3, String msg4, int delayTime1, int delayTime2, int delayTime3, int delayTime4)
{
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println(msg1);
    delay(delayTime1);
    display.display();
    display.println(msg2);
    delay(delayTime2);
    display.display();
    display.println(msg3);
    delay(delayTime3);
    display.display();
    display.println(msg4);
    delay(delayTime4);
    display.display();
    delay(1000); // Esperar 1 segundo para que el usuario vea el mensaje
}

void rebootWithMessage(const char *reason)
{
    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.printf("[Watchdog] Reinicio por: %s\n", reason);
        xSemaphoreGive(SerialMutex);
    }

    // Configurar watchdog corto para reinicio forzado
    esp_task_wdt_init(1, true); // 1 segundo
    while (1)
    {
    } // Espera el reinicio
}

bool waitForStableHigh()
{
    const int timeout = 100;  // ms
    const int stableTime = 5; // ms
    unsigned long startTime = millis();
    unsigned long highStartTime = 0;

    while (millis() - startTime < timeout)
    {
        if (digitalRead(SEN_SONIC_RX) == HIGH)
        {
            if (highStartTime == 0)
            {
                highStartTime = millis();
            }
            else if (millis() - highStartTime >= stableTime)
            {
                return true; // Condición cumplida
            }
        }
        else
        {
            highStartTime = 0; // Reset al detectar LOW
        }
        delayMicroseconds(10);
    }
    return false; // Timeout alcanzado
}

void systemInit()
{
    // Inicializar OLED
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    {
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("[OLED] Error al iniciar");
            xSemaphoreGive(SerialMutex);
        }
    }
    else
    {
        showOledMessage(" --Setup--", "", " Starting", "   system", 000, 000, 000, 000);
        delay(2000); // Esperar 1 segundo para que el usuario vea el mensaje
    }

    // Configurar Watchdog solo para inicialización (3 segundos)
    // esp_task_wdt_init(3, true);

    // Intentar crear mutex con timeout
    TickType_t startTime = xTaskGetTickCount();
    while ((xTaskGetTickCount() - startTime) < mutexCreationTimeout)
    {
        DataMutex = xSemaphoreCreateMutex();
        if (DataMutex != NULL)
        {
            mutexEstado = "Mutex   OK";
            // NUEVO: Uso de mutex para serial
            if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
            {
                Serial.println("[Init] Mutex creado correctamente");
                xSemaphoreGive(SerialMutex);
            }
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    if (DataMutex == NULL)
    {
        mutexEstado = "Mutex   ERR";
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("[Init] Error al crear mutex");
            xSemaphoreGive(SerialMutex);
        }
    }

    senSonicoEstado = "Sonic   NDE";
    if (waitForStableHigh()) // Espera a que SEN_SONIC_RX esté en HIGH estable por 5ms
    {
        unsigned long startTime = millis();
        while (true)
        {
            if (SenSonicSerial.available() >= 4)
            {
                senSonicoEstado = "Sonic   OK";
                // NUEVO: Uso de mutex para serial
                if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
                {
                    Serial.println("[Init] Sonic   OK");
                    xSemaphoreGive(SerialMutex);
                }
                break;
            }
            if (millis() - startTime >= 300)
            {
                senSonicoEstado = "Sonic   ERR";
                // NUEVO: Uso de mutex para serial
                if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
                {
                    Serial.println("[Init] Sonic   ERR");
                    xSemaphoreGive(SerialMutex);
                }
                break;
            }
            delay(1);
        }
    }

    // Mutex creado: Desactivar Watchdog
    // esp_task_wdt_deinit();

    showOledMessage(" --Setup--", "System  OK", mutexEstado, senSonicoEstado, 500, 1000, 1000, 1000);
    vTaskDelay(errorDisplayTime); // Esperar 3 segundos para que el usuario vea el mensaje
    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println("[Init] Mutex creado");
        xSemaphoreGive(SerialMutex);
    }
}

void GetNodoNumero()
{
    // Leer entradas digitales y combinarlas en un índice binario
    if (voltNodoNumero <= 1425)
    {
        nodoNumero = 0;
    }
    else if (voltNodoNumero >= 1426 && voltNodoNumero <= 1603)
    {
        nodoNumero = 4;
    }
    else if (voltNodoNumero >= 1604 && voltNodoNumero <= 1806)
    {
        nodoNumero = 2;
    }
    else if (voltNodoNumero >= 1807 && voltNodoNumero <= 2061)
    {
        nodoNumero = 6;
    }
    else if (voltNodoNumero >= 2062 && voltNodoNumero <= 2405)
    {
        nodoNumero = 1;
    }
    else if (voltNodoNumero >= 2406 && voltNodoNumero <= 2879)
    {
        nodoNumero = 5;
    }
    else if (voltNodoNumero >= 2880 && voltNodoNumero <= 3630)
    {
        nodoNumero = 3;
    }
    else if (voltNodoNumero >= 3631)
    {
        nodoNumero = 7;
    }
}

void mostrarNumeroNodoOLED()
{
    String texto = "N" + String(nodoNumero);
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(98, 0);
    display.print(texto);
    display.display();
    delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
}

void LimpiarBuffer()
{
    uint32_t startTime = millis();
    int bytesDescartados = 0;
    while (SenSonicSerial.available() > 0 && (millis() - startTime) < 20)
    {
        SenSonicSerial.read();
        bytesDescartados++;
    }
    // Serial.print("Descartados: ");
    // Serial.println(bytesDescartados);
}

void MostrarDatosEnOLED(String modoOp, String edoCalib, String edoBomba, String edoFlujo)
{
    // Caracteres para animación (rotación inversa)
    static const char animChars[] = {'\\', '-', '/', '|'};
    static int8_t animIndex = 0; // Índice del carácter actual
    uint16_t w, h;
    int16_t x1, y1;

    String textoN = "N" + String(nodoNumero);

    display.setTextSize(2);
    display.clearDisplay(); // Limpiar la pantalla OLED
    display.setCursor(0, 0);
    display.print(modoOp); // Mostrar el modo de operación
    display.setCursor(60, 0);
    display.print(animChars[animIndex]); // Mostrar el carácter de animación
    display.setCursor(98, 0);
    display.print(textoN); //  Mostrar el número de nodo

    display.getTextBounds(edoCalib, 0, 0, &x1, &y1, &w, &h); // Calcular la posición para centrar el texto
    int16_t x = (SCREEN_WIDTH - w) / 2;
    int16_t y = (SCREEN_HEIGHT - h) / 2;

    display.setCursor(x, y);
    display.print(edoCalib); // Mostrar el estado de la calibración
    display.setCursor(0, y + 4);
    display.print(edoBomba); // Mostrar el estado de la bomba
    display.setCursor(112, y + 4);
    display.print(edoFlujo); // Mostrar el estado de el flujo
    display.display();

    animIndex = (animIndex + 3) % 4; // Rotar caracter de animación entre 0 y 3
}

void MostrarNivelEscaladoEnOLED(String modoOp, uint8_t nivelPorcentaje, String edoBomba, String edoFlujo)
{
    static const char animChars[] = {'\\', '-', '/', '|'};
    static int8_t animIndex = 0;
    static uint8_t updateOled = 0;
    uint16_t w, h;
    int16_t x1, y1;

    updateOled++;
    bool updateMainContent = (updateOled % 5 == 0);

    if (updateMainContent)
    {
        // --- Solo se ejecuta cada 5 veces ---
        display.clearDisplay(); // Limpiar solo cuando se actualiza el contenido principal

        String textoN = "N" + String(nodoNumero);

        // Parte superior (modo, animación y número de nodo)
        display.setTextSize(2); // Limpiar la pantalla OLED
        display.setCursor(0, 0);
        display.print(modoOp); // Mostrar el modo de operación
        display.setCursor(60, 0);
        display.print(animChars[animIndex]); // Mostrar el carácter de animación
        display.setCursor(98, 0);
        display.print(textoN); // Mostrar el número de nodo

        // Contenido principal (porcentaje y barra de progreso)
        display.setTextSize(3);
        display.getTextBounds(String(nivelPorcentaje) + "%", 0, 0, &x1, &y1, &w, &h);
        int16_t x = (SCREEN_WIDTH - w) / 2;
        int16_t y = (SCREEN_HEIGHT - h) / 2;
        display.setCursor(x, y);

        if ((modoOp == "RUNS") || (modoOp == "RUNP")) // Mostrar porcentaje y barra de progreso solo en modos RUNS o RUNP
        {
            display.print(String(nivelPorcentaje) + "%");
            display.drawRect(BAR_X - 1, BAR_Y - 1, BAR_WIDTH + 2, BAR_HEIGHT + 2, SSD1306_WHITE);
            int filled = (BAR_WIDTH * nivelPorcentaje) / 100;
            display.fillRect(BAR_X, BAR_Y, filled, BAR_HEIGHT, SSD1306_WHITE);
        }
        else if (modoOp == "NSEN") // Si no se dtecta el sensor sonico A0221AU
        {
            display.print("NSEN");
        }

        display.setTextSize(2);
        display.setCursor(0, y + 4);
        display.print(edoBomba); // Mostrar el estado de la bomba
        display.setCursor(112, y + 4);
        display.print(edoFlujo); // Mostrar el estado del flujo
    }
    else
    {
        // --- Actualización suave del carácter animado (sin borrar pantalla) ---
        display.setTextSize(2);
        display.fillRect(60, 0, 12, 16, SSD1306_BLACK);
        display.setCursor(60, 0);
        display.print(animChars[animIndex]); // Escribe el nuevo carácter
    }

    display.display();
    animIndex = (animIndex + 3) % 4; // Rotación inversa (0 → 3 → 2 → 1 → 0...)
}

void InicializarOLED()
{
    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println("[OLED] Inicializando OLED...");
        xSemaphoreGive(SerialMutex);
    }
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    {
        for (;;)
            ;
    }
    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println("[OLED] OLED inicializado correctamente.");
        xSemaphoreGive(SerialMutex);
    }
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);

    // Crear el texto con el carácter de animación
    String texto = "OLED OK";

    // Calcular la posición para centrar el texto
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds(texto, 0, 0, &x1, &y1, &w, &h);
    int16_t x = (SCREEN_WIDTH - w) / 2;
    int16_t y = (SCREEN_HEIGHT - h) / 2;

    // Mostrar el texto
    display.setCursor(x, y);
    display.print(texto);
    display.display();
    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println("[OLED] OLED OK");
        xSemaphoreGive(SerialMutex);
    }

    delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
    display.clearDisplay();
    delay(1000);
}

void BlinkModbusLeds()
{
    // Indica actividad de Modbus RTU
    digitalWrite(modbusRxLed, HIGH);
    vTaskDelay(10 / portTICK_PERIOD_MS);
    digitalWrite(modbusRxLed, LOW);
    vTaskDelay(10 / portTICK_PERIOD_MS);
    digitalWrite(modbusTxLed, HIGH);
    vTaskDelay(10 / portTICK_PERIOD_MS);
    digitalWrite(modbusTxLed, LOW);
}

// Función para escribir 1 byte en la EEPROM
void writeEEPROM(uint16_t address, uint8_t data)
{
    Wire.beginTransmission(EEPROM_I2C_ADDRESS);
    Wire.write((uint8_t)(address >> 8));   // MSB
    Wire.write((uint8_t)(address & 0xFF)); // LSB
    Wire.write(data);
    Wire.endTransmission();
    delay(5); // Tiempo de escritura de la EEPROM
}

// Función para leer 1 byte de la EEPROM
uint8_t readEEPROM(uint16_t address)
{
    Wire.beginTransmission(EEPROM_I2C_ADDRESS);
    Wire.write((uint8_t)(address >> 8));   // MSB
    Wire.write((uint8_t)(address & 0xFF)); // LSB
    Wire.endTransmission();
    Wire.requestFrom(EEPROM_I2C_ADDRESS, 1);
    return Wire.read();
}

// Función para escribir un entero de 2 bytes en la EEPROM
void writeEEPROM2Bytes(uint16_t address, uint16_t data)
{
    writeEEPROM(address, (uint8_t)(data >> 8));       // MSB
    writeEEPROM(address + 1, (uint8_t)(data & 0xFF)); // LSB
}

// Función para leer un entero de 2 bytes de la EEPROM
uint16_t readEEPROM2Bytes(uint16_t address)
{
    uint8_t msb = readEEPROM(address);
    uint8_t lsb = readEEPROM(address + 1);
    return (msb << 8) | lsb;
}

// Función para cargar los valores de calibración del sensor sonico desde la EEPROM
void loadSonicoCalibrationFromEEPROM()
{
    maxSonicoValue = readEEPROM2Bytes(EEPROM_MAX_SONIC_VAL_ADDR);
    minSonicoValue = readEEPROM2Bytes(EEPROM_MIN_SONIC_VAL_ADDR);
    maxSonicoCalibrated = readEEPROM(EEPROM_MAX_SONIC_CAL_STAT_ADDR);
    minSonicoCalibrated = readEEPROM(EEPROM_MIN_SONIC_CAL_STAT_ADDR);
    calibradoSonico = readEEPROM(EEPROM_SONIC_CALIB_STATUS_ADDR);
    // calibrarSonico = readEEPROM(EEPROM_SONIC_CALIB_MODE_ADDR);
    //  NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.print("maxSonicoValue ");
        Serial.println(maxSonicoValue);
        Serial.print("minSonicoValue ");
        Serial.println(minSonicoValue);
        Serial.print("maxSonicoCalibrated ");
        Serial.println(maxSonicoCalibrated);
        Serial.print("maxSonicoCalibrated ");
        Serial.println(minSonicoCalibrated);
        Serial.print("calibradoSonico ");
        Serial.println(calibradoSonico);
        Serial.print("calibrarSonico ");
        // Serial.println(calibrarSonico);
        xSemaphoreGive(SerialMutex);
    }
}

// Función para guardar los valores de calibración del sensor sonico en la EEPROM
void saveSonicoCalibrationToEEPROM()
{
    writeEEPROM2Bytes(EEPROM_MAX_SONIC_VAL_ADDR, maxSonicoValue);
    writeEEPROM2Bytes(EEPROM_MIN_SONIC_VAL_ADDR, minSonicoValue);
    writeEEPROM(EEPROM_MAX_SONIC_CAL_STAT_ADDR, maxSonicoCalibrated);
    writeEEPROM(EEPROM_MIN_SONIC_CAL_STAT_ADDR, minSonicoCalibrated);
    writeEEPROM(EEPROM_SONIC_CALIB_STATUS_ADDR, calibradoSonico);
    // writeEEPROM(EEPROM_SONIC_CALIB_MODE_ADDR, calibrarSonico);
    //  NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.print("EEPROM_MAX_SONIC_VAL_ADDR  ");
        Serial.println(maxSonicoValue);
        Serial.print("EEPROM_MIN_SONIC_VAL_ADDR ");
        Serial.println(minSonicoValue);
        Serial.print("EEPROM_MAX_SONIC_CAL_STAT_ADDR  ");
        Serial.println(maxSonicoCalibrated);
        Serial.print("EEPROM_MIN_SONIC_CAL_STAT_ADDR ");
        Serial.println(minSonicoCalibrated);
        Serial.print("EEPROM_SONIC_CALIB_STATUS_ADDR  ");
        Serial.println(calibradoSonico);
        Serial.print("EEPROM_SONIC_CALIB_MODE_ADDR ");
        // Serial.println(calibrarSonico);
        xSemaphoreGive(SerialMutex);
    }
}

// Función para cargar los valores de calibración del sensor de presión desde la EEPROM
void loadPresionCalibrationFromEEPROM()
{
    maxPresionValue = readEEPROM2Bytes(EEPROM_MAX_PRESION_VAL_ADDR);
    minPresionValue = readEEPROM2Bytes(EEPROM_MIN_PRESION_VAL_ADDR);
    maxPresionCalibrated = readEEPROM(EEPROM_MAX_PRESION_CAL_STAT_ADDR);
    minPresionCalibrated = readEEPROM(EEPROM_MIN_PRESION_CAL_STAT_ADDR);
    calibradoPresion = readEEPROM(EEPROM_PRESION_CALIB_STATUS_ADDR);
    // calibrarSensorPresion = readEEPROM(EEPROM_PRESION_CALIB_MODE_ADDR);
    //  NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.print("maxPresionValue ");
        Serial.println(maxPresionValue);
        Serial.print("minPresionValue ");
        Serial.println(minPresionValue);
        Serial.print("maxPresionCalibrated ");
        Serial.println(maxPresionCalibrated);
        Serial.print("minPresionCalibrated ");
        Serial.println(minPresionCalibrated);
        Serial.print("calibradoPresion ");
        Serial.println(calibradoPresion);
        Serial.print("calibrarSensorPresion ");
        // Serial.println(calibrarSensorPresion);
        xSemaphoreGive(SerialMutex);
    }
}

// Función para guardar los valores de calibración del sensor de presión en la EEPROM
void savePresionCalibrationToEEPROM()
{
    writeEEPROM2Bytes(EEPROM_MAX_PRESION_VAL_ADDR, maxPresionValue);
    writeEEPROM2Bytes(EEPROM_MIN_PRESION_VAL_ADDR, minPresionValue);
    writeEEPROM(EEPROM_MAX_PRESION_CAL_STAT_ADDR, maxPresionCalibrated);
    writeEEPROM(EEPROM_MIN_PRESION_CAL_STAT_ADDR, minPresionCalibrated);
    writeEEPROM(EEPROM_PRESION_CALIB_STATUS_ADDR, calibradoPresion);
    // writeEEPROM(EEPROM_PRESION_CALIB_MODE_ADDR, calibrarSensorPresion);
    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.print("EEPROM_MAX_PRESION_VAL_ADDR  ");
        Serial.println(maxPresionValue);
        Serial.print("EEPROM_MIN_PRESION_VAL_ADDR ");
        Serial.print(minPresionValue);
        Serial.print("EEPROM_MAX_PRESION_CAL_STAT_ADDR  ");
        Serial.println(maxPresionCalibrated);
        Serial.print("EEPROM_MIN_PRESION_CAL_STAT_ADDR ");
        Serial.print(minPresionCalibrated);
        Serial.print("EEPROM_PRESION_CALIB_STATUS_ADDR  ");
        Serial.println(calibradoPresion);
        Serial.print("EEPROM_PRESION_CALIB_MODE_ADDR ");
        // Serial.print(calibrarSensorPresion);
        xSemaphoreGive(SerialMutex);
    }
}

void NivelSonico()
{
    // Esperar 5ms inicio (Le puse 5ms porque el sensor A0221AU envía datos cada 100ms y esta en IDEL  por lo menos 90ms)
    // es para asegurar que el primer byte que se reciba sea el encabezado 0xFF

    if (waitForStableHigh()) // Espera a que SEN_SONIC_RX esté en HIGH estable por 5ms
    {
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("RX estable, leyendo datos del sensor A0221AU...");
            xSemaphoreGive(SerialMutex);
        }
        LimpiarBuffer(); // Limpia el buffer de la UART del sensor A0221AU

        // Bucle para esperar hasta que haya al menos 4 bytes disponibles o se alcance el timeout de 100 ms
        unsigned long startTime = millis();
        while (SenSonicSerial.available() < 4)
        {
            if (millis() - startTime >= 100)
            {
                break; // Timeout de 100 ms alcanzado
            }
            delay(1);
        }

        // Leer los 4 bytes del sensor A0221AU
        for (int i = 0; i < 4; i++)
        {
            bufferSonic[i] = SenSonicSerial.read();
        }
        // Verificar el encabezado del paquete
        if (bufferSonic[0] == 0xFF)
        {
            uint8_t checksum = (bufferSonic[0] + bufferSonic[1] + bufferSonic[2]) & 0xFF;

            if (checksum == bufferSonic[3])
            {
                nivelUartSonico = ((uint16_t)bufferSonic[1] << 8) | bufferSonic[2];
                senSonicoEstado = "Sonic   OK";
            }
            else
            {
                senSonicoEstado = "Sonic ERR";
            }
        }
    }
    else
    {
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("RX no estable, descartando datos.");
            xSemaphoreGive(SerialMutex);
        }
        nivelUartSonico = 0;           // Asignar 0 si no se recibe un encabezado válido
        senSonicoEstado = "Sonic NDE"; // Establecemos el estado del sensor sonico A0221AU (No Detectado)
    }

    if (senSonicoEstado == "Sonic   OK")
    {
        senSonicoDetectado = true;
        switch (med0_cal1_Sonico) // 0 = Medir, 1 = Calibrar
        {
        case false:                     // Run (Monitor)
            modoOperacion = "RUNS";     // Modo de operación: RUNS
            lastNivelMax = nivelMaxDin; // Guarda el estado previo de la varilla digital de nivel máximo
            lastNivelMin = nivelMinDin; // Guarda el estado previo de la varilla digital de nivel mínimo

            // Se obtiene el valor escalado sin filtrar
            nivelSonicoEscalado = map(nivelUartSonico, minSonicoValue, maxSonicoValue, 0, 100);
            // AQUI se aplica el filtro de media móvil
            nivelSonicoFiltrado = SuavizarLectura(nivelSonicoEscalado);
            MostrarNivelEscaladoEnOLED(modoOperacion, nivelSonicoFiltrado, "B", "F"); // Mostrar en OLED
            break;
        case true:                         // Calibrar
            modoOperacion = "CALS";        // Modo de operación: CALS
            currentNivelMax = nivelMaxDin; // Guarda el estado actual de la varilla digital de nivel máximo
            currentNivelMin = nivelMinDin; // Guarda el estado actual de la varilla digital de nivel mínimo

            // Detectar transición de nivel máximo ( 01 o 10)
            if (lastNivelMax != currentNivelMax)
            {
                maxSonicoValue = nivelUartSonico; // Guardar valor del ADC_Sonico
                maxSonicoCalibrated = true;       // Marcar máximo sonico como calibrado
                sonicoStatus = "CAL H";           // Actualizar estado de calibración sonico
                saveSonicoCalibrationToEEPROM();  // Guardar en EEPROM
                if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
                {
                    Serial.println("Max sonico: " + String(maxSonicoValue) + " - Guardado en EEPROM");
                    xSemaphoreGive(SerialMutex);
                }
            }
            // Detectar transición de nivel mínimo ( 0 a 1 o 1 a 0)
            if (lastNivelMin != currentNivelMin)
            {
                minSonicoValue = nivelUartSonico; // Guardar valor mínimo del ADC
                minSonicoCalibrated = true;       // Marcar mínimo como calibrado
                sonicoStatus = "CAL L";           // Actualizar estado de calibración
                saveSonicoCalibrationToEEPROM();  // Guardar en EEPROM
                if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
                {
                    Serial.println("Min sonico: " + String(minSonicoValue) + " - Guardado en EEPROM");
                    xSemaphoreGive(SerialMutex);
                }
            }

            if (minSonicoCalibrated == LOW && maxSonicoCalibrated == LOW)
            {
                sonicoStatus = "CAL...";
            }

            // Verificar si la calibración está completa
            if (maxSonicoCalibrated && minSonicoCalibrated)
            {
                if ((maxSonicoValue < minSonicoValue) || (maxSonicoValue == 0 && minSonicoValue == 0))
                {
                    sonicoStatus = "CAL ERR"; // Actualizar estado de calibración";
                    calibradoSonico = false;  // Marcar sensor sonico como "no calibrado"
                }
                else if (maxSonicoValue > minSonicoValue)
                {
                    sonicoStatus = "CAL OK";         // Actualizar estado de calibración";
                    med0_cal1_Sonico = false;        // Desactivar modo calibración de sensor sonico
                    calibradoSonico = true;          // Marcar sensor sonico como "calibrado"
                    saveSonicoCalibrationToEEPROM(); // Guardar calibradoSonico en EEPROM
                    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
                    {
                        Serial.println("Calibración sonico exitosa guardada en EEPROM");
                        xSemaphoreGive(SerialMutex);
                    }
                }
            }
            lastNivelMax = currentNivelMax; // Guarda el estado previo de la varilla digital de nivel máximo
            lastNivelMin = currentNivelMin; // Guarda el estado previo de la varilla digital de nivel mínimo

            nivelSonicoEscalado = 255;                                 // Evitar división por cero si no está calibrado
            MostrarDatosEnOLED(modoOperacion, sonicoStatus, "B", "F"); // Mostrar en OLED
            break;
        }
    }
    else
    {
        senSonicoDetectado = false;
        switch (med0_cal1_Sonico) // 0 = Medir, 1 = Calibrar
        {
        case false:                 // Run (Monitor)
            modoOperacion = "RUNS"; // Modo de operación: RUNS
            sonicoStatus = "NO SEN";
            MostrarDatosEnOLED(modoOperacion, sonicoStatus, "B", "F"); // Mostrar en OLED
            break;
        case true:                  // Calibrar
            modoOperacion = "CALS"; // Modo de operación: CALS
            sonicoStatus = "NO SEN";
            MostrarDatosEnOLED(modoOperacion, sonicoStatus, "B", "F"); // Mostrar en OLED
            break;
        }
    }

    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.printf("Nivel sonico: %d\n", nivelSonicoFiltrado);
        xSemaphoreGive(SerialMutex);
    }

    // Toma el mutex
    if (xSemaphoreTake(DataMutex, portMAX_DELAY) == pdTRUE)
    {
        auxiliarInputReg0[8] = maxSonicoCalibrated;
        auxiliarInputReg0[9] = minSonicoCalibrated;
        auxiliarInputReg0[10] = calibradoSonico;
        auxiliarInputReg0[11] = med0_cal1_Sonico;

        auxiliarInputReg1[0] = senSonicoDetectado;

        ModbusTxData.inputRegisters[2] = nivelSonicoFiltrado;

        xSemaphoreGive(DataMutex); // Libera el mutex
    }
}

void NivelPresion()
{
    nivelAdcPresion = analogRead(sensorPs1); // Lee el valor analógico de D34

    if (nivelAdcPresion > 20) // modo de operación: RUNP (RUN Presión)
    {
        senPresionEstado = "Presion OK";
    }
    else
    {
        // NUEVO: Uso de mutex para serial
        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println("sensor de presión no detectado");
            xSemaphoreGive(SerialMutex);
        }
        nivelAdcPresion = 0;
        senPresionEstado = "Press NDE";
    }

    if (senPresionEstado == "Presion OK")
    {
        senPresionDetectado = true;
        switch (med0_cal1_Presion) // 0 = Medir, 1 = Calibrar
        {
        case false:                     // Run (Monitor)
            modoOperacion = "RUNP";     // Modo de operación: RUNP
            lastNivelMax = nivelMaxDin; // Guarda el estado previo de la varilla digital de nivel máximo
            lastNivelMin = nivelMinDin; // Guarda el estado previo de la varilla digital de nivel mínimo

            // Se obtiene el valor escalado sin filtrar
            nivelPresionEscalado = map(nivelAdcPresion, minPresionValue, maxPresionValue, 0, 100);
            // Asegurar que está entre 0-100
            nivelPresionEscalado = constrain(nivelPresionEscalado, 0, 100);
            // AQUI se aplica el filtro de media móvil
            nivelPresionFiltrado = SuavizarLectura(nivelPresionEscalado);
            MostrarNivelEscaladoEnOLED(modoOperacion, nivelPresionFiltrado, "B", "F");
            break;
        case true:                         // Calibrar
            modoOperacion = "CALP";        // Modo de operación: CALS
            currentNivelMax = nivelMaxDin; // Guarda el estado actual de la varilla digital de nivel máximo
            currentNivelMin = nivelMinDin; // Guarda el estado previo de la varilla digital de nivel mínimo

            // Detectar transición de nivel máximo
            if (lastNivelMax != currentNivelMax)
            {
                maxPresionValue = nivelAdcPresion; // Guardar valor del ADC_Presion
                maxPresionCalibrated = true;       // Marcar máximo presion como calibrado
                presionStatus = "CAL H";           // Actualizar estado de calibración presion
                savePresionCalibrationToEEPROM();  // Guardar en EEPROM
                if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
                {
                    Serial.println("Max presion: " + String(maxPresionValue) + " - Guardado en EEPROM");
                    xSemaphoreGive(SerialMutex);
                }
            }

            // Detectar transición de nivel mínimo
            if (lastNivelMin != currentNivelMin)
            {
                minPresionValue = nivelAdcPresion;
                minPresionCalibrated = true;
                presionStatus = "CAL L";
                savePresionCalibrationToEEPROM(); // Guardar en EEPROM
                if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
                {
                    Serial.println("Min presion: " + String(minPresionValue) + " - Guardado en EEPROM");
                    xSemaphoreGive(SerialMutex);
                }
            }

            if (minPresionCalibrated == LOW && maxPresionCalibrated == LOW)
            {
                sonicoStatus = "CAL...";
            }

            static bool flagEscalar = true;

            // Verificar si la calibración está completa
            if (maxPresionCalibrated && minPresionCalibrated && flagEscalar)
            {
                flagEscalar = false;
                if (maxPresionValue < minPresionValue)
                {
                    presionStatus = "CAL ERR";
                    calibradoPresion = false;
                }
                else if (maxPresionValue > minPresionValue)
                {
                    presionStatus = "CAL OK";
                    med0_cal1_Presion = false; // Desactivar modo calibración de sensor presion
                    calibradoPresion = true;
                    savePresionCalibrationToEEPROM(); // Guardar estado en EEPROM

                    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
                    {
                        Serial.println("Calibración presion exitosa guardada en EEPROM");
                        xSemaphoreGive(SerialMutex);
                    }
                }
            }
            lastNivelMax = currentNivelMax;
            lastNivelMin = currentNivelMin;
            MostrarDatosEnOLED(modoOperacion, presionStatus, "B", "F"); // Mostrar en OLED
            break;
        }
    }
    else
    {
        senPresionDetectado = false;
        switch (med0_cal1_Presion) // 0 = Medir, 1 = Calibrar
        {
        case false:                 // Run (Monitor)
            modoOperacion = "RUNP"; // Modo de operación: RUNS
            sonicoStatus = "NO SEN";
            MostrarDatosEnOLED(modoOperacion, sonicoStatus, "B", "F"); // Mostrar en OLED
            break;
        case true:                  // Calibrar
            modoOperacion = "CALP"; // Modo de operación: CALS
            sonicoStatus = "NO SEN";
            MostrarDatosEnOLED(modoOperacion, sonicoStatus, "B", "F"); // Mostrar en OLED
            break;
        }
    }

    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.printf("Nivel presion: %d\n", nivelPresionFiltrado);
        xSemaphoreGive(SerialMutex);
    }

    // Toma el mutex
    if (xSemaphoreTake(DataMutex, portMAX_DELAY) == pdTRUE)
    {
        auxiliarInputReg0[12] = maxPresionCalibrated;
        auxiliarInputReg0[13] = minPresionCalibrated;
        auxiliarInputReg0[14] = calibradoPresion;
        auxiliarInputReg0[15] = med0_cal1_Presion;

        auxiliarInputReg1[1] = senPresionDetectado;

        ModbusTxData.inputRegisters[3] = nivelPresionFiltrado;
        xSemaphoreGive(DataMutex); // Libera el mutex
    }
}

// Preparar datos para enviar por Modbus RTU
void PrepararDatosTx()
{
    // Empaquetar los 16 booleanos de auxiliarInputReg0[] en un uint16_t
    uint16_t packedAuxBits = 0; // Inicializar todos los bits en 0
    for (int i = 0; i < 16; i++)
    {
        if (auxiliarInputReg0[i])
        {
            packedAuxBits |= (1 << i); // Setear el bit i si el booleano es true
        }
        // Si es false, el bit ya está en 0 por inicialización
    }
    ModbusTxData.inputRegisters[0] = packedAuxBits; // Asignar al registro Modbus

    //  Empaquetar los 16 booleanos de auxiliarInputReg1[] en un uint16_t
    packedAuxBits = 0; // Inicializar todos los bits en 0
    for (int i = 0; i < 16; i++)
    {
        if (auxiliarInputReg1[i])
        {
            packedAuxBits |= (1 << i); // Setear el bit i si el booleano es true
        }
        // Si es false, el bit ya está en 0 por inicialización
    }
    ModbusTxData.inputRegisters[1] = packedAuxBits; // Asignar al registro Modbus
}

void TaskModbusRtu(void *pvParameters)
{
    (void)pvParameters;
    for (;;)
    {
        PrepararDatosTx();
        // Toma el mutex antes de llamar a poll
        if (xSemaphoreTake(DataMutex, portMAX_DELAY) == pdTRUE)
        {
            if (modbus.poll())
            {
                BlinkModbusLeds();
                PrepararDatosRx(); // Datos recibidos desde el Maestro
            }
            xSemaphoreGive(DataMutex); // Libera el mutex después de poll y lectura
        }

        vTaskDelay(1 / portTICK_PERIOD_MS);
    }
}

void TaskReadDins(void *pvParameters) // Task para leer entradas digitales del PCF8574 y GPIOs
{
    (void)pvParameters;

    // Configurar PWM en GPIO15
    ledcSetup(PWM_CHANNEL, PWM_FREQ, PWM_RESOLUTION);
    ledcAttachPin(PWM_PIN, PWM_CHANNEL);

    // Estado inicial de la señal PWM
    bool pwmActive = true;
    ledcWrite(PWM_CHANNEL, 128); // PWM encendido al inicio
    TickType_t lastSwitchTime = xTaskGetTickCount();

    while (1)
    {
        TickType_t currentTime = xTaskGetTickCount();

        // --- Seleccionar tiempos según modo ---
        TickType_t activeTimeTicks, inactiveTimeTicks;
        if (bombeo_Reposo) // modo Bombeo
        {
            activeTimeTicks = pwmActiveTimeBombeo * 1000 / portTICK_PERIOD_MS;
            inactiveTimeTicks = pwmInactiveTimeBombeo * 1000 / portTICK_PERIOD_MS;
        }
        else // modo Monitor
        {
            activeTimeTicks = pwmActiveTimeMonitor * 1000 / portTICK_PERIOD_MS;
            inactiveTimeTicks = pwmInactiveTimeMonitor * 1000 / portTICK_PERIOD_MS;
        }

        // --- Cambiar estado PWM según temporización ---
        if (pwmActive && (currentTime - lastSwitchTime >= activeTimeTicks))
        {
            ledcWrite(PWM_CHANNEL, 0); // Apagar PWM
            pwmActive = false;
            lastSwitchTime = currentTime;
        }
        else if (!pwmActive && (currentTime - lastSwitchTime >= inactiveTimeTicks))
        {
            ledcWrite(PWM_CHANNEL, 128); // Encender PWM
            pwmActive = true;
            lastSwitchTime = currentTime;
        }

        if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.printf("(pwmActive: %d)\n", pwmActive);
            xSemaphoreGive(SerialMutex);
        }

        // --- Leer entradas del PCF8574 solo cuando PWM está activo ---
        if (pwmActive)
        {
            Wire.requestFrom(PCF8574_ADDRESS, (uint8_t)1);
            if (Wire.available())
            {
                if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
                {
                    Serial.println("(Exito al leer PCF8574");
                    xSemaphoreGive(SerialMutex);
                }

                uint8_t pcfData = Wire.read();
                if (xSemaphoreTake(DataMutex, portMAX_DELAY) == pdTRUE)
                {
                    // Leer entradas digitales del PCF8574
                    const uint8_t pinMap[8] = {0, 1, 2, 3, 7, 6, 5, 4}; // P0, P1, P2, P3, P7, P6, P5, P4

                    for (int i = 0; i < 8; i++)
                    {
                        auxiliarInputReg0[i] = !(pcfData & (1 << pinMap[i]));
                    }

                    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
                    {
                        Serial.printf("PCF8574 Data --Nota desordenado por eso se usa Map--: 0x%02X\n", pcfData);
                        Serial.printf("auxiliarInputReg0[0-7]: ");
                        for (int i = 0; i < 8; i++)
                        {
                            Serial.print(auxiliarInputReg0[i]);
                            Serial.print(" ");
                        }
                        Serial.println();
                        xSemaphoreGive(SerialMutex);
                    }

                    auxiliarInputReg1[8] = ~digitalRead(din_A8);
                    auxiliarInputReg1[9] = ~digitalRead(din_A9);

                    // variables para la calibracion de nivel
                    nivelMinDin = auxiliarInputReg0[2]; // PCF8574_P2
                    nivelMaxDin = auxiliarInputReg0[4]; // PCF8574_P7

                    xSemaphoreGive(DataMutex);
                }
            }
            else
            {
                if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
                {
                    Serial.println("Error al leer PCF8574");
                    xSemaphoreGive(SerialMutex);
                }
            }
        }

        // Pequeño delay para no sobrecargar la CPU
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}

void TaskMedirNivel(void *pvParameters) // Task para medir el nivel por presion y ultrasonido
{
    (void)pvParameters;

    while (1)
    {
        switch (selSonicoPresion) // 0 = SensorSonico, 1 = SensorPresion
        {
        case 0:            // Sensor nivel Sonico
            NivelSonico(); // funcion para leer/calibrar el sensor sonico
            if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
            {
                Serial.println("TaskMedirNivel-NivelSonico");
                xSemaphoreGive(SerialMutex);
            }
            break;
        case 1:             // Sensor nivel Presion
            NivelPresion(); // funcion para leer/calibrar el sensor de presion
            // NUEVO: Uso de mutex para serial
            if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
            {
                Serial.println("TaskMedirNivel-NivelPresion");
                xSemaphoreGive(SerialMutex);
            }
            break;
        }
    }
    vTaskDelay(100 / portTICK_PERIOD_MS);
}

void TaskDisparador(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        switch (selSonicoPresion)
        {
        case 0:
            // Detectar flanco de subida (Sonico)
            if (calibrarSonicoT && !calibrarSonicoT_1 && !med0_cal1_Sonico)
            {
                med0_cal1_Sonico = true;
                maxSonicoCalibrated = false;
                minSonicoCalibrated = false;
                calibradoSonico = false;
                sonicoStatus = "CAL...";
            }

            if (!calibrarSonicoT)
            {
                med0_cal1_Sonico = false;
            }
            calibrarSonicoT_1 = calibrarSonicoT;

            if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
            {
                Serial.printf("calibrarSonicoT: %d\n", calibrarSonicoT);
                xSemaphoreGive(SerialMutex);
            }
            break;
        case 1:
            // Detectar flanco de subida (Presion)
            if (calibrarPresionT && !calibrarPresionT_1 && !med0_cal1_Presion)
            {
                med0_cal1_Presion = true;
                maxPresionCalibrated = false;
                minPresionCalibrated = false;
                calibradoPresion = false;
                presionStatus = "CAL...";
            }

            if (calibrarPresionT == LOW)
            {
                med0_cal1_Presion = false;
            }
            calibrarPresionT_1 = calibrarPresionT;

            if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
            {
                Serial.printf("calibrarPresionT: %d\n", calibrarPresionT);
                xSemaphoreGive(SerialMutex);
            }
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(100)); // 100 ms de respiro
    }
}

void setup()
{
    delay(500); // Añade un pequeño delay aquí, 100-500 ms suelen ser suficiente
    Serial.begin(115200);
    // NUEVO: Crear el mutex para la salida serial. Esto debe ser lo primero
    // antes de cualquier otra tarea o llamada a Serial.
    SerialMutex = xSemaphoreCreateMutex();
    // NUEVO: Verificar que el mutex se haya creado correctamente.
    if (SerialMutex == NULL)
    {
        // En un caso real, esto podría ser un problema crítico.
        // Aquí lo manejamos con un mensaje si el monitor está disponible.
        Serial.println("Error al crear el SerialMutex!");
    }
    while (!Serial)
        ;

    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println("Iniciando ESP32-S3 Esclavo (Nodo 2 - Cisterna) con multi-core...");
        xSemaphoreGive(SerialMutex);
    }

    // Inicializar pines IOs
    pinMode(flashingPin, OUTPUT);
    pinMode(flashPin, INPUT);
    pinMode(msdCSPin, OUTPUT);
    pinMode(modbusRxLed, OUTPUT);
    pinMode(modbusTxLed, OUTPUT);
    digitalWrite(flashingPin, LOW);
    digitalWrite(modbusRxLed, LOW);
    digitalWrite(modbusTxLed, LOW);

    // Inicializar entradas digitales
    pinMode(din_A8, INPUT_PULLUP);
    pinMode(din_A9, INPUT_PULLUP);

    // Opcional: Configurar resolución del ADC (por defecto 12 bits)
    analogReadResolution(12); // Resolución: 0-4095

    // Inicializar I2C
    Wire.begin(21, 22); // SDA=GPIO21, SCL=GPIO22

    InicializarOLED(); // Inicializar OLED

    // Leer el voltaje del divisor de tension del número de nodo
    voltNodoNumero = analogRead(nodoNumeroVoltDiv);

    // Obtener el número de nodo
    GetNodoNumero();

    // Verificar si está seleccionado el flasheo
    if (digitalRead(flashPin) == LOW)
    {
        modoOperacion = "FLASH"; // Modo de operación: FLASH
        FlashSystem();           // Llamar a la función de flasheo si el pin está en LOW
    }

    // Inicializar UART1 para el sensor A0221AU
    SenSonicSerial.begin(SEN_SONIC_BAUDRATE, SERIAL_8N1, SEN_SONIC_RX, SEN_SONIC_TX); // UART1: RX=GPIO12, TX=GPIO14
    // Leer en EEPROM los datos de la calibracion  del sensor sonico
    loadSonicoCalibrationFromEEPROM();
    // Leer en EEPROM los datos de la calibracion  del sensor de presion
    loadPresionCalibrationFromEEPROM();

    systemInit(); // Inicializar el sistema

    // Inicializar Serial2 para Modbus
    Serial2.begin(MODBUS_BAUDRATE, SERIAL_8N1, 16, 17);

    // Configurar esclavo Modbus
    modbus.begin(nodoNumero, MODBUS_BAUDRATE, SERIAL_8N1);
    modbus.configureHoldingRegisters(ModbusRxData.holdingRegisters, HOLD_REGS);
    modbus.configureInputRegisters(ModbusTxData.inputRegisters, INPUT_REGS);

    // NUEVO: Uso de mutex para serial
    if (xSemaphoreTake(SerialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println("Modbus RTU Esclavo configurado: ID=2, RX=16, TX=17, DE=13, Baud= MODBUS_BAUDRATE");
        xSemaphoreGive(SerialMutex);
    }

    // Inicializar arrays de datos

    // Configurar afinidad de núcleos
    BaseType_t core1 = 0;
    BaseType_t core2 = 1;

    // Crear tareas
    xTaskCreatePinnedToCore(TaskModbusRtu, "Modbus RTU", 10000, NULL, 2, NULL, core1);
    xTaskCreatePinnedToCore(TaskReadDins, "Leer entradas digitales", 5000, NULL, 1, NULL, core2);
    xTaskCreatePinnedToCore(TaskMedirNivel, "Medir nivel", 5000, NULL, 1, NULL, core2);
    xTaskCreatePinnedToCore(TaskDisparador, "TaskDisparador", 2048, NULL, 1, NULL, core1);
    // Eliminar la tarea de loop
    vTaskDelete(NULL);
}

void loop()
{
    // No se ejecuta
}
