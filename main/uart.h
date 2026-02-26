#pragma once

#include <inttypes.h>

#include "driver/uart.h"

#include "esp_ble_mesh_defs.h"

esp_err_t uart_init(uint32_t buf_size);
void uart_loop(uint32_t uart_buf_size);
