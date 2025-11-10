#!/bin/bash
export QT_QPA_PLATFORM=xcb
BUILDDIR="build"
VSTDIR=~/.vst3
VST=0
GUI=0
SDK=0
CLEAN=0
# Options
while getopts 'vgsc' opt
do
  case ${opt} in
  v) VST=1;;
  g) GUI=1;;
  s) SDK=1;;
  c) CLEAN=1;;
  \?) echo " Invalid option - $OPTARG " >&2;;
  esac
done

# Clean the build directory
if [[ $CLEAN = 1 ]]; then
  clear && clear
  echo "Cleaning..."
  rm -rf "$BUILDDIR"
  rm -rf "$VSTDIR/afk.vst3"
  echo -e "\nCleaning finished"
  sleep 1
  clear && clear
fi

# Commands
buildsdk() {
    echo "=== Building VST3 SDK ==="
    echo "Creating build directory: $BUILDDIR/vst3"
    mkdir -p "$BUILDDIR"
    chmod 755 "$BUILDDIR"
    echo "=== CMake Configuration ==="
    echo "Options:"
    echo "-DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=ON"
    echo "-DSMTG_ENABLE_VST3_HOSTING_EXAMPLES=ON"
    echo "-DSMTG_RUN_VST_VALIDATOR=OFF"
    echo "-DSMTG_ENABLE_VSTGUI_SUPPORT=ON"
    echo "-DBUILD_PLUGIN=OFF"
    
    echo "=== Running CMake ==="
    cmake -B "$BUILDDIR"\
        -DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF \
        -DSMTG_ENABLE_VST3_HOSTING_EXAMPLES=OFF \
        -DSMTG_ENABLE_VSTGUI_SUPPORT=ON \
        -DSMTG_RUN_VST_VALIDATOR=OFF \
        -DBUILD_PLUGIN=OFF \
    
    echo "=== Running make with verbose output ==="
    make -C "$BUILDDIR" VERBOSE=1
}

buildvst() {
    echo "=== Building VST3 plugin (no GUI) ==="
    echo "Creating build directory: $BUILDDIR"
    mkdir -p "$BUILDDIR"
    chmod 755 "$BUILDDIR"
    echo "=== CMake Configuration ==="
    echo "Options:"
    echo "-DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF"
    echo "-DSMTG_ENABLE_VST3_HOSTING_EXAMPLES=OFF"
    echo "-DSMTG_ENABLE_VSTGUI_SUPPORT=OFF"
    echo "-DBUILD_PLUGIN=ON"
    echo "-DUSE_IMGUI=OFF"
    
    echo "=== Running CMake ==="
    cmake -B "$BUILDDIR"\
        -DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF \
        -DSMTG_ENABLE_VST3_HOSTING_EXAMPLES=OFF \
        -DSMTG_ENABLE_VSTGUI_SUPPORT=OFF \
        -DBUILD_PLUGIN=ON \
        -DUSE_IMGUI=OFF
    
    echo "=== Running make with verbose output ==="
    make -C "$BUILDDIR" VERBOSE=1
    
    echo "=== Copying plugin to user directory ==="
    mkdir -p "$VSTDIR"
    cp -r "$BUILDDIR"/afk.vst3 "$VSTDIR" 
}

buildvstandgui() {
    echo "=== Building VST3 plugin with GUI ==="
    echo "Creating build directory: $BUILDDIR"
    mkdir -p "$BUILDDIR"
    chmod 755 "$BUILDDIR"
    echo "=== CMake Configuration ==="
    echo "Options:"
    echo "-DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF"
    echo "-DSMTG_ENABLE_VST3_HOSTING_EXAMPLES=OFF"
    echo "-DUSE_IMGUI=ON"
    echo "-DSDL3_DIR=/usr/local"
    echo "-DOpenGL3_DIR=/usr"
    
    echo "=== Running CMake ==="
    cmake -B "$BUILDDIR"\
        -DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF \
        -DSMTG_ENABLE_VST3_HOSTING_EXAMPLES=OFF \
        -DBUILD_PLUGIN=ON \
        -DUSE_IMGUI=ON \
        -DSDL3_DIR=/usr/local \
        -DOpenGL3_DIR=/usr
    
    echo "=== Running make with verbose output ==="
    make -C "$BUILDDIR" VERBOSE=1
    
    echo "=== Copying plugin to user directory ==="
    mkdir -p "$VSTDIR"
    cp -r "$BUILDDIR"/afk.vst3 "$VSTDIR"
}
# Build vst3sdk 
if [[ $SDK = 1 ]]; then
  clear && clear
  echo "Building VST3 SDK."
  buildsdk &
  echo -e "\nBuild finished"
fi
# Build plugin no-gui 
if [[ $VST = 1 ]]; then
  clear && clear
  echo "Building VST3"
  buildvst &
  echo -e "\nBuild finished."
fi
# Build plugin entirely
if [[ $GUI = 1 ]]; then
  clear && clear
  echo "Building VST3 with GUI".
  buildvstandgui &
  echo -e "\nBuild finished"
fi

