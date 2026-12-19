idf_component_register(SRCS "main.c" "coil.c" "scene.c" "star_font.c"
    INCLUDE_DIRS "." REQUIRES bsp esp_timer esp_hw_support nvs_flash)
if("$ENV{STAR_COIL_LANGUAGE}" STREQUAL "en")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE STAR_COIL_EN=1)
endif()
