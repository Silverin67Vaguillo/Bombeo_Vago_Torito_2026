package com.example.pbombas

import android.Manifest
import android.bluetooth.*
import android.content.Context
import android.content.Intent
import android.content.pm.ActivityInfo
import android.content.pm.PackageManager
import android.media.AudioManager
import android.media.ToneGenerator
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.util.Log
import android.view.MotionEvent
import android.widget.PopupMenu
import android.widget.Toast
import androidx.activity.result.contract.ActivityResultContracts
import androidx.activity.viewModels
import androidx.annotation.DrawableRes
import androidx.appcompat.app.AppCompatActivity
import androidx.core.app.ActivityCompat
import androidx.core.content.ContextCompat
import androidx.navigation.NavController
import androidx.navigation.fragment.NavHostFragment
import androidx.navigation.ui.NavigationUI
import com.example.pbombas.databinding.ActivityMainBinding
import java.util.*


class MainActivity : AppCompatActivity(), BiometricAuthHelper.AuthModeChangeListener {

    private lateinit var binding: ActivityMainBinding
    private val sharedViewModelMa: SharedViewModel by viewModels()
    val toneG = ToneGenerator(AudioManager.STREAM_ALARM, 100)
    var value: String = "hola"
    private val REQUEST_ENABLE_BT = 1
    private lateinit var bluetoothAdapter: BluetoothAdapter
    private var bluetoothGatt: BluetoothGatt? = null
    private var writeCharacteristic: BluetoothGattCharacteristic? = null
    private var isBleReady = false
    private val deviceName = "ESP32_S3_BLE"
    private val serviceUUID = "5278be9b-290b-4d9a-b37b-a73f8d1ddd00"
    private val CHAR_READ_UUID = "5278be9b-290b-4d9a-b37b-a73f8d1ddd01"
    private val CHAR_WRITE_UUID = "5278be9b-290b-4d9a-b37b-a73f8d1ddd02"
    private val CHAR_NOTIFY_UUID = "5278be9b-290b-4d9a-b37b-a73f8d1ddd03"
    private val CLIENT_CHARACTERISTIC_CONFIG = "00002902-0000-1000-8000-00805f9b34fb"
    var charWrite = ByteArray(140) { 0 }
    private val handler = Handler(Looper.getMainLooper())

    // NUEVAS VARIABLES AGREGADAS
    private lateinit var biometricAuthHelper: BiometricAuthHelper
    private val controlManager = ControlManager()
    private lateinit var navController: NavController

    // NUEVAS VARIABLES para control de colores del BNV
    private val colorMonitor by lazy { ContextCompat.getColor(this, R.color.monitor_color) }
    private val colorControl by lazy { ContextCompat.getColor(this, R.color.control_color) }
    private val colorAjuste by lazy { ContextCompat.getColor(this, R.color.ajuste_color) }

    private val writeBleRunnable = object : Runnable {
        override fun run() {
            if (isBleReady) {
                // writeBLE()
                handler.postDelayed(this, 1000)
            }
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)
        setupNavegacion()

        this.setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT)

        val bluetoothManager = getSystemService(Context.BLUETOOTH_SERVICE) as BluetoothManager
        bluetoothAdapter = bluetoothManager.adapter

        updateConnectionStatusText("Esperando conexión BLE...")

        if (!bluetoothAdapter.isEnabled) {
            val enableBtIntent = Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE)
            startActivityForResult(enableBtIntent, REQUEST_ENABLE_BT)
        } else {
            checkPermissionsAndStartScan()
        }

        // Nuevo codigo inicio
        /**
         * Actualiza el buffer de escritura BLE con un array completo de bytes.
         * @param data El array de bytes de 140 elementos a escribir.
         */
        fun updateAllchartWrite(data: ByteArray) {
            if (data.size == 140) {
                System.arraycopy(data, 0, charWrite, 0, 140)
            } else {
                Log.e("BLE_Data", "Tamaño de datos incorrecto. Se esperan 140 bytes.")
            }
        }


