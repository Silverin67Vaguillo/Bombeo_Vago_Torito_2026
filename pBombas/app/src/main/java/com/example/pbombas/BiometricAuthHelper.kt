package com.example.pbombas

import android.content.Context
import android.content.pm.PackageManager
import android.hardware.biometrics.BiometricPrompt
import android.os.Build
import android.os.CancellationSignal
import android.os.Handler
import android.os.Looper
import android.widget.Toast
import androidx.annotation.RequiresApi
import androidx.appcompat.app.AppCompatActivity
import androidx.biometric.BiometricManager
import androidx.biometric.BiometricPrompt as AndroidXBiometricPrompt
import androidx.core.content.ContextCompat
import androidx.fragment.app.FragmentActivity
import java.util.concurrent.Executor

class BiometricAuthHelper(private val activity: FragmentActivity, private val controlManager: ControlManager) {

    private lateinit var executor: Executor
    private lateinit var biometricPrompt: AndroidXBiometricPrompt
    private lateinit var promptInfo: AndroidXBiometricPrompt.PromptInfo
    private var authCallback: AuthenticationCallback? = null
    private val timeoutHandler = Handler(Looper.getMainLooper())
    private var timeoutRunnable: Runnable? = null
    private val TIMEOUT_DURATION = 10000 * 1000L // 10000 segundos en milisegundos
    private var currentAuthMode: AuthMode = AuthMode.MONITOR

    // NUEVA VARIABLE: Listener para cambios de modo
    private var authModeChangeListener: AuthModeChangeListener? = null

    interface AuthenticationCallback {
        fun onAuthenticationSuccess(mode: AuthMode)
        fun onAuthenticationError(error: String)
        fun onAuthenticationFailed()
        fun onTimeoutToMonitorMode()
    }

    // NUEVA INTERFACE: Para notificar cambios de modo de autenticación
    interface AuthModeChangeListener {
        fun onAuthModeChanged(mode: AuthMode)
    }

    enum class AuthMode {
        MONITOR, CONTROL, AJUSTE
    }

    // NUEVO MÉTODO: Establecer listener para cambios de modo
    fun setAuthModeChangeListener(listener: AuthModeChangeListener) {
        this.authModeChangeListener = listener
    }

    fun setupBiometric(callback: AuthenticationCallback) {
        this.authCallback = callback
        executor = ContextCompat.getMainExecutor(activity)

        biometricPrompt = AndroidXBiometricPrompt(activity, executor, object : AndroidXBiometricPrompt.AuthenticationCallback() {
            override fun onAuthenticationError(errorCode: Int, errString: CharSequence) {
                super.onAuthenticationError(errorCode, errString)
                authCallback?.onAuthenticationError(errString.toString())
            }

            override fun onAuthenticationSucceeded(result: AndroidXBiometricPrompt.AuthenticationResult) {
                super.onAuthenticationSucceeded(result)
                val sharedPref = activity.getSharedPreferences("AUTH_MODE", Context.MODE_PRIVATE)
                val mode = sharedPref.getString("CURRENT_MODE", "MONITOR")

                val authMode = when (mode) {
                    "AJUSTE" -> AuthMode.AJUSTE
                    "CONTROL" -> AuthMode.CONTROL
                    else -> AuthMode.MONITOR
                }

                currentAuthMode = authMode
                controlManager.setControlMode(when (authMode) {
                    AuthMode.AJUSTE -> ControlManager.ControlMode.AJUSTE
                    AuthMode.CONTROL -> ControlManager.ControlMode.CONTROL
                    else -> ControlManager.ControlMode.MONITOR
                })

                // NUEVA LÍNEA: Notificar cambio de modo
                authModeChangeListener?.onAuthModeChanged(authMode)

                authCallback?.onAuthenticationSuccess(authMode)

                if (authMode != AuthMode.MONITOR) {
                    startTimeout()
                }
            }

            override fun onAuthenticationFailed() {
                super.onAuthenticationFailed()
                authCallback?.onAuthenticationFailed()
            }
        })
    }

