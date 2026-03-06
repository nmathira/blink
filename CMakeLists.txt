# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(PICO_BOARD pico_w CACHE STRING "Board type")

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)



project(rfid_client C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(rfid_client
    main.c
    lib/mfrc522.c
    lib/printer.c
    # lib/flashstore.c
    lib/utils.c
    )

add_library(pico_mqtt_lib
        lib/pico_mqtt/pico_mqtt.c
    )
target_include_directories(pico_mqtt_lib PUBLIC
        lib/pico_mqtt
        ${CMAKE_CURRENT_LIST_DIR}   # <-- finds lwipopts.h
    )

target_link_libraries(pico_mqtt_lib
        pico_stdlib
        pico_cyw43_arch_lwip_poll
        pico_lwip_mqtt
    )


# pull in common dependencies
# target_link_libraries(blink pico_stdlib hardware_spi kvstore kvstore_default hardware_uart)
target_link_libraries(rfid_client
    pico_stdlib
    pico_cyw43_arch_lwip_poll
    pico_lwip_mqtt
    hardware_spi
    hardware_uart
)


# set_source_files_properties(src/kvstore.c PROPERTIES LANGUAGE C)

# if (PICO_CYW43_SUPPORTED)
#     target_link_libraries(rfid_client pico_cyw43_arch_none)
# endif()


# create map/bin/hex file etc.
pico_add_extra_outputs(rfid_client)
pico_enable_stdio_usb(rfid_client 1)

target_link_libraries(rfid_client pico_mqtt_lib)
target_include_directories(rfid_client PRIVATE ${CMAKE_CURRENT_LIST_DIR})

# add url via pico_set_program_url
# pico_enable_stdio_uart(blink 0)

# add_subdirectory(lib/pico-kvstore)
