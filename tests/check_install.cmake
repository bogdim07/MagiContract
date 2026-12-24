# Instalarea trebuie să pună executabilul, fișierul .desktop și, dacă există, pictograma.
# Variabile: BUILD_DIR (folderul de build), PREFIX (unde se instalează), HAS_ICON (ON sau OFF).
execute_process(COMMAND ${CMAKE_COMMAND} --install ${BUILD_DIR} --prefix ${PREFIX}
                RESULT_VARIABLE result
                OUTPUT_QUIET
                ERROR_VARIABLE err)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "cmake --install a eșuat: ${err}")
endif()
foreach(file IN ITEMS bin/MagicContract share/applications/magicontract.desktop)
    if(NOT EXISTS "${PREFIX}/${file}")
        message(FATAL_ERROR "Lipsește ${file} după instalare.")
    endif()
endforeach()
if(HAS_ICON AND NOT EXISTS "${PREFIX}/share/icons/hicolor/256x256/apps/magicontract.png")
    message(FATAL_ERROR "Lipsește pictograma după instalare.")
endif()