    fun authenticateForControl() {
        val sharedPref = activity.getSharedPreferences("AUTH_MODE", Context.MODE_PRIVATE)
        with(sharedPref.edit()) {
            putString("CURRENT_MODE", "CONTROL")
            apply()
        }

        promptInfo = AndroidXBiometricPrompt.PromptInfo.Builder()
            .setTitle("Autenticación requerida")
            .setSubtitle("Coloca tu huella para acceder al modo Control")
            .setDescription("Esto habilitará los controles del fragment de inicio")
            .setNegativeButtonText("Cancelar")
            .build()

        if (isBiometricAvailable()) {
            biometricPrompt.authenticate(promptInfo)
        } else {
            Toast.makeText(activity, "Autenticación biométrica no disponible", Toast.LENGTH_SHORT).show()
        }
    }

    fun authenticateForAjuste() {
        val sharedPref = activity.getSharedPreferences("AUTH_MODE", Context.MODE_PRIVATE)
        with(sharedPref.edit()) {
            putString("CURRENT_MODE", "AJUSTE")
            apply()
        }

        promptInfo = AndroidXBiometricPrompt.PromptInfo.Builder()
            .setTitle("Autenticación requerida")
            .setSubtitle("Coloca tu huella para acceder al modo Ajuste")
            .setDescription("Esto habilitará todos los controles de la aplicación")
            .setNegativeButtonText("Cancelar")
            .build()

        if (isBiometricAvailable()) {
            biometricPrompt.authenticate(promptInfo)
        } else {
            Toast.makeText(activity, "Autenticación biométrica no disponible", Toast.LENGTH_SHORT).show()
        }
    }

    fun setMonitorMode() {
        stopTimeout()

        val sharedPref = activity.getSharedPreferences("AUTH_MODE", Context.MODE_PRIVATE)
        with(sharedPref.edit()) {
            putString("CURRENT_MODE", "MONITOR")
            apply()
        }

        currentAuthMode = AuthMode.MONITOR
        controlManager.setControlMode(ControlManager.ControlMode.MONITOR)

        // NUEVA LÍNEA: Notificar cambio de modo
        authModeChangeListener?.onAuthModeChanged(AuthMode.MONITOR)

        authCallback?.onAuthenticationSuccess(AuthMode.MONITOR)
    }

    fun resetTimeout() {
        if (currentAuthMode == AuthMode.CONTROL || currentAuthMode == AuthMode.AJUSTE) {
            stopTimeout()
            startTimeout()
        }
    }

    private fun startTimeout() {
        stopTimeout()

        timeoutRunnable = Runnable {
            val sharedPref = activity.getSharedPreferences("AUTH_MODE", Context.MODE_PRIVATE)
            with(sharedPref.edit()) {
                putString("CURRENT_MODE", "MONITOR")
                apply()
            }

            currentAuthMode = AuthMode.MONITOR
            controlManager.setControlMode(ControlManager.ControlMode.MONITOR)

            // NUEVA LÍNEA: Notificar cambio de modo
            authModeChangeListener?.onAuthModeChanged(AuthMode.MONITOR)

            authCallback?.onTimeoutToMonitorMode()

            Toast.makeText(
                activity,
                "Sesión expirada. Cambiando a modo Monitor por seguridad.",
                Toast.LENGTH_LONG
            ).show()
        }

        timeoutHandler.postDelayed(timeoutRunnable!!, TIMEOUT_DURATION)
    }

    fun stopTimeout() {
        timeoutRunnable?.let { runnable ->
            timeoutHandler.removeCallbacks(runnable)
            timeoutRunnable = null
        }
    }

    fun getCurrentAuthMode(): AuthMode = currentAuthMode

    fun onDestroy() {
        stopTimeout()
    }

    private fun isBiometricAvailable(): Boolean {
        val biometricManager = BiometricManager.from(activity)
        return when (biometricManager.canAuthenticate(BiometricManager.Authenticators.BIOMETRIC_WEAK)) {
            BiometricManager.BIOMETRIC_SUCCESS -> {
                true
            }
            BiometricManager.BIOMETRIC_ERROR_NO_HARDWARE -> {
                Toast.makeText(activity, "No hay sensor biométrico disponible", Toast.LENGTH_SHORT).show()
                false
            }
            BiometricManager.BIOMETRIC_ERROR_HW_UNAVAILABLE -> {
                Toast.makeText(activity, "Sensor biométrico no disponible", Toast.LENGTH_SHORT).show()
                false
            }
            BiometricManager.BIOMETRIC_ERROR_NONE_ENROLLED -> {
                Toast.makeText(activity, "No hay huellas registradas", Toast.LENGTH_SHORT).show()
                false
            }
            else -> {
                false
            }
        }
    }
}