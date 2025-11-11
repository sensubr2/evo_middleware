#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <stdarg.h>

#include "util.h"
#include "settings.h"

extern ccl_platform_t *gPlatformIf;

static char *convert_unixtime(uint64_t timestamp, char *str, unsigned int len);

void ccl_console_log(ccl_log_level_t level, const char* format, ...)
{
    static unsigned int logging = (unsigned int) CCL_LOG_LEVEL_DEBUG+1;
    static const struct _LogTitle {
        size_t length;
        const char *message;
    }  logTitle[5] = {
        {7,  "libccl:"},        /* CCL_LOG_LEVEL_NONE  = 0 */
        {13, "libccl:ERROR:"},  /* CCL_LOG_LEVEL_ERROR = 1 */
        {12, "libccl:WARN:"},   /* CCL_LOG_LEVEL_WARN  = 2 */
        {12, "libccl:INFO:"},   /* CCL_LOG_LEVEL_INFO  = 3 */
        {13, "libccl:DEBUG:"}   /* CCL_LOG_LEVEL_DEBUG = 4 */
    };
    uint64_t current_timestamp = 0;
    char timestamp_str[CCL_BUFSIZE] = {0};
    char buf[CCL_BUFSIZE*2] = {0};
    char log[CCL_BUFSIZE*2] = {0};
    size_t pos, len;
    va_list args;

    va_start(args, format);
#if defined(_WIN32)
    vsnprintf_s(log, sizeof(log), _TRUNCATE, format, args);
#else
    vsnprintf(log, sizeof(log), format, args);
#endif

    va_end (args);

    /* first time to see the current setting */
    if (gSettings && logging > CCL_LOG_LEVEL_DEBUG) {
        logging = gSettings->log_level;
    }

    if (logging == CCL_LOG_LEVEL_NONE) {
        return;
    }

    if (level > (ccl_log_level_t) logging) {
        return;
    }

    if (gPlatformIf->epoch_time_ms) {
        current_timestamp = gPlatformIf->epoch_time_ms();
    }

    convert_unixtime(current_timestamp, timestamp_str, CCL_BUFSIZE);

    pos = 0;
    len = logTitle[level].length;

    ccl_strncpy(buf, sizeof(buf), logTitle[level].message, logTitle[level].length);


    /* copy the timestamp string */
    pos += len;
    len = strlen(timestamp_str);
    ccl_strncpy(&buf[pos], (sizeof(buf) - pos), timestamp_str, len);

    /* copy the space string */
    pos += len;
    len = 2;
    ccl_strncpy(&buf[pos], (sizeof(buf) - pos), ": ", len);


    /* copy the log message */
    pos += len;
    len = strlen(log);
    ccl_strncpy(&buf[pos], (sizeof(buf) - pos), log, len);

    if (NULL != gPlatformIf && NULL != gPlatformIf->console_log) {
        /*console log was already NULL checked*/
        gPlatformIf->console_log(buf);
	}
}

static char *convert_unixtime(uint64_t timestamp, char *str, unsigned int len)
{
    if (timestamp > 1000) {
        int millisecond = (int) (timestamp % 1000);
        size_t size;
        struct tm ltime;
#if defined(_WIN64)
        __time64_t timestamp_second = (__time64_t) (timestamp / 1000);
        _localtime64_s(&ltime, &timestamp_second);
#elif defined(_WIN32)
        __time32_t timestamp_second = (__time32_t) (timestamp / 1000);
        _localtime32_s(&ltime, &timestamp_second);
#else
        time_t timestamp_second = (time_t) (timestamp / 1000);
        localtime_r(&timestamp_second, &ltime);
#endif
        size = strftime(str, len, "%m/%d/%y %H:%M:%S", &ltime);
        snprintf((str + size), (len - size), ".%03d", millisecond);
    } else {
        snprintf(str, len, "%d", (int) timestamp);
    }

    return str;
}

int ccl_strcasecmp (const char *s1, const char *s2)
{
    const unsigned char *p1 = (const unsigned char *) s1;
    const unsigned char *p2 = (const unsigned char *) s2;
    int c1, c2;

    if (p1 == p2) return 0;

    do {
        c1 = tolower (*p1++);
        c2 = tolower (*p2++);
        if (c1 == '\0') break;
    } while (c1 == c2);

    return c1 - c2;
}

int ccl_strncasecmp (const char *s1, const char *s2, unsigned int n)
{
    const unsigned char *p1 = (const unsigned char *) s1;
    const unsigned char *p2 = (const unsigned char *) s2;
    int c1, c2;

    if (p1 == p2 || n == 0) return 0;

    do {
        c1 = tolower (*p1++);
        c2 = tolower (*p2++);
        if (c1 == '\0' || c1 != c2) return c1 - c2;
    } while (--n > 0);

    return c1 - c2;
}

char *ccl_strncpy(char *dest, size_t size, const char *source, size_t count)
{
    char *d;
    const char *s;
    unsigned int i;

    if (dest == NULL || source == NULL || size == 0 || count == 0) return NULL;

    d = dest;
    s = source;
    i = 0;

    while (*s && i < size && i < count) {
        *d++ = *s++;
        i++;
    }

    if (i >= size) {
        /* copied to max, last character is truncated */
        dest[size-1] = 0;
    } else {
        dest[i] = 0;
    }

    return dest;
}

/**
 * Returns a copy of the given string.  If it is a NULL string, it
 * returns NULL, but if it is an empty string, it retuns an empty
 * string which needs to be freed.  On Windows, strdup() is
 * deprecated.
 */
char *ccl_strdup(const char *src)
{
    size_t len;
    char *dup, *d;
    const char *s;
    /* return null for null */
    if (src == NULL) return NULL;
    len = strlen(src);
    dup = (char *) gPlatformIf->mem_alloc(len + 1);
    /* not enough memory */
    if (dup == NULL) return NULL;
    s = src;
    d = dup;
    while (*s) *d++ = *s++;
    dup[len] = 0;
    return dup;
}

/* Private CCL base64 character table */
static const unsigned char ccl_base64_table[] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H',
                                 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
                                 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X',
                                'Y', 'Z', 'a', 'b', 'c', 'd', 'e', 'f',
                                'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n',
                                'o', 'p', 'q', 'r', 's', 't', 'u', 'v',
                                'w', 'x', 'y', 'z', '0', '1', '2', '3',
                                '4', '5', '6', '7', '8', '9', '+', '/'};

/**
 * Base64 encode which converts the input to Base64 format.
 */
int ccl_base64_encode(const unsigned char *input_msg,
                    const int input_msg_len, unsigned char *output_msg,
                    const int output_msg_max_len)
{
    int i = 0;
    int output_msg_len = 0;

    output_msg_len = 4 * ((input_msg_len + 2) / 3);

    /* Check for the output size */
    if(output_msg_max_len < output_msg_len) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "BASE64 output_msg_max_len insufficient %d", output_msg_max_len);

        return 0;
    }

    for(i = 0; i < (input_msg_len / 3); i++) {
        int input_index = i * 3;
        int output_index = i * 4;

        int index = input_msg[input_index] >> 2;
        output_msg[output_index] = ccl_base64_table[index];

        index = ((input_msg[input_index] & 0x03)<<4) | (input_msg[input_index+1]>>4);
        output_msg[output_index+1] = ccl_base64_table[index];

        index = ((input_msg[input_index+1] & 0x0F)<<2) | (input_msg[input_index+2]>>6);
        output_msg[output_index+2] = ccl_base64_table[index];

        index = (input_msg[input_index+2] & 0x3F);
        output_msg[output_index+3] = ccl_base64_table[index];
    }

    if(input_msg_len > (i*3)) {
        int output_index = i * 4;
        int input_index = i * 3;
        int index;

        output_msg[output_index]   = '=';
        output_msg[output_index+1] = '=';
        output_msg[output_index+2] = '=';
        output_msg[output_index+3] = '=';

        index = input_msg[input_index] >> 2;
        output_msg[output_index] = ccl_base64_table[index];

        index = ((input_msg[input_index++] & 0x03)<<4);
        index |= (input_index < input_msg_len) ? (input_msg[input_index]>>4) : 0;
        output_msg[output_index+1] = ccl_base64_table[index];

        if(input_index < input_msg_len) {
            index = ((input_msg[input_index++] & 0x0F)<<2);
            index |= (input_index < input_msg_len) ? (input_msg[input_index]>>6) : 0;
            output_msg[output_index+2] = ccl_base64_table[index];
        }

        if(input_index < input_msg_len) {
            index = (input_msg[input_index] & 0x3F);
            output_msg[output_index+3] = ccl_base64_table[index];
        }
    }

    return output_msg_len;
}
