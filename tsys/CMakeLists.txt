include(${CMAKE_SOURCE_DIR}/cmake/FreestandingUser.cmake)

enable_language(ASM)

add_custom_target(tsys_all
    COMMENT "All freestanding .tsys apps"
)

add_tsys(echo         echo/echo.c)
add_tsys(uname        uname/uname.c)
add_tsys(cat          cat/cat.c)
add_tsys(edit         edit/edit.c)
add_tsys(lsdrv        lsdrv/lsdrv.c)
add_tsys(help         help/help.c)
add_tsys(fetch        fetch/fetch.c)
add_tsys(hello_tlibc  hello_tlibc/hello.c)
add_tsys(httpget      httpget/httpget.c)
add_tsys(tup          tup/tup.c)
add_tsys(tls_toy      tls_toy/tls_toy.c)
add_tsys(about
    ${CMAKE_SOURCE_DIR}/usr/src/about/main.c
    libluna
)
add_tsys(ls           ls/ls.c)
add_tsys(clear        clear/clear.c)
add_tsys(service      service/service.c)
add_tsys(tsysd        tsysd/tsysd.c)
add_tsys(lspci        lspci/lspci.c)
add_tsys(lsnet        lspci/lspci.c) # same source, argv[0] differs when run as lsnet
