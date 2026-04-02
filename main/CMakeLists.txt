idf_component_register(
    SRCS "ble_mesh_init.c" "ble_mesh_nvs.c" "main.c" "messaging.c" "node.c" "provisioner.c" "uart.c"
    INCLUDE_DIRS "."
    REQUIRES bt nvs_flash esp_driver_uart mbedtls
)
