if (TARGET tinyusb_device)
    add_executable(cameraclockgen
            cameraclockgen.c
            )

    # pull in common dependencies
    target_link_libraries(cameraclockgen pico_stdlib hardware_pio)

    # enable usb output, disable uart output
    pico_enable_stdio_usb(cameraclockgen 1)
    pico_enable_stdio_uart(cameraclockgen 0)

    # create map/bin/hex/uf2 file etc.
    pico_add_extra_outputs(cameraclockgen)

    # add url via pico_set_program_url
    example_auto_set_url(cameraclockgen)
elseif(PICO_ON_DEVICE)
    message(WARNING "not building cameraclockgen because TinyUSB submodule is not initialized in the SDK")
endif()
