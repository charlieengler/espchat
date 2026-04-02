#include "esp_ble_mesh_defs.h"
#include "esp_random.h"
#include "mbedtls/pkcs5.h"
#include "mbedtls/md.h"
#include "mbedtls/gcm.h"

#include "messaging.h"

#define TAG "ESPCHAT_PROV"

#define KEY_LEN 32

char *global_passphrase = NULL;

void derive_key_from_passphrase(const char *passphrase, uint8_t *key_out) {
    const char *salt = "ESPChatMeshSalt";

    mbedtls_pkcs5_pbkdf2_hmac_ext(
        MBEDTLS_MD_SHA256,
        (const unsigned char *)passphrase,
        strlen(passphrase),
        (const unsigned char *)salt,
        strlen(salt),
        10000,
        KEY_LEN,
        key_out
    );
}

int encrypt_message(uint8_t *key, uint8_t *plaintext, size_t len, uint8_t *output) {
    mbedtls_gcm_context gcm;
    mbedtls_gcm_init(&gcm);

    uint8_t iv[12];
    esp_fill_random(iv, sizeof(iv));

    mbedtls_gcm_setkey(&gcm,
        MBEDTLS_CIPHER_ID_AES,
        key,
        256);

    mbedtls_gcm_crypt_and_tag(
        &gcm,
        MBEDTLS_GCM_ENCRYPT,
        len,
        iv, sizeof(iv),
        NULL, 0,
        plaintext,
        output,
        16,
        output + len
    );

    memcpy(output + len + 16, iv, 12);

    return len + 16 + 12;
}

int decrypt_message(uint8_t *key, uint8_t *input, size_t len, uint8_t *plaintext) {
    size_t msg_len = len - 28;

    uint8_t *tag = input + msg_len;
    uint8_t *iv  = input + msg_len + 16;

    mbedtls_gcm_context gcm;
    mbedtls_gcm_init(&gcm);

    mbedtls_gcm_setkey(&gcm,
        MBEDTLS_CIPHER_ID_AES,
        key,
        256);

    return mbedtls_gcm_auth_decrypt(
        &gcm,
        msg_len,
        iv, 12,
        NULL, 0,
        tag, 16,
        input,
        plaintext
    );
}

void set_passphrase(char *passphrase, size_t len) {
    global_passphrase = malloc(len + 1);

    memcpy(global_passphrase, passphrase, len);
    global_passphrase[len] = '\0';
}

esp_err_t send_msg(void (*send_cb)(struct msg_pkt *), struct msg_pkt *pkt) {
    if(!pkt) {
        ESP_LOGE(TAG, "Message packet is NULL");

        return -1;
    }

    if (pkt->msg_len == 0 || pkt->msg_len >= MAX_MSG_LEN) {
        ESP_LOGE(TAG, "Invalid message length, must be less than %s", MAX_MSG_LEN);

        return -1;
    }

    pkt->msg[pkt->msg_len] = '\0';
    pkt->msg_len++;

    uint8_t msg_key[KEY_LEN];
    derive_key_from_passphrase(global_passphrase, msg_key);

    const size_t encrypted_msg_len = pkt->msg_len + 16 + 12;

    uint8_t *encrypted_msg = malloc(encrypted_msg_len);
    if(encrypt_message(msg_key, (uint8_t*)pkt->msg, pkt->msg_len, encrypted_msg) != encrypted_msg_len) {
        ESP_LOGE(TAG, "Failed to encrypt message, incorrect length returned");

        return -1;
    }

    memcpy(pkt->msg, encrypted_msg, encrypted_msg_len);
    pkt->msg_len = encrypted_msg_len;

    free(encrypted_msg);

    send_cb(pkt);

    pkt->msg[0] = '\0';
    pkt->msg_len = 0;

    return ESP_OK;
}

esp_err_t decode_pkt(uint8_t *data, uint16_t len) {
    struct msg_pkt *pkt = malloc(sizeof(struct msg_pkt));

    memcpy(pkt, data, sizeof(*pkt));

    uint8_t msg_key[KEY_LEN];
    derive_key_from_passphrase(global_passphrase, msg_key);

    uint8_t *decrypted_msg = malloc(pkt->msg_len);
    int res = decrypt_message(msg_key, (uint8_t*)pkt->msg, pkt->msg_len, decrypted_msg);
    if(res == MBEDTLS_ERR_GCM_BAD_INPUT) {
        ESP_LOGE(TAG, "Unable to decrypt message, bad input");
    } else if(res == MBEDTLS_ERR_GCM_AUTH_FAILED) {
        ESP_LOGE(TAG, "Unable to decrypt message, tag mismatch");
    }

    ESP_LOGW(TAG, "(%u bytes)[%s] %s", len, pkt->username, decrypted_msg);

    free(decrypted_msg);
    free(pkt);

    return ESP_OK;
}
