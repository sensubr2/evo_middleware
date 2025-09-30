
#include "system_common.h"

#ifndef DIAL_SERVER_INTERNAL_HEADER
#define DIAL_SERVER_INTERNAL_HEADER

#define DIAL_SERVER_EV_REGISTER_DIAL_WITH_UPNP          (0x1)
#define DIAL_SERVER_EV_DEREGISTER_DIAL_WITH_UPNP        (0x2)
#define DIAL_SERVER_EV_START_DIAL_SERVER                (0x3)


char *DIAL_UTIL_UrlEncode(const char *str);

char DIAL_UTIL_ToHex (char code);

void *DIAL_Malloc(uint32_t size);

void *DIAL_Calloc(uint32_t nmemb, uint32_t size);

SYSTEM_STATUS DIAL_Free(void *ptr);

SYSTEM_STATUS DIAL_PostEventToDialThread( uint32_t event, 
               const void *payload, uint32_t payload_length);
#endif

