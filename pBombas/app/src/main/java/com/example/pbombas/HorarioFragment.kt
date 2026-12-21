package com.example.pbombas

import android.content.res.ColorStateList
import android.os.Bundle
import android.util.Log
import android.view.LayoutInflater
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import android.widget.EditText
import androidx.core.content.ContextCompat
import androidx.fragment.app.Fragment
import androidx.fragment.app.activityViewModels
import com.example.pbombas.databinding.FragmentHorarioBinding
import com.google.android.material.timepicker.MaterialTimePicker
import com.google.android.material.timepicker.TimeFormat
import kotlin.random.Random
import android.media.AudioManager
import android.media.ToneGenerator
import com.google.android.material.chip.Chip

class HorarioFragment : Fragment() {

    private var _binding: FragmentHorarioBinding? = null
    private val binding get() = _binding!!

    // Propiedad para el ViewModel
    private val viewModel: SharedViewModel by activityViewModels()

    // Mapa para asociar cada Chip con su byte y bit
    private lateinit var chipMapBanderasN1: Map<Chip, Pair<Int, Int>>
    private lateinit var chipMap: Map<Chip, Pair<Int, Int>>
    private lateinit var chipMapEsp32: Map<Chip, Pair<Int, Int>>

    // Mapa para asociar cada EditText con sus bytes de datos
    private lateinit var timeMapApp: Map<EditText, Pair<Int, Int>>
    private lateinit var timeMapEsp32: Map<EditText, Pair<Int, Int>>

    val toneGen = ToneGenerator(AudioManager.STREAM_MUSIC, 100)

    // Variables de clase para almacenar los tokens aleatorios
    private var tokenH: Byte = 0
    private var tokenL: Byte = 0

    private var receivedTokenH: Byte = 0
    private var receivedTokenL: Byte = 0

    private var firstUpdateH: Byte = 0
    private var firstUpdateL: Byte = 0
    private var firstUpdateDone: Boolean = false
    private var byPass: Boolean = false

    override fun onCreateView(
        inflater: LayoutInflater, container: ViewGroup?,
        savedInstanceState: Bundle?
    ): View {
        _binding = FragmentHorarioBinding.inflate(inflater, container, false)
        return binding.root
    }

    override fun onViewCreated(view: View, savedInstanceState: Bundle?) {
        super.onViewCreated(view, savedInstanceState)

        // Inicializa el mapa de chips después de que el binding esté disponible

        // Pair (byte, bit)
        chipMapBanderasN1 = mapOf(
            binding.chipSaveToEeprom to Pair(15, 0),
            binding.chipNuevo to Pair(15, 1),
           // binding.reserva to Pair(15, 2),
           // binding.reserva to Pair(15, 3),
        )

        // Pair (byte, bit)
        chipMap = mapOf(
            binding.chipDomingoM to Pair(13, 0),
            binding.chipLunesM to Pair(13, 1),
            binding.chipMartesM to Pair(13, 2),
            binding.chipMiercolesM to Pair(13, 3),
            binding.chipJuevesM to Pair(13, 4),
            binding.chipViernesM to Pair(13, 5),
            binding.chipSabadoM to Pair(13, 6),
            binding.chipDomingoT to Pair(14, 0),
            binding.chipLunesT to Pair(14, 1),
            binding.chipMartesT to Pair(14, 2),
            binding.chipMiercolesT to Pair(14, 3),
            binding.chipJuevesT to Pair(14, 4),
            binding.chipViernesT to Pair(14, 5),
            binding.chipSabadoT to Pair(14, 6)
        )

        // ← AGREGAR ESTE NUEVO MAPA (es igual al chipMap pero para recibir datos)
        chipMapEsp32 = mapOf(
            binding.chipDomingoM to Pair(13, 0),
            binding.chipLunesM to Pair(13, 1),
            binding.chipMartesM to Pair(13, 2),
            binding.chipMiercolesM to Pair(13, 3),
            binding.chipJuevesM to Pair(13, 4),
            binding.chipViernesM to Pair(13, 5),
            binding.chipSabadoM to Pair(13, 6),
            binding.chipDomingoT to Pair(14, 0),
            binding.chipLunesT to Pair(14, 1),
            binding.chipMartesT to Pair(14, 2),
            binding.chipMiercolesT to Pair(14, 3),
            binding.chipJuevesT to Pair(14, 4),
            binding.chipViernesT to Pair(14, 5),
            binding.chipSabadoT to Pair(14, 6)
        )

        // Inicializa el mapa
        timeMapApp = mapOf(
            binding.etSemanaM to Pair(-1, -1), // Dummy
            binding.etDomingoM to Pair(16, 17),
            binding.etLunesM to Pair(18, 19),
            binding.etMartesM to Pair(20, 21),
            binding.etMiercolesM to Pair(22, 23),
            binding.etJuevesM to Pair(24, 25),
            binding.etViernesM to Pair(26, 27),
            binding.etSabadoM to Pair(30, 31),

            binding.etSemanaT to Pair(-1, -1),  // Dummy
            binding.etDomingoT to Pair(32, 33),
            binding.etLunesT to Pair(34, 35),
            binding.etMartesT to Pair(36, 37),
            binding.etMiercolesT to Pair(38, 39),
            binding.etJuevesT to Pair(40, 41),
            binding.etViernesT to Pair(42, 43),
            binding.etSabadoT to Pair(44, 45)
        )

        timeMapEsp32 = mapOf(
            binding.etDomingoM to Pair(16, 17),
            binding.etLunesM to Pair(18, 19),
            binding.etMartesM to Pair(20, 21),
            binding.etMiercolesM to Pair(22, 23),
            binding.etJuevesM to Pair(24, 25),
            binding.etViernesM to Pair(26, 27),
            binding.etSabadoM to Pair(30, 31),

            binding.etDomingoT to Pair(32, 33),
            binding.etLunesT to Pair(34, 35),
            binding.etMartesT to Pair(36, 37),
            binding.etMiercolesT to Pair(38, 39),
            binding.etJuevesT to Pair(40, 41),
            binding.etViernesT to Pair(42, 43),
            binding.etSabadoT to Pair(44, 45)
        )

        observeBleIn()
        setupTimePickers()
        setupChipListeners()
        setupBanderasN1ChipListeners()
    }

