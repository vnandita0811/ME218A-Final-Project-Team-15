set(DEPENDENT_MP_BIN2HEXFramework4PIC32_2026_default_V2Rs_Ibq "c:/Program Files/Microchip/xc32/v6.00/bin/xc32-bin2hex.exe")
set(DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_V2Rs_Ibq "${CMAKE_CURRENT_LIST_DIR}/../../../../out/Framework4PIC32_2026/production/default-production.elf")
set(DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_V2Rs_Ibq "${CMAKE_CURRENT_LIST_DIR}/../../../../out/Framework4PIC32_2026/production")
set(DEPENDENT_BYPRODUCTSFramework4PIC32_2026_default_V2Rs_Ibq ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_V2Rs_Ibq}/${sourceFileNameFramework4PIC32_2026_default_V2Rs_Ibq}.c)
add_custom_command(
    OUTPUT ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_V2Rs_Ibq}/${sourceFileNameFramework4PIC32_2026_default_V2Rs_Ibq}.c
    COMMAND ${DEPENDENT_MP_BIN2HEXFramework4PIC32_2026_default_V2Rs_Ibq} --image ${DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_V2Rs_Ibq} --image-generated-c ${sourceFileNameFramework4PIC32_2026_default_V2Rs_Ibq}.c --image-generated-h ${sourceFileNameFramework4PIC32_2026_default_V2Rs_Ibq}.h --image-copy-mode ${modeFramework4PIC32_2026_default_V2Rs_Ibq} --image-offset ${addressFramework4PIC32_2026_default_V2Rs_Ibq} 
    WORKING_DIRECTORY ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_V2Rs_Ibq}
    DEPENDS ${DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_V2Rs_Ibq})
add_custom_target(
    dependent_produced_source_artifactFramework4PIC32_2026_default_V2Rs_Ibq 
    DEPENDS ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_V2Rs_Ibq}/${sourceFileNameFramework4PIC32_2026_default_V2Rs_Ibq}.c
    )
