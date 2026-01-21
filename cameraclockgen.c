/**
 * Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pll.h"
#include "hardware/clocks.h"
#include "hardware/structs/pll.h"
#include "hardware/structs/clocks.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "xvs.pio.h"
#include "xhs.pio.h"
#include <string.h>
#include <stdlib.h>

#define BUFFER_SIZE 64

// Maximum length of input command
#define MAX_COMMAND_LEN 100

#define CAM1_GENXHS 5
#define CAM1_GENXVS 4
#define CAM2_GENXHS 12
#define CAM2_GENXVS 11

#define SYS_CLOCK_KHz 74.25 * 1000 * 2

uint offset_xhs = 0;
uint offset_xvs = 0;

uint CAM1_VMAX = 0;
uint CAM1_HMAX = 0;

uint CAM2_VMAX = 0;
uint CAM2_HMAX = 0;

PIO pio = pio0;

void setClock(int port, int HMAX, int VMAX){

    if(port == 1){
        if(CAM1_VMAX == VMAX && CAM1_HMAX == HMAX) return;
        CAM1_VMAX = VMAX;
        CAM1_HMAX = HMAX;
    }
    else if(port == 2){
        if(CAM2_VMAX == VMAX && CAM2_HMAX == HMAX) return;
        CAM2_VMAX = VMAX;
        CAM2_HMAX = HMAX;
    }

    //Commit changes
    
    pio_sm_exec(pio, 0, pio_encode_jmp(offset_xhs));
    pio_sm_exec(pio, 1, pio_encode_jmp(offset_xvs));
    pio_sm_exec(pio, 2, pio_encode_jmp(offset_xhs));
    pio_sm_exec(pio, 3, pio_encode_jmp(offset_xvs));
    pio_enable_sm_mask_in_sync(pio,0x00);
    pio->txf[0] =  CAM1_HMAX * 2 - 34; //XHS
    pio->txf[1] = CAM1_VMAX;  //XVS
    pio->txf[2] = CAM2_HMAX * 2 - 34; //XHS
    pio->txf[3] = CAM2_VMAX;  //XVS
    pio_enable_sm_mask_in_sync(pio,0x0F);

    if (CAM1_VMAX == 0 && CAM1_HMAX ==0){
        gpio_put(CAM1_GENXHS, 0);
        gpio_put(CAM1_GENXVS, 0);
    }
    if (CAM2_VMAX == 0 && CAM2_HMAX ==0){
        gpio_put(CAM2_GENXHS, 0);
        gpio_put(CAM2_GENXVS, 0);
    }
}

void camera_xhs_program_init(PIO pio, uint sm, uint offset, uint pin) {
    // Initialize the GPIO pins for the PIO
    pio_gpio_init(pio, pin);
    // Set the XHS and XVS pins to be used by the state machine
    pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, true); // Set XHS pin direction
    // Configure the state machine
    pio_sm_config c = xhs_program_get_default_config(offset);
    //sm_config_set_set_pins(&c, pin, 1);
    sm_config_set_sideset_pins(&c, pin);

    sm_config_set_clkdiv(&c, 1); // Set the clock divider

    // Initialize the state machine
    pio_sm_init(pio, sm, offset, &c);
}

void camera_xvs_program_init(PIO pio, uint sm, uint offset, uint pin, uint input) {
    // Initialize the GPIO pins for the PIO
    pio_gpio_init(pio, pin);
    // Set the XHS and XVS pins to be used by the state machine
    pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, true); // Set XHS pin direction
    // Configure the state machine
    pio_sm_config c = xvs_program_get_default_config(offset);
    sm_config_set_set_pins(&c, pin, 1);
    sm_config_set_in_pins(&c, input);
    //sm_config_set_sideset_pins(&c, pin);
    hw_set_bits(&pio->input_sync_bypass, 1u << 9);
    sm_config_set_clkdiv(&c, 5); // Set the clock divider

    // Initialize the state machine
    pio_sm_init(pio, sm, offset, &c);
}

// Maximum length of input command
#define MAX_COMMAND_LEN 100

// Function to parse and execute the command
void executeCommand(char *command) {
    char cmdName[20], typeChar, cmdOptions[5];
    int port, HMAX, VMAX, type, vc;

    // Parse the command name (CmdName)
    sscanf(command, "%s", cmdName);

    if (strcmp(cmdName, "set") == 0) {
        // Parse the port and type character (set port typeChar)
        sscanf(command, "%*s %d", &port);
        // Parse HMAX and VMAX for Generate Output
        sscanf(command, "%*s %*d %d %d", &HMAX, &VMAX);

        setClock(port, HMAX, VMAX);
        printf("Port %d set to Generate Output with HMAX: %d, VMAX: %d.\n", port, HMAX, VMAX);
    } 
    else {
        // Invalid command
        printf("Unknown command. Try again.\n");
        printf("Command format: set [Camera Number] [HMAX] [VMAX]\n");
        printf("For example: set 0 550 4500\n");
    }
}




int main() {
    set_sys_clock_khz(SYS_CLOCK_KHz, true);
    stdio_init_all();

    // Initialize PIO
    uint sm = 0;
    offset_xhs = pio_add_program(pio, &xhs_program);
    offset_xvs = pio_add_program(pio, &xvs_program);

    // Configure the state machine with XHS and XVS pins
    camera_xhs_program_init(pio, 0, offset_xhs, CAM1_GENXHS);
    camera_xvs_program_init(pio, 1, offset_xvs, CAM1_GENXVS,CAM1_GENXHS);

    camera_xhs_program_init(pio, 2, offset_xhs, CAM2_GENXHS);
    camera_xvs_program_init(pio, 3, offset_xvs, CAM2_GENXVS,CAM2_GENXHS);

    setClock(1, 550, 2250);
    setClock(2, 660, 2250);

    printf("SystemClock %u kHz\n", frequency_count_khz(CLOCKS_FC0_SRC_VALUE_CLK_SYS));

    // Buffer to hold the incoming serial data
    char buffer[BUFFER_SIZE];
    int buffer_index = 0;

    // Instructions for the user
    printf("Welcome to the Camera Control CLI!\n");
    printf("Use the following commands:\n");
    printf("  set <port> [HMAX VMAX] - Configure the port \n");
    printf("  exit                           - Exit the program\n");
    printf("\nEnter command: ");

    while (true) {
        char c = getchar();  // Read a character (could be from a serial port)
        printf("%c", c);  // Echo the character back (optional)

        // Check for end of line or buffer overflow
        if (c == '\n' || c == '\r' || buffer_index >= BUFFER_SIZE - 1) {
            buffer[buffer_index] = '\0';  // Null-terminate the string
            printf("\n");
            executeCommand(buffer);
            buffer_index = 0;
        } else {
            // Add the character to the buffer
            buffer[buffer_index++] = c;
        }
    }
}