    /**
     * Configura los listeners para los chips
     */
    private fun setupChipListeners() {
        chipMap.keys.forEach { chip ->
            chip.setOnClickListener {
                onChipClicked(chip)
            }
        }
        Log.d("Chip", "Listeners configurados para ${chipMap.size} chips")
    }

    /**
     * Configura los listeners para los chips de BanderasN1 (comportamiento diferente)
     */
    private fun setupBanderasN1ChipListeners() {
        chipMapBanderasN1.keys.forEach { chip ->
            chip.setOnClickListener {
                onBanderasN1ChipClicked(chip)
            }
        }
        Log.d("Chip", "Listeners configurados para ${chipMapBanderasN1.size} chips de BanderasN1")
    }

        /**
     * Maneja el clic en un chip
     */
    private fun onChipClicked(chip: Chip) {
        val indices = chipMap[chip] ?: return
        val (byteIndex, bitIndex) = indices

        // Obtener el array actual (es ByteArray, no IntArray)
        val currentArray = viewModel.fragmentsData.value ?: return

        // CORRECCIÓN: Convertir Byte a Int para operaciones de bits
        val byteValue = currentArray[byteIndex].toInt() and 0xFF  // ← Conversión crucial
        val currentBitValue = ((byteValue shr bitIndex) and 1) == 1
        val newBitValue = !currentBitValue

        // Generar nuevos tokens
        tokenH = Random.nextInt(0, 256).toByte()
        tokenL = Random.nextInt(0, 256).toByte()

        // UNA sola llamada al ViewModel
        viewModel.setBitWithTokens(byteIndex, bitIndex, newBitValue, tokenH, tokenL)

        // Actualizar la UI localmente
        updateChipAppearance(chip, newBitValue)

        // Un solo tono
        toneGen.startTone(ToneGenerator.TONE_PROP_BEEP, 150)

        Log.d("Chip", "Chip ${chip.text} - Estado: $newBitValue - Byte: $byteIndex, Bit: $bitIndex")
    }

