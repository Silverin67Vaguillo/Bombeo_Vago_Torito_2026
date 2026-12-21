package com.example.pbombas

import androidx.lifecycle.LiveData
import androidx.lifecycle.MutableLiveData
import androidx.lifecycle.ViewModel
import androidx.lifecycle.map
import android.util.Log

// Clase de datos para almacenar horas y minutos de manera limpia
data class Time(val hour: Int = 0, val minute: Int = 0)

// Clase de datos para la confirmación de comandos
data class Confirmation(val token: Int, val byteIndex: Int, val bitIndex: Int)

class SharedViewModel : ViewModel() {
    // =========================================================================
    // INICIO: VARIABLES BLE_IN (Datos BLE entrando a la App)
    // =========================================================================
    // Array para almacenar los 140 bytes recibidos de la conexión BLE.
    private val _bleDataArray = MutableLiveData<IntArray>(IntArray(140) { 0 })
    val bleDataArray: LiveData<IntArray> = _bleDataArray

    /**
     * Función para obtener el valor booleano de un bit de cualquier byte en el array.
     * @param bytePosition La posición del byte en el array (de 0 a 139).
     * @param bitPosition La posición del bit a obtener dentro de ese byte (de 0 a 7).
     * @return El valor booleano (true si el bit es 1, false si es 0).
     */
    fun getBit(byteIndex: Int, bitPosition: Int): Boolean {
        // Asegúrate de que el array no sea nulo y el índice sea válido.
        val byteValue = _bleDataArray.value?.getOrNull(byteIndex) ?: return false
        return (byteValue shr bitPosition) and 1 == 1
    }

    /**
     * Obtiene el valor entero de un byte en el array de datos BLE.
     * @param byteIndex La posición del byte en el array (0 a 139).
     * @return El valor entero del byte, o 0 si el índice es inválido o el array es nulo.
     */
    fun getByte(byteIndex: Int): Int {
        // Obtenemos el array actual o retornamos 0 si es nulo.
        val currentArray = _bleDataArray.value ?: return 0

        // Verificamos si el índice está dentro de los límites del array.
        return if (byteIndex >= 0 && byteIndex < currentArray.size) {
            currentArray[byteIndex]
        } else {
            // Manejamos un índice fuera de rango.
            Log.e("SharedViewModel", "Error: El índice $byteIndex está fuera de los límites del array.")
            0
        }
    }

    /**
     * Actualiza el LiveData del array completo con los datos recibidos de BLE.
     * @param bleData El array de bytes de 140 elementos recibido por BLE.
     */
    fun updateBytesFromBle(bleData: ByteArray) {
        // Asegúrate de que el array tiene un tamaño suficiente.
        if (bleData.size == 140) {
            // Convierte el ByteArray a un IntArray y actualiza el LiveData.
            _bleDataArray.value = IntArray(140) { i -> bleData[i].toInt() }

            // Formato BIN agrupado 8x8 para el LogCat
            val formattedBin = buildString {
                for (i in bleData.indices) {
                    append(String.format("%8s", Integer.toBinaryString(bleData[i].toInt() and 0xFF)).replace(' ', '0'))
                    if ((i + 1) % 14 == 0) append("\n") else append(" ")
                }
            }
            Log.i("SharedViewModel", "Datos copiados al ViewModel (BIN 8x8):\n$formattedBin")
        } else {
            // Maneja el caso en que el array no es del tamaño esperado.
            Log.e("SharedViewModel", "Error: El array recibido no tiene el tamaño esperado (140 bytes). Tamaño actual: ${bleData.size}")
        }
    }

    // =========================================================================
    // FIN: VARIABLES BLE_IN (Datos BLE entrando a la App)
    // =========================================================================

    // =========================================================================
    // INICIO: DATOS RECIBIDOS DESDE LOS FRAGMENTS
    // =========================================================================
    //  LiveData para el buffer de datos de los fragmentos.
    //  Initialize a 140-byte buffer for all fragment data.
    //  The fixed Modbus addresses are set here from the beginning.
    private val _fragmentsData = MutableLiveData<ByteArray>(
        ByteArray(140) { 0 }.apply {
            this[0] = 0
            this[1] = 1
            this[28] = 1
            this[29] = 1
            this[56] = 0
            this[57] = 2
            this[84] = 0
            this[85] = 3
            this[112] = 0
            this[113] = 4
        }
    )
    val fragmentsData: LiveData<ByteArray> = _fragmentsData

    /**
     * Actualiza el buffer de datos de los fragmentos con un solo byte en un índice específico.
     * @param dato El byte a copiar.
     * @param index El índice en el array de 140 bytes donde se copiará el dato.
     */
    fun updateBytesFromFrags(dato: Byte, index: Int) {
        val currentBuffer = _fragmentsData.value ?: return

        // Verifica si el índice es válido.
        if (index < 0 || index >= currentBuffer.size) {
            Log.e("SharedViewModel", "Error: El índice $index está fuera de los límites del buffer.")
            return
        }

        // Crea una copia mutable del array para modificarlo.
        val newBuffer = currentBuffer.clone()

        // Asigna el nuevo byte al índice.
        newBuffer[index] = dato

        // Actualiza el LiveData para notificar a los observadores.
        _fragmentsData.value = newBuffer

        Log.i("SharedViewModel", "Dato '$dato' copiado al buffer en el índice $index.")
    }

