![Build](https://github.com/daniscript18/audio-stream/actions/workflows/ci.yml/badge.svg)
![License](https://img.shields.io/badge/license-MIT-green.svg)

# Audio Stream UDP

Sistema de transmisión de audio en tiempo real a través de red local (Ethernet),
con **baja latencia**, usando **UDP + Opus**, compatible con:

- 🖥️ **Servidor**: Windows 7/8/8.1/10/11 (64-bit32-bit)
- 💻 **Cliente**: Windows 7/8/8.1/10/11 (64-bit/32-bit)

Incluye aplicaciones **CLI** y **GUI (Qt 5.12)**, compiladas con **MSVC 2017**.

---

## 🚀 Características

- 🎙️ Captura de micrófono en tiempo real
- 📡 Streaming por **UDP** (latencia mínima)
- 🔊 Decodificación y reproducción en cliente
- 🎧 Compatible con **VB-Audio Virtual Cable** (micrófono virtual)
- 🧠 Codec **Opus** (usado por Discord, Zoom, WebRTC)
- 🪟 Interfaces gráficas con **Qt Widgets**
- 🧩 Builds separados **x86 / x64**
- 📦 Ejecutables `.exe` listos para distribución

---

## 🧱 Arquitectura

```

┌──────────────┐      UDP + Opus     ┌──────────────┐
│   SERVER     │  ───────────────▶   │   CLIENT     │
│ Win7 x86     │                     │ Win10 x64    │
│ Mic físico   │                     │ VB-Cable     │
│ PortAudio    │                     │ Output audio │
└──────────────┘                     └──────────────┘

```

---

## 🛠️ Tecnologías

- **C++17**
- **PortAudio** – captura y reproducción
- **Opus (libopus)** – compresión de audio
- **Qt 5.12 (Widgets)** – GUI
- **CMake**
- **vcpkg**
- **MSVC 2017**

---

## 📁 Estructura del proyecto

```

audio-stream/
├─ src/
│  ├─ common/          # Red, paquetes, utilidades
│  ├─ server/          # Servidor CLI
│  ├─ client/          # Cliente CLI
│  └─ gui/
│     ├─ common/       # Dispositivos de audio
│     ├─ server/       # GUI servidor
│     └─ client/       # GUI cliente
├─ scripts/
│  ├─ build-x64.ps1
│  ├─ build-x86.ps1
│  └─ build-all.ps1
├─ CMakeLists.txt
└─ README.md

````

---

## ⚙️ Requisitos

### Sistema
- Windows 7 (x86) o Windows 10/11 (x64)
- Visual Studio Build Tools 2017
- CMake ≥ 3.16
- PowerShell

### Dependencias
- **Qt 5.12.x (MSVC 2017 32/64-bit)**
- **vcpkg**
  - `opus`
  - `portaudio`

---

## 🧪 Compilación rápida (recomendada)

```powershell
.\scripts\build-all.ps1
````

Esto:

* Compila **x64 (cliente)**
* Compila **x86 (servidor)**
* Ejecuta `windeployqt`
* Genera `.exe` listos para usar

---

## ▶️ Uso

### Servidor

* Ejecuta `server_gui.exe`
* Selecciona micrófono
* Indica IP del cliente
* Presiona **Start**

### Cliente

* Ejecuta `client_gui.exe`
* Selecciona salida (ej. `CABLE Input`)
* Presiona **Start**

---

## 🧠 Notas técnicas

* El servidor usa frames fijos (20 ms)
* El cliente maneja decodificación dinámica
* El sistema está optimizado para LAN (<25 ms)
* No requiere TCP, ni drivers personalizados

---

## 📦 Distribución

Para cada `.exe`:

* Ejecutar `windeployqt`
* Instalar **VC++ Redistributable 2017**
* (Cliente) instalar **VB-Audio Virtual Cable**

---

## 📄 Licencia

Este proyecto está licenciado bajo la **MIT License**.
Ver archivo `LICENSE` para más detalles.

---

## 🤝 Contribuciones

Pull requests y mejoras son bienvenidas.
Este proyecto fue diseñado con enfoque educativo y práctico.

---