package com.example.pbombas

import android.media.AudioManager
import android.media.ToneGenerator
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.util.Log
import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import androidx.core.content.ContextCompat
import androidx.fragment.app.Fragment
import androidx.fragment.app.activityViewModels
import com.example.pbombas.databinding.FragmentInicioBinding
import android.widget.ToggleButton
import com.example.pbombas.ProgressAnimatorController

class InicioFragment : Fragment(R.layout.fragment_inicio) {
    private var _binding: FragmentInicioBinding? = null
    private val binding get() = _binding!!
    private val viewModel: SharedViewModel by activityViewModels()

    // Controladores para cada par de ProgressBar y TextView
    private lateinit var frenteController: ProgressAnimatorController
    private lateinit var fondoController: ProgressAnimatorController
    private lateinit var cisternaController: ProgressAnimatorController

    override fun onCreateView(
        inflater: LayoutInflater, container: ViewGroup?,
        savedInstanceState: Bundle?
    ): View {
        _binding = FragmentInicioBinding.inflate(inflater, container, false)
        return binding.root
    }

    override fun onViewCreated(view: View, savedInstanceState: Bundle?) {
        super.onViewCreated(view, savedInstanceState)

        // Inicializa los controladores con sus respectivas vistas en onViewCreated
        frenteController = ProgressAnimatorController(binding.pbNivelTfrente, binding.tvNivelFrente)
        fondoController = ProgressAnimatorController(binding.pbNivelTfondo, binding.tvNivelFondo)
        cisternaController = ProgressAnimatorController(binding.pbNivelCisterna, binding.tvNivelCisterna)

        observeBleIn()
    }

    private fun setIndicadoresState(
        toggleButton: ToggleButton,
        condition: Boolean,
        activeDrawable: Int = R.drawable.toggle_border_kaspersky,
        inactiveDrawable: Int = R.color.fondoTbInactivo,
        activeTextColor: Int = R.color.colorKaspersky,
        inactiveTextColor: Int = R.color.textoTbInactivo
    ) {
        if (condition) {
            val drawable = ContextCompat.getDrawable(requireContext(), activeDrawable)
            toggleButton.background = drawable
            toggleButton.setTextColor(ContextCompat.getColor(requireContext(), activeTextColor))
        } else {
            val defaultDrawable = ContextCompat.getDrawable(requireContext(), inactiveDrawable)
            toggleButton.background = defaultDrawable
            toggleButton.setTextColor(ContextCompat.getColor(requireContext(), inactiveTextColor))
        }
    }

    private fun observeBleIn() {
        viewModel.bleDataArray.observe(viewLifecycleOwner) {
            val pwm1MonFrente = viewModel.getBit(58, 0)
            val pwm2MonFrente = viewModel.getBit(58, 1)
            val nivelBajoFrente = viewModel.getBit(58, 2)
            val nivelMedioFrente = viewModel.getBit(58, 3)
            val nivelAltoFrente = viewModel.getBit(58, 4)
            val flujoFrente = viewModel.getBit(58, 5)

            val pwm1MonFondo = viewModel.getBit(86, 0)
            val pwm2MonFondo = viewModel.getBit(86, 1)
            val nivelBajoFondo = viewModel.getBit(86, 2)
            val nivelMedioFondo = viewModel.getBit(86, 3)
            val nivelAltoFondo = viewModel.getBit(86, 4)
            val flujoFondo = viewModel.getBit(86, 5)

            val pwm1MonCisterna = viewModel.getBit(114, 0)
            val pwm2MonCisterna = viewModel.getBit(114, 1)
            val nivelBajoCisterna = viewModel.getBit(114, 2)
            val nivelMedioCisterna = viewModel.getBit(114, 3)
            val nivelAltoCisterna = viewModel.getBit(114, 4)
            val flujoCisterna = viewModel.getBit(114, 5)

            val senFrenteSonico = 0
            val senFondoSonico = 0
            val senCisternaSonico = 0

            //val nivelFrenteSonico = viewModel.getByte(62)
           // val nivelFrentePresion = viewModel.getByte(64)

           // val nivelFondoSonico = viewModel.getByte(90)
           // val nivelFondoPresion = viewModel.getByte(92)

            val nivelFrenteSonico = viewModel.getByte(118)
            val nivelFrentePresion = viewModel.getByte(120)

            val nivelFondoSonico = viewModel.getByte(118)
            val nivelFondoPresion = viewModel.getByte(120)

            val nivelCisternaSonico = viewModel.getByte(118)
            val nivelCisternaPresion = viewModel.getByte(120)

            // Indicadores tinaco Frente
            setIndicadoresState(binding.tbVigAFrente, pwm1MonFrente)
            setIndicadoresState(binding.tbVigBFrente, pwm2MonFrente)
            setIndicadoresState(binding.tbBajoFrente, nivelBajoFrente)
            setIndicadoresState(binding.tbMedioFrente, nivelMedioFrente)
            setIndicadoresState(binding.tbAltoFrente, nivelAltoFrente)
            setIndicadoresState(binding.tbFlujoFrente, flujoFrente)

            // Indicadores tinaco Fondo
            setIndicadoresState(binding.tbVigAFondo, pwm1MonFondo)
            setIndicadoresState(binding.tbVigBFondo, pwm2MonFondo)
            setIndicadoresState(binding.tbBajoFondo, nivelBajoFondo)
            setIndicadoresState(binding.tbMedioFondo, nivelMedioFondo)
            setIndicadoresState(binding.tbAltoFondo, nivelAltoFondo)
            setIndicadoresState(binding.tbFlujoFondo, flujoFondo)

            // Indicadores tinaco Cisterna
            setIndicadoresState(binding.tbVigACisterna, pwm1MonCisterna)
            setIndicadoresState(binding.tbVigBCisterna, pwm2MonCisterna)
            setIndicadoresState(binding.tbBajoCisterna, nivelBajoCisterna)
            setIndicadoresState(binding.tbMedioCisterna, nivelMedioCisterna)
            setIndicadoresState(binding.tbAltoCisterna, nivelAltoCisterna)
            setIndicadoresState(binding.tbFlujoCisterna, flujoCisterna)

            // Lógica unificada para actualizar los controladores
            val valorFrente = if (senFrenteSonico == 0) nivelFrenteSonico else nivelFrentePresion
            frenteController.updateProgress(valorFrente)

            val valorFondo = if (senFondoSonico == 0) nivelFondoSonico else nivelFondoPresion
            fondoController.updateProgress(valorFondo)

            val valorCisterna = if (senCisternaSonico == 0) nivelCisternaSonico else nivelCisternaPresion
            cisternaController.updateProgress(valorCisterna)
        }
    }

    override fun onDestroyView() {
        super.onDestroyView()
        _binding = null
    }
}