#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <ModbusRTUSlave.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <SD.h>
#include <SPI.h>
#include <Update.h>

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

//---------------help
unsigned long previousMillis = 0; // Variable para almacenar el último tiempo de actualización
const long interval = 15000;      // Intervalo en milisegundos (10 segundos)
bool valueIsHigh = true;
//-------------------hemp

//=== Cantidad de elememntos  modbusRTU
#define HOLD_REGS 28  // M ---> E
#define INPUT_REGS 26 // M <--- E

// Definiciones BLE inicio (puedes ajustar estos valores)
#define BLE_SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define BLE_CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define BLE_ENABLE_PIN 38 // GPIO para controlar BLE

// Variables globales BLE
BLEServer *pServer = nullptr;
BLEService *pService = nullptr;
BLECharacteristic *pCharacteristic = nullptr;
bool deviceConnected = false;
bool oldDeviceConnected = false;
bool bleEnabled = false; // Estado actual del BLE
// Definiciones BLE fin

#define SDA_PIN 1 // Pines personalizados para I2C en ESP32-S3
#define SCL_PIN 2
#define SCREEN_WIDTH 128 // Dimensiones de la pantalla (128x128)
#define SCREEN_HEIGHT 128
#define OLED_RESET -1  // Pin de reset del OLED, -1 si no se usa
#define OLED_ADDR 0x3C // Dirección I2C del OLED
// Crear el objeto para el display OLED SH110X
Adafruit_SH1107 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Configuración EEPROM
#define EEPROM_ADDR 0x57
#define IMAGE_SIZE 2048  // 128x128 píxeles (2048 bytes)
#define SYMBOL_SIZE_3 72 // 24x24 píxeles (72 bytes)
#define SYMBOL_SIZE_2 32 // 16x16 píxeles (32 bytes)
#define SYMBOL_SIZE_1 8  // 8x8 píxeles (8 bytes)

// Agrega esto después de tus otros defines, alrededor de la línea 30:

//=== Configuración EEPROM para datos de horarios ===
#define ADDR_ESTADOS_MANANA 0x0000
#define ADDR_ESTADOS_TARDE 0x0001
#define ADDR_HORARIOS_MANANA 0x0002
#define ADDR_HORARIOS_TARDE 0x0010

/* proporcionale estas declacaciones a ChatGPT y el generara las direcciones
#define SYMBOL3_BASE_ADDR 0X5400
#define SYMBOL3_OFFSET 72
#define SYMBOL3_COUNT 20
#define SYMBOL3_ADDR(n) (SYMBOL3_BASE_ADDR + ((n) - 1) * SYMBOL3_OFFSET)*/

// Direccion y simbolos tamaño 3 en EEPROM
const uint16_t SYMBOL3_ADDRS[20] = {
    0x5400, // SYMBOL2_ADDR(0)
    0x5448, // SYMBOL2_ADDR(1)
    0x5490, // SYMBOL2_ADDR(2)
    0x54D8, // SYMBOL2_ADDR(3)
    0x5520, // SYMBOL2_ADDR(4)
    0x5568, // SYMBOL2_ADDR(5)
    0x55B0, // SYMBOL2_ADDR(6)
    0x55F8, // SYMBOL2_ADDR(7)
    0x5640, // SYMBOL2_ADDR(8)
    0x5688, // SYMBOL2_ADDR(9)
    0x56D0, // SYMBOL2_ADDR(10)
    0x5718, // SYMBOL2_ADDR(11)
    0x5760, // SYMBOL2_ADDR(12)
    0x57A8, // SYMBOL2_ADDR(13)
    0x57F0, // SYMBOL2_ADDR(14)
    0x5838, // SYMBOL2_ADDR(15)
    0x5880, // SYMBOL2_ADDR(16)
    0x58C8, // SYMBOL2_ADDR(17)
    0x5910, // SYMBOL2_ADDR(18)
    0x5958  // SYMBOL2_ADDR(19)
};
static uint8_t symbolBuffer3[20];

/* proporcionale estas declacaciones a ChatGPT y el generara las direcciones
// Direccion de simbolos tamaño 2 en EEPROM
#define SYMBOL2_BASE_ADDR 0X59A0
#define SYMBOL2_OFFSET 32
#define SYMBOL2_COUNT 20
#define SYMBOL2_ADDR(n) (SYMBOL2_BASE_ADDR + ((n) - 1) * SYMBOL2_OFFSET)*/

// Direccion y simbolos tamaño 2 en EEPROM
const uint16_t SYMBOL2_ADDRS[20] = {
    0x59A0, // SYMBOL2_ADDR(0)
    0x59C0, // SYMBOL2_ADDR(1)
    0x59E0, // SYMBOL2_ADDR(2)
    0x5A00, // SYMBOL2_ADDR(3)
    0x5A20, // SYMBOL2_ADDR(4)
    0x5A40, // SYMBOL2_ADDR(5)
    0x5A60, // SYMBOL2_ADDR(6)
    0x5A80, // SYMBOL2_ADDR(7)
    0x5AA0, // SYMBOL2_ADDR(8)
    0x5AC0, // SYMBOL2_ADDR(9)
    0x5AE0, // SYMBOL2_ADDR(10)
    0x5B00, // SYMBOL2_ADDR(11)
    0x5B20, // SYMBOL2_ADDR(12)
    0x5B40, // SYMBOL2_ADDR(13)
    0x5B60, // SYMBOL2_ADDR(14)
    0x5B80, // SYMBOL2_ADDR(15)
    0x5BA0, // SYMBOL2_ADDR(16)
    0x5BC0, // SYMBOL2_ADDR(17)
    0x5BE0, // SYMBOL2_ADDR(18)
    0x5C00  // SYMBOL2_ADDR(19)
};
static uint8_t symbolBuffer2[20];

/* proporcionale estas declacaciones a ChatGPT y el generara las direcciones
#define SYMBOL1_BASE_ADDR 0x5C20
#define SYMBOL1_OFFSET 8
#define SYMBOL1_COUNT 20
#define SYMBOL1_ADDR(n) (SYMBOL1_BASE_ADDR + ((n) - 1) * SYMBOL1_OFFSET) */

