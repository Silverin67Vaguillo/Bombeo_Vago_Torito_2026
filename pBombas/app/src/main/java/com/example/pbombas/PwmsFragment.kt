package com.example.pbombas

import android.graphics.Rect
import android.os.Bundle
import android.view.View
import android.view.ViewTreeObserver
import androidx.fragment.app.Fragment
import androidx.fragment.app.activityViewModels
import com.example.pbombas.databinding.FragmentPwmsBinding
import com.google.android.material.textfield.TextInputEditText

class PwmsFragment : Fragment() {

    private var _binding: FragmentPwmsBinding? = null
    private val binding get() = _binding!!

    // Usamos activityViewModels() para obtener la instancia compartida del ViewModel.
    private val viewModel: SharedViewModel by activityViewModels()

    // Estado para detectar keyboard visible/hidden
    private var isKeyboardVisible = false
    private var keyboardListener: ViewTreeObserver.OnGlobalLayoutListener? = null
    private var rootViewForKeyboard: View? = null

    // Clase para mantener estado por EditText (original + si confirmó con Enter)
    private data class EditState(var originalValue: String? = null, var confirmed: Boolean = false)

    override fun onCreateView(
        inflater: android.view.LayoutInflater, container: android.view.ViewGroup?,
        savedInstanceState: Bundle?
    ): View {
        _binding = FragmentPwmsBinding.inflate(inflater, container, false)
        return binding.root
    }

    override fun onViewCreated(view: View, savedInstanceState: Bundle?) {
        super.onViewCreated(view, savedInstanceState)

        setupEditTextListeners()

        // ---- Listener para detectar cuando el teclado aparece/desaparece ----
        // Usamos la view raíz del contenido de la actividad para medir el tamaño visible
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

    private fun setupEditTextListeners() {
        val e1 = binding.etTimePwmAntivoBombeo
        val e2 = binding.etTimePwmInactivoBombeo
        val e3 = binding.etTimePwmAntivoMonitor
        val e4 = binding.etTimePwmInactivoMonitor
        val e5 = binding.etTimeFlujoBfrente
        val e6 = binding.etTimeFlujoBfondo
        val e7 = binding.etTimeFlujoBSuccion

        setupEditorAction(e1, e2) { viewModel.update_TimePwmAntivoBombeo(it) }
        setupEditorAction(e2, e3) { viewModel.update_TimePwmInactivoBombeo(it) }
        setupEditorAction(e3, e4) { viewModel.update_TimePwmAntivoMonitor(it) }
        setupEditorAction(e4, e5) { viewModel.update_TimePwmInactivoMonitor(it) }
        setupEditorAction(e5, e6) { viewModel.update_TimeFlujoBfrente(it) }
        setupEditorAction(e6, e7) { viewModel.update_TimeFlujoBfondo(it) }
        setupEditorAction(e7, null) { viewModel.update_TimeFlujoBSuccion(it) } // Último, sin siguiente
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
        val imm = requireContext().getSystemService(android.content.Context.INPUT_METHOD_SERVICE)
                as android.view.inputmethod.InputMethodManager
        imm.hideSoftInputFromWindow(view.windowToken, 0)

        // si ocultamos programáticamente el teclado, también quitar foco (por seguridad)
        view.clearFocus()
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
