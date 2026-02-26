#include "esp_ble_mesh_defs.h"

#include "messaging.h"

#define TAG "ESPCHAT_PROV"

esp_err_t send_msg(void (*send_cb)(struct msg_pkt *), struct msg_pkt *pkt) {
    if(!pkt) {
        ESP_LOGE(TAG, "Message packet is NULL");

        return -1;
    }

    if (pkt->msg_len == 0 || pkt->msg_len > MAX_MSG_LEN) {
        ESP_LOGE(TAG, "Invalid message length");

        return -1;
    }

    send_cb(pkt);

    pkt->msg[0] = '\0';
    pkt->msg_len = 0;

    return ESP_OK;
}

esp_err_t decode_pkt(uint8_t *data, uint16_t len) {
    struct msg_pkt *pkt = malloc(sizeof(struct msg_pkt));

    strncpy(pkt->username, (char*)data, MAX_NAME_LEN);
    strncpy(pkt->msg, (char*)(data + MAX_NAME_LEN), MAX_MSG_LEN);
    memcpy(&pkt->msg_len, (char*)(data + MAX_NAME_LEN + MAX_MSG_LEN), sizeof(uint16_t));

    printf("\n");
    ESP_LOGI(TAG, "(%u bytes)[%s]:  %s", len, pkt->username, pkt->msg);
    printf("\n");

    free(pkt);

    return ESP_OK;
}
