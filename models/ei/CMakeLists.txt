set(root "${CMAKE_CURRENT_LIST_DIR}")
set(sdk "${root}/edge-impulse-sdk")
file(GLOB_RECURSE ei_src "${sdk}/tensorflow/*.cc" "${sdk}/tensorflow/*.c" "${sdk}/dsp/*.cpp")
list(APPEND ei_src
    "${sdk}/porting/espressif/debug_log.cpp"
    "${sdk}/porting/espressif/ei_classifier_porting.cpp"
    "${root}/tflite-model/tflite_learn_1191901_5_compiled.cpp")
idf_component_register(SRCS ${ei_src} PRIV_REQUIRES esp_timer)
# Let the export detect ESP-IDF 5 from sdkconfig before selecting its FreeRTOS port.
# Keep option arguments attached when PlatformIO translates the IDF build flags.
target_compile_options(${COMPONENT_LIB} PUBLIC
    "-isystem${root}" "-isystem${sdk}" "-isystem${root}/tflite-model" "-isystem${root}/model-parameters")
target_compile_definitions(${COMPONENT_LIB} PUBLIC EIDSP_USE_ESP_DSP=0 EI_CLASSIFIER_TFLITE_ENABLE_ESP_NN=0)
target_compile_options(${COMPONENT_LIB} PUBLIC -includesdkconfig.h)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers
    -Wno-deprecated-declarations -Wno-unused-variable -Wno-unused-function -Wno-maybe-uninitialized)