//  Direccion y simbolos tamaño 1 en EEPROM
const uint16_t SYMBOL1_ADDRS[20] = {
    0x5C20, // SYMBOL1_ADDR(0)
    0x5C28, // SYMBOL1_ADDR(1)
    0x5C30, // SYMBOL1_ADDR(2)
    0x5C38, // SYMBOL1_ADDR(3)
    0x5C40, // SYMBOL1_ADDR(4)
    0x5C48, // SYMBOL1_ADDR(5)
    0x5C50, // SYMBOL1_ADDR(6)
    0x5C58, // SYMBOL1_ADDR(7)
    0x5C60, // SYMBOL1_ADDR(8)
    0x5C68, // SYMBOL1_ADDR(9)
    0x5C70, // SYMBOL1_ADDR(10)
    0x5C78, // SYMBOL1_ADDR(11)
    0x5C80, // SYMBOL1_ADDR(12)
    0x5C88, // SYMBOL1_ADDR(13)
    0x5C90, // SYMBOL1_ADDR(14)
    0x5C98, // SYMBOL1_ADDR(15)
    0x5CA0, // SYMBOL1_ADDR(16)
    0x5CA8, // SYMBOL1_ADDR(17)
    0x5CB0, // SYMBOL1_ADDR(18)
    0x5CB8  // SYMBOL1_ADDR(19)
};
static uint8_t symbolBuffer1[20];

//---------------------------------------ModbusRTU i------------------------------------------
const uint8_t modbusRxLed = 21;  // Modbus RX LED
const uint8_t modbusTxLed = 35;  // Modbus TX LED
const uint8_t modbusErrLed = 36; // Modbus error LED
const uint8_t dePin = 8;

ModbusRTUSlave modbus(Serial2, dePin); // Serial port, driver enable pin for RS-485

// Parámetros de la barra de nivel
#define BAR_WIDTH 124
#define BAR_HEIGHT 10
#define BAR_X 2
#define BAR_Y (SCREEN_HEIGHT - BAR_HEIGHT - 2)

#define MODBUS_BAUDRATE 19200 // Baudrate del Modbus RTU

String modoOperacion; // Variable para almacenar el modo de operación del sistema ESP32-S3

// Pines para modo FLASH y CS de la memoria microSD
const uint8_t flashingPin = 6; // Pin para el LED indicador de FLASHING
const uint8_t flashPin = 4;    // Pin de entrar en modo FLASH
const uint8_t msdCSPin = 47;   // Pin CS de la memoria microSD

// Declaracion de 2 entradas digitales
const uint8_t IN8 = 38;
const uint8_t IN9 = 37;

// Variables para indicar el numero de nodo
int voltNodoNumero;     // Variable para almacenar el voltaje del divisor de tension del número de nodo
uint8_t nodoNumero = 1; // Variable para almacenar el número de nodo (0-7)
uint16_t Nodo_Pack;     // Variable para almacenar el número de nodo y numero de paquete de datos

// PCF8574 configuration
const uint8_t PCF8574_OUTS_ADDRESS = 0x21;    // U27
const uint8_t PCF8574_INS_ADDRESS = 0x22;     // U29
const uint8_t PCF8574_EXTERNO_ADDRESS = 0x23; // Uextra

// chips del fragment_horario.xml en la App
bool salvarEnEeprom;
bool salvadoEnEeprom;

bool estadoDomingoManana;
bool estadoLunesManana;
bool estadoMartesManana;
bool estadoMiercolesManana;
bool estadoJuevessManana;
bool estadoViernesManana;
bool estadoSabadoManana;

bool estadoDomingoTarde;
bool estadoLunesTarde;
bool estadoMartesTarde;
bool estadoMiercolesTarde;
bool estadoJuevessTarde;
bool estadoViernesTarde;
bool estadoSabadoTarde;

uint16_t firstUpdate = 0x1967;

uint8_t minutosDomingoManana;
uint8_t horasDomingoManana;
uint8_t minutosLunesManana;
uint8_t horasLunesManana;
uint8_t minutosMartesManana;
uint8_t horasMartesManana;
uint8_t minutosMiercolesManana;
uint8_t horasMiercolesManana;
uint8_t minutosJuevesManana;
uint8_t horasJuevesManana;
uint8_t minutosViernesManana;
uint8_t horasViernesManana;
uint8_t minutosSabadoManana;
uint8_t horasSabadoManana;

uint8_t minutosDomingoTarde;
uint8_t horasDomingoTarde;
uint8_t minutosLunesTarde;
uint8_t horasLunesTarde;
uint8_t minutosMartesTarde;
uint8_t horasMartesTarde;
uint8_t minutosMiercolesTarde;
uint8_t horasMiercolesTarde;
uint8_t minutosJuevesTarde;
uint8_t horasJuevesTarde;
uint8_t minutosViernesTarde;
uint8_t horasViernesTarde;
uint8_t minutosSabadoTarde;
uint8_t horasSabadoTarde;

// N2 coils M--->E
bool flujoDin_N2;
bool nivelMaxDin_N2;
bool nivelMedioDin_N2;
bool nivelMinDin_N2;
bool nivelAuxDin_N2;
bool pwm2MonDin_N2;
bool pwm1MonDin_N2;
bool maxSonicoCalibrated_N2;
bool minSonicoCalibrated_N2;
bool calibradoSonico_N2;
bool calibrarSonicoMode_N2;
bool maxPresionCalibrated_N2;
bool minPresionCalibrated_N2;
bool calibradoPresion_N2;
bool calibrarPresionMode_N2;
bool selSonicoPresion_N2;
// N3 coils M--->E
bool flujoDin_N3;
bool nivelMaxDin_N3;
bool nivelMedioDin_N3;
bool nivelMinDin_N3;
bool nivelAuxDin_N3;
bool pwm2MonDin_N3;
bool pwm1MonDin_N3;
bool maxSonicoCalibrated_N3;
bool minSonicoCalibrated_N3;
bool calibradoSonico_N3;
bool calibrarSonicoMode_N3;
bool maxPresionCalibrated_N3;
bool minPresionCalibrated_N3;
bool calibradoPresion_N3;
bool calibrarPresionMode_N3;
bool selSonicoPresion_N3;
// N4 coils M--->E
bool flujoDin_N4;
bool nivelMaxDin_N4;
bool nivelMedioDin_N4;
bool nivelMinDin_N4;
bool nivelAuxDin_N4;
bool pwm2MonDin_N4;
bool pwm1MonDin_N4;
bool maxSonicoCalibrated_N4;
bool minSonicoCalibrated_N4;
bool calibradoSonico_N4;
bool calibrarSonicoMode_N4;
bool maxPresionCalibrated_N4;
bool minPresionCalibrated_N4;
bool calibradoPresion_N4;
bool calibrarPresionMode_N4;
bool selSonicoPresion_N4;
// N2 holdingRegisters M--->E
uint16_t nivelSonicoEscalado_N2;
uint16_t nivelPresionEscalado_N2;
uint16_t tempPcb_N2;
uint16_t pwmActiveTime_N2;
uint16_t pwmInactiveTime_N2;
// N3 holdingRegisters M--->E
uint16_t nivelSonicoEscalado_N3;
uint16_t nivelPresionEscalado_N3;
uint16_t tempPcb_N3;
uint16_t pwmActiveTime_N3;
uint16_t pwmInactiveTime_N3;
// N4 holdingRegisters M--->E
uint16_t nivelSonicoEscalado_N4;
uint16_t nivelPresionEscalado_N4;
uint16_t tempPcb_N4;
uint16_t pwmActiveTime_N4;
uint16_t pwmInactiveTime_N4;