    fun getFragmentsDataArray(): ByteArray? {
        return _fragmentsData.value?.clone()
    }

    /**
     * Actualiza todo el array de fragmentsData en una sola operación
     */
    fun updateFragmentsDataArray(newArray: ByteArray) {
        if (newArray.size == 140) {
            _fragmentsData.value = newArray
            Log.i("Fox", "Array completo actualizado (${newArray.size} bytes)")
        } else {
            Log.e("Fox", "Error: El array debe tener 140 bytes, tiene ${newArray.size}")
        }
    }

    /**
     * **NUEVA FUNCIÓN**
     * Actualiza un byte específico en el buffer de datos de los fragmentos.
     * Esto es útil para actualizar bytes completos (como los tokens).
     * @param byteIndex El índice del byte a modificar (0-139).
     * @param value El valor del byte a establecer.
     */
    fun setByte(byteIndex: Int, value: Byte) {
        val currentBuffer = _fragmentsData.value ?: return

        if (byteIndex < 0 || byteIndex >= currentBuffer.size) {
            Log.e("Fox", "Error: El índice $byteIndex está fuera de los límites del buffer. No se pudo actualizar el byte.")
            return
        }

        val newBuffer = currentBuffer.clone()
        newBuffer[byteIndex] = value
        _fragmentsData.value = newBuffer
        Log.i("Fox", "Byte en el índice $byteIndex actualizado a $value.")
    }

    /**
     * Establece o apaga un bit específico en el buffer de datos del fragmento.
     * @param byteIndex El índice del byte a modificar (0-139).
     * @param bitIndex El índice del bit dentro del byte (0-7).
     * @param value El valor a establecer (true para 1, false para 0).
     */
    fun setBit(byteIndex: Int, bitIndex: Int, value: Boolean) {
        val currentBuffer = _fragmentsData.value ?: return

        // Verifica que el índice del byte y el bit sean válidos.
        if (byteIndex < 0 || byteIndex >= currentBuffer.size || bitIndex < 0 || bitIndex > 7) {
            Log.e("setBit", "Índice de byte o bit inválido.")
            return
        }

        // Obtiene el byte actual y crea una copia mutable del buffer.
        var byteToUpdate = currentBuffer[byteIndex]
        val newBuffer = currentBuffer.clone()

        // Realiza las operaciones bit a bit.
        if (value) {
            // Establece el bit: OR con un '1' en la posición del bit.
            byteToUpdate = (byteToUpdate.toInt() or (1 shl bitIndex)).toByte()
        } else {
            // Apaga el bit: AND con un '0' en la posición del bit.
            byteToUpdate = (byteToUpdate.toInt() and (1 shl bitIndex).inv()).toByte()
        }

        // Actualiza el byte modificado en el nuevo buffer.
        newBuffer[byteIndex] = byteToUpdate

        // Notifica a los observadores con el buffer actualizado.
        _fragmentsData.value = newBuffer

        Log.i("setBit", "Bit $bitIndex del byte $byteIndex establecido a $value.")
    }

     /**
     * Actualiza un bit específico y los tokens en una sola operación
     */
    fun setBitWithTokens(byteIndex: Int, bitIndex: Int, value: Boolean, tokenH: Byte, tokenL: Byte) {
        val currentArray = _fragmentsData.value ?: return
        val newArray = currentArray.clone()

        // Obtener el byte actual y convertirlo a Int para operaciones de bits
        val byteValue = newArray[byteIndex].toInt() and 0xFF
        val newByteValue = if (value) {
            byteValue or (1 shl bitIndex)
        } else {
            byteValue and (1 shl bitIndex).inv()
        }

        // Convertir de vuelta a Byte y asignar al array
        newArray[byteIndex] = newByteValue.toByte()

        // Actualizar tokens en las posiciones 54 y 55
        newArray[54] = tokenH
        newArray[55] = tokenL

        // Una sola actualización del LiveData
        _fragmentsData.value = newArray

        Log.d("ViewModel", "Bit actualizado: Byte=$byteIndex, Bit=$bitIndex, Value=$value")
    }


    /**
     * Parsea la confirmación recibida del ESP32 del array de datos BLE.
     * Se asume que el token está en los bytes 54 y 55, y los índices de byte y bit
     * están en los bytes 56 y 57.
     */
    fun getReceivedConfirmation(): Confirmation {
        val currentArray = _bleDataArray.value ?: return Confirmation(-1, -1, -1) // Invalid confirmation

        if (currentArray.size > 57) {
            // Re-ensambla el token de 16 bits de los bytes 54 y 55
            val highByte = currentArray[16] and 0xFF
            val lowByte = currentArray[17] and 0xFF
            val receivedToken = (highByte shl 8) or lowByte

            // Lee los índices de byte y bit de los bytes 56 y 57
            val confirmedByteIndex = currentArray[16]
            val confirmedBitIndex = currentArray[17]

            return Confirmation(receivedToken, confirmedByteIndex, confirmedBitIndex)
        }
        return Confirmation(-1, -1, -1) // Invalid confirmation if buffer is too small
    }

