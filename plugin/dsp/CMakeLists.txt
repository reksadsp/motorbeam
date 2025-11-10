if(BUILD_PLUGIN)
    add_library(dsp_lib STATIC
        afk_processor.cpp
        afk_controller.cpp
        factory.cpp
        ressources/transientTables.cpp
        ressources/oscillatorTables.cpp
        ressources/filtercoefTables.cpp
    )
    target_include_directories(dsp_lib PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include                        # Local dsp includes
    )
    target_include_directories(dsp_lib PUBLIC
        ${PROJECT_SOURCE_DIR}/vst3sdk                              # SDK root
        ${PROJECT_SOURCE_DIR}/vst3sdk/base                         # Base SDK stuff
        ${PROJECT_SOURCE_DIR}/vst3sdk/pluginterfaces               # Interfaces
        ${PROJECT_SOURCE_DIR}/vst3sdk/public.sdk                   # Public SDK
        ${PROJECT_SOURCE_DIR}/vst3sdk/public.sdk/source            # Source code
        ${PROJECT_SOURCE_DIR}/vst3sdk/public.sdk/source/vst        # VST core classes
    )
else()
    idf_component_register(
                        SRCS afk_processor.cpp
                             esp_fxobjects.cpp
                             ressources/transientTables.cpp
                             ressources/oscillatorTables.cpp
                             #ressources/filtercoefTables.cpp
                        INCLUDE_DIRS include  ${CMAKE_CURRENT_SOURCE_DIR}/include 
                        REQUIRES usb tinyusb usb_stream
                        )
endif()