    /**
     * Maneja el clic en chips de BanderasN1 con comportamiento diferente
     */
    private fun onBanderasN1ChipClicked(chip: Chip) {
        val indices = chipMapBanderasN1[chip] ?: return
        val (byteIndex, bitIndex) = indices

        // Obtener el array actual
        val currentArray = viewModel.fragmentsData.value ?: return

        // Convertir Byte a Int para operaciones de bits
        val byteValue = currentArray[byteIndex].toInt() and 0xFF
        val currentBitValue = ((byteValue shr bitIndex) and 1) == 1
        val newBitValue = !currentBitValue

        // Generar nuevos tokens
        tokenH = Random.nextInt(0, 256).toByte()
        tokenL = Random.nextInt(0, 256).toByte()

        // Llamada al ViewModel con comportamiento específico para BanderasN1
        viewModel.setBitWithTokens(byteIndex, bitIndex, newBitValue, tokenH, tokenL)

        // Actualizar la UI localmente con comportamiento diferente
        updateBanderasN1ChipAppearance(chip, newBitValue)

        // Tonos diferentes para distinguir los tipos de chips
        toneGen.startTone(ToneGenerator.TONE_PROP_BEEP2, 150) // ← Tonos diferentes

        Log.d("BanderasN1Chip", "Chip ${chip.text} - Estado: $newBitValue - Byte: $byteIndex, Bit: $bitIndex")
    }

    /**
     * Actualiza apariencia específica para chips de BanderasN1
     */
    private fun updateBanderasN1ChipAppearance(chip: Chip, isActivated: Boolean) {
        if (isActivated) {
            // Estilos diferentes para chips BanderasN1 activados
            chip.setChipBackgroundColorResource(R.color.recuadros) // ← Color diferente
            chip.setTextColor(ContextCompat.getColor(requireContext(), R.color.black)) // ← Texto negro
            chip.chipStrokeColor = ColorStateList.valueOf(ContextCompat.getColor(requireContext(), R.color.rojo_rbv))
            chip.chipStrokeWidth = 3f // ← Borde más grueso
        } else {
            // Estilos diferentes para chips BanderasN1 desactivados
            chip.setChipBackgroundColorResource(R.color.black)
            chip.setTextColor(ContextCompat.getColor(requireContext(), R.color.white))
            chip.chipStrokeColor = ColorStateList.valueOf(ContextCompat.getColor(requireContext(), R.color.rojo_rbv))
            chip.chipStrokeWidth = 2f
        }
        chip.isClickable = true
    }

    // Función auxiliar para actualizar apariencia del chip
    private fun updateChipAppearance(chip: Chip, isActivated: Boolean) {
        if (isActivated) {
            chip.setChipBackgroundColorResource(R.color.recuadros)
            chip.setTextColor(ContextCompat.getColor(requireContext(), android.R.color.white))
            chip.chipStrokeColor = ColorStateList.valueOf(ContextCompat.getColor(requireContext(), R.color.rojo_rbv))
        } else {
            chip.setChipBackgroundColorResource(R.color.black)
            chip.setTextColor(ContextCompat.getColor(requireContext(), android.R.color.white))
            chip.chipStrokeColor = ColorStateList.valueOf(ContextCompat.getColor(requireContext(), R.color.rojo_rbv))
        }
        chip.isClickable = true
    }

    private fun observeBleIn() {
        viewModel.bleDataArray.observe(viewLifecycleOwner) { newData ->
            val TAG = "BleObserver"

            if (newData != null && newData.size > 55) {
                firstUpdateL = newData[52].toByte()
                firstUpdateH = newData[53].toByte()

                receivedTokenH = newData[54].toByte()
                receivedTokenL = newData[55].toByte()

                Log.d(
                    TAG,
                    "Comparando tokens. App H: $tokenH, App L: $tokenL | BLE H: $receivedTokenH, BLE L: $receivedTokenL"
                )

                if (firstUpdateH == 0x19.toByte() && firstUpdateL == 0x67.toByte()) {
                    byPass = true
                    Log.d(TAG, "Primera actualizacion")
                }

                if ((receivedTokenH == tokenH && receivedTokenL == tokenL) || (byPass == true && firstUpdateDone == false)) {

                    if (byPass == true && firstUpdateDone == false) {
                        firstUpdateDone = true
                        toneGen.startTone(ToneGenerator.TONE_PROP_BEEP, 200)
                    }

                    Log.d(TAG, "Tokens 33/33 recibidos. Actualizando UI.")

                    // Actualizar EditTexts
                    updateEditTextsFromBleData(newData)

                    // Actualizar chips
                    updateChipsFromBleData(newData)

                    // Actualizar chips
                    updateChipsBanderaFromBleData(newData)

                    toneGen.startTone(ToneGenerator.TONE_PROP_BEEP, 200)
                    tokenH = Random.nextInt(0, 256).toByte()
                    tokenL = Random.nextInt(0, 256).toByte()

                } else {
                    Log.w(
                        TAG,
                        "Tokens no coinciden. Recibido: H=${receivedTokenH}, L=${receivedTokenL}"
                    )
                }
            }
        }
    }