    // =========================================================================
    // FIN: DATOS RECIBIDOS DESDE LOS FRAGMENTS
    // =========================================================================





    // Entradas digitales ExtraTinaco Frente (empacadas en 1 byte) inicio
    private val _ExtraFrenteBit0 = MutableLiveData<Boolean>(false)
    val ExtratfrenteBit0: LiveData<Boolean> = _ExtraFrenteBit0

    private val _ExtraFrenteBit1 = MutableLiveData<Boolean>(false)
    val ExtratfrenteBit1: LiveData<Boolean> = _ExtraFrenteBit1

    private val _ExtraFrenteBit2 = MutableLiveData<Boolean>(false)
    val ExtraFrenteBit2: LiveData<Boolean> = _ExtraFrenteBit2

    private val _ExtraFrenteBit3 = MutableLiveData<Boolean>(false)
    val ExtraFrenteBit3: LiveData<Boolean> = _ExtraFrenteBit3

    private val _ExtraFrenteBit4 = MutableLiveData<Boolean>(false)
    val ExtraFrenteBit4: LiveData<Boolean> = _ExtraFrenteBit4

    private val _ExtraFrenteBit5 = MutableLiveData<Boolean>(false)
    val ExtraFrenteBit5: LiveData<Boolean> = _ExtraFrenteBit5

    private val _ExtraFrenteBit6 = MutableLiveData<Boolean>(false)
    val ExtraFrenteBit6: LiveData<Boolean> = _ExtraFrenteBit6

    private val _ExtraFrenteBit7 = MutableLiveData<Boolean>(false)
    val ExtraFrenteBit7: LiveData<Boolean> = _ExtraFrenteBit7
    // Entradas digitales Tinaco Frente (empacadas en 1 byte) fin

    // Entradas digitales ExtraTinaco fondo (empacadas en 1 byte) inicio
    private val _ExtraFondoBit0 = MutableLiveData<Boolean>(false)
    val ExtratfondoBit0: LiveData<Boolean> = _ExtraFondoBit0

    private val _ExtraFondoBit1 = MutableLiveData<Boolean>(false)
    val ExtratfondoBit1: LiveData<Boolean> = _ExtraFondoBit1

    private val _ExtraFondoBit2 = MutableLiveData<Boolean>(false)
    val ExtratfondoBit2: LiveData<Boolean> = _ExtraFondoBit2

    private val _ExtraFondoBit3 = MutableLiveData<Boolean>(false)
    val ExtratfondoBit3: LiveData<Boolean> = _ExtraFondoBit3

    private val _ExtraFondoBit4 = MutableLiveData<Boolean>(false)
    val ExtratfondoBit4: LiveData<Boolean> = _ExtraFondoBit4

    private val _ExtraFondoBit5 = MutableLiveData<Boolean>(false)
    val ExtratfondoBit5: LiveData<Boolean> = _ExtraFondoBit5

    private val _ExtraFondoBit6 = MutableLiveData<Boolean>(false)
    val ExtratfondoBit6: LiveData<Boolean> = _ExtraFondoBit6

    private val _ExtraFondoBit7 = MutableLiveData<Boolean>(false)
    val ExtratfondoBit7: LiveData<Boolean> = _ExtraFondoBit7
    // Entradas digitales Tinaco fondo (empacadas en 1 byte) fin

    // Entradas digitales ExtraTinaco cisterna (empacadas en 1 byte) inicio
    private val _ExtraCisternaBit0 = MutableLiveData<Boolean>(false)
    val ExtratcisternaBit0: LiveData<Boolean> = _ExtraCisternaBit0

    private val _ExtraCisternaBit1 = MutableLiveData<Boolean>(false)
    val ExtratcisternaBit1: LiveData<Boolean> = _ExtraCisternaBit1

    private val _ExtraCisternaBit2 = MutableLiveData<Boolean>(false)
    val ExtratcisternaBit2: LiveData<Boolean> = _ExtraCisternaBit2

    private val _ExtraCisternaBit3 = MutableLiveData<Boolean>(false)
    val ExtratcisternaBit3: LiveData<Boolean> = _ExtraCisternaBit3

    private val _ExtraCisternaBit4 = MutableLiveData<Boolean>(false)
    val ExtratcisternaBit4: LiveData<Boolean> = _ExtraCisternaBit4

    private val _ExtraCisternaBit5 = MutableLiveData<Boolean>(false)
    val ExtratcisternaBit5: LiveData<Boolean> = _ExtraCisternaBit5

    private val _ExtraCisternaBit6 = MutableLiveData<Boolean>(false)
    val ExtratcisternaBit6: LiveData<Boolean> = _ExtraCisternaBit6

