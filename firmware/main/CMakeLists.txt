# See the build system documentation in IDF programming guide
# for more information about component CMakeLists.txt files.

idf_component_register(
    SRCS                main.cpp
                        message_handling.cpp

    INCLUDE_DIRS       	"../components/interface/include" 
                        "../components/network/include" 
                        "../components/userinterface/include"
                        "../components/hardware/include"
                        "../components/midi/include"
                        "../components/audio/include"
                        "../config"

    					 # optional, add here public include directories
    PRIV_INCLUDE_DIRS     # optional, add here private include directories
    REQUIRES             	# optional, list the public requirements (component names)
    PRIV_REQUIRES          	 # optional, list the public requirements (component names)
 )

target_compile_options(${COMPONENT_LIB} PRIVATE -std=c++20)

#spiffs_create_partition_image(storage ../samples FLASH_IN_PROJECT DEPENDS post_build_binary)

### Webapp

set(WEBAPP_DIR ${CMAKE_CURRENT_LIST_DIR}/../webapp)
set(WEBAPP_REACT_DIR ${WEBAPP_DIR}/webapp-2.0)
set(WEBAPP_REACT_BUILD_DIR ${WEBAPP_REACT_DIR}/dist)

# Build react app
ExternalProject_Add(frontend_project
  SOURCE_DIR ${WEBAPP_REACT_DIR}
  DOWNLOAD_COMMAND ""
  CONFIGURE_COMMAND bun install
  BUILD_COMMAND bun run build:prod
  BUILD_IN_SOURCE true
  INSTALL_COMMAND ""
  BUILD_BYPRODUCTS ${WEBAPP_REACT_BUILD_DIR}
)

# Create a SPIFFS image with frontend files
spiffs_create_partition_image(storage ${WEBAPP_REACT_BUILD_DIR} FLASH_IN_PROJECT DEPENDS frontend_project)

### Flatbuffers
set(FLATBUFFERS_SUBMODULE_PATH ${WEBAPP_DIR}/flatbuffers-compiler)
set(FLATBUFFERS_FLATC_EXECUTABLE ${WEBAPP_DIR}/build-flatc/flatc)
set(FLATBUFFERS_MESSAGE_DEFS ${WEBAPP_DIR}/message-definitions/all.fbs)

# Make core flatbuffer headers available PUBLICly, so components depending on main can find them
target_include_directories(${COMPONENT_LIB} PUBLIC "${FLATBUFFERS_SUBMODULE_PATH}/include")

# Compile flat buffer definitions to cpp headers
set(COMPILED_FLATBUFFER_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/flat)
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${FLATBUFFERS_SUBMODULE_PATH}/CMake)
include(BuildFlatBuffers)
build_flatbuffers(${FLATBUFFERS_MESSAGE_DEFS} "" flatbuffer_messages_utils "" ${COMPILED_FLATBUFFER_OUTPUT_DIR} "" "")

# Create library with generated flatbuffer headers
add_library(flatbuffer_messages INTERFACE)
add_dependencies(flatbuffer_messages flatbuffer_messages_utils)
target_include_directories(flatbuffer_messages INTERFACE ${COMPILED_FLATBUFFER_OUTPUT_DIR})

add_dependencies(flatbuffer_messages_utils frontend_project)

# Link the main component library against the flatbuffer_messages interface library
# This ensures the include directories from flatbuffer_messages are used by COMPONENT_LIB
# Use PUBLIC linkage so that components depending on main (like userinterface) also get the include path.
target_link_libraries(${COMPONENT_LIB} PUBLIC flatbuffer_messages)