    /**
     * Actualiza los EditTexts de tiempo con los datos recibidos por BLE
     */
    private fun updateEditTextsFromBleData(newData: IntArray) {
        timeMapEsp32.forEach { (editText, indices) ->
            val horaByte = newData[indices.first]
            val minutoByte = newData[indices.second]

            val hora = horaByte.toInt()
            val minuto = minutoByte.toInt()

            val horaFormateada = String.format("%02d", hora)
            val minutoFormateado = String.format("%02d", minuto)

            val tiempoCompleto = "$horaFormateada:$minutoFormateado"
            editText.setText(tiempoCompleto)

            val miColorVerde =
                ContextCompat.getColor(requireContext(), R.color.white)
            editText.setTextColor(miColorVerde)
        }
    }

    /**
     * Actualiza el estado de los chips basado en los datos recibidos por BLE
     */
    private fun updateChipsFromBleData(newData: IntArray) {
        chipMapEsp32.forEach { (chip, indices) ->
            val (byteIndex, bitIndex) = indices

            // Verificar que el índice del byte esté dentro del rango de los datos
            if (byteIndex < newData.size) {
                val byteValue = newData[byteIndex]

                // Leer el bit específico (0 = desactivado, 1 = activado)
                val isBitSet = (byteValue shr bitIndex) and 1 == 1

                if (isBitSet) {
                    // Chip activado en el ESP32 - ponerlo en rojo y deshabilitado
                    chip.setChipBackgroundColorResource(R.color.recuadros)
                    chip.setTextColor(ContextCompat.getColor(requireContext(), android.R.color.white))
                    chip.chipStrokeColor = ColorStateList.valueOf(ContextCompat.getColor(requireContext(), R.color.black))
                    chip.isEnabled = true
                    chip.isClickable = true
                } else {
                    // Chip desactivado en el ESP32 - ponerlo en verde y habilitado
                    chip.setChipBackgroundColorResource(R.color.black)
                    chip.setTextColor(ContextCompat.getColor(requireContext(), android.R.color.white))
                    chip.chipStrokeColor = ColorStateList.valueOf(ContextCompat.getColor(requireContext(), R.color.black))
                    chip.isEnabled = true
                    chip.isClickable = true
                }

                Log.d("ChipBLE", "Chip ${chip.text} - Byte $byteIndex, Bit $bitIndex = $isBitSet")
            }
        }
    }

    /**
     * Actualiza el estado de los chips basado en los datos recibidos por BLE
     */
    private fun updateChipsBanderaFromBleData(newData: IntArray) {
        chipMapEsp32.forEach { (chip, indices) ->
            val (byteIndex, bitIndex) = indices

            // Verificar que el índice del byte esté dentro del rango de los datos
            if (byteIndex < newData.size) {
                val byteValue = newData[byteIndex]

                // Leer el bit específico (0 = desactivado, 1 = activado)
                val isBitSet = (byteValue shr bitIndex) and 1 == 1

                if (isBitSet) {
                    // Chip activado en el ESP32 - ponerlo en rojo y deshabilitado
                    chip.setChipBackgroundColorResource(R.color.recuadros)
                    chip.setTextColor(ContextCompat.getColor(requireContext(), android.R.color.white))
                    chip.chipStrokeColor = ColorStateList.valueOf(ContextCompat.getColor(requireContext(), R.color.black))
                    chip.isEnabled = true
                    chip.isClickable = true
                    chip.isChecked = false
                } else {
                    // Chip desactivado en el ESP32 - ponerlo en verde y habilitado
                    chip.setChipBackgroundColorResource(R.color.black)
                    chip.setTextColor(ContextCompat.getColor(requireContext(), android.R.color.white))
                    chip.chipStrokeColor = ColorStateList.valueOf(ContextCompat.getColor(requireContext(), R.color.black))
                    chip.isEnabled = true
                    chip.isClickable = true
                }

                Log.d("ChipBLE", "Chip ${chip.text} - Byte $byteIndex, Bit $bitIndex = $isBitSet")
            }
        }
    }



