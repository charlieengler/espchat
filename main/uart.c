#include "uart.h"


#if CONFIG_DEVICE_ROLE_PROVISIONER
#include "provisioner.h"
#define SEND_CB example_ble_mesh_send_vendor_message
#elif CONFIG_DEVICE_ROLE_NODE
#include "node.h"
#define SEND_CB node_send_vendor_message
#endif

esp_err_t uart_init(uint32_t buf_size) {
    esp_err_t err;

    QueueHandle_t uart_queue;

    err = uart_driver_install(UART_NUM_0, buf_size, buf_size, 10, &uart_queue, 0);
    if(err != ESP_OK) {
        ESP_LOGE(TAG, "uart_driver_install() failed (err %d)", err);

        return err;
    }

    return ESP_OK;
}

void uart_loop(uint32_t uart_buf_size) {
    esp_err_t err;

    char msg[uart_buf_size];
    int msg_len = 0;

    while (1) {
        char data[uart_buf_size];
        int recv_len = 0;

        err = uart_get_buffered_data_len(UART_NUM_0, (size_t*)&recv_len);
        if(err != ESP_OK) {
            ESP_LOGE(TAG, "uart_get_buffered_data_len() failed (err %d)", err);

            continue;
        }

        recv_len = uart_read_bytes(UART_NUM_0, data, recv_len, 100);
        if(msg_len + recv_len > uart_buf_size - 1) {
            send_msg(SEND_CB, msg, &msg_len);
        }

        for (int i = 0; i < recv_len; i++) {
            char c = data[i];

            // ENTER key
            if (c == '\r' || c == '\n') {
                uart_write_bytes(UART_NUM_0, "\r\n", 2);
                send_msg(SEND_CB, msg, &msg_len);
                msg_len = 0;
                continue;
            }

            // BACKSPACE (ASCII 127 or 8)
            if (c == 127 || c == 8) {
                if (msg_len > 0) {
                    msg_len--;
                    msg[msg_len] = '\0';

                    // erase character visually
                    uart_write_bytes(UART_NUM_0, "\b \b", 3);
                }
                continue;
            }

            // Normal character
            if (msg_len < uart_buf_size - 1) {
                msg[msg_len++] = c;
                msg[msg_len] = '\0';

                uart_write_bytes(UART_NUM_0, &c, 1);  // echo
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