// Ins/Outs nodo 7 (ESP32-S3 yo mismo)
bool In_N1[10];        // In0_N1 a In9_N1 (índices 0-9)
bool In_N1_externo[8]; // In0_N1_externo a In8_N1_externo (índices 0-7)
bool out_N1[8];        // out0_N1 a out7_N1 (índices 0-7)

// Variables nodo N7
bool flagBombaFrenteRun; // Bandera para arrancar la bomba del Frente
bool flagBombaFondoeRun; // Bandera para arrancar la bomba del Fondo

// Estructuras para almacenar datos ModBusRTU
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

// Mutex para protección de datos compartidos
SemaphoreHandle_t DataMutex = NULL;
const TickType_t mutexCreationTimeout = pdMS_TO_TICKS(2000); // 2 segundos para crear mutex
const TickType_t errorDisplayTime = pdMS_TO_TICKS(3000);     // 3 segundos mensaje error
String mutexEstado;

// Prototipos de función
// En la sección de prototipos (alrededor de la línea 180), agrega:
void LeerAjustesDeEeprom();
void GuardaAjustesEnEeprom();
void LeerIns();
void MandoManual();
void ActualizarDatosModBusEntrada();
void mensajesFlash(String modoOpe, String mensaje1, String mensaje2);
bool UpdateFirmware(const String &filename);
void FlashSystem();
void showOledMessage(String msg1, String msg2, String msg3, String msg4, int delayTime1, int delayTime2, int delayTime3, int delayTime4);
void rebootWithMessage(const char *reason);

void systemInit();
void mostrarNumeroNodoOLED();

void InicializarOLED();
void BlinkModbusLeds();

// Prototipos de función para manejo de EEPROM
void writeEEPROM(uint16_t address, uint8_t data);
uint8_t readEEPROM(uint16_t address);
void writeEEPROM2Bytes(uint16_t address, uint16_t data);
uint16_t readEEPROM2Bytes(uint16_t address);

void TaskModbusRtu(void *pvParameters);
void TaskReadDins(void *pvParameters);

// Callbacks BLE inicio
class MyServerCallbacks : public BLEServerCallbacks
{
  void onConnect(BLEServer *pServer)
  {
    deviceConnected = true;
    Serial.println("Dispositivo BLE conectado");
  };

  void onDisconnect(BLEServer *pServer)
  {
    deviceConnected = false;
    Serial.println("Dispositivo BLE desconectado");
    // No reiniciamos advertising aquí, lo manejamos en la tarea principal
  }
};
// Callbacks BLE fin

// REEMPLAZA tu función GuardaAjustesEnEeprom() vacía (busca alrededor de la línea 400)
// por esta versión completa:

void GuardaAjustesEnEeprom()
{
  Serial.println("Guardando ajustes en EEPROM...");

  // 1. Guardar estados Mañana (8 bits)
  uint8_t estadosManana = 0;
  estadosManana |= (estadoDomingoManana << 0);
  estadosManana |= (estadoLunesManana << 1);
  estadosManana |= (estadoMartesManana << 2);
  estadosManana |= (estadoMiercolesManana << 3);
  estadosManana |= (estadoJuevessManana << 4);
  estadosManana |= (estadoViernesManana << 5);
  estadosManana |= (estadoSabadoManana << 6);
  writeEEPROM(ADDR_ESTADOS_MANANA, estadosManana);

  // 2. Guardar estados Tarde (8 bits)
  uint8_t estadosTarde = 0;
  estadosTarde |= (estadoDomingoTarde << 0);
  estadosTarde |= (estadoLunesTarde << 1);
  estadosTarde |= (estadoMartesTarde << 2);
  estadosTarde |= (estadoMiercolesTarde << 3);
  estadosTarde |= (estadoJuevessTarde << 4);
  estadosTarde |= (estadoViernesTarde << 5);
  estadosTarde |= (estadoSabadoTarde << 6);
  writeEEPROM(ADDR_ESTADOS_TARDE, estadosTarde);

  // 3. Guardar horarios Mañana (cada día = 2 bytes)
  writeEEPROM2Bytes(ADDR_HORARIOS_MANANA + 0, (horasDomingoManana << 8) | minutosDomingoManana);
  writeEEPROM2Bytes(ADDR_HORARIOS_MANANA + 2, (horasLunesManana << 8) | minutosLunesManana);
  writeEEPROM2Bytes(ADDR_HORARIOS_MANANA + 4, (horasMartesManana << 8) | minutosMartesManana);
  writeEEPROM2Bytes(ADDR_HORARIOS_MANANA + 6, (horasMiercolesManana << 8) | minutosMiercolesManana);
  writeEEPROM2Bytes(ADDR_HORARIOS_MANANA + 8, (horasJuevesManana << 8) | minutosJuevesManana);
  writeEEPROM2Bytes(ADDR_HORARIOS_MANANA + 10, (horasViernesManana << 8) | minutosViernesManana);
  writeEEPROM2Bytes(ADDR_HORARIOS_MANANA + 12, (horasSabadoManana << 8) | minutosSabadoManana);

  // 4. Guardar horarios Tarde (cada día = 2 bytes)
  writeEEPROM2Bytes(ADDR_HORARIOS_TARDE + 0, (horasDomingoTarde << 8) | minutosDomingoTarde);
  writeEEPROM2Bytes(ADDR_HORARIOS_TARDE + 2, (horasLunesTarde << 8) | minutosLunesTarde);
  writeEEPROM2Bytes(ADDR_HORARIOS_TARDE + 4, (horasMartesTarde << 8) | minutosMartesTarde);
  writeEEPROM2Bytes(ADDR_HORARIOS_TARDE + 6, (horasMiercolesTarde << 8) | minutosMiercolesTarde);
  writeEEPROM2Bytes(ADDR_HORARIOS_TARDE + 8, (horasJuevesTarde << 8) | minutosJuevesTarde);
  writeEEPROM2Bytes(ADDR_HORARIOS_TARDE + 10, (horasViernesTarde << 8) | minutosViernesTarde);
  writeEEPROM2Bytes(ADDR_HORARIOS_TARDE + 12, (horasSabadoTarde << 8) | minutosSabadoTarde);

  salvadoEnEeprom = 1;

  Serial.println("Ajustes guardados correctamente en EEPROM");
}

// AGREGA esta nueva función después de GuardaAjustesEnEeprom():

