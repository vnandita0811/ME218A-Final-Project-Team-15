set(DEPENDENT_MP_BIN2HEXFramework4PIC32_2026_default_hAoBUsI_ "c:/Program Files/Microchip/xc32/v6.00/bin/xc32-bin2hex.exe")
set(DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_hAoBUsI_ ${CMAKE_CURRENT_LIST_DIR}/../../../../out/Framework4PIC32_2026/production/default-production.elf)
set(DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_hAoBUsI_ ${CMAKE_CURRENT_LIST_DIR}/../../../../out/Framework4PIC32_2026/production)
set(DEPENDENT_BYPRODUCTSFramework4PIC32_2026_default_hAoBUsI_ ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_hAoBUsI_}/${sourceFileNameFramework4PIC32_2026_default_hAoBUsI_}.c)
add_custom_command(
    OUTPUT ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_hAoBUsI_}/${sourceFileNameFramework4PIC32_2026_default_hAoBUsI_}.c
    COMMAND ${DEPENDENT_MP_BIN2HEXFramework4PIC32_2026_default_hAoBUsI_} --image ${DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_hAoBUsI_} --image-generated-c ${sourceFileNameFramework4PIC32_2026_default_hAoBUsI_}.c --image-generated-h ${sourceFileNameFramework4PIC32_2026_default_hAoBUsI_}.h --image-copy-mode ${modeFramework4PIC32_2026_default_hAoBUsI_} --image-offset ${addressFramework4PIC32_2026_default_hAoBUsI_} 
    WORKING_DIRECTORY ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_hAoBUsI_}
    DEPENDS ${DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_hAoBUsI_})
add_custom_target(
    dependent_produced_source_artifactFramework4PIC32_2026_default_hAoBUsI_ 
    DEPENDS ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_hAoBUsI_}/${sourceFileNameFramework4PIC32_2026_default_hAoBUsI_}.c
    )