    private val _ExtraCisternaBit7 = MutableLiveData<Boolean>(false)
    val ExtratcisternaBit7: LiveData<Boolean> = _ExtraCisternaBit7
    // Entradas digitales Tinaco cisterna (empacadas en 1 byte) fin



    // Entradas digitales Sensores Frente (empacadas en 1 byte) inicio
    private val _SensTfrenteBit0 = MutableLiveData<Boolean>(false)
    val SensTfrenteBit0: LiveData<Boolean> = _SensTfrenteBit0

    private val _SensTfrenteBit1 = MutableLiveData<Boolean>(false)
    val SensTfrenteBit1: LiveData<Boolean> = _SensTfrenteBit1

    private val _SensTfrenteBit2 = MutableLiveData<Boolean>(false)
    val SensTfrenteBit2: LiveData<Boolean> = _SensTfrenteBit2

    private val _SensTfrenteBit3 = MutableLiveData<Boolean>(false)
    val SensTfrenteBit3: LiveData<Boolean> = _SensTfrenteBit3

    private val _SensTfrenteBit4 = MutableLiveData<Boolean>(false)
    val SensTfrenteBit4: LiveData<Boolean> = _SensTfrenteBit4

    private val _SensTfrenteBit5 = MutableLiveData<Boolean>(false)
    val SensTfrenteBit5: LiveData<Boolean> = _SensTfrenteBit5

    private val _SensTfrenteBit6 = MutableLiveData<Boolean>(false)
    val SensTfrenteBit6: LiveData<Boolean> = _SensTfrenteBit6

    private val _SensTfrenteBit7 = MutableLiveData<Boolean>(false)
    val SensTfrenteBit7: LiveData<Boolean> = _SensTfrenteBit7
    // Entradas digitales Tinaco Frente (empacadas en 1 byte) fin

    // Entradas digitales Sensores Fondo (empacadas en 1 byte) inicio
    private val _SensTfondoBit0 = MutableLiveData<Boolean>(false)
    val SensTfondoBit0: LiveData<Boolean> = _SensTfondoBit0

    private val _SensTfondoBit1 = MutableLiveData<Boolean>(false)
    val SensTfondoBit1: LiveData<Boolean> = _SensTfondoBit1

    private val _SensTfondoBit2 = MutableLiveData<Boolean>(false)
    val SensTfondoBit2: LiveData<Boolean> = _SensTfondoBit2

    private val _SensTfondoBit3 = MutableLiveData<Boolean>(false)
    val SensTfondoBit3: LiveData<Boolean> = _SensTfondoBit3

    private val _SensTfondoBit4 = MutableLiveData<Boolean>(false)
    val SensTfondoBit4: LiveData<Boolean> = _SensTfondoBit4

    private val _SensTfondoBit5 = MutableLiveData<Boolean>(false)
    val SensTfondoBit5: LiveData<Boolean> = _SensTfondoBit5

    private val _SensTfondoBit6 = MutableLiveData<Boolean>(false)
    val SensTfondoBit6: LiveData<Boolean> = _SensTfondoBit6

    private val _SensTfondoBit7 = MutableLiveData<Boolean>(false)
    val SensTfondoBit7: LiveData<Boolean> = _SensTfondoBit7
    // Entradas digitales Tinaco Fondo (empacadas en 1 byte) fin

    // Entradas digitales Sensores Cisterna (empacadas en 1 byte) inicio
    private val _SensCisternaBit0 = MutableLiveData<Boolean>(false)
    val SensCisternaBit0: LiveData<Boolean> = _SensCisternaBit0

    private val _SensCisternaBit1 = MutableLiveData<Boolean>(false)
    val SensCisternaBit1: LiveData<Boolean> = _SensCisternaBit1

    private val _SensCisternaBit2 = MutableLiveData<Boolean>(false)
    val SensCisternaBit2: LiveData<Boolean> = _SensCisternaBit2

    private val _SensCisternaBit3 = MutableLiveData<Boolean>(false)
    val SensCisternaBit3: LiveData<Boolean> = _SensCisternaBit3

    private val _SensCisternaBit4 = MutableLiveData<Boolean>(false)
    val SensCisternaBit4: LiveData<Boolean> = _SensCisternaBit4

    private val _SensCisternaBit5 = MutableLiveData<Boolean>(false)
    val SensCisternaBit5: LiveData<Boolean> = _SensCisternaBit5

    private val _SensCisternaBit6 = MutableLiveData<Boolean>(false)
    val SensCisternaBit6: LiveData<Boolean> = _SensCisternaBit6

    private val _SensCisternaBit7 = MutableLiveData<Boolean>(false)
    val SensCisternaBit7: LiveData<Boolean> = _SensCisternaBit7
    // Entradas digitales Tinaco Cisterna (empacadas en 1 byte) fin


    // Entradas digitales Tinaco Frente (empacadas en 1 byte) inicio
    private val _tfrenteBit0 = MutableLiveData<Boolean>(false)
    val tfrenteBit0: LiveData<Boolean> = _tfrenteBit0

