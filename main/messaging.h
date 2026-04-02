#ifndef _MESSAGING_H_
#define _MESSAGING_H_

#include <stdio.h>
#include <inttypes.h>

#define MAX_PKT_LEN (380 - 3)
#define MAX_NAME_LEN 32
// Subtracting 12 and 16 for the encrypted message size
#define MAX_MSG_LEN (MAX_PKT_LEN - MAX_NAME_LEN - sizeof(uint16_t) - 16 - 12)

struct msg_pkt {
    char username[MAX_NAME_LEN];
    char msg[MAX_MSG_LEN];
    uint16_t msg_len;
};

void set_passphrase(char *passphrase, size_t len);
esp_err_t send_msg(void (*send_cb)(struct msg_pkt *), struct msg_pkt *pkt);
esp_err_t decode_pkt(uint8_t *data, uint16_t len);

#endif
