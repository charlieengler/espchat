#include "uart.h"
#include "messaging.h"

#if CONFIG_DEVICE_ROLE_PROVISIONER
#include "provisioner.h"
#define SEND_CB example_ble_mesh_send_vendor_message
#elif CONFIG_DEVICE_ROLE_NODE
#include "node.h"
#define SEND_CB node_send_vendor_message
#endif

uint8_t username_set = 0;
uint8_t passphrase_set = 0;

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

    // TODO: Free me at some point
    struct msg_pkt *pkt = malloc(sizeof(struct msg_pkt));
    pkt->msg[0] = '\0';
    pkt->msg_len = 0;

    while (1) {
        char data[uart_buf_size];
        int recv_len = 0;

        err = uart_get_buffered_data_len(UART_NUM_0, (size_t*)&recv_len);
        if(err != ESP_OK) {
            ESP_LOGE(TAG, "uart_get_buffered_data_len() failed (err %d)", err);

            continue;
        }

        recv_len = uart_read_bytes(UART_NUM_0, data, recv_len, 100);
        if(recv_len > uart_buf_size - 1) {
            ESP_LOGE(TAG, "Message is too long for uart buffer");

            continue;
        }

        for (int i = 0; i < recv_len; i++) {
            char c = data[i];

            if(c == '\r' || c == '\n') {
                uart_write_bytes(UART_NUM_0, "\r\n", 2);
                if(!username_set) {
                    if(strlen(pkt->msg) < MAX_NAME_LEN) {
                        strncpy(pkt->username, pkt->msg, MAX_NAME_LEN);

                        username_set = 1;

                        ESP_LOGW(TAG, "Please enter your passphrase:");
                    } else {
                        ESP_LOGE(TAG, "Invalid name length, must be less than %s", MAX_NAME_LEN - 1);
                    }
                } else if(username_set && !passphrase_set) {
                    set_passphrase(pkt->msg, strlen(pkt->msg));

                    passphrase_set = 1;

                    ESP_LOGW(TAG, "Please enter your chat messages:");
                } else {
                    send_msg(SEND_CB, pkt);
                }

                pkt->msg_len = 0;
                pkt->msg[0] = '\0';

                continue;
            }

            if(c == 127 || c == 8) {
                if(pkt->msg_len > 0) {
                    pkt->msg_len--;
                    pkt->msg[pkt->msg_len] = '\0';

                    uart_write_bytes(UART_NUM_0, "\b \b", 3);
                }

                continue;
            }

            if(pkt->msg_len < MAX_MSG_LEN - 1) {
                pkt->msg[pkt->msg_len++] = c;
                pkt->msg[pkt->msg_len] = '\0';

                uart_write_bytes(UART_NUM_0, &c, 1);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