    private val _tfrenteBit1 = MutableLiveData<Boolean>(false)
    val tfrenteBit1: LiveData<Boolean> = _tfrenteBit1

    private val _tfrenteBit2 = MutableLiveData<Boolean>(false)
    val tfrenteBit2: LiveData<Boolean> = _tfrenteBit2

    private val _tfrenteBit3 = MutableLiveData<Boolean>(false)
    val tfrenteBit3: LiveData<Boolean> = _tfrenteBit3

    private val _tfrenteBit4 = MutableLiveData<Boolean>(false)
    val tfrenteBit4: LiveData<Boolean> = _tfrenteBit4

    private val _tfrenteBit5 = MutableLiveData<Boolean>(false)
    val tfrenteBit5: LiveData<Boolean> = _tfrenteBit5

    private val _tfrenteBit6 = MutableLiveData<Boolean>(false)
    val tfrenteBit6: LiveData<Boolean> = _tfrenteBit6

    private val _tfrenteBit7 = MutableLiveData<Boolean>(false)
    val tfrenteBit7: LiveData<Boolean> = _tfrenteBit7
    // Entradas digitales Tinaco Frente (empacadas en 1 byte) fin

    // Entradas digitales Tinaco Fondo (empacadas en 1 byte) inicio
    private val _tfondoBit0 = MutableLiveData<Boolean>(false)
    val tfondoBit0: LiveData<Boolean> = _tfondoBit0

    private val _tfondoBit1 = MutableLiveData<Boolean>(false)
    val tfondoBit1: LiveData<Boolean> = _tfondoBit1

    private val _tfondoBit2 = MutableLiveData<Boolean>(false)
    val tfondoBit2: LiveData<Boolean> = _tfondoBit2

    private val _tfondoBit3 = MutableLiveData<Boolean>(false)
    val tfondoBit3: LiveData<Boolean> = _tfondoBit3

    private val _tfondoBit4 = MutableLiveData<Boolean>(false)
    val tfondoBit4: LiveData<Boolean> = _tfondoBit4

    private val _tfondoBit5 = MutableLiveData<Boolean>(false)
    val tfondoBit5: LiveData<Boolean> = _tfondoBit5

    private val _tfondoBit6 = MutableLiveData<Boolean>(false)
    val tfondoBit6: LiveData<Boolean> = _tfondoBit6

    private val _tfondoBit7 = MutableLiveData<Boolean>(false)
    val tfondoBit7: LiveData<Boolean> = _tfondoBit7
    // Entradas digitales Tinaco Fondo (empacadas en 1 byte) fin

    // Entradas digitales Cisterna (empacadas en 1 byte) inicio
    private val _cisternaBit0 = MutableLiveData<Boolean>(false)
    val cisternaBit0: LiveData<Boolean> = _cisternaBit0

    private val _cisternaBit1 = MutableLiveData<Boolean>(false)
    val cisternaBit1: LiveData<Boolean> = _cisternaBit1

    private val _cisternaBit2 = MutableLiveData<Boolean>(false)
    val cisternaBit2: LiveData<Boolean> = _cisternaBit2

    private val _cisternaBit3 = MutableLiveData<Boolean>(false)
    val cisternaBit3: LiveData<Boolean> = _cisternaBit3

    private val _cisternaBit4 = MutableLiveData<Boolean>(false)
    val cisternaBit4: LiveData<Boolean> = _cisternaBit4

    private val _cisternaBit5 = MutableLiveData<Boolean>(false)
    val cisternaBit5: LiveData<Boolean> = _cisternaBit5

    private val _cisternaBit6 = MutableLiveData<Boolean>(false)
    val cisternaBit6: LiveData<Boolean> = _cisternaBit6

    private val _cisternaBit7 = MutableLiveData<Boolean>(false)
    val cisternaBit7: LiveData<Boolean> = _cisternaBit7
    // Entradas digitales Cisterna (empacadas en 1 byte) fin


    // -------------------------------------------------------------
    // LiveData para los chips de control (empacados en bytes)
    // -------------------------------------------------------------
    private val _autoManChipsByte = MutableLiveData<Byte>(0)
    val autoManChipsByte: LiveData<Byte> = _autoManChipsByte

    private val _stopRunValveChipsByte = MutableLiveData<Byte>(0)
    val stopRunValveChipsByte: LiveData<Byte> = _stopRunValveChipsByte

    private val _startSwitchesByte = MutableLiveData<Byte>(0)
    val startSwitchesByte: LiveData<Byte> = _startSwitchesByte

    private val _endSwitchesByte = MutableLiveData<Byte>(0)
    val endSwitchesByte: LiveData<Byte> = _endSwitchesByte

    private val _tFrenteControlByte = MutableLiveData<Byte>(0)
    val tFrenteControlByte: LiveData<Byte> = _tFrenteControlByte

    private val _tFondoControlByte = MutableLiveData<Byte>(0)
    val tFondoControlByte: LiveData<Byte> = _tFondoControlByte

