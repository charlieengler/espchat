#pragma once

#include <stdio.h>

int send_msg(void (*send_cb)(char *, int), char *msg, int *msg_len);
