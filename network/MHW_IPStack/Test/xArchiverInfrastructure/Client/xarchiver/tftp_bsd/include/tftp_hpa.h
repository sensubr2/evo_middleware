#pragma once

#ifdef  __cplusplus
extern "C" {
#endif


#include "extern.h"

void set_socket(const int sock);
void set_tftp_server(const char* addr, const int port);

typedef void (progress_callback)(unsigned long bytes_sent, char* user_data);
void set_progress_callback(progress_callback cb, char* udata);

#ifdef  __cplusplus
}
#endif
