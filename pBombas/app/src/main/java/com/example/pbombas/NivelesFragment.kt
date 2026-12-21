package com.example.pbombas

import android.content.Context
import android.graphics.Rect
import android.os.Bundle
import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.view.ViewTreeObserver
import android.view.inputmethod.InputMethodManager
import androidx.core.content.ContextCompat
import androidx.fragment.app.Fragment
import androidx.fragment.app.activityViewModels
import com.example.pbombas.databinding.FragmentNivelesBinding
import com.google.android.material.chip.Chip
import com.google.android.material.textfield.TextInputEditText

class NivelesFragment : Fragment() {

    private val viewModel: SharedViewModel by activityViewModels()
    private var _binding: FragmentNivelesBinding? = null
    private val binding get() = _binding!!

    // Estado para detectar keyboard visible/hidden
    private var isKeyboardVisible = false
    private var keyboardListener: ViewTreeObserver.OnGlobalLayoutListener? = null
    private var rootViewForKeyboard: View? = null

    // Clase para mantener estado por EditText (original + si confirmó con Enter)
    private data class EditState(var originalValue: String? = null, var confirmed: Boolean = false)

    override fun onCreateView(
        inflater: LayoutInflater,
        container: ViewGroup?,
        savedInstanceState: Bundle?
    ): View {
        _binding = FragmentNivelesBinding.inflate(inflater, container, false)
        return binding.root
    }

    override fun onViewCreated(view: View, savedInstanceState: Bundle?) {
        super.onViewCreated(view, savedInstanceState)

        observeBleData() // Llama a la función que observa todos los datos BLE_in

        setupEditTextListeners()
        setupClickListeners()

        setupObservers()
        teclado()
    }

    private fun teclado() {
        // ---- Listener para detectar cuando el teclado aparece/desaparece ----
        rootViewForKeyboard = requireActivity().window.decorView.findViewById(android.R.id.content)

        keyboardListener = ViewTreeObserver.OnGlobalLayoutListener {
            val root = rootViewForKeyboard ?: return@OnGlobalLayoutListener
            val r = Rect()
            root.getWindowVisibleDisplayFrame(r)
            val screenHeight = root.rootView.height
            val heightDiff = screenHeight - r.height()
            // si la diferencia es > 15% de la altura de la pantalla, consideramos teclado visible
            val keyboardNowVisible = heightDiff > screenHeight * 0.15

            if (isKeyboardVisible && !keyboardNowVisible) {
                // teclado se ocultó: quitar foco del view enfocado (si es EditText)
                val focused = requireActivity().currentFocus
                if (focused is TextInputEditText) {
                    // quitar foco — esto disparará el OnFocusChangeListener que restaura valor si no se confirmó
                    focused.clearFocus()
                }
            }
            isKeyboardVisible = keyboardNowVisible
        }
        // registrar listener
        rootViewForKeyboard?.viewTreeObserver?.addOnGlobalLayoutListener(keyboardListener)
    }

    private fun observeBleData() {
        viewModel.bleDataArray.observe(viewLifecycleOwner) {
            val pwm1MonCisterna = viewModel.getBit(114, 0)
            val maximoFrente = viewModel.getByte(5)
            val minimoFrente = viewModel.getByte(5)
            val maximoFondo = viewModel.getByte(5)
            val minimoFondo = viewModel.getByte(5)

        }
    }

    private fun setupEditTextListeners() {
        // Convertir los EditText a TextInputEditText para mantener consistencia
        val e1 = binding.etPorcMinTfrente
        val e2 = binding.etPorcMaxTfrente
        val e3 = binding.etPorcMinTfondo
        val e4 = binding.etPorcMaxTfondo

    }

    private fun setupClickListeners() {
        // Grupo 1: Tfrente
        binding.chipMinMaxTfrente.setOnClickListener { viewModel.updateNivelTfrenteSelection(2) }
        binding.chipMinMedTfrente.setOnClickListener { viewModel.updateNivelTfrenteSelection(3) }
        binding.chipMedMaxTfrente.setOnClickListener { viewModel.updateNivelTfrenteSelection(4) }
        binding.chipPorcientoTfrente.setOnClickListener { viewModel.updateNivelTfrenteSelection(5) }

        // Grupo 2: Tfondo
        binding.chipMinMaxTfondo.setOnClickListener { viewModel.updateNivelTfondoSelection(2) }
        binding.chipMinMedTfondo.setOnClickListener { viewModel.updateNivelTfondoSelection(3) }
        binding.chipMedMaxTfondo.setOnClickListener { viewModel.updateNivelTfondoSelection(4) }
        binding.chipPorcientoTfondo.setOnClickListener { viewModel.updateNivelTfondoSelection(5) }
    }