// Observa el LiveData que contiene el buffer de datos de los fragmentos.
        sharedViewModelMa.fragmentsData.observe(this) { fragmentDataBuffer ->
            if (isBleReady) {
                // Llama a la nueva función renombrada.
                Log.w("Cox", "ahi voy")
                updateAllchartWrite(fragmentDataBuffer)
                writeBLE()
            }
        }



        // Nuevo codigo  fin


        // --- Inicio de Observadores Modificados ---
        // Observa el byte de control del Tinaco Frente
        sharedViewModelMa.tFrenteControlByte.observe(this) { byteValue ->
            if (isBleReady) {
                updatechartWrite(58, byteValue)
                fill_IDs()
                writeBLE()
            }
        }
        // Observa el byte de control del Tinaco Fondo
        sharedViewModelMa.tFondoControlByte.observe(this) { byteValue ->
            if (isBleReady) {
                updatechartWrite(86, byteValue)
                fill_IDs()
                writeBLE()
            }
        }
        // Observa el byte de control de la Cisterna
        sharedViewModelMa.cisternaControlByte.observe(this) { byteValue ->
            if (isBleReady) {
                updatechartWrite(114, byteValue)
                fill_IDs()
                writeBLE()
            }
        }

        // --- Fin de Observadores Modificados ---

        // El resto de los observadores para los otros datos que no están en el byte combinado se mantienen sin cambios
        sharedViewModelMa.nivelTfrenteSelection.observe(this) { selection ->
            if (isBleReady) {
                updatechartWrite(9, selection.toByte())
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.nivelTfondoSelection.observe(this) { selection ->
            if (isBleReady) {
                updatechartWrite(10, selection.toByte())
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.porcMaxTfrente.observe(this) { value ->
            if (isBleReady) {
                updatechartWrite(11, value.toByte())
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.porcMinTfrente.observe(this) { value ->
            if (isBleReady) {
                updatechartWrite(12, value.toByte())
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.porcMaxTfondo.observe(this) { value ->
            if (isBleReady) {
                updatechartWrite(13, value.toByte())
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.porcMinTfondo.observe(this) { value ->
            if (isBleReady) {
                updatechartWrite(14, value.toByte())
                fill_IDs()
                writeBLE()
            }
        }
        // ELIMINAR O COMENTAR ESTE OBSERVADOR
        // sharedViewModelMa.sensoresByte.observe(this) { byteValue ->
        //     if (isBleReady) {
        //         updatechartWrite(58, byteValue)
        //         updatechartWrite(86, byteValue)
        //         updatechartWrite(114, byteValue)
        //         fill_IDs()
        writeBLE()
        //     }
        // }

        sharedViewModelMa.autoManChipsByte.observe(this) { byteValue ->
            if (isBleReady) {
                updatechartWrite(21, byteValue)
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.stopRunValveChipsByte.observe(this) { byteValue ->
            if (isBleReady) {
                updatechartWrite(22, byteValue)
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.dato1.observe(this) { valor ->
            if (isBleReady) {
                val byteValue = valor.coerceIn(0, 255).toByte()
                updatechartWrite(64, byteValue)
                updatechartWrite(92, byteValue)
                updatechartWrite(120, byteValue)
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.dato2.observe(this) { valor ->
            if (isBleReady) {
                val byteValue = valor.coerceIn(0, 255).toByte()
                updatechartWrite(65, byteValue)
                updatechartWrite(93, byteValue)
                updatechartWrite(121, byteValue)
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.dato3.observe(this) { valor ->
            if (isBleReady) {
                val byteValue = valor.coerceIn(0, 255).toByte()
                updatechartWrite(66, byteValue)
                updatechartWrite(94, byteValue)
                updatechartWrite(122, byteValue)
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.dato4.observe(this) { valor ->
            if (isBleReady) {
                val byteValue = valor.coerceIn(0, 255).toByte()
                updatechartWrite(67, byteValue)
                updatechartWrite(95, byteValue)
                updatechartWrite(123, byteValue)
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.dato5.observe(this) { valor ->
            if (isBleReady) {
                val byteValue = valor.coerceIn(0, 255).toByte()
                updatechartWrite(5, byteValue)
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.dato6.observe(this) { valor ->
            if (isBleReady) {
                val byteValue = valor.coerceIn(0, 255).toByte()
                updatechartWrite(6, byteValue)
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.dato7.observe(this) { valor ->
            if (isBleReady) {
                val byteValue = valor.coerceIn(0, 255).toByte()
                updatechartWrite(7, byteValue)
                fill_IDs()
                writeBLE()
            }
        }

        sharedViewModelMa.startSwitchesByte.observe(this) { byteValue ->
            if (isBleReady) {
                updatechartWrite(24, byteValue)
                fill_IDs()
                writeBLE()
            }
        }
        sharedViewModelMa.endSwitchesByte.observe(this) { byteValue ->
            if (isBleReady) {
                updatechartWrite(25, byteValue)
                fill_IDs()
                writeBLE()
            }
        }

        initializeBiometricAuth()
        setupMenuIcon()

        // NUEVA LÍNEA: Establecer el listener para cambios de modo
        biometricAuthHelper.setAuthModeChangeListener(this)

        // NUEVA LÍNEA: Inicializar con color de modo Monitor
        updateBottomNavigationColors(BiometricAuthHelper.AuthMode.MONITOR)
    }

    // NUEVO MÉTODO: Implementar la interface AuthModeChangeListener
    override fun onAuthModeChanged(mode: BiometricAuthHelper.AuthMode) {
        updateBottomNavigationColors(mode)
    }

    // NUEVO MÉTODO: Actualizar colores del BottomNavigationView
    private fun updateBottomNavigationColors(authMode: BiometricAuthHelper.AuthMode) {
        val colorStateList = when (authMode) {
            BiometricAuthHelper.AuthMode.MONITOR -> {
                android.content.res.ColorStateList.valueOf(colorMonitor)
            }

            BiometricAuthHelper.AuthMode.CONTROL -> {
                android.content.res.ColorStateList.valueOf(colorControl)
            }

            BiometricAuthHelper.AuthMode.AJUSTE -> {
                android.content.res.ColorStateList.valueOf(colorAjuste)
            }
        }

        // Aplicar el color a los iconos del BottomNavigationView
        binding.bottomNavigationView.itemIconTintList = colorStateList

        // También cambiar el color del texto
        binding.bottomNavigationView.itemTextColor = colorStateList

        Log.d("BNV_COLORS", "Colores actualizados para modo: $authMode")
    }

    // MÉTODO ALTERNATIVO: Con animación suave (opcional)
    private fun updateBottomNavigationColorsWithAnimation(authMode: BiometricAuthHelper.AuthMode) {
        val targetColor = when (authMode) {
            BiometricAuthHelper.AuthMode.MONITOR -> colorMonitor
            BiometricAuthHelper.AuthMode.CONTROL -> colorControl
            BiometricAuthHelper.AuthMode.AJUSTE -> colorAjuste
        }

        // Crear animación de transición de color
        val currentColor =
            binding.bottomNavigationView.itemIconTintList?.defaultColor ?: colorMonitor
        val colorAnimation = android.animation.ValueAnimator.ofArgb(currentColor, targetColor)

        colorAnimation.duration = 300 // 300ms de duración
        colorAnimation.addUpdateListener { animator ->
            val animatedColor = animator.animatedValue as Int
            val colorStateList = android.content.res.ColorStateList.valueOf(animatedColor)
            binding.bottomNavigationView.itemIconTintList = colorStateList
            binding.bottomNavigationView.itemTextColor = colorStateList
        }

        colorAnimation.start()
    }

    private fun initializeBiometricAuth() {
        biometricAuthHelper = BiometricAuthHelper(this, controlManager)
        biometricAuthHelper.setupBiometric(object : BiometricAuthHelper.AuthenticationCallback {
            override fun onAuthenticationSuccess(mode: BiometricAuthHelper.AuthMode) {
                when (mode) {
                    BiometricAuthHelper.AuthMode.CONTROL -> {
                        controlManager.setControlMode(ControlManager.ControlMode.CONTROL)
                        Toast.makeText(
                            this@MainActivity,
                            "Modo Control activado",
                            Toast.LENGTH_SHORT
                        ).show()
                        //  updateAppModeImage(R.drawable.icon_arrow_24)
                    }

                    BiometricAuthHelper.AuthMode.AJUSTE -> {
                        controlManager.setControlMode(ControlManager.ControlMode.AJUSTE)
                        Toast.makeText(
                            this@MainActivity,
                            "Modo Ajuste activado",
                            Toast.LENGTH_SHORT
                        ).show()
                        // updateAppModeImage(R.drawable.icon_ajustes)
                    }

                    BiometricAuthHelper.AuthMode.MONITOR -> {
                        controlManager.setControlMode(ControlManager.ControlMode.MONITOR)
                        // updateAppModeImage(R.drawable.icon_lupa)
                    }
                }
                applyControlsToCurrentFragment()
            }

            override fun onAuthenticationError(error: String) {
                Toast.makeText(
                    this@MainActivity,
                    "Error de autenticación: $error",
                    Toast.LENGTH_SHORT
                ).show()
            }

            override fun onAuthenticationFailed() {
                Toast.makeText(this@MainActivity, "Autenticación fallida", Toast.LENGTH_SHORT)
                    .show()
            }

            override fun onTimeoutToMonitorMode() {
                toneG.startTone(ToneGenerator.TONE_PROP_ACK)
                controlManager.setControlMode(ControlManager.ControlMode.MONITOR)
                // updateAppModeImage(R.drawable.icon_lupa)
                applyControlsToCurrentFragment()
            }
        })
    }

    private fun setupMenuIcon() {
        binding.ivOpciones.setOnClickListener { view ->
            showOptionsMenu(view)
        }
    }

    private fun showOptionsMenu(view: android.view.View) {
        val popup = PopupMenu(this, view)
        popup.menuInflater.inflate(R.menu.menu_options, popup.menu)

        popup.setOnMenuItemClickListener { menuItem ->
            when (menuItem.itemId) {
                R.id.menu_monitor -> {
                    biometricAuthHelper.setMonitorMode()
                    true
                }

                R.id.menu_control -> {
                    biometricAuthHelper.authenticateForControl()
                    true
                }

                R.id.menu_ajuste -> {
                    biometricAuthHelper.authenticateForAjuste()
                    true
                }

                else -> false
            }
        }
        popup.show()
    }

    private fun applyControlsToCurrentFragment() {
        val navHostFragment = supportFragmentManager.findFragmentById(R.id.nav_host_fragment)
        val currentFragment = navHostFragment?.childFragmentManager?.fragments?.firstOrNull()

        currentFragment?.let { fragment ->
            when (fragment.javaClass.simpleName) {
                "InicioFragment" -> {
                    controlManager.applyControlsToFragmentInicio(fragment)
                }

                else -> {
                    controlManager.applyControlsToOtherFragments(fragment)
                }
            }
        }
    }

    private val bluetoothGattCallback = object : BluetoothGattCallback() {
        override fun onConnectionStateChange(gatt: BluetoothGatt?, status: Int, newState: Int) {
            super.onConnectionStateChange(gatt, status, newState)
            runOnUiThread {
                if (newState == BluetoothProfile.STATE_CONNECTED) {
                    Log.d("BLE", "Conectado al servidor GATT.")
                    updateConnectionStatusText("Conectado al dispositivo BLE")
                    gatt?.requestMtu(143)
                } else if (newState == BluetoothProfile.STATE_DISCONNECTED) {
                    Log.d("BLE", "Desconectado del servidor GATT.")
                    updateConnectionStatusText("Desconectado del dispositivo BLE")
                    isBleReady = false
                    handler.removeCallbacks(writeBleRunnable)
                    autoReconnect()
                }
            }
        }

        override fun onMtuChanged(gatt: BluetoothGatt, mtu: Int, status: Int) {
            super.onMtuChanged(gatt, mtu, status)
            runOnUiThread {
                if (status == BluetoothGatt.GATT_SUCCESS) {
                    Log.d("BLE", "MTU cambiado a: $mtu")
                    gatt.discoverServices()
                } else {
                    Log.e("BLE", "Fallo al cambiar MTU con estado: $status")
                    updateConnectionStatusText("Error al configurar MTU")
                }
            }
        }

        override fun onServicesDiscovered(gatt: BluetoothGatt?, status: Int) {
            super.onServicesDiscovered(gatt, status)
            runOnUiThread {
                if (status == BluetoothGatt.GATT_SUCCESS) {
                    setupCharacteristics(gatt)
                } else {
                    Log.e("BLE", "Fallo al descubrir servicios: $status")
                    updateConnectionStatusText("Error al descubrir servicios BLE")
                }
            }
        }

        override fun onCharacteristicRead(
            gatt: BluetoothGatt?,
            characteristic: BluetoothGattCharacteristic?,
            status: Int
        ) {
        }

        override fun onCharacteristicWrite(
            gatt: BluetoothGatt?,
            characteristic: BluetoothGattCharacteristic?,
            status: Int
        ) {
        }

        override fun onCharacteristicChanged(
            gatt: BluetoothGatt?,
            characteristic: BluetoothGattCharacteristic?
        ) {
            super.onCharacteristicChanged(gatt, characteristic)
            val value = characteristic?.value
            runOnUiThread {
                value?.let { data ->
                    // Formato HEX (igual que antes)
                    val formattedHex = formatByteArrayToHexGrid(data)
                    Log.w("BLE_Notify", "Notificación recibida (HEX):\n$formattedHex")

                    // Formato BIN agrupado 8x8
                    val formattedBin = buildString {
                        for (i in data.indices) {
                            append(
                                String.format(
                                    "%8s",
                                    Integer.toBinaryString(data[i].toInt() and 0xFF)
                                ).replace(' ', '0')
                            )
                            if ((i + 1) % 14 == 0) append("\n") else append(" ")
                        }
                    }
                    Log.w("BLE_Notify", "Notificación recibida (BIN 8x8):\n$formattedBin")

                    sharedViewModelMa.updateBytesFromBle(data)
                    // Procesar datos

                } ?: run {
                    Log.w("BLE_Notify", "El valor de la característica de notificación es nulo.")
                }
            }
        }


    }

    private fun formatByteArrayToHexGrid(data: ByteArray): String {
        val builder = StringBuilder()
        builder.append("\n")

        for (i in data.indices) {
            if (i % 14 == 0) {
                builder.append("(${String.format("%03d", i)}): ")
            }
            builder.append(String.format("%02X ", data[i]))
            if ((i + 1) % 14 == 0 && i < data.size - 1) {
                builder.append("\n")
            }
        }
        return builder.toString()
    }

    private fun formatByteArrayToBinaryGrid(data: ByteArray): String {
        val builder = StringBuilder()
        builder.append("\n")

        for (i in data.indices) {
            if (i % 14 == 0) {
                builder.append("(${String.format("%03d", i)}): ")
            }
            val binaryString =
                String.format("%8s", Integer.toBinaryString(data[i].toInt() and 0xFF))
                    .replace(' ', '0')
            builder.append("$binaryString ")
            if ((i + 1) % 14 == 0 && i < data.size - 1) {
                builder.append("\n")
            }
        }
        return builder.toString()
    }

    private val requestPermissionLauncher =
        registerForActivityResult(ActivityResultContracts.RequestPermission()) { granted ->
            if (granted) {
                startBleScan()
            } else {
                Toast.makeText(this, "Permiso de ubicación denegado.", Toast.LENGTH_LONG).show()
            }
        }

    private fun checkPermissionsAndStartScan() {
        when {
            ContextCompat.checkSelfPermission(
                this,
                Manifest.permission.ACCESS_FINE_LOCATION
            ) == PackageManager.PERMISSION_GRANTED -> {
                startBleScan()
            }

            else -> {
                requestPermissionLauncher.launch(Manifest.permission.ACCESS_FINE_LOCATION)
            }
        }
    }

    private fun startBleScan() {
        val scanCallback = object : android.bluetooth.le.ScanCallback() {
            override fun onScanResult(callbackType: Int, result: android.bluetooth.le.ScanResult) {
                super.onScanResult(callbackType, result)
                val device = result.device
                if (device.name == deviceName) {
                    if (ActivityCompat.checkSelfPermission(
                            this@MainActivity,
                            Manifest.permission.BLUETOOTH_SCAN
                        ) == PackageManager.PERMISSION_GRANTED
                    ) {
                        bluetoothAdapter.bluetoothLeScanner.stopScan(this)
                    }
                    connectToDevice(device)
                }
            }

            override fun onScanFailed(errorCode: Int) {
                super.onScanFailed(errorCode)
                Log.e("BLE_Scan", "Fallo en el escaneo BLE con código: $errorCode")
            }
        }
        val scanner = bluetoothAdapter.bluetoothLeScanner
        val scanFilter = android.bluetooth.le.ScanFilter.Builder()
            .setDeviceName(deviceName)
            .build()
        val scanSettings = android.bluetooth.le.ScanSettings.Builder()
            .setScanMode(android.bluetooth.le.ScanSettings.SCAN_MODE_LOW_LATENCY)
            .build()
        if (ActivityCompat.checkSelfPermission(
                this,
                Manifest.permission.BLUETOOTH_SCAN
            ) == PackageManager.PERMISSION_GRANTED
        ) {
            scanner.startScan(listOf(scanFilter), scanSettings, scanCallback)
        } else {
            if (android.os.Build.VERSION.SDK_INT >= android.os.Build.VERSION_CODES.S) {
                requestPermissions(arrayOf(Manifest.permission.BLUETOOTH_SCAN), 2)
            }
        }
    }

    private fun connectToDevice(device: BluetoothDevice) {
        if (ActivityCompat.checkSelfPermission(
                this,
                Manifest.permission.BLUETOOTH_CONNECT
            ) == PackageManager.PERMISSION_GRANTED
        ) {
            bluetoothGatt = device.connectGatt(this, false, bluetoothGattCallback)
        } else {
            if (android.os.Build.VERSION.SDK_INT >= android.os.Build.VERSION_CODES.S) {
                requestPermissions(arrayOf(Manifest.permission.BLUETOOTH_CONNECT), 3)
            }
        }
    }

    private fun setupCharacteristics(gatt: BluetoothGatt?) {
        val service = gatt?.getService(UUID.fromString(serviceUUID))
        if (service != null) {
            val notifyCharacteristic = service.getCharacteristic(UUID.fromString(CHAR_NOTIFY_UUID))
            if (notifyCharacteristic != null) {
                if (ActivityCompat.checkSelfPermission(
                        this,
                        Manifest.permission.BLUETOOTH_CONNECT
                    ) == PackageManager.PERMISSION_GRANTED
                ) {
                    gatt.setCharacteristicNotification(notifyCharacteristic, true)
                    val descriptor = notifyCharacteristic.getDescriptor(
                        UUID.fromString(CLIENT_CHARACTERISTIC_CONFIG)
                    )
                    descriptor?.let {
                        it.value = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                        gatt.writeDescriptor(it)
                    }
                }
            }

            val writeChar = service.getCharacteristic(UUID.fromString(CHAR_WRITE_UUID))
            if (writeChar != null) {
                writeCharacteristic = writeChar
                isBleReady = true
                runOnUiThread {
                    updateConnectionStatusText("BLE listo para comunicación")
                    handler.post(writeBleRunnable)
                }
                Log.d("BLE_Setup", "¡BLE listo para escribir! Característica guardada.")
            } else {
                Log.e("BLE_Setup", "Característica de escritura no encontrada: $CHAR_WRITE_UUID")
                runOnUiThread {
                    updateConnectionStatusText("Error: Característica de escritura no encontrada")
                }
            }

            val readCharacteristic = service.getCharacteristic(UUID.fromString(CHAR_READ_UUID))
            if (readCharacteristic != null) {
                if ((readCharacteristic.properties and BluetoothGattCharacteristic.PROPERTY_READ) != 0) {
                    if (ActivityCompat.checkSelfPermission(
                            this,
                            Manifest.permission.BLUETOOTH_CONNECT
                        ) == PackageManager.PERMISSION_GRANTED
                    ) {
                        gatt.readCharacteristic(readCharacteristic)
                    }
                } else {
                    Log.d("BLE_Setup", "Característica de lectura no soporta PROPERTY_READ")
                }
            } else {
                Log.e("BLE_Setup", "Característica de lectura no encontrada: $CHAR_READ_UUID")
            }
        } else {
            Log.e("BLE", "Servicio no encontrado: $serviceUUID")
            runOnUiThread {
                updateConnectionStatusText("Error: Servicio BLE no encontrado")
            }
        }
    }

    private fun autoReconnect() {
        Handler(Looper.getMainLooper()).postDelayed({
            if (bluetoothGatt != null) {
                if (ActivityCompat.checkSelfPermission(
                        this,
                        Manifest.permission.BLUETOOTH_CONNECT
                    ) == PackageManager.PERMISSION_GRANTED
                ) {
                    bluetoothGatt?.connect()
                }
            }
        }, 2000)
    }

    private fun updateHorariosToBLE(horariosMap: Map<String, Pair<Time, Time>>) {
        horariosMap.forEach { (key, times) ->
            val startTime = times.first
            val endTime = times.second
            when (key) {
                "Domingo" -> {
                    updatechartWrite(30, startTime.hour.toByte())
                    updatechartWrite(31, startTime.minute.toByte())
                    updatechartWrite(32, endTime.hour.toByte())
                    updatechartWrite(33, endTime.minute.toByte())
                }

                "Lunes" -> {
                    updatechartWrite(34, startTime.hour.toByte())
                    updatechartWrite(35, startTime.minute.toByte())
                    updatechartWrite(36, endTime.hour.toByte())
                    updatechartWrite(37, endTime.minute.toByte())
                }
                // Agrega casos para los demás días si es necesario
            }
        }
    }

    fun fill_IDs() {
        updatechartWrite(0, 0)
        updatechartWrite(1, 1)
        updatechartWrite(28, 1)
        updatechartWrite(29, 1)
        updatechartWrite(56, 0)
        updatechartWrite(57, 2)
        updatechartWrite(84, 0)
        updatechartWrite(85, 3)
        updatechartWrite(112, 0)
        updatechartWrite(113, 4)
    }

    fun updatechartWrite(index: Int, value: Byte) {
        if (index in charWrite.indices) {
            charWrite[index] = value
        } else {
            Log.e("BLE_Data", "Índice $index fuera de rango para charWrite.")
        }
    }

    fun writeBLE() {
        toneG.startTone(ToneGenerator.TONE_CDMA_PIP, 50)
        if (bluetoothGatt == null || writeCharacteristic == null) {
            Toast.makeText(this, "BLE no listo para escribir", Toast.LENGTH_SHORT).show()
            return
        }
        if (ActivityCompat.checkSelfPermission(
                this,
                Manifest.permission.BLUETOOTH_CONNECT
            ) != PackageManager.PERMISSION_GRANTED
        ) {
            return
        }
        writeCharacteristic?.let { characteristic ->
            characteristic.value = charWrite

            // Inicio del LogCat, puedes seleccionar hex o bin

            // Agregar log para mostrar los datos salientes en hex
            val formattedHex = formatByteArrayToHexGrid(charWrite)
            Log.d("Cox", "Datos BLE enviados (hex): $formattedHex")

            // Agregar log para mostrar los datos salientes en bin
            //val formattedBinary = formatByteArrayToBinaryGrid(charWrite)
            //Log.d("BLE_Write", "Datos BLE enviados (bin): $formattedBinary")

            // Fin del LogCat

            if ((characteristic.properties and BluetoothGattCharacteristic.PROPERTY_WRITE) == 0 &&
                (characteristic.properties and BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE) == 0
            ) {
                return
            }
            if (!bluetoothGatt!!.writeCharacteristic(characteristic)) {
                Log.e("BLE_Write", "Fallo al enviar la solicitud de escritura.")
            }
        }
    }

    fun readBLE() {
    }

    private fun updateConnectionStatusText(status: String) {
        when (status) {
            "Conectado al dispositivo BLE",
            "BLE listo para comunicación" -> {
                binding.ivBle.setImageResource(R.drawable.icon_ble_connected)
                binding.ivBle.contentDescription = getString(R.string.ble_icon_connected)
            }

            "Desconectado del dispositivo BLE",
            "Error al configurar MTU",
            "Error al descubrir servicios BLE",
            "Error: Característica de escritura no encontrada",
            "Error: Servicio BLE no encontrado" -> {
                binding.ivBle.setImageResource(R.drawable.icon_ble_disconnected)
                binding.ivBle.contentDescription = getString(R.string.ble_icon_disconnected)
            }

            else -> {
                binding.ivBle.setImageResource(R.drawable.icon_ble_waiting)
                binding.ivBle.contentDescription = getString(R.string.ble_icon_waiting)
            }
        }
    }

    private fun setupNavegacion() {
        val bottomNavigationView = binding.bottomNavigationView
        val navHostFragment =
            supportFragmentManager.findFragmentById(R.id.nav_host_fragment) as NavHostFragment
        navController = navHostFragment.navController
        NavigationUI.setupWithNavController(bottomNavigationView, navController)

        navController.addOnDestinationChangedListener { _, _, _ ->
            Handler(Looper.getMainLooper()).postDelayed({
                applyControlsToCurrentFragment()
            }, 100)
        }
    }

    //  private fun updateAppModeImage(@DrawableRes drawableResId: Int) {
    // binding.ivAppMode.setImageResource(drawableResId)
    //  }

    override fun dispatchTouchEvent(ev: MotionEvent?): Boolean {
        if (biometricAuthHelper.getCurrentAuthMode() != BiometricAuthHelper.AuthMode.MONITOR) {
            biometricAuthHelper.resetTimeout()
        }
        return super.dispatchTouchEvent(ev)
    }

    override fun onDestroy() {
        super.onDestroy()
        handler.removeCallbacks(writeBleRunnable)
        if (ActivityCompat.checkSelfPermission(
                this,
                Manifest.permission.BLUETOOTH_CONNECT
            ) == PackageManager.PERMISSION_GRANTED
        ) {
            bluetoothGatt?.disconnect()
            bluetoothGatt?.close()
        }
    }

    override fun onRequestPermissionsResult(
        requestCode: Int,
        permissions: Array<out String>,
        grantResults: IntArray
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        when (requestCode) {
            2 -> {
                if ((grantResults.isNotEmpty() && grantResults[0] == PackageManager.PERMISSION_GRANTED)) {
                    startBleScan()
                }
            }

            3 -> {
                if (!((grantResults.isNotEmpty() && grantResults[0] == PackageManager.PERMISSION_GRANTED))) {
                    Toast.makeText(this, "Permiso BLUETOOTH_CONNECT denegado.", Toast.LENGTH_LONG)
                        .show()
                }
            }
        }
    }
}