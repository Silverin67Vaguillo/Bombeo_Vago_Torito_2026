# 🚰 Sistema de Bombeo Vago Torito (2026)

Repositorio centralizado (monorepo) con el código fuente de los **4 nodos de control en PlatformIO** y la **aplicación móvil en Android Studio**.

---

## 📌 Estado General del Proyecto
* **Versión actual del sistema:** `v0.1-dev` (Respaldo inicial)
* **Última actualización:** Diciembre 2026
* **Estado:** 🟡 En desarrollo / Pruebas de integración

---

## 🧩 Estructura y Progreso por Módulo

| Carpeta | Plataforma / Hardware | Función Principal | Versión | Estado |
| :--- | :--- | :--- | :---: | :--- |
| `E1_MCMT_ESP32S3_PIO/` | PlatformIO (VS Code) | *Esclavo Tablero de control / Estación control y mando* | `v0.1` | 🟢  |
| `ER_MCMT_ESP32S3_PIO/` | PlatformIO (VS Code) | *Esclavo remoto Naranjo / Monitoreo y mando* | `v0.1` | 🟢  |
| `Ex_MCMT_ESP32_PIO/`   | PlatformIO (VS Code) | *Esclavos Tinacos-Cisterna / Medicion* | `v0.1` | 🟢   |
| `M_MCMT_ESP32S3_PIO/`  | PlatformIO (VS Code) | *Maestro / Administrador * | `v0.1` | 🟢  |
| `App_Android/`         | Android Studio       | Interfaz de monitoreo y control remoto | `v0.1` | 🟢   |



---

## 🔗 Compatibilidad entre Versiones
* **App Android `v0.1`** ↔️ Compatible con el protocolo de comunicación del firmware **`v0.1`** de los nodos PlatformIO.

---

## 📝 Registro de Avances (Bitácora)

### [14/12/2026] - Respaldo Inicial
* **Hecho:** Creación del repositorio centralizado en GitHub y configuración de `.gitignore` global.
* **En curso:** *(Anota aquí en qué estabas trabajando hoy antes de cerrar)*.
* **Próximos pasos:**
  * [ ] *Tarea pendiente 1 ()*
  * [ ] *Tarea pendiente 2 ()*

---