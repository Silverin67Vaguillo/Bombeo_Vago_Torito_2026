package com.example.pbombas

import android.media.AudioManager
import android.media.ToneGenerator
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.LayoutInflater
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import android.widget.TextView
import androidx.core.content.ContextCompat
import androidx.fragment.app.Fragment
import androidx.fragment.app.activityViewModels
import com.example.pbombas.databinding.FragmentSensoresBinding
import com.google.android.material.chip.Chip
import android.util.Log
import androidx.appcompat.app.AlertDialog

class SensoresFragment : Fragment() {
    private var _binding: FragmentSensoresBinding? = null
    private val binding get() = _binding!!
    private val sharedViewModelSe: SharedViewModel by activityViewModels()

    private val RELEASE_DELAY_MS = 150L
    private var toneGenerator: ToneGenerator? = null

    // Aquí declaras tu variable global (propiedad del fragmento)
    private var senTfrente_0s_1p: Boolean = false
    private var senTfondo_0s_1p: Boolean = false
    private var senCisterna_0s_1p: Boolean = false

    // Variable booleana para controlar el "lock"
    private var lockFrente: Boolean = false
    private var lockFondo: Boolean = false
    private var lockCisterna: Boolean = false
    private val handler = Handler(Looper.getMainLooper())
    private var antiRepetirFrente = false
    private var antiRepetirFondo = false
    private var antiRepetirCisterna = false

    override fun onCreateView(
        inflater: LayoutInflater, container: ViewGroup?,
        savedInstanceState: Bundle?
    ): View {
        _binding = FragmentSensoresBinding.inflate(inflater, container, false)
        toneGenerator = ToneGenerator(AudioManager.STREAM_NOTIFICATION, 100)
        return binding.root
    }

    override fun onViewCreated(view: View, savedInstanceState: Bundle?) {
        super.onViewCreated(view, savedInstanceState)
        atenderClick()
        observeBleData() // Llama a la función que observa todos los datos BLE
    }

