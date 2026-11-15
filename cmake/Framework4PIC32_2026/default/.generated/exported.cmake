set(DEPENDENT_MP_BIN2HEXFramework4PIC32_2026_default_V_SnXGSV "c:/Program Files/Microchip/xc32/v6.00/bin/xc32-bin2hex.exe")
set(DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_V_SnXGSV ${CMAKE_CURRENT_LIST_DIR}/../../../../out/Framework4PIC32_2026/default.elf)
set(DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_V_SnXGSV ${CMAKE_CURRENT_LIST_DIR}/../../../../out/Framework4PIC32_2026)
set(DEPENDENT_BYPRODUCTSFramework4PIC32_2026_default_V_SnXGSV ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_V_SnXGSV}/${sourceFileNameFramework4PIC32_2026_default_V_SnXGSV}.c)
add_custom_command(
    OUTPUT ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_V_SnXGSV}/${sourceFileNameFramework4PIC32_2026_default_V_SnXGSV}.c
    COMMAND ${DEPENDENT_MP_BIN2HEXFramework4PIC32_2026_default_V_SnXGSV} --image ${DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_V_SnXGSV} --image-generated-c ${sourceFileNameFramework4PIC32_2026_default_V_SnXGSV}.c --image-generated-h ${sourceFileNameFramework4PIC32_2026_default_V_SnXGSV}.h --image-copy-mode ${modeFramework4PIC32_2026_default_V_SnXGSV} --image-offset ${addressFramework4PIC32_2026_default_V_SnXGSV} 
    WORKING_DIRECTORY ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_V_SnXGSV}
    DEPENDS ${DEPENDENT_DEPENDENT_TARGET_ELFFramework4PIC32_2026_default_V_SnXGSV})
add_custom_target(
    dependent_produced_source_artifactFramework4PIC32_2026_default_V_SnXGSV 
    DEPENDS ${DEPENDENT_TARGET_DIRFramework4PIC32_2026_default_V_SnXGSV}/${sourceFileNameFramework4PIC32_2026_default_V_SnXGSV}.c
    )
