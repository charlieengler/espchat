#ifndef _MESSAGING_H_
#define _MESSAGING_H_

#include <stdio.h>
#include <inttypes.h>

#define MAX_PKT_LEN 377
#define MAX_NAME_LEN 32
#define MAX_MSG_LEN MAX_PKT_LEN - MAX_NAME_LEN - sizeof(uint16_t)

struct msg_pkt {
    char username[MAX_NAME_LEN];
    char msg[MAX_MSG_LEN];
    uint16_t msg_len;
};

esp_err_t send_msg(void (*send_cb)(struct msg_pkt *), struct msg_pkt *pkt);
esp_err_t decode_pkt(uint8_t *data, uint16_t len);

#endif
