if(NOT TSYS_DIR OR NOT ISO_BIN)
    message(FATAL_ERROR "CopyTsysToIso: TSYS_DIR and ISO_BIN required")
endif()

# APPS may be a semicolon- or space-separated list
string(REPLACE " " ";" _apps "${APPS}")

foreach(app ${_apps})
    set(src "${TSYS_DIR}/${app}")
    if(EXISTS "${src}")
        message(STATUS "  [ISO]  boot/bin/${app}")
        file(COPY "${src}" DESTINATION "${ISO_BIN}")
    else()
        message(WARNING "missing ${src} (skip)")
    endif()
endforeach()