void LeerAjustesDeEeprom()
{
  Serial.println("Leyendo ajustes desde EEPROM...");

  // 1. Leer estados Mañana
  uint8_t estadosManana = readEEPROM(ADDR_ESTADOS_MANANA);
  estadoDomingoManana = (estadosManana >> 0) & 1;
  estadoLunesManana = (estadosManana >> 1) & 1;
  estadoMartesManana = (estadosManana >> 2) & 1;
  estadoMiercolesManana = (estadosManana >> 3) & 1;
  estadoJuevessManana = (estadosManana >> 4) & 1;
  estadoViernesManana = (estadosManana >> 5) & 1;
  estadoSabadoManana = (estadosManana >> 6) & 1;

  // 2. Leer estados Tarde
  uint8_t estadosTarde = readEEPROM(ADDR_ESTADOS_TARDE);
  estadoDomingoTarde = (estadosTarde >> 0) & 1;
  estadoLunesTarde = (estadosTarde >> 1) & 1;
  estadoMartesTarde = (estadosTarde >> 2) & 1;
  estadoMiercolesTarde = (estadosTarde >> 3) & 1;
  estadoJuevessTarde = (estadosTarde >> 4) & 1;
  estadoViernesTarde = (estadosTarde >> 5) & 1;
  estadoSabadoTarde = (estadosTarde >> 6) & 1;

  // 3. Leer horarios Mañana
  uint16_t horarioDomingoM = readEEPROM2Bytes(ADDR_HORARIOS_MANANA + 0);
  horasDomingoManana = (horarioDomingoM >> 8) & 0xFF;
  minutosDomingoManana = horarioDomingoM & 0xFF;

  uint16_t horarioLunesM = readEEPROM2Bytes(ADDR_HORARIOS_MANANA + 2);
  horasLunesManana = (horarioLunesM >> 8) & 0xFF;
  minutosLunesManana = horarioLunesM & 0xFF;

  uint16_t horarioMartesM = readEEPROM2Bytes(ADDR_HORARIOS_MANANA + 4);
  horasMartesManana = (horarioMartesM >> 8) & 0xFF;
  minutosMartesManana = horarioMartesM & 0xFF;

  uint16_t horarioMiercolesM = readEEPROM2Bytes(ADDR_HORARIOS_MANANA + 6);
  horasMiercolesManana = (horarioMiercolesM >> 8) & 0xFF;
  minutosMiercolesManana = horarioMiercolesM & 0xFF;

  uint16_t horarioJuevesM = readEEPROM2Bytes(ADDR_HORARIOS_MANANA + 8);
  horasJuevesManana = (horarioJuevesM >> 8) & 0xFF;
  minutosJuevesManana = horarioJuevesM & 0xFF;

  uint16_t horarioViernesM = readEEPROM2Bytes(ADDR_HORARIOS_MANANA + 10);
  horasViernesManana = (horarioViernesM >> 8) & 0xFF;
  minutosViernesManana = horarioViernesM & 0xFF;

  uint16_t horarioSabadoM = readEEPROM2Bytes(ADDR_HORARIOS_MANANA + 12);
  horasSabadoManana = (horarioSabadoM >> 8) & 0xFF;
  minutosSabadoManana = horarioSabadoM & 0xFF;

  // 4. Leer horarios Tarde
  uint16_t horarioDomingoT = readEEPROM2Bytes(ADDR_HORARIOS_TARDE + 0);
  horasDomingoTarde = (horarioDomingoT >> 8) & 0xFF;
  minutosDomingoTarde = horarioDomingoT & 0xFF;

  uint16_t horarioLunesT = readEEPROM2Bytes(ADDR_HORARIOS_TARDE + 2);
  horasLunesTarde = (horarioLunesT >> 8) & 0xFF;
  minutosLunesTarde = horarioLunesT & 0xFF;

  uint16_t horarioMartesT = readEEPROM2Bytes(ADDR_HORARIOS_TARDE + 4);
  horasMartesTarde = (horarioMartesT >> 8) & 0xFF;
  minutosMartesTarde = horarioMartesT & 0xFF;

  uint16_t horarioMiercolesT = readEEPROM2Bytes(ADDR_HORARIOS_TARDE + 6);
  horasMiercolesTarde = (horarioMiercolesT >> 8) & 0xFF;
  minutosMiercolesTarde = horarioMiercolesT & 0xFF;

  uint16_t horarioJuevesT = readEEPROM2Bytes(ADDR_HORARIOS_TARDE + 8);
  horasJuevesTarde = (horarioJuevesT >> 8) & 0xFF;
  minutosJuevesTarde = horarioJuevesT & 0xFF;

  uint16_t horarioViernesT = readEEPROM2Bytes(ADDR_HORARIOS_TARDE + 10);
  horasViernesTarde = (horarioViernesT >> 8) & 0xFF;
  minutosViernesTarde = horarioViernesT & 0xFF;

  uint16_t horarioSabadoT = readEEPROM2Bytes(ADDR_HORARIOS_TARDE + 12);
  horasSabadoTarde = (horarioSabadoT >> 8) & 0xFF;
  minutosSabadoTarde = horarioSabadoT & 0xFF;

  Serial.println("Ajustes leídos correctamente desde EEPROM");
}

  void enableBLE()
  {
    if (!bleEnabled)
    {
      Serial.println("Activando BLE...");

      // Crear dispositivo BLE
      BLEDevice::init("ESP32-S3 Esclavo");

      // Crear servidor BLE
      pServer = BLEDevice::createServer();
      pServer->setCallbacks(new MyServerCallbacks());

      // Crear servicio BLE
      pService = pServer->createService(BLE_SERVICE_UUID);

      // Crear característica BLE
      pCharacteristic = pService->createCharacteristic(
          BLE_CHARACTERISTIC_UUID,
          BLECharacteristic::PROPERTY_READ |
              BLECharacteristic::PROPERTY_WRITE |
              BLECharacteristic::PROPERTY_NOTIFY);

      // Iniciar servicio
      pService->start();

      // Iniciar advertising
      BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
      pAdvertising->addServiceUUID(BLE_SERVICE_UUID);
      pAdvertising->setScanResponse(true);
      pAdvertising->setMinPreferred(0x06); // Ayuda con problemas de conexión en iPhone
      BLEDevice::startAdvertising();

      bleEnabled = true;
      Serial.println("BLE activado y anunciando...");
    }
  }

  void disableBLE()
  {
    if (bleEnabled)
    {
      Serial.println("Desactivando BLE...");

      if (deviceConnected)
      {
        pServer->disconnect(0); // Desconectar clientes
      }

      BLEDevice::deinit(true); // Liberar recursos BLE
      pServer = nullptr;
      pService = nullptr;
      pCharacteristic = nullptr;

      bleEnabled = false;
      deviceConnected = false;
      oldDeviceConnected = false;

      Serial.println("BLE desactivado");
    }
  }

  void LeerIns()
  {
    // Leer entradas digitales directas al ESP32-S3  pcb_madre
    In_N1[8] = ~digitalRead(IN8); //
    In_N1[9] = ~digitalRead(IN9); //

    // Para In_N1_8 (al bit 0):
    // Limpiar el bit 0 y luego establecerlo si In_N1_8 es verdadero

    // Leer salidas digitales pcb_madre
    /*   Wire.requestFrom(PCF8574_OUTS_ADDRESS, (uint8_t)1);
      if (Wire.available())
      {
        uint8_t pcfDataOut = Wire.read();
        nodosData.inputRegisters[23] = pcfDataOut; // Guardar datos de PCF8574_EXTERNO en inputRegisters[23]
        nodosData.inputRegisters[23] = 0b0000000011111111; //
      } */

    //-------------help

    //-------------help

    // Leer entradas digitales internas pcb_madre
    Wire.requestFrom(PCF8574_INS_ADDRESS, (uint8_t)1);
    if (Wire.available())
    {
      uint8_t pcfDataIns = Wire.read();
      ModbusTxData.inputRegisters[24] = ~pcfDataIns; // Guardar datos de PCF8574_INS en inputRegisters[24]

      In_N1[0] = ~bitRead(pcfDataIns, 4); //
      In_N1[1] = ~bitRead(pcfDataIns, 5); //
      In_N1[2] = ~bitRead(pcfDataIns, 3); //
      In_N1[3] = ~bitRead(pcfDataIns, 2); //
      In_N1[4] = ~bitRead(pcfDataIns, 1); //
      In_N1[5] = ~bitRead(pcfDataIns, 0); //
      In_N1[6] = ~bitRead(pcfDataIns, 6); //
      In_N1[7] = ~bitRead(pcfDataIns, 7); //
    }

    // Leer entradas digitales externas pcb_hijo
    Wire.requestFrom(PCF8574_EXTERNO_ADDRESS, (uint8_t)1);
    if (Wire.available())
    {
      uint8_t pcfDataExt = Wire.read();
      ModbusTxData.inputRegisters[25] = ~pcfDataExt; // Guardar datos de PCF8574_EXTERNO en inputRegisters[25]

      In_N1_externo[0] = ~bitRead(pcfDataExt, 0); //
      In_N1_externo[1] = ~bitRead(pcfDataExt, 1); //
      In_N1_externo[2] = ~bitRead(pcfDataExt, 2); //
      In_N1_externo[3] = ~bitRead(pcfDataExt, 3); //
      In_N1_externo[4] = ~bitRead(pcfDataExt, 4); //
      In_N1_externo[5] = ~bitRead(pcfDataExt, 5); //
      In_N1_externo[6] = ~bitRead(pcfDataExt, 6); //
      In_N1_externo[7] = ~bitRead(pcfDataExt, 7); //
    }
  }

  void MandoManual()
  {
    // if (flagBombaFrenteRunMan == true)
    // {
    //   flagBombaFrenteRunMan = true;
    //   Serial.println("arrancar la bomba del Frente en manual ");
    // }
    // else
    // {
    //   flagBombaFrenteRunMan = false;
    //   Serial.println("apagar la bomba del Frente en manual");
    // }
  }
  // Configuración del OLED
  void SystemInit()
  {
    // Intentar crear mutex con timeout
    TickType_t startTime = xTaskGetTickCount();
    while ((xTaskGetTickCount() - startTime) < mutexCreationTimeout)
    {
      DataMutex = xSemaphoreCreateMutex();
      if (DataMutex != NULL)
      {
        mutexEstado = "Mutex   OK";
        Serial.println("[Init] Mutex creado correctamente");
        break;
      }
      vTaskDelay(pdMS_TO_TICKS(100));
    }

    if (DataMutex == NULL)
    {
      mutexEstado = "Mutex  ERR";
      Serial.println("[Init] Error al crear mutex");
    }
  }

  /**
   * @brief Modifica un bit específico en un registro Modbus
   * @param registro Referencia al registro específico que se modificará
   * @param bitNum Número del bit a modificar (0-15)
   * @param value Valor a escribir (true = 1, false = 0)
   * @return true si éxito, false si error en parámetros
   */
  bool modificarBitRegistro(uint16_t &registro, uint8_t bitNum, bool value)
  {
    // Validar parámetros
    if (bitNum > 15)
    {
      Serial.printf("Error: bitNum %d inválido (debe ser 0-15)\n", bitNum);
      return false;
    }

    // Guardar valor anterior para debug (opcional)
    uint16_t valorAnterior = registro;

    // Modificar el bit específico
    if (value)
    {
      // Poner el bit en 1 (OR bitwise)
      registro |= (1 << bitNum);
    }
    else
    {
      // Poner el bit en 0 (AND con el complemento)
      registro &= ~(1 << bitNum);
    }

    return true;
  }

  void ActualizarDatosModBusEntrada()
  {
    Nodo_Pack = ModbusRxData.holdingRegisters[0];

    salvarEnEeprom = bitRead(ModbusRxData.holdingRegisters[7], 8);

    estadoDomingoManana = bitRead(ModbusRxData.holdingRegisters[6], 8);
    estadoLunesManana = bitRead(ModbusRxData.holdingRegisters[6], 9);
    estadoMartesManana = bitRead(ModbusRxData.holdingRegisters[6], 10);
    estadoMiercolesManana = bitRead(ModbusRxData.holdingRegisters[6], 11);
    estadoJuevessManana = bitRead(ModbusRxData.holdingRegisters[6], 12);
    estadoViernesManana = bitRead(ModbusRxData.holdingRegisters[6], 13);
    estadoSabadoManana = bitRead(ModbusRxData.holdingRegisters[6], 14);

    estadoDomingoTarde = bitRead(ModbusRxData.holdingRegisters[7], 0);
    estadoLunesTarde = bitRead(ModbusRxData.holdingRegisters[7], 1);
    estadoMartesTarde = bitRead(ModbusRxData.holdingRegisters[7], 2);
    estadoMiercolesTarde = bitRead(ModbusRxData.holdingRegisters[7], 3);
    estadoJuevessTarde = bitRead(ModbusRxData.holdingRegisters[7], 4);
    estadoViernesTarde = bitRead(ModbusRxData.holdingRegisters[7], 5);
    estadoSabadoTarde = bitRead(ModbusRxData.holdingRegisters[7], 6);

    horasDomingoManana = (ModbusRxData.holdingRegisters[8] >> 8) & 0x00FF;
    minutosDomingoManana = ModbusRxData.holdingRegisters[8] & 0x00FF;

    horasLunesManana = (ModbusRxData.holdingRegisters[9] >> 8) & 0x00FF;
    minutosLunesManana = ModbusRxData.holdingRegisters[9] & 0x00FF;

    horasMartesManana = (ModbusRxData.holdingRegisters[10] >> 8) & 0x00FF;
    minutosMartesManana = ModbusRxData.holdingRegisters[10] & 0x00FF;

    horasMiercolesManana = (ModbusRxData.holdingRegisters[11] >> 8) & 0x00FF;
    minutosMiercolesManana = ModbusRxData.holdingRegisters[11] & 0x00FF;

    horasJuevesManana = (ModbusRxData.holdingRegisters[12] >> 8) & 0x00FF;
    minutosJuevesManana = ModbusRxData.holdingRegisters[12] & 0x00FF;

    horasViernesManana = (ModbusRxData.holdingRegisters[13] >> 8) & 0x00FF;
    minutosViernesManana = ModbusRxData.holdingRegisters[13] & 0x00FF;

    horasSabadoManana = (ModbusRxData.holdingRegisters[15] >> 8) & 0x00FF;
    minutosSabadoManana = ModbusRxData.holdingRegisters[15] & 0x00FF;

    horasDomingoTarde = (ModbusRxData.holdingRegisters[16] >> 8) & 0x00FF;
    minutosDomingoTarde = ModbusRxData.holdingRegisters[16] & 0x00FF;

    horasLunesTarde = (ModbusRxData.holdingRegisters[17] >> 8) & 0x00FF;
    minutosLunesTarde = ModbusRxData.holdingRegisters[17] & 0x00FF;

    horasMartesTarde = (ModbusRxData.holdingRegisters[18] >> 8) & 0x00FF;
    minutosMartesTarde = ModbusRxData.holdingRegisters[18] & 0x00FF;

    horasMiercolesTarde = (ModbusRxData.holdingRegisters[19] >> 8) & 0x00FF;
    minutosMiercolesTarde = ModbusRxData.holdingRegisters[19] & 0x00FF;

    horasJuevesTarde = (ModbusRxData.holdingRegisters[20] >> 8) & 0x00FF;
    minutosJuevesTarde = ModbusRxData.holdingRegisters[20] & 0x00FF;

    horasViernesTarde = (ModbusRxData.holdingRegisters[21] >> 8) & 0x00FF;
    minutosViernesTarde = ModbusRxData.holdingRegisters[21] & 0x00FF;

    horasSabadoTarde = (ModbusRxData.holdingRegisters[22] >> 8) & 0x00FF;
    minutosSabadoTarde = ModbusRxData.holdingRegisters[22] & 0x00FF;

    ModbusTxData.inputRegisters[0] = 0x1234;

    // Modificar bit mdel registro n en ModbusTxData.inputRegisters
    modificarBitRegistro(ModbusTxData.inputRegisters[5], 8, estadoDomingoManana);
    modificarBitRegistro(ModbusTxData.inputRegisters[5], 9, estadoLunesManana);
    modificarBitRegistro(ModbusTxData.inputRegisters[5], 10, estadoMartesManana);
    modificarBitRegistro(ModbusTxData.inputRegisters[5], 11, estadoMiercolesManana);
    modificarBitRegistro(ModbusTxData.inputRegisters[5], 12, estadoJuevessManana);
    modificarBitRegistro(ModbusTxData.inputRegisters[5], 13, estadoViernesManana);
    modificarBitRegistro(ModbusTxData.inputRegisters[5], 14, estadoSabadoManana);

    modificarBitRegistro(ModbusTxData.inputRegisters[6], 0, estadoDomingoTarde);
    modificarBitRegistro(ModbusTxData.inputRegisters[6], 1, estadoLunesTarde);
    modificarBitRegistro(ModbusTxData.inputRegisters[6], 2, estadoMartesTarde);
    modificarBitRegistro(ModbusTxData.inputRegisters[6], 3, estadoMiercolesTarde);
    modificarBitRegistro(ModbusTxData.inputRegisters[6], 4, estadoJuevessTarde);
    modificarBitRegistro(ModbusTxData.inputRegisters[6], 5, estadoViernesTarde);
    modificarBitRegistro(ModbusTxData.inputRegisters[6], 6, estadoSabadoTarde);

    modificarBitRegistro(ModbusTxData.inputRegisters[6], 8, salvadoEnEeprom);

    // Asignaciones para el turno de mañana (Lunes a Domingo)
    ModbusTxData.inputRegisters[7] = (horasDomingoManana << 8) | minutosDomingoManana;
    ModbusTxData.inputRegisters[8] = (horasLunesManana << 8) | minutosLunesManana;
    ModbusTxData.inputRegisters[9] = (horasMartesManana << 8) | minutosMartesManana;
    ModbusTxData.inputRegisters[10] = (horasMiercolesManana << 8) | minutosMiercolesManana;
    ModbusTxData.inputRegisters[11] = (horasJuevesManana << 8) | minutosJuevesManana;
    ModbusTxData.inputRegisters[12] = (horasViernesManana << 8) | minutosViernesManana;
    ModbusTxData.inputRegisters[13] = (horasSabadoManana << 8) | minutosSabadoManana;

    // Asignaciones para el turno de tarde (Lunes a Domingo)
    ModbusTxData.inputRegisters[14] = (horasDomingoTarde << 8) | minutosDomingoTarde;
    ModbusTxData.inputRegisters[15] = (horasLunesTarde << 8) | minutosLunesTarde;
    ModbusTxData.inputRegisters[16] = (horasMartesTarde << 8) | minutosMartesTarde;
    ModbusTxData.inputRegisters[17] = (horasMiercolesTarde << 8) | minutosMiercolesTarde;
    ModbusTxData.inputRegisters[18] = (horasJuevesTarde << 8) | minutosJuevesTarde;
    ModbusTxData.inputRegisters[19] = (horasViernesTarde << 8) | minutosViernesTarde;
    ModbusTxData.inputRegisters[20] = (horasSabadoTarde << 8) | minutosSabadoTarde;

    // Mostrar estados de la mañana (registro 13)
    Serial.println("--- Turno Mañana ---");
    Serial.printf("Domingo Mañana: %d\n", estadoDomingoManana);
    Serial.printf("Lunes Mañana: %d\n", estadoLunesManana);
    Serial.printf("Martes Mañana: %d\n", estadoMartesManana);
    Serial.printf("Miércoles Mañana: %d\n", estadoMiercolesManana);
    Serial.printf("Jueves Mañana: %d\n", estadoJuevessManana);
    Serial.printf("Viernes Mañana: %d\n", estadoViernesManana);
    Serial.printf("Sábado Mañana: %d\n", estadoSabadoManana);

    // Mostrar estados de la tarde (registro 14)
    Serial.println("--- Turno Tarde ---");
    Serial.printf("Domingo Tarde: %d\n", estadoDomingoTarde);
    Serial.printf("Lunes Tarde: %d\n", estadoLunesTarde);
    Serial.printf("Martes Tarde: %d\n", estadoMartesTarde);
    Serial.printf("Miércoles Tarde: %d\n", estadoMiercolesTarde);
    Serial.printf("Jueves Tarde: %d\n", estadoJuevessTarde);
    Serial.printf("Viernes Tarde: %d\n", estadoViernesTarde);
    Serial.printf("Sábado Tarde: %d\n", estadoSabadoTarde);

    Serial.printf("horasDomingoManana: %d\n", horasDomingoManana);
    Serial.printf("minutosDomingoManana: %d\n", minutosDomingoManana);
    Serial.printf("horasLunesManana: %d\n", horasLunesManana);
    Serial.printf("minutosLunesManana: %d\n", minutosLunesManana);
    Serial.printf("horasMartesManana: %d\n", horasMartesManana);
    Serial.printf("minutosMartesManana: %d\n", minutosMartesManana);
    Serial.printf("horasMiercolesManana: %d\n", horasMiercolesManana);
    Serial.printf("minutosMiercolesManana: %d\n", minutosMiercolesManana);
    Serial.printf("horasJuevesManana: %d\n", horasJuevesManana);
    Serial.printf("minutosJuevesManana: %d\n", minutosJuevesManana);
    Serial.printf("horasViernesManana: %d\n", horasViernesManana);
    Serial.printf("minutosViernesManana: %d\n", minutosViernesManana);
    Serial.printf("horasSabadoManana: %d\n", horasSabadoManana);
    Serial.printf("minutosSabadoManana: %d\n", minutosSabadoManana);

    Serial.printf("horasDomingoTarde: %d\n", horasDomingoTarde);
    Serial.printf("minutosDomingoTarde: %d\n", minutosDomingoTarde);
    Serial.printf("horasLunesTarde: %d\n", horasLunesTarde);
    Serial.printf("minutosLunesTarde: %d\n", minutosLunesTarde);
    Serial.printf("horasMartesTarde: %d\n", horasMartesTarde);
    Serial.printf("minutosMartesTarde: %d\n", minutosMartesTarde);
    Serial.printf("horasMiercolesTarde: %d\n", horasMiercolesTarde);
    Serial.printf("minutosMiercolesTarde: %d\n", minutosMiercolesTarde);
    Serial.printf("horasJuevesTarde: %d\n", horasJuevesTarde);
    Serial.printf("minutosJuevesTarde: %d\n", minutosJuevesTarde);
    Serial.printf("horasViernesTarde: %d\n", horasViernesTarde);
    Serial.printf("minutosViernesTarde: %d\n", minutosViernesTarde);
    Serial.printf("horasSabadoTarde: %d\n", horasSabadoTarde);
    Serial.printf("minutosSabadoTarde: %d\n", minutosSabadoTarde);

    ModbusTxData.inputRegisters[24] = firstUpdate;
    ModbusTxData.inputRegisters[25] = ModbusRxData.holdingRegisters[27];
    Serial.printf("TokenHL: 0x%04X\n", ModbusTxData.inputRegisters[25]);
    Serial.printf("Nodo_Pack: 0x%04X\n", Nodo_Pack);
  }

  void mensajesFlash(String modoOpe, String mensaje1, String mensaje2)
  {
    // Mostrar mensajes en OLED
    /* display.clearDisplay();
     display.setTextSize(2);
     display.setTextColor(SSD1306_WHITE);
     display.setCursor(0, 0);
     display.println(modoOpe);
     display.println(mensaje1);
     display.println(mensaje2);
     display.display();*/
  }

  bool UpdateFirmware(const String &filename)
  {
    File firmwareFile = SD.open(filename);
    if (!firmwareFile)
    {
      Serial.println("No se pudo abrir el archivo de firmware: " + filename);
      mensajesFlash(modoOperacion, "*.BIN", "ERROR");
      delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
      return false;
    }

    size_t firmwareSize = firmwareFile.size();
    if (!Update.begin(firmwareSize))
    { // Inicia la actualización
      Serial.println("Error al iniciar la actualización.");
      mensajesFlash(modoOperacion, "FLASH INIT", "ERROR");
      delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
      firmwareFile.close();
      return false;
    }

    Serial.println("Actualizando firmware desde: " + filename);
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
      Serial.println("Actualización completada.");
      mensajesFlash(modoOperacion, "FLASH OK", "");
      delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
      firmwareFile.close();
      return true;
    }
    else
    {
      Serial.println("Error en la actualización: " + String(Update.getError()));
      mensajesFlash(modoOperacion, "FLASH", "ERROR");
      delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
      firmwareFile.close();
      return false;
    }
  }

  void FlashSystem()
  {
    mensajesFlash(modoOperacion, "", "");
    Serial.println("Modo Flash");

    // Inicializar microSD
    if (!SD.begin(msdCSPin))
    {
      Serial.println("Error al inicializar la tarjeta SD.");
      mensajesFlash(modoOperacion, "MICROSD", "ERROR");
      delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
      return;
    }
    Serial.println("Tarjeta SD inicializada correctamente.");
    mensajesFlash(modoOperacion, "MICROSD", "OK");
    delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje

    // Leer el índice del programa seleccionado
    int programIndex = nodoNumero;
    Serial.println("Índice del programa seleccionado: " + String(programIndex));

    // Determinar el nombre del archivo
    String programName = "/nodo" + String(programIndex) + ".bin";
    mensajesFlash(modoOperacion, "nodo", String(programIndex) + ".bin");
    delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje

    // Intentar actualizar el firmware
    if (UpdateFirmware(programName))
    {
      Serial.println("Actualización exitosa, reiniciando...");
      mensajesFlash(modoOperacion, "FLASH OK", "");
      delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
      mensajesFlash(modoOperacion, "BOOTTING", "...");
      delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
      ESP.restart();
    }
    else
    {
      Serial.println("Error en la actualización del firmware.");
      mensajesFlash(modoOperacion, "FLASH", "ERROR");
      delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
    }
  }

  void showOledMessage(String msg1, String msg2, String msg3, String msg4, int delayTime1, int delayTime2, int delayTime3, int delayTime4)
  {
    /* display.clearDisplay();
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
     delay(1000);*/
    // Esperar 1 segundo para que el usuario vea el mensaje
  }

  void rebootWithMessage(const char *reason)
  {
    Serial.printf("[Watchdog] Reinicio por: %s\n", reason);

    // Configurar watchdog corto para reinicio forzado
    // esp_task_wdt_init(1, true); // 1 segundo
    while (1)
    {
    } // Espera el reinicio
  }

  void mostrarNumeroNodoOLED()
  {
    String texto = "N" + String(nodoNumero);
    display.setTextSize(2);
    // display.setTextColor(SSD1306_WHITE);
    display.setCursor(98, 0);
    display.print(texto);
    display.display();
    delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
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

  void MostrarNivelEnOLED(String modoOp, String edoBomba, String edoFlujo, uint8_t nivelPorcentaje)
  {
    /*static const char animChars[] = {'\\', '-', '/', '|'};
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
    animIndex = (animIndex + 3) % 4; // Rotación inversa (0 → 3 → 2 → 1 → 0...)*/
  }

  void InicializarOLED()
  {
    // Inicializar OLED
    /*  Serial.println("[OLED] Inicializando OLED...");
      if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
      {
        for (;;)
          ;
      }
      Serial.println("[OLED] OLED inicializado correctamente.");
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
      Serial.println("[OLED] OLED OK");

      delay(2000); // Esperar 2 segundos para que el usuario vea el mensaje
      display.clearDisplay();
      delay(1000);*/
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
    Wire.beginTransmission(EEPROM_ADDR);
    Wire.write((uint8_t)(address >> 8));   // MSB
    Wire.write((uint8_t)(address & 0xFF)); // LSB
    Wire.write(data);
    Wire.endTransmission();
    delay(5); // Tiempo de escritura de la EEPROM
  }

  // Función para leer 1 byte de la EEPROM
  uint8_t readEEPROM(uint16_t address)
  {
    Wire.beginTransmission(EEPROM_ADDR);
    Wire.write((uint8_t)(address >> 8));   // MSB
    Wire.write((uint8_t)(address & 0xFF)); // LSB
    Wire.endTransmission();
    Wire.requestFrom(EEPROM_ADDR, 1);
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

  // Configuración de Modbus RTU
  void setupMoBusRTU()
  {
    Serial2.begin(MODBUS_BAUDRATE, SERIAL_8N1, 18, 17);
    modbus.begin(nodoNumero, MODBUS_BAUDRATE, SERIAL_8N1);
    // Datos entrantes
    modbus.configureHoldingRegisters(ModbusRxData.holdingRegisters, HOLD_REGS);
    // Datos salientes
    modbus.configureInputRegisters(ModbusTxData.inputRegisters, INPUT_REGS);

    Serial.println("Modbus RTU configurado: RX=18, TX=17, DE=8, Baud=xxx");
    pinMode(modbusRxLed, OUTPUT);
    pinMode(modbusTxLed, OUTPUT);
    pinMode(modbusErrLed, OUTPUT);
    digitalWrite(modbusRxLed, LOW);
    digitalWrite(modbusTxLed, LOW);
    digitalWrite(modbusErrLed, LOW);
  }

  void TaskControl(void *pvParameters)
  {
    (void)pvParameters;
    for (;;)
    {
      Serial.println("TaskControl en Core 2 activo.");
      LeerIns();
      MandoManual();
      vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
  }

  void TaskModbusRtu(void *pvParameters)
  {
    (void)pvParameters;
    for (;;)
    {
      // Toma el mutex antes de llamar a poll
      if (xSemaphoreTake(DataMutex, portMAX_DELAY) == pdTRUE)
      {
        if (modbus.poll())
        {
          BlinkModbusLeds();
          ActualizarDatosModBusEntrada();                // Datos recibidos desde el Maestro
          if (salvarEnEeprom)
          {
            salvadoEnEeprom = 0;
            GuardaAjustesEnEeprom(); // Salva los ajustes en la EEPROM
          }
            LeerAjustesDeEeprom();
          }

        xSemaphoreGive(DataMutex); // Libera el mutex después de poll y lectura
      }

      vTaskDelay(1 / portTICK_PERIOD_MS);
    }
  }

  void TaskBLE(void *pvParameters)
  {
    // Configurar el pin de control BLE
    pinMode(BLE_ENABLE_PIN, INPUT_PULLUP);

    // Estado anterior del pin para detectar cambios
    bool lastPinState = digitalRead(BLE_ENABLE_PIN);

    for (;;)
    {
      // Leer estado actual del pin
      bool currentPinState = digitalRead(BLE_ENABLE_PIN);

      // Detectar flanco de bajada (HIGH -> LOW)
      if (lastPinState == HIGH && currentPinState == LOW)
      {
        // Invertir estado del BLE
        if (bleEnabled)
        {
          disableBLE();
        }
        else
        {
          enableBLE();
        }
        // Pequeño delay para evitar rebotes
        vTaskDelay(50 / portTICK_PERIOD_MS);
      }

      lastPinState = currentPinState;

      // Si BLE está activado, manejar conexiones y datos
      if (bleEnabled)
      {
        // Manejo de conexión/desconexión
        if (!deviceConnected && oldDeviceConnected)
        {
          delay(500); // Dar tiempo para que se complete la desconexión
          oldDeviceConnected = deviceConnected;
          // Reiniciar advertising si no hay conexión
          BLEDevice::startAdvertising();
          Serial.println("BLE anunciando para nueva conexión");
        }
        if (deviceConnected && !oldDeviceConnected)
        {
          oldDeviceConnected = deviceConnected;
        }

        // Aquí puedes añadir lógica para enviar datos periódicamente
        if (deviceConnected)
        {
          // Ejemplo: Enviar un valor cada segundo
          static uint32_t value = 0;
          char txString[10];
          sprintf(txString, "%d", value++);
          pCharacteristic->setValue(txString);
          pCharacteristic->notify();
          Serial.printf("Enviando valor BLE: %s\n", txString);
        }
      }

      vTaskDelay(100 / portTICK_PERIOD_MS); // Esperar 100ms entre verificaciones
    }
  }

  void setup()
  {
    delay(500); // Añade un pequeño delay aquí, 100-500 ms suelen ser suficiente
    Serial.begin(115200);
    while (!Serial)
      ;

    Serial.println("Iniciando ESP32-S3 Esclavo 1 con multi-core...");

    Serial.println("Initializing I2C...");
    Wire.begin(SDA_PIN, SCL_PIN); // Inicializar I2C en los pines especificados
    Wire.setClock(400000);
    SystemInit(); // Inicializar el sistema

    LeerAjustesDeEeprom();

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
    pinMode(IN8, INPUT_PULLUP);
    pinMode(IN9, INPUT_PULLUP);

    // Inicializar I2C
    Wire.begin(1, 2); // SDA=GPIO1, SCL=GPIO2

    // InicializarOLED(); // Inicializar OLED

    // Verificar si está seleccionado el flasheo
    if (digitalRead(flashPin) == LOW)
    {
      modoOperacion = "FLASH"; // Modo de operación: FLASH
      FlashSystem();           // Llamar a la función de flasheo si el pin está en LOW
    }



    setupMoBusRTU();

    // Configurar afinidad de núcleos
    BaseType_t core1 = 0;
    BaseType_t core2 = 1;

    // Crear tareas
    xTaskCreatePinnedToCore(TaskModbusRtu, "Modbus RTU", 10000, NULL, 2, NULL, core1);
    xTaskCreatePinnedToCore(TaskControl, "Monitor", 4096, NULL, 1, NULL, core2);
    xTaskCreatePinnedToCore(TaskBLE, "BLE Communication", 8192, NULL, 1, NULL, core2); // Aumenté la pila a 8192

    // Eliminar la tarea de loop
    vTaskDelete(NULL);
  }

  void loop()
  {
    // No se ejecuta
  }