    private fun setupTimePickers() {
        val timeEditTexts = timeMapApp.keys.toList()
        timeEditTexts.forEach { editText ->
            editText.setOnTouchListener { view, event ->
                if (event.action == MotionEvent.ACTION_UP) {
                    showTimePicker(view as EditText)
                    return@setOnTouchListener true
                }
                return@setOnTouchListener false
            }
            editText.isFocusable = false
            editText.isClickable = true
        }
    }

    private fun showTimePicker(editText: EditText) {
        val picker = MaterialTimePicker.Builder()
            .setTimeFormat(TimeFormat.CLOCK_24H)
            .setTitleText("Seleccionar hora")
            .setInputMode(MaterialTimePicker.INPUT_MODE_CLOCK)
            .build()

        picker.addOnPositiveButtonClickListener {
            val selectedHour = picker.hour
            val selectedMinute = picker.minute

            val formattedTime = String.format("%02d:%02d", selectedHour, selectedMinute)
            val miColorRojo = ContextCompat.getColor(requireContext(), R.color.rojo_rbv)

            // Actualizar la UI
            when (editText) {
                binding.etSemanaM -> {
                    // Actualizar todos los EditText de la mañana
                    listOf(
                        binding.etDomingoM, binding.etLunesM, binding.etMartesM,
                        binding.etMiercolesM, binding.etJuevesM, binding.etViernesM,
                        binding.etSabadoM, binding.etSemanaM
                    ).forEach { et ->
                        et.setText(formattedTime)
                        et.setTextColor(miColorRojo)
                    }
                }
                binding.etSemanaT -> {
                    // Actualizar todos los EditText de la tarde
                    listOf(
                        binding.etDomingoT, binding.etLunesT, binding.etMartesT,
                        binding.etMiercolesT, binding.etJuevesT, binding.etViernesT,
                        binding.etSabadoT, binding.etSemanaT
                    ).forEach { et ->
                        et.setText(formattedTime)
                        et.setTextColor(miColorRojo)
                    }
                }
                else -> {
                    // Actualización individual normal
                    editText.setText(formattedTime)
                    editText.setTextColor(miColorRojo)
                }
            }

            // Enviar datos al ViewModel
            sendDataToViewModel(editText, selectedHour, selectedMinute)

            // Generar tono inmediatamente después del envío
            toneGen.startTone(ToneGenerator.TONE_PROP_BEEP, 200)
        }

        picker.show(parentFragmentManager, "time_picker_tag")
    }

    private fun sendDataToViewModel(editText: EditText, hour: Int, minute: Int) {
        // Obtener el array actual del ViewModel
        val currentArray = viewModel.fragmentsData.value ?: return

        // Crear una copia del array
        val newArray = currentArray.clone()

        // Definir los grupos de días
        val diasManana = listOf(16 to 17, 18 to 19, 20 to 21, 22 to 23, 24 to 25, 26 to 27, 30 to 31)
        val diasTarde = listOf(32 to 33, 34 to 35, 36 to 37, 38 to 39, 40 to 41, 42 to 43, 44 to 45)

        when (editText) {
            binding.etSemanaM -> {
                // Actualizar todos los días de la mañana
                diasManana.forEach { (horaIdx, minutoIdx) ->
                    newArray[horaIdx] = hour.toByte()
                    newArray[minutoIdx] = minute.toByte()
                }
            }
            binding.etSemanaT -> {
                // Actualizar todos los días de la tarde
                diasTarde.forEach { (horaIdx, minutoIdx) ->
                    newArray[horaIdx] = hour.toByte()
                    newArray[minutoIdx] = minute.toByte()
                }
            }
            else -> {
                // Actualización individual
                val indices = timeMapApp[editText]
                if (indices?.first != -1) {
                    newArray[indices!!.first] = hour.toByte()
                    newArray[indices.second] = minute.toByte()
                }
            }
        }

        // Generar tokens y actualizar
        tokenH = Random.nextInt(0, 256).toByte()
        tokenL = Random.nextInt(0, 256).toByte()
        newArray[54] = tokenH
        newArray[55] = tokenL

        // Actualizar el ViewModel (esto debería trigger el envío BLE)
        viewModel.updateFragmentsDataArray(newArray)

        Log.d("TimePicker", "Datos enviados al ViewModel - Hora: $hour, Minuto: $minute")
    }

    override fun onDestroyView() {
        super.onDestroyView()
        _binding = null
    }
}