    private val _cisternaControlByte = MutableLiveData<Byte>(0)
    val cisternaControlByte: LiveData<Byte> = _cisternaControlByte

    // LiveData derivados del fragmento_sensores para observar cada estado individualmente
    // Chips del Sensor Tfrente
    val chipSelSensorTfrenteState: LiveData<Boolean> = _tFrenteControlByte.map { byte ->
        (byte.toInt() and (1 shl 0)) != 0 }
    val chipMedirTfrenteState: LiveData<Boolean> = _tFrenteControlByte.map { byte ->
        (byte.toInt() and (1 shl 1)) != 0 }
    val chipCalibrarTfrenteState: LiveData<Boolean> = _tFrenteControlByte.map { byte ->
        (byte.toInt() and (1 shl 2)) != 0 }

    // Chips del Sensor Tfondo
    val chipSelSensorTfondoState: LiveData<Boolean> = _tFondoControlByte.map { byte ->
        (byte.toInt() and (1 shl 0)) != 0 }
    val chipMedirTfondoState: LiveData<Boolean> = _tFondoControlByte.map { byte ->
        (byte.toInt() and (1 shl 1)) != 0 }
    val chipCalibrarTfondoState: LiveData<Boolean> = _tFondoControlByte.map { byte ->
        (byte.toInt() and (1 shl 2)) != 0 }

    // Chips del Sensor Cisterna
    val chipSelSensorCisternaState: LiveData<Boolean> = _cisternaControlByte.map { byte ->
        (byte.toInt() and (1 shl 0)) != 0 }
    val chipMedirCisternaState: LiveData<Boolean> = _cisternaControlByte.map { byte ->
        (byte.toInt() and (1 shl 1)) != 0 }
    val chipCalibrarCisternaState: LiveData<Boolean> = _cisternaControlByte.map { byte ->
        (byte.toInt() and (1 shl 2)) != 0 }


    //-------Datos BLE de entrada inicio------
    private val _nivelCisterna = MutableLiveData<Int>(0)
    val nivelCisterna: LiveData<Int> = _nivelCisterna

    private val _nivelTfrente = MutableLiveData<Int>(0)
    val nivelTfrente: LiveData<Int> = _nivelTfrente

    private val _nivelTfondo = MutableLiveData<Int>(0)
    val nivelTfondo: LiveData<Int> = _nivelTfondo

    fun updateNivelCisterna(nivel: Int) {
        val progress = nivel.coerceIn(0, 100)
        if (_nivelCisterna.value != progress) {
            _nivelCisterna.value = progress
        }
    }

    fun updateNivelTfrente(nivel: Int) {
        val progress = nivel.coerceIn(0, 100)
        if (_nivelTfrente.value != progress) {
            _nivelTfrente.value = progress
        }
    }

    fun updateNivelTfondo(nivel: Int) {
        val progress = nivel.coerceIn(0, 100)
        if (_nivelTfondo.value != progress) {
            _nivelTfondo.value = progress
        }
    }

    // --------------------------------------------------------------------
    // INICIO: NUEVO CÓDIGO PARA NIVELESFRAGMENT
    // --------------------------------------------------------------------
    private val _nivelTfrenteSelection = MutableLiveData<Int>(2)
    val nivelTfrenteSelection: LiveData<Int> = _nivelTfrenteSelection

    private val _nivelTfondoSelection = MutableLiveData<Int>(2)
    val nivelTfondoSelection: LiveData<Int> = _nivelTfondoSelection

    private val _porcMinTfrente = MutableLiveData<Int>(0)
    val porcMinTfrente: LiveData<Int> = _porcMinTfrente

    private val _porcMaxTfrente = MutableLiveData<Int>(100)
    val porcMaxTfrente: LiveData<Int> = _porcMaxTfrente

    private val _porcMinTfondo = MutableLiveData<Int>(0)
    val porcMinTfondo: LiveData<Int> = _porcMinTfondo

    private val _porcMaxTfondo = MutableLiveData<Int>(100)
    val porcMaxTfondo: LiveData<Int> = _porcMaxTfondo

    fun updateNivelTfrenteSelection(selection: Int) {
        if (selection in 2..5 && _nivelTfrenteSelection.value != selection) {
            _nivelTfrenteSelection.value = selection
        }
    }

    fun updateNivelTfondoSelection(selection: Int) {
        if (selection in 2..5 && _nivelTfondoSelection.value != selection) {
            _nivelTfondoSelection.value = selection
        }
    }

