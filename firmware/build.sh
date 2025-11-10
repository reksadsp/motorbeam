#!/bin/bash
SERIALPORT="/dev/ttyACM0"
BUILDDIR="build"
DEVICE_DIR="/media/clemi/drumbeam/"
SAMPLES="storage.bin"

MP3=0
BOOT=0
BUILD=0
FLASH=0
MOVE=0
CLEAN=0

# Options
while getopts 'subfmc' opt
do
  case ${opt} in
  s) MP3=1;;
  u) BOOT=1;;
  b) BUILD=1;;
  f) FLASH=1;;
  m) MOVE=1;;
  c) CLEAN=1;;
  \?) echo " Invalid option - $OPTARG " >&2;;
  esac
done


# Clean the build directory
if [[ $CLEAN = 1 ]]; then
  clear && clear
  echo "Cleaning..."
  idf.py fullclean &>/dev/null 
  rm -rf "$BUILDDIR"
  echo -e "\nCleaning finished"
  sleep 1 
  clear && clear
fi

# Commands
build() {
    export BUILD_TARGET=esp32s3
    if ! idf.py build; then
        echo "Build failed with error: $?"
        exit 1
    fi
}
flash() {
    if ! idf.py -p "$SERIALPORT" flash; then
        echo "Flash failed with error: $?"
        exit 1    
    fi
}

boot() {(cd ~/afk/drumbeam_bootloader/ports/espressif && make SERIAL="$SERIALPORT" flash)}

mp3() {(python esp-idf/components/spiffs/spiffsgen.py 0x100000 samples "$SAMPLES" &>/dev/null)
          (parttool.py --port "$SERIALPORT" --esptool-erase-args "force" write_partition --partition-name=storage --input "$SAMPLES" &>/dev/null)}

# Execute requested actions in a fixed order so combined flags run sequentially
ACTIONS_SELECTED=$((MP3 + BOOT + BUILD + FLASH + MOVE))
if [[ $ACTIONS_SELECTED -gt 0 ]]; then
  # 1) Bootloader
  if [[ $BOOT = 1 ]]; then
    clear && clear
    echo "Flashing Bootloader."
    boot
    echo -e "\nFlashing bootloader finished"
  fi

  # 2) Build firmware
  if [[ $BUILD = 1 ]]; then
    echo "Building Firmware."
    build
    echo -e "\nBuild finished"
  fi

  # 3) Flash application firmware
  if [[ $FLASH = 1 ]]; then
    clear && clear
    echo "Flashing Firmware."
    flash
    echo -e "\nFlashing firmware finished"
  fi

  # 4) Create and flash the MP3 partition image
  if [[ $MP3 = 1 ]]; then
    clear && clear
    echo "Loading Samples."
    mp3
    echo -e "\nLoading finished"
  fi

  # 5) Move the UF2 artifact to the mounted mass storage
  if [[ $MOVE = 1 ]]; then
    clear && clear
    echo "Moving Firmware."
    if [[ ! -f "$BUILDDIR/combined.uf2" ]]; then
      echo "Error: $BUILDDIR/combined.uf2 not found. Did the build produce a UF2?"
      exit 1
    fi
    if [[ ! -d "$DEVICE_DIR" ]]; then
      echo "Error: Device directory $DEVICE_DIR not found/mounted."
      exit 1
    fi
    mv "$BUILDDIR/combined.uf2" "$DEVICE_DIR"
    echo -e "\nMoving finished"
  fi

  exit 0
fi
