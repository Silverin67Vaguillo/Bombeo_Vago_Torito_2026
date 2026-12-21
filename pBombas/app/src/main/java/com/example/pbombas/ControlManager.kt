package com.example.pbombas

import android.view.View
import android.widget.EditText
import androidx.fragment.app.Fragment
import com.google.android.material.chip.Chip

class ControlManager {

    enum class ControlMode {
        DISABLED,    // Todos los controles deshabilitados (estado inicial)
        MONITOR,     // Solo lectura (sin autenticación)
        CONTROL,     // Solo controles del fragment_inicio habilitados
        AJUSTE       // Todos los controles habilitados
    }

    private var currentMode = ControlMode.DISABLED

    fun setControlMode(mode: ControlMode) {
        currentMode = mode
    }

    fun getCurrentMode(): ControlMode {
        return currentMode
    }

    fun applyControlsToFragmentInicio(fragment: Fragment) {
        val view = fragment.view ?: return

        when (currentMode) {
            ControlMode.DISABLED, ControlMode.MONITOR -> { // Updated to handle MONITOR mode
                disableAllControlsInFragment(view)
            }
            ControlMode.CONTROL, ControlMode.AJUSTE -> { // Combine CONTROL and AJUSTE for InicioFragment
                enableFragmentInicioControls(view)
            }
        }
    }

    fun applyControlsToOtherFragments(fragment: Fragment) {
        val view = fragment.view ?: return

        when (currentMode) {
            ControlMode.DISABLED, ControlMode.MONITOR -> { // Updated to handle MONITOR mode
                disableAllControlsInFragment(view)
            }
            ControlMode.CONTROL -> {
                disableAllControlsInFragment(view) // No controls enabled in CONTROL for other fragments
            }
            ControlMode.AJUSTE -> {
                enableAllControlsInFragment(view)
            }
        }
    }

    private fun enableFragmentInicioControls(view: View) {
        // Habilitar chips de control del fragment_inicio
        enableChips(view)
    }

    private fun enableAllControlsInFragment(view: View) {
        // Habilitar todos los controles
        enableChips(view)
        enableEditTexts(view)

    }

    private fun disableAllControlsInFragment(view: View) {
        // Deshabilitar todos los controles
        disableChips(view)
        disableEditTexts(view)

    }

    private fun enableChips(view: View) {
        // Chips del fragment_inicio
        view.findViewById<Chip>(R.id.chipAutoManBombaTfrente)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipStopBombaTfrente)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipRunBombaTfrente)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipAutoManBombaTfondo)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipStopBombaTfondo)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipRunBombaTfondo)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipAutoManBombaSuccion)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipStopBombaSuccion)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipRunBombaSuccion)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipElectrovalvula)?.let {
            it.isEnabled = true
            it.isClickable = true
        }

        // Chips de otros fragments (solo si estamos en modo AJUSTE)
        if (currentMode == ControlMode.AJUSTE) {
            enableAllFragmentChips(view)
        }
    }

    private fun enableAllFragmentChips(view: View) {


        // Chips de sensores


        // Chips de límites
        view.findViewById<Chip>(R.id.chipMinMaxTfrente)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipMinMedTfrente)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipMedMaxTfrente)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipPorcientoTfrente)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipMinMaxTfondo)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipMinMedTfondo)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipMedMaxTfondo)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
        view.findViewById<Chip>(R.id.chipPorcientoTfondo)?.let {
            it.isEnabled = true
            it.isClickable = true
        }
    }

    private fun disableChips(view: View) {
        // Deshabilitar todos los chips
        val chipIds = listOf(
            // Fragment inicio
            R.id.chipAutoManBombaTfrente, R.id.chipStopBombaTfrente, R.id.chipRunBombaTfrente,
            R.id.chipAutoManBombaTfondo, R.id.chipStopBombaTfondo, R.id.chipRunBombaTfondo,
            R.id.chipAutoManBombaSuccion, R.id.chipStopBombaSuccion, R.id.chipRunBombaSuccion,
            R.id.chipElectrovalvula,
            // Otros fragments
            R.id.chipMinMaxTfrente, R.id.chipMinMedTfrente, R.id.chipMedMaxTfrente, R.id.chipPorcientoTfrente,
            R.id.chipMinMaxTfondo, R.id.chipMinMedTfondo, R.id.chipMedMaxTfondo, R.id.chipPorcientoTfondo
        )

        chipIds.forEach { chipId ->
            view.findViewById<Chip>(chipId)?.let { chip ->
                chip.isEnabled = false
                chip.isClickable = false
            }
        }
    }

    private fun enableEditTexts(view: View) {
        val editTextIds = listOf(
            // Horarios
            R.id.etSemanaM, R.id.etSemanaT, R.id.etLunesM, R.id.etLunesT,
            R.id.etMartesM, R.id.etMartesT, R.id.etMiercolesM, R.id.etMiercolesT,
            R.id.etJuevesM, R.id.etJuevesT, R.id.etViernesM, R.id.etViernesT,
            R.id.etSabadoM, R.id.etSabadoT,
            // PWM
            R.id.etTimePwmAntivoBombeo, R.id.etTimePwmInactivoBombeo,
            R.id.etTimePwmAntivoMonitor, R.id.etTimePwmInactivoMonitor,
            // Flujo
            R.id.etTimeFlujoBfrente, R.id.etTimeFlujoBfondo, R.id.etTimeFlujoBSuccion,
            // Límites
            R.id.etPorcMaxTfrente, R.id.etPorcMinTfrente,
            R.id.etPorcMaxTfondo, R.id.etPorcMinTfondo
        )

        editTextIds.forEach { editTextId ->
            view.findViewById<EditText>(editTextId)?.let { editText ->
                editText.isEnabled = true
                editText.isFocusable = true
                editText.isFocusableInTouchMode = true
            }
        }
    }

    private fun disableEditTexts(view: View) {
        val editTextIds = listOf(
            R.id.etSemanaM, R.id.etSemanaT, R.id.etLunesM, R.id.etLunesT,
            R.id.etMartesM, R.id.etMartesT, R.id.etMiercolesM, R.id.etMiercolesT,
            R.id.etJuevesM, R.id.etJuevesT, R.id.etViernesM, R.id.etViernesT,
            R.id.etSabadoM, R.id.etSabadoT,
            R.id.etTimePwmAntivoBombeo, R.id.etTimePwmInactivoBombeo,
            R.id.etTimePwmAntivoMonitor, R.id.etTimePwmInactivoMonitor,
            R.id.etTimeFlujoBfrente, R.id.etTimeFlujoBfondo, R.id.etTimeFlujoBSuccion,
            R.id.etPorcMaxTfrente, R.id.etPorcMinTfrente,
            R.id.etPorcMaxTfondo, R.id.etPorcMinTfondo
        )

        editTextIds.forEach { editTextId ->
            view.findViewById<EditText>(editTextId)?.let { editText ->
                editText.isEnabled = false
                editText.isFocusable = false
                editText.isFocusableInTouchMode = false
            }
        }
    }







}