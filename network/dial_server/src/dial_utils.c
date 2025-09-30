#include <stdio.h>

#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#include <sys/ipc.h>
#include <sys/shm.h>

/* General includes */
#include "type.h"
/*HDI includes*/
#include "hditype.h"
#include "hdievent.h"

#include "dial_server.h"
#include "dial_int.h"
#include "dial_debug.h"

/* Returns a url-encoded version of str */
/* IMPORTANT: be sure to free() the returned string after use */
char *DIAL_UTIL_UrlEncode(const char *str) {
    const char *pstr;
    char *buf, *pbuf;
    pstr = str;
    buf = DIAL_Malloc(strlen(str) * 3 + 1);
    pbuf = buf;
    if( buf )
    {
        while (*pstr) {
            if (isalnum(*pstr) || *pstr == '-' || *pstr == '_' || *pstr == '.' || *pstr == '~')
                *pbuf++ = *pstr;
            else if (*pstr == ' ')
                *pbuf++ = '+';
            else
                *pbuf++ = '%', *pbuf++ = DIAL_UTIL_ToHex(*pstr >> 4), *pbuf++ = DIAL_UTIL_ToHex(*pstr & 15);
            pstr++;
        }
        *pbuf = '\0';
    }
    return buf;
}

/* Converts an integer value to its hex character*/
char DIAL_UTIL_ToHex (char code) 
{
    static char hex[] = "0123456789abcdef";
    return hex[code & 15];
}


