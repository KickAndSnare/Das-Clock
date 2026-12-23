idf_component_register(SRCS "main.c" "zh.c" "display_fonts.c" INCLUDE_DIRS "." REQUIRES bsp bt esp_timer nvs_flash)

if(DAS_DEFAULT_EN)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DAS_DEFAULT_EN=1)
endif()