    /**
     * Función auxiliar para configurar el comportamiento de cada EditText:
     * - Guarda el valor original al ganar foco
     * - Si pierde foco sin confirmar (enter), restaura el valor original
     * - Al presionar Enter confirma y ejecuta updateAction
     */
    private fun setupEditorAction(
        currentEditText: TextInputEditText,
        nextEditText: TextInputEditText?,
        updateAction: (Int) -> Unit
    ) {
        // creamos y guardamos el EditState en el tag del EditText
        val state = EditState(currentEditText.text?.toString(), false)
        currentEditText.tag = state

        currentEditText.setOnFocusChangeListener { v, hasFocus ->
            val s = v?.tag as? EditState
            if (hasFocus) {
                // Al entrar, actualizamos el original y marcamos no confirmado
                s?.originalValue = currentEditText.text?.toString()
                s?.confirmed = false
            } else {
                // Al salir, si no se confirmó, restauramos el valor original
                if (s != null && !s.confirmed) {
                    currentEditText.setText(s.originalValue)
                }
            }
        }

        currentEditText.setOnEditorActionListener { _, _, _ ->
            val value = currentEditText.text.toString().toIntOrNull() ?: 0
            updateAction(value)

            // Marcamos como confirmado
            val s = currentEditText.tag as? EditState
            s?.confirmed = true

            if (nextEditText != null) {
                // Mover el foco al siguiente EditText
                nextEditText.requestFocus()
            } else {
                // Último: ocultar teclado y quitar foco
                ocultarTeclado(currentEditText)
                currentEditText.clearFocus()
            }

            true
        }
    }

    private fun ocultarTeclado(view: View) {
        val imm = requireContext().getSystemService(Context.INPUT_METHOD_SERVICE)
                as InputMethodManager
        imm.hideSoftInputFromWindow(view.windowToken, 0)

        // si ocultamos programáticamente el teclado, también quitar foco (por seguridad)
        view.clearFocus()
    }

    private fun setupObservers() {
        // Observador para el grupo de chips 1 (Tfrente)
        viewModel.nivelTfrenteSelection.observe(viewLifecycleOwner) { selection ->
            val chipGroup = listOf(
                binding.chipMinMaxTfrente,
                binding.chipMinMedTfrente,
                binding.chipMedMaxTfrente,
                binding.chipPorcientoTfrente
            )
            val selectedChipId = when (selection) {
                2 -> R.id.chipMinMaxTfrente
                3 -> R.id.chipMinMedTfrente
                4 -> R.id.chipMedMaxTfrente
                5 -> R.id.chipPorcientoTfrente
                else -> View.NO_ID
            }
            updateChipGroupUI(chipGroup, selectedChipId)
            binding.etPorcMinTfrente.isEnabled = (selection == 5)
            binding.etPorcMaxTfrente.isEnabled = (selection == 5)
        }

        // Observador para el grupo de chips 2 (Tfondo)
        viewModel.nivelTfondoSelection.observe(viewLifecycleOwner) { selection ->
            val chipGroup = listOf(
                binding.chipMinMaxTfondo,
                binding.chipMinMedTfondo,
                binding.chipMedMaxTfondo,
                binding.chipPorcientoTfondo
            )
            val selectedChipId = when (selection) {
                2 -> R.id.chipMinMaxTfondo
                3 -> R.id.chipMinMedTfondo
                4 -> R.id.chipMedMaxTfondo
                5 -> R.id.chipPorcientoTfondo
                else -> View.NO_ID
            }
            updateChipGroupUI(chipGroup, selectedChipId)
            binding.etPorcMinTfondo.isEnabled = (selection == 5)
            binding.etPorcMaxTfondo.isEnabled = (selection == 5)
        }

        // Observadores para los EditText
        viewModel.porcMinTfrente.observe(viewLifecycleOwner) { value ->
            if (binding.etPorcMinTfrente.text.toString() != value.toString()) {
                binding.etPorcMinTfrente.setText(value.toString())
            }
        }
        viewModel.porcMaxTfrente.observe(viewLifecycleOwner) { value ->
            if (binding.etPorcMaxTfrente.text.toString() != value.toString()) {
                binding.etPorcMaxTfrente.setText(value.toString())
            }
        }
        viewModel.porcMinTfondo.observe(viewLifecycleOwner) { value ->
            if (binding.etPorcMinTfondo.text.toString() != value.toString()) {
                binding.etPorcMinTfondo.setText(value.toString())
            }
        }
        viewModel.porcMaxTfondo.observe(viewLifecycleOwner) { value ->
            if (binding.etPorcMaxTfondo.text.toString() != value.toString()) {
                binding.etPorcMaxTfondo.setText(value.toString())
            }
        }
    }

    /**
     * Actualiza la apariencia visual de un grupo de chips basado en el ID seleccionado.
     */
    private fun updateChipGroupUI(chips: List<Chip>, selectedId: Int) {
        chips.forEach { chip ->
            if (chip.id == selectedId) {
                chip.chipBackgroundColor =
                    ContextCompat.getColorStateList(requireContext(), R.color.colorKaspersky)
                chip.setTextColor(ContextCompat.getColor(requireContext(), android.R.color.black))
            } else {
                chip.chipBackgroundColor =
                    ContextCompat.getColorStateList(requireContext(), R.color.defaultChipColor)
                chip.setTextColor(ContextCompat.getColor(requireContext(), android.R.color.black))
            }
        }
    }

    override fun onDestroyView() {
        super.onDestroyView()
        // remover listener para evitar fugas
        try {
            rootViewForKeyboard?.viewTreeObserver?.removeOnGlobalLayoutListener(keyboardListener)
        } catch (e: Exception) {
            // ignore
        }
        _binding = null
    }
}