    fun updatePorcMinTfrente(value: Int) {
        if (_porcMinTfrente.value != value) _porcMinTfrente.value = value
    }
    fun updatePorcMaxTfrente(value: Int) {
        if (_porcMaxTfrente.value != value) _porcMaxTfrente.value = value
    }
    fun updatePorcMinTfondo(value: Int) {
        if (_porcMinTfondo.value != value) _porcMinTfondo.value = value
    }
    fun updatePorcMaxTfondo(value: Int) {
        if (_porcMaxTfondo.value != value) _porcMaxTfondo.value = value
    }
    // -------------------------------------------------------------
    // LiveData para datos recibidos por BLE (mutable list)
    // -------------------------------------------------------------
    private val _dataList = MutableLiveData<List<Int>>()
    val dataList: LiveData<List<Int>> get() = _dataList
    fun setData(data: List<Int>) {
        _dataList.value = data
    }
    private val _dato1 = MutableLiveData<Int>()
    val dato1: LiveData<Int> = _dato1
    fun update_TimePwmAntivoBombeo(value: Int) {
        _dato1.value = value
    }
    private val _dato2 = MutableLiveData<Int>()
    val dato2: LiveData<Int> = _dato2
    fun update_TimePwmInactivoBombeo(value: Int) {
        _dato2.value = value
    }
    private val _dato3 = MutableLiveData<Int>()
    val dato3: LiveData<Int> = _dato3
    fun update_TimePwmAntivoMonitor(value: Int) {
        _dato3.value = value
    }
    private val _dato4 = MutableLiveData<Int>()
    val dato4: LiveData<Int> = _dato4
    fun update_TimePwmInactivoMonitor(value: Int) {
        _dato4.value = value
    }
    private val _dato5 = MutableLiveData<Int>()
    val dato5: LiveData<Int> = _dato5
    fun update_TimeFlujoBfrente(value: Int) {
        _dato5.value = value
    }
    private val _dato6 = MutableLiveData<Int>()
    val dato6: LiveData<Int> = _dato6
    fun update_TimeFlujoBfondo(value: Int) {
        _dato6.value = value
    }
    private val _dato7 = MutableLiveData<Int>()
    val dato7: LiveData<Int> = _dato7
    fun update_TimeFlujoBSuccion(value: Int) {
        _dato7.value = value
    }

    // LiveData derivados para los estados individuales de los Chips
    val chipAutoManBombaTfrenteState: LiveData<Boolean> = _autoManChipsByte.map { byte ->
        (byte.toInt() and (1 shl 0)) != 0
    }
    val chipAutoManBombaTfondoState: LiveData<Boolean> = _autoManChipsByte.map { byte ->
        (byte.toInt() and (1 shl 1)) != 0
    }
    val chipAutoManBombaSuccionState: LiveData<Boolean> = _autoManChipsByte.map { byte ->
        (byte.toInt() and (1 shl 2)) != 0
    }

    val chipStopBombaTfrenteState: LiveData<Boolean> = _stopRunValveChipsByte.map { byte ->
        (byte.toInt() and (1 shl 0)) != 0
    }
    val chipRunBombaTfrenteState: LiveData<Boolean> = _stopRunValveChipsByte.map { byte ->
        (byte.toInt() and (1 shl 1)) != 0
    }
    val chipStopBombaTfondoState: LiveData<Boolean> = _stopRunValveChipsByte.map { byte ->
        (byte.toInt() and (1 shl 2)) != 0
    }
    val chipRunBombaTfondoState: LiveData<Boolean> = _stopRunValveChipsByte.map { byte ->
        (byte.toInt() and (1 shl 3)) != 0
    }
    val chipStopBombaSuccionState: LiveData<Boolean> = _stopRunValveChipsByte.map { byte ->
        (byte.toInt() and (1 shl 4)) != 0
    }
    val chipRunBombaSuccionState: LiveData<Boolean> = _stopRunValveChipsByte.map { byte ->
        (byte.toInt() and (1 shl 5)) != 0
    }

    val horarioIntervaloStatus: LiveData<Boolean> = _startSwitchesByte.map { byte ->
        (byte.toInt() and (1 shl 7)) != 0
    }

    fun updateChipsAutoManByte(chipIndex: Int, isChecked: Boolean) {
        val currentByte = _autoManChipsByte.value ?: 0
        val newByte = if (isChecked) {
            (currentByte.toInt() or (1 shl chipIndex)).toByte()
        } else {
            (currentByte.toInt() and (0xFF xor (1 shl chipIndex))).toByte()
        }
        if (newByte != currentByte) {
            _autoManChipsByte.value = newByte
            Log.d("SharedViewModel", "autoManChipsByte actualizado: ${String.format("0x%02X", newByte)}")
        } else {
            Log.d("SharedViewModel", "autoManChipsByte no cambió: ${String.format("0x%02X", currentByte)}")
        }
    }

    fun updateChipsStopRunValveByte(bitPosition: Int, isSet: Boolean) {
        val currentByte = _stopRunValveChipsByte.value ?: 0
        val newByte = if (isSet) {
            (currentByte.toInt() or (1 shl bitPosition)).toByte()
        } else {
            (currentByte.toInt() and (0xFF xor (1 shl bitPosition))).toByte()
        }
        if (newByte != currentByte) {
            _stopRunValveChipsByte.value = newByte
            Log.d("SharedViewModel", "stopRunValveChipsByte actualizado: ${String.format("0x%02X", newByte)}")
        } else {
            Log.d("SharedViewModel", "stopRunValveChipsByte no cambió: ${String.format("0x%02X", currentByte)}")
        }
    }

    fun updateChipsSensorTfrenteByte(bitPosition: Int, isSet: Boolean) {
        val currentByte = _tFrenteControlByte.value ?: 0
        val newByte = if (isSet) {
            (currentByte.toInt() or (1 shl bitPosition)).toByte()
        } else {
            (currentByte.toInt() and (0xFF xor (1 shl bitPosition))).toByte()
        }
        if (newByte != currentByte) {
            _tFrenteControlByte.value = newByte
            Log.d("SharedViewModel", "stopRunValveChipsByte actualizado: ${String.format("0x%02X", newByte)}")
        } else {
            Log.d("SharedViewModel", "stopRunValveChipsByte no cambió: ${String.format("0x%02X", currentByte)}")
        }
    }

    fun updateChipsSensorTfondoByte(bitPosition: Int, isSet: Boolean) {
        val currentByte = _tFondoControlByte.value ?: 0
        val newByte = if (isSet) {
            (currentByte.toInt() or (1 shl bitPosition)).toByte()
        } else {
            (currentByte.toInt() and (0xFF xor (1 shl bitPosition))).toByte()
        }
        if (newByte != currentByte) {
            _tFondoControlByte.value = newByte
            Log.d("SharedViewModel", "stopRunValveChipsByte actualizado: ${String.format("0x%02X", newByte)}")
        } else {
            Log.d("SharedViewModel", "stopRunValveChipsByte no cambió: ${String.format("0x%02X", currentByte)}")
        }
    }

    fun updateChipsSensorCisternaByte(bitPosition: Int, isSet: Boolean) {
        val currentByte = _cisternaControlByte.value ?: 0
        val newByte = if (isSet) {
            (currentByte.toInt() or (1 shl bitPosition)).toByte()
        } else {
            (currentByte.toInt() and (0xFF xor (1 shl bitPosition))).toByte()
        }
        if (newByte != currentByte) {
            _cisternaControlByte.value = newByte
            Log.d("SharedViewModel", "stopRunValveChipsByte actualizado: ${String.format("0x%02X", newByte)}")
        } else {
            Log.d("SharedViewModel", "stopRunValveChipsByte no cambió: ${String.format("0x%02X", currentByte)}")
        }
    }

    fun setAutoManChipsByte(byte: Byte) {
        if (_autoManChipsByte.value != byte) {
            _autoManChipsByte.value = byte
            Log.d("SharedViewModel", "setAutoManChipsByte: ${String.format("0x%02X", byte)}")
        } else {
            Log.d("SharedViewModel", "setAutoManChipsByte no cambió: ${String.format("0x%02X", byte)}")
        }
    }

    fun setStopRunValveChipsByte(byte: Byte) {
        if (_stopRunValveChipsByte.value != byte) {
            _stopRunValveChipsByte.value = byte
            Log.d("SharedViewModel", "setStopRunValveChipsByte: ${String.format("0x%02X", byte)}")
        } else {
            Log.d("SharedViewModel", "setStopRunValveChipsByte no cambió: ${String.format("0x%02X", byte)}")
        }
    }

    fun setStartSwitchesByte(byte: Byte) {
        if (_startSwitchesByte.value != byte) {
            _startSwitchesByte.value = byte
            Log.d("SharedViewModel", "setStartSwitchesByte: ${String.format("0x%02X", byte)}")
        } else {
            Log.d("SharedViewModel", "setStartSwitchesByte no cambió: ${String.format("0x%02X", byte)}")
        }
    }

    fun setEndSwitchesByte(byte: Byte) {
        if (_endSwitchesByte.value != byte) {
            _endSwitchesByte.value = byte
            Log.d("SharedViewModel", "setEndSwitchesByte: ${String.format("0x%02X", byte)}")
        } else {
            Log.d("SharedViewModel", "setEndSwitchesByte no cambió: ${String.format("0x%02X", byte)}")
        }
    }

    fun setTFrenteControlByte(byte: Byte) {
        if (_tFrenteControlByte.value != byte) {
            _tFrenteControlByte.value = byte
            Log.d("SharedViewModel", "setTFrenteControlByte: ${String.format("0x%02X", byte)}")
        } else {
            Log.d("SharedViewModel", "setTFrenteControlByte no cambió: ${String.format("0x%02X", byte)}")
        }
    }

    fun setTFondoControlByte(byte: Byte) {
        if (_tFondoControlByte.value != byte) {
            _tFondoControlByte.value = byte
            Log.d("SharedViewModel", "setTFondoControlByte: ${String.format("0x%02X", byte)}")
        } else {
            Log.d("SharedViewModel", "setTFondoControlByte no cambió: ${String.format("0x%02X", byte)}")
        }
    }

    fun setCisternaControlByte(byte: Byte) {
        if (_cisternaControlByte.value != byte) {
            _cisternaControlByte.value = byte
            Log.d("SharedViewModel", "setCisternaControlByte: ${String.format("0x%02X", byte)}")
        } else {
            Log.d("SharedViewModel", "setCisternaControlByte no cambió: ${String.format("0x%02X", byte)}")
        }
    }
}