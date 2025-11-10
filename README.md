# 🎛️ DrumBeam Build Script

This repository includes the source code for developping sound generation and processing for both **drumbeam** firmware and VST3 plugin. 
The build script **afk.sh** is designed for deploying software components for the entire audio project. It will call the ESP-IDF build system and the VST3 build system through build_embedded.sh and build_desktop.sh scripts via CMake. These scripts support operations such as compilation, bootloader flashing, MP3 sample partition creation and more.

## 🖥️ Prerequisites

Ensure you have the following installed:

- ESP-IDF v5.1 (with absolute path $HOME/esp/esp-idf)
- `spiffsgen.py` and `parttool.py` (from ESP-IDF tools)
- Build tools (`make`, `cmake`, `g++`, etc.)
- Linux environment (due to `/dev`, `lsusb`, etc.)

## 🔧 Scripts Overview

The embedded script **build_embedded.sh** automates several build and deployment tasks related to:

- **Cleaning** build directories.
- **Exporting environment variables** for ESP-IDF.
- **Building** the firmware.
- **Flashing** the firmware to the connected ESP32-S3 device.
- **Custom bootloader** image creation and flashing to the connected device.
- **MP3 sample** image generation and flashing to a partition on the connected device.

The desktop script **build_desktop.sh** automates several build and deployment tasks related to:

- **Cleaning** build directories.
- **Building Steinberg SDK** for VST3 plugins.
- **Building** the headless VST3 plugin.
- **Building** the VST3 plugin including it's GUI.
- **Installing** the VST3 plugin to the home .vst3 directory.

## 📦 Script Parameters

You can run the **afk.sh** script without any flags to perform all tasks.
Use the following flags to specify which target to build:


| Command | Description |
|------|-------------|
| `afk.sh -p` | Build the VST3 plugin only. |
| `afk.sh -f` | Build the ESP32-S3 firmware only. |
| `plugin/build.sh -c` | Clean build artifacts. |
| `plugin/build.sh -s` | Build Steinberg SDK. |
| `plugin/build.sh -v` | Build VST3 plugin headless. |
| `plugin/build.sh -g` | Build VST3 plugin with GUI. |
| `firmware/build.sh -c` | Clean build artifacts. |
| `firmware/build.sh -b` | Build firmware. |
| `firmware/build.sh -f` | Flash firmware. |
| `firmware/build.sh -u` | Flash custom bootloader. |
| `firmware/build.sh -m` | Flash MP3 samples. |

Multiple flags can be combined, e.g.:

```bash
firmware/build.sh -cbue
```

## 🚀 Getting Started

1. Clone the repository:
   ```bash
   git clone https://gitlab.com/afk_audio/development/audio-project.git
   cd audio-project
   ```

2. Initialize and update submodules:
   ```bash
   git submodule update --init --recursive
   ```

3. Build the project:
   ```bash
   ./afk.sh
   ```

4. Flash the firmware:
   ```bash
   mv firmware/build/audio-project.uf2 /media/$USER/drumbeam/
   ```

5. Test the project:
   Connect a USB-C audio converter to your drumbeam, and plug your headphones to the converter. 
   Open your DAW and load the VST3 plugin. Connect the drumbeam to your computer.
   Load your favorite preset using the webapp and enjoy playing with your sounds !