    private fun atenderClick() {
        // Escuchador para el Chip de Selección Sonico/Presion Frente
        binding.chipSelSensorFrente.setOnClickListener {
            val isChecked = binding.chipSelSensorFrente.isChecked
            binding.chipSelSensorFrente.text = if (isChecked) "Presion" else "Sonico"
            sharedViewModelSe.setBit(58, 0, isChecked)
        }
        // Escuchador para el Chip de Calibrar/Monitor Frente
        binding.chipCalibrarFrente.setOnClickListener {
            val isChecked = binding.chipCalibrarFrente.isChecked
            binding.chipCalibrarFrente.text = if (isChecked) "Calibrar" else "Monitor"
            sharedViewModelSe.setBit(58, 1, isChecked)
        }

        // Escuchador para el Chip de Selección Sonico/Presion Fondo
        binding.chipSelSensorFondo.setOnClickListener {
            val isChecked = binding.chipSelSensorFondo.isChecked
            binding.chipSelSensorFondo.text = if (isChecked) "Presion" else "Sonico"
            sharedViewModelSe.setBit(86, 0, isChecked)
        }
        // Escuchador para el Chip de Calibrar/Monitor Fondo
        binding.chipCalibrarFondo.setOnClickListener {
            val isChecked = binding.chipCalibrarFondo.isChecked
            binding.chipCalibrarFondo.text = if (isChecked) "Calibrar" else "Monitor"
            sharedViewModelSe.setBit(86, 1, isChecked)
        }

        // Escuchador para el Chip de Selección Sonico/Presion Cisterna
        binding.chipSelSensorCisterna.setOnClickListener {
            val isChecked = binding.chipSelSensorCisterna.isChecked
            binding.chipSelSensorCisterna.text = if (isChecked) "Presion" else "Sonico"
            sharedViewModelSe.setBit(114, 0, isChecked)
        }

        // Escuchador para el Chip de Calibrar/Monitor Frente
        binding.chipCalibrarFrente.setOnClickListener {
            val isChecked = binding.chipCalibrarFrente.isChecked
            if (isChecked) {
                // El usuario quiere INICIAR la calibración
                AlertDialog.Builder(requireContext())
                    .setTitle("Confirmar Calibración")
                    .setMessage("¿Está seguro de que desea iniciar el proceso de calibración para el sensor de nivel del tinaco del frente?")
                    .setPositiveButton("Sí") { dialog, which ->
                        // Si el usuario confirma, ejecuta la lógica de inicio.
                        binding.chipCalibrarFrente.text = "Calibrando..."
                        // Reiniciamos la bandera para permitir una nueva confirmación
                        antiRepetirFrente = false
                        // 1. Activa la variable 'lockCisterna'.
                        lockFrente = true
                        Log.i("SensoresFragment", "Variable 'lockCisterna' activada.")

                        // 2. Envía la instrucción de calibración.
                        sharedViewModelSe.setBit(114, 1, true)

                        // 3. Usa un Handler para desactivar 'lockCisterna' después de 3 segundos.
                        handler.postDelayed({
                            lockFrente = false
                            Log.i("SensoresFragment", "Variable 'lockCisterna' desactivada.")
                        }, 6000) // 3000 ms = 3 segundos
                    }
                    .setNegativeButton("No") { dialog, which ->
                        binding.chipCalibrarFrente.isChecked = false
                    }
                    .setOnCancelListener {
                        binding.chipCalibrarFrente.isChecked = false
                    }
                    .show()
            } else {
                // El usuario quiere CANCELAR la calibración
                AlertDialog.Builder(requireContext())
                    .setTitle("Confirmar Cancelación")
                    .setMessage("El proceso de calibración está en curso. ¿Está seguro de que desea cancelarlo?")
                    .setPositiveButton("Sí") { dialog, which ->
                        binding.chipCalibrarFrente.text = "Calibrar"
                        sharedViewModelSe.setBit(114, 1, false)
                    }
                    .setNegativeButton("No") { dialog, which ->
                        binding.chipCalibrarFrente.isChecked = true
                    }
                    .setOnCancelListener {
                        binding.chipCalibrarFrente.isChecked = true
                    }
                    .show()
            }
        }

        // Escuchador para el Chip de Calibrar/Monitor Fondo
        binding.chipCalibrarFondo.setOnClickListener {
            val isChecked = binding.chipCalibrarFondo.isChecked
            if (isChecked) {
                // El usuario quiere INICIAR la calibración
                AlertDialog.Builder(requireContext())
                    .setTitle("Confirmar Calibración")
                    .setMessage("¿Está seguro de que desea iniciar el proceso de calibración para el sensor de nivel del tinaco del fondo?")
                    .setPositiveButton("Sí") { dialog, which ->
                        // Si el usuario confirma, ejecuta la lógica de inicio.
                        binding.chipCalibrarFondo.text = "Calibrando..."
                        // Reiniciamos la bandera para permitir una nueva confirmación
                        antiRepetirFondo = false
                        // 1. Activa la variable 'lockCisterna'.
                        lockFondo = true
                        Log.i("SensoresFragment", "Variable 'lockCisterna' activada.")

                        // 2. Envía la instrucción de calibración.
                        sharedViewModelSe.setBit(114, 1, true)

                        // 3. Usa un Handler para desactivar 'lockCisterna' después de 3 segundos.
                        handler.postDelayed({
                            lockFondo = false
                            Log.i("SensoresFragment", "Variable 'lockCisterna' desactivada.")
                        }, 6000) // 3000 ms = 3 segundos
                    }
                    .setNegativeButton("No") { dialog, which ->
                        binding.chipCalibrarFondo.isChecked = false
                    }
                    .setOnCancelListener {
                        binding.chipCalibrarFondo.isChecked = false
                    }
                    .show()
            } else {
                // El usuario quiere CANCELAR la calibración
                AlertDialog.Builder(requireContext())
                    .setTitle("Confirmar Cancelación")
                    .setMessage("El proceso de calibración está en curso. ¿Está seguro de que desea cancelarlo?")
                    .setPositiveButton("Sí") { dialog, which ->
                        binding.chipCalibrarFondo.text = "Calibrar"
                        sharedViewModelSe.setBit(114, 1, false)
                    }
                    .setNegativeButton("No") { dialog, which ->
                        binding.chipCalibrarFondo.isChecked = true
                    }
                    .setOnCancelListener {
                        binding.chipCalibrarFondo.isChecked = true
                    }
                    .show()
            }
        }

        // Escuchador para el Chip de Calibrar/Monitor Cisterna
        binding.chipCalibrarCisterna.setOnClickListener {
            val isChecked = binding.chipCalibrarCisterna.isChecked
            if (isChecked) {
                // El usuario quiere INICIAR la calibración
                AlertDialog.Builder(requireContext())
                    .setTitle("Confirmar Calibración")
                    .setMessage("¿Está sseguro de que desea iniciar el proceso de calibración para el sensor de nivel del tinaco cisterna?")
                    .setPositiveButton("Sí") { dialog, which ->
                        // Si el usuario confirma, ejecuta la lógica de inicio.
                        binding.chipCalibrarCisterna.text = "Calibrando..."
                        // Reiniciamos la bandera para permitir una nueva confirmación
                        antiRepetirCisterna = false
                        // 1. Activa la variable 'lockCisterna'.
                        lockCisterna = true
                        Log.i("SensoresFragment", "Variable 'lockCisterna' activada.")

                        // 2. Envía la instrucción de calibración.
                        sharedViewModelSe.setBit(114, 1, true)

                        // 3. Usa un Handler para desactivar 'lockCisterna' después de 3 segundos.
                        handler.postDelayed({
                            lockCisterna = false
                            Log.i("SensoresFragment", "Variable 'lockCisterna' desactivada.")
                        }, 6000) // 3000 ms = 3 segundos
                    }
                    .setNegativeButton("No") { dialog, which ->
                        binding.chipCalibrarCisterna.isChecked = false
                    }
                    .setOnCancelListener {
                        binding.chipCalibrarCisterna.isChecked = false
                    }
                    .show()
            } else {
                // El usuario quiere CANCELAR la calibración
                AlertDialog.Builder(requireContext())
                    .setTitle("Confirmar Cancelación")
                    .setMessage("El proceso de calibración está en curso. ¿Está seguro de que desea cancelarlo?")
                    .setPositiveButton("Sí") { dialog, which ->
                        binding.chipCalibrarCisterna.text = "Calibrar"
                        sharedViewModelSe.setBit(114, 1, false)
                    }
                    .setNegativeButton("No") { dialog, which ->
                        binding.chipCalibrarCisterna.isChecked = true
                    }
                    .setOnCancelListener {
                        binding.chipCalibrarCisterna.isChecked = true
                    }
                    .show()
            }
        }

    }

    private fun observeBleData() {
        sharedViewModelSe.bleDataArray.observe(viewLifecycleOwner) {
            // Obtén el valor (%) delos niveles desde el ViewModel
            val nivelFrente = sharedViewModelSe.getByte(62)
            val nivelFondo = sharedViewModelSe.getByte(90)
            val nivelCisterna = sharedViewModelSe.getByte(118)

            // Verifica el estado de los bits en el byte 115.
            val bit115_0 = sharedViewModelSe.getBit(115, 0)
            val bit115_1 = sharedViewModelSe.getBit(115, 1)

            // Verifica el estado de los bits en el byte 116.
            val bit116_0 = sharedViewModelSe.getBit(116, 0)
            val bit1 = sharedViewModelSe.getBit(116, 1)
            val bit2 = sharedViewModelSe.getBit(116, 2)

            // Actualiza los textos que indican el nivel (%)
            binding.tv2NivelFrente.text = nivelFrente.toString() + "%"
            binding.tv2NivelFondo.text = nivelFondo.toString() + "%"
            binding.tv2NivelCisterna.text = nivelCisterna.toString() + "%"

            // Lógica para textView deteccion del sensor del Frente
            if (bit116_0) {
                binding.tv2DetectFrente.text = "Detectado"
                binding.tv2DetectFrente.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.colorKaspersky
                    )
                )
            } else {
                binding.tv2DetectFrente.text = "No detectado"
                binding.tv2DetectFrente.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.ble_disconnected
                    )
                )
            }

            // Lógica para textView calibracion nivel-alto del Frente
            if (bit115_0) {
                binding.tv2CalHFrente.text = "Calibrado"
                binding.tv2CalHFrente.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.colorKaspersky
                    )
                )
            } else {
                binding.tv2CalHFrente.text = "No calibrado"
                binding.tv2CalHFrente.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.ble_disconnected
                    )
                )
            }

            // Lógica para textView calibracion nivel-bajo del Frente
            if (bit115_1) {
                binding.tv2CalLFrente.text = "Calibrado"
                binding.tv2CalLFrente.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.colorKaspersky
                    )
                )
            } else {
                binding.tv2CalLFrente.text = "No calibrado"
                binding.tv2CalLFrente.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.ble_disconnected
                    )
                )
            }

            // Lógica para textView deteccion del sensor del Fondo
            if (bit116_0) {
                binding.tv2DetectFondo.text = "Detectado"
                binding.tv2DetectFondo.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.colorKaspersky
                    )
                )
            } else {
                binding.tv2DetectFondo.text = "No detectado"
                binding.tv2DetectFondo.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.ble_disconnected
                    )
                )
            }

            // Lógica para textView calibracion nivel-alto  del Fondo
            if (bit115_0) {
                binding.tv2CalHFondo.text = "Calibrado"
                binding.tv2CalHFondo.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.colorKaspersky
                    )
                )
            } else {
                binding.tv2CalHFondo.text = "No calibrado"
                binding.tv2CalHFondo.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.ble_disconnected
                    )
                )
            }

            // Lógica para textView calibracion nivel-bajo  del Fondo
            if (bit115_1) {
                binding.tv2CalLCisterna.text = "Calibrado"
                binding.tv2CalLCisterna.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.colorKaspersky
                    )
                )
            } else {
                binding.tv2CalLFondo.text = "No calibrado"
                binding.tv2CalLFondo.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.ble_disconnected
                    )
                )
            }

            // Lógica para textView deteccion del sensor de la Cisterna
            if (bit116_0) {
                binding.tv2DetectCisterna.text = "Detectado"
                binding.tv2DetectCisterna.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.colorKaspersky
                    )
                )
            } else {
                binding.tv2DetectCisterna.text = "No detectado"
                binding.tv2DetectCisterna.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.ble_disconnected
                    )
                )
            }

            // Lógica para textView calibracion nivel-alto de la Cisterna
            if (bit115_0) {
                binding.tv2CalHCisterna.text = "Calibrado"
                binding.tv2CalHCisterna.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.colorKaspersky
                    )
                )
            } else {
                binding.tv2CalHCisterna.text = "No calibrado"
                binding.tv2CalHCisterna.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.ble_disconnected
                    )
                )
            }

            // Lógica para textView calibracion nivel-bajo de la Cisterna
            if (bit115_1) {
                binding.tv2CalLCisterna.text = "Calibrado"
                binding.tv2CalLCisterna.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.colorKaspersky
                    )
                )
            } else {
                binding.tv2CalLCisterna.text = "No calibrado"
                binding.tv2CalLCisterna.setTextColor(
                    ContextCompat.getColor(
                        requireContext(),
                        R.color.ble_disconnected
                    )
                )
            }

            // Verificamos si la calibración de la cisterna se ha completado.
            // Si el bit 115, bit 0 Y bit 115, bit 1 son true, significa que la calibración terminó.
            if ( !lockCisterna && !antiRepetirCisterna && bit115_0 && bit115_1) {
                // Activamos la bandera para evitar ejecuciones repetidas
                antiRepetirCisterna = true
                // Desmarcamos el chip y cambiamos el texto a "Monitor".
                binding.chipCalibrarCisterna.isChecked = false
                binding.chipCalibrarCisterna.text = "Calibrar"
                // Envía la instrucción de calibración.
                sharedViewModelSe.setBit(114, 1, false)
            }
        }
    }


    override fun onDestroyView() {
        super.onDestroyView()
        _binding = null
    }
}