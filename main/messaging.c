#include "esp_ble_mesh_defs.h"

#include "messaging.h"

#define TAG "ESPCHAT_PROV"

int send_msg(void (*send_cb)(char *, int), char *msg, int *msg_len) {
    if (!msg || *msg_len == 0 || *msg_len > 380) {
        ESP_LOGE(TAG, "Invalid message length");

        return -1;
    }

    send_cb(msg, *msg_len);

    msg[0] = '\0';
    *msg_len = 0;

    return ESP_OK;
}
