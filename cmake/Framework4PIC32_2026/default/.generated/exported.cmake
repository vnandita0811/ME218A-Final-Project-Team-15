set(DEPENDENT_MP_BIN2HEXFramework4PIC32_2026_default_whEL648Y "c:/Program Files/Microchip/xc32/v6.00/bin/xc32-bin2hex.exe")
set(DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_whEL648Y "${CMAKE_CURRENT_LIST_DIR}/../../../../out/Framework4PIC32_2026/default.elf")
set(DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_whEL648Y "${CMAKE_CURRENT_LIST_DIR}/../../../../out/Framework4PIC32_2026")
set(DEPENDENT_BYPRODUCTSFramework4PIC32_2026_default_whEL648Y ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_whEL648Y}/${sourceFileNameFramework4PIC32_2026_default_whEL648Y}.c)
add_custom_command(
    OUTPUT ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_whEL648Y}/${sourceFileNameFramework4PIC32_2026_default_whEL648Y}.c
    COMMAND ${DEPENDENT_MP_BIN2HEXFramework4PIC32_2026_default_whEL648Y} --image ${DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_whEL648Y} --image-generated-c ${sourceFileNameFramework4PIC32_2026_default_whEL648Y}.c --image-generated-h ${sourceFileNameFramework4PIC32_2026_default_whEL648Y}.h --image-copy-mode ${modeFramework4PIC32_2026_default_whEL648Y} --image-offset ${addressFramework4PIC32_2026_default_whEL648Y} 
    WORKING_DIRECTORY ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_whEL648Y}
    DEPENDS ${DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_whEL648Y})
add_custom_target(
    dependent_produced_source_artifactFramework4PIC32_2026_default_whEL648Y 
    DEPENDS ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_whEL648Y}/${sourceFileNameFramework4PIC32_2026_default_whEL648Y}.c
    )
