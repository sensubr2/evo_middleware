/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     :
*  File Name            : mdm_mock_mhcore.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file has stubs & Mock for Core related queries.
*
*******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>
#include <semaphore.h>
#include <pthread.h>

#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "ucos.h"

typedef unsigned long XCONNECTION;

/*! \brief Xconnection types */
typedef enum
{
    /* Basic xconnection types, to be opened through the PSC */
    XCONNTYPE_LIVE_VIEWING,
    XCONNTYPE_LIVE_PAUSE_RECORD,
    XCONNTYPE_SCHEDULED_RECORD,
    XCONNTYPE_PLAYBACK,
    /* xconnection used to keep tables updated when no other running with
    a frontend involved. opened automatically by the core when it is necessary */
    XCONNTYPE_NULL_CONSUMER,
    /* xconnection opened when application wants to check LNB-Cable-Tuner
    phisical connection with APIStartTuningMonitoring */
    XCONNTYPE_TUNING_MONITORING,
    XCONNTYPE_VOD_PLAYBACK,
    XCONNTYPE_SERVICE_GROUP_DISCOVERY,   /* Service Group Discovery*/
    XCONNTYPE_NETWORK_FILE_PLAYBACK     /* HTTP Streaming Player */
} XCONNTYPE;

typedef enum _XCONNSTATE
{
    XCONN_STATE_START,         /*!< 0. Not to be used by client, It's
                                   only to validate the user input. */
    XCONN_STATE_CREATED,       /*!< 1. Media connection created. */
    XCONN_STATE_OPENED,        /*!< 2. Media connection opened. */
    XCONN_STATE_PREPARED,      /*!< 3. Media connection prepared. */
    XCONN_STATE_RUNNING,       /*!< 4. Media connection enters running state. */
    XCONN_STATE_STOPPED,       /*!< 5. Media connection stopped. */
    XCONN_STATE_FREED,         /*!< 6. Media connection freed. */
    XCONN_STATE_CLOSED,        /*!< 7. Media connection closed. */
    XCONN_STATE_SERVICE_START, /*!< 8. Media connection service start. */
    XCONN_STATE_SERVICE_STOP,  /*!< 9. Media connection service stop.  */
    XCONN_STATE_END            /*!< 10. Not to be used by client, It's
                                    only to validate the user input. */
} XCONNSTATE;


LONG Coresnprintf(char *s, size_t n, const char *format, ...);
LONG Corevsnprintf(char *s, size_t n, const char *format, va_list ap);
USHORT Corestrnlen(const char *s, int count);


#ifdef ISDIGIT
#undef ISDIGIT
#endif
#define ISDIGIT(c) (((c) >= '0') && ((c) <= '9'))

#define BREAK_EVEN_POINT ((size_t)6)

#define FAST_MEMCPY(d,s,n) \
    do { register size_t nn = (size_t)(n); \
        if (nn >= BREAK_EVEN_POINT) { memcpy((d), (s), nn); } \
        else if (nn >(size_t) 0) {\
            register char *dd; register const char *ss; \
            for ((ss=(s)), (dd=(d)); nn>(size_t)0; nn--) { *(dd++) = *(ss++); } } else { /*Nothing to do */ } } while(0)

#define FAST_MEMSET(d,c,n) \
    do { register size_t nn = (size_t)(n); \
        if (nn >= BREAK_EVEN_POINT) { memset((d), (int)(c), nn); } \
        else if (nn > (size_t)0) {\
            register char *dd; register const int cc=(int)(c); \
            for (dd=(d); nn>(size_t)0; nn--) { *(dd++) = cc;} } else {/*Nothing to do */} } while(0)

#define MIN(a,b) (((a)<(b))?(a):(b))

/**********************/
/* Exported functions */
/**********************/

/*lint -save -e960 */
/*******************************************************************************
 *
 *  Function Name : Coresnprintf
 *  Description   : Copy the given string to alocated buffer
 *
 *  Parameters    : char *s      -> text to be copied
 *                : size_t n     -> max length of the buffer
 *                : const char *format, ...    -> variable number of arguments
 *
 *  Changes       : char *s
 *  Returns       : number of characters copied to the buffer
 *
 ******************************************************************************/
LONG Coresnprintf(char *s, size_t n, const char *format, ...)
    /*lint -restore */
{
    va_list         args;
    int             ret;

    va_start(args, format);
    ret = Corevsnprintf(s, n, format, args);
    va_end(args);
    return ret;
}

/*******************************************************************************
 *
 *  Function Name : Corevsnprintf
 *  Description   : Copy the given string to alocated buffer
 *
 *  Parameters    : char *s      -> text to be copied
 *                : size_t n     -> max length of the buffer
 *                : const char *format   -> variable pointer to the input string
 *                : va_list args  ->pointer to the list of arguments
 *
 *  Changes       : char *s
 *  Returns       : number of characters copied to the buffer
 *
 ******************************************************************************/
LONG Corevsnprintf(char *s, size_t max_len, const char *format, va_list args)
{
    size_t          str_len = (size_t) 0;
    const char     *p = format;

    if (!p) {
        p = "";
    }
    while (*p) {
        if (*p != '%') {
            const char     *q = strchr(p + 1, '%');
            size_t          n = !q ? Corestrnlen(p, max_len) : ((size_t) q - (size_t) p);
            if (str_len < max_len) {
                size_t          avail = max_len - str_len;
                FAST_MEMCPY(s + str_len, p, MIN(n, avail));
            }
            p += n;
            str_len += n;
        } else {
            size_t          min_field_width = (size_t) 0;
            size_t          precision = (size_t) 0;
            int             zero_padding = 0;
            int             precision_specified = 0;
            int             justify_left = 0;
            int             alternate_form = 0;
            int             force_sign = 0;
            int             space_for_positive = 1;
            char            length_modifier = '\0';
            char            tmp[32];
            const char     *str_arg;
            size_t          str_arg_len;
            unsigned char   uchar_arg;
            size_t          number_of_zeros_to_pad = (size_t) 0;
            size_t          zero_padding_insertion_ind = (size_t) 0;
            char            format_spec = '\0';

            str_arg = NULL;
            p++;
            while ((*p == '0') || (*p == '-') || (*p == '+') || (*p == ' ') || (*p == '#') || (*p == '\'')) {
                switch (*p) {
                case '0':
                    zero_padding = 1;
                    break;
                case '-':
                    justify_left = 1;
                    break;
                case '+':
                    force_sign = 1;
                    space_for_positive = 0;
                    break;
                case ' ':
                    force_sign = 1;
                    break;
                case '#':
                    alternate_form = 1;
                    break;
                case '\'':
                    break;
                default:
                    break;
                }
                p++;
            }

            if (*p == '*') {
                int             j;
                p++;
                /*lint -save -e* */
                j = va_arg(args, int);
                /*lint -restore */
                if (j >= 0) {
                    min_field_width = (size_t) j;
                } else {
                    min_field_width = (size_t) - j;
                    justify_left = 1;
                }
            } else if (ISDIGIT((int) (*p))) {
                unsigned int    uj = (unsigned int) *(p++) - (unsigned int) '0';
                while (ISDIGIT((int) (*p))) {
                    uj = ((10u * uj) + (unsigned int) *(p++)) - (unsigned int) '0';
                }
                min_field_width = (size_t) uj;
            } else {
                /* Nothing to do here */
            }

            if (*p == '.') {
                p++;
                precision_specified = 1;
                if (*p == '*') {
                    /*lint -save -e* */
                    int             j = va_arg(args, int);
                    /*lint -restore */
                    p++;
                    if (j >= 0) {
                        precision = (size_t) j;
                    } else {
                        precision_specified = 0;
                        precision = (size_t) 0;
                    }
                } else if (ISDIGIT((int) (*p))) {
                    unsigned int    uj = (unsigned int) (*p++ - '0');
                    while (ISDIGIT((int) (*p))) {
                        uj = (10u * uj) + (unsigned int) (*p++ - '0');
                    }
                    precision = (size_t) uj;
                } else {
                }
            }
            if ((*p == 'h') || (*p == 'l')) {
                length_modifier = *p;
                p++;
                if ((length_modifier == 'l') && (*p == 'l')) {
                    p++;
                }
            }
            format_spec = *p;
            switch (format_spec) {
            case 'i':
                format_spec = 'd';
                break;
            case 'D':
                format_spec = 'd';
                length_modifier = 'l';
                break;
            case 'U':
                format_spec = 'u';
                length_modifier = 'l';
                break;
            case 'O':
                format_spec = 'o';
                length_modifier = 'l';
                break;
            default:
                break;
            }
            switch (format_spec) {
            case '%':
            case 'c':
            case 's':
                length_modifier = '\0';
                str_arg_len = (size_t) 1;
                switch (format_spec) {
                case '%':
                    str_arg = p;
                    break;
                case 'c':{
                    /*lint -save -e* */
                    int             j = va_arg(args, int);
                    /*lint -restore */
                    uchar_arg = (unsigned char) j;
                    str_arg = (const char *) &uchar_arg;
                    break;
                }
                case 's':
                    /*lint -save -e* */
                    str_arg = va_arg(args, const char *);
                    /*lint -restore */
                    if (!str_arg) {
                        str_arg_len = (size_t) 0;
                    } else if (!precision_specified) {
                        str_arg_len = Corestrnlen(str_arg, max_len);
                    } else if (precision == (size_t) 0) {
                        str_arg_len = (size_t) 0;
                    } else {
                        const char     *q = memchr(str_arg, '\0', MIN(precision, 0x7fffffff));
                        str_arg_len = !q ? (size_t) precision : ((size_t) q - (size_t) str_arg);
                    }
                    break;
                default:
                    break;
                }
                break;
            case 'd':
            case 'u':
            case 'o':
            case 'x':
            case 'X':
            case 'p':{
                int             arg_sign = 0;
                int             int_arg = 0;
                unsigned int    uint_arg = 0u;
                long int        long_arg = 0L;
                unsigned long int ulong_arg = 0uL;
                void           *ptr_arg = NULL;
                if (format_spec == 'p') {
                    length_modifier = '\0';
                    /*lint -save -e* */
                    ptr_arg = va_arg(args, void *);
                    /*lint -restore */
                    if (ptr_arg != NULL) {
                        arg_sign = 1;
                    }
                } else if (format_spec == 'd') {
                    switch (length_modifier) {
                    case '\0':
                    case 'h':
                        /*lint -save -e* */
                        int_arg = va_arg(args, int);
                        /*lint -restore */
                        if (int_arg > 0) {
                            arg_sign = 1;
                        } else if (int_arg < 0) {
                            arg_sign = -1;
                        } else {
                            /* Nothing to do */
                        }
                        break;
                    case 'l':
                        /*lint -save -e* */
                        long_arg = va_arg(args, long int);
                        /*lint -restore */
                        if (long_arg > 0) {
                            arg_sign = 1;
                        } else if (long_arg < 0) {
                            arg_sign = -1;
                        } else {
                            /* Nothing to do */
                        }
                        break;
                    default:
                        break;
                    }
                } else {
                    switch (length_modifier) {
                    case '\0':
                    case 'h':
                        /*lint -save -e* */
                        uint_arg = va_arg(args, unsigned int);
                        /*lint -restore */
                        if (uint_arg) {
                            arg_sign = 1;
                        }
                        break;
                    case 'l':
                        /*lint -save -e* */
                        ulong_arg = va_arg(args, unsigned long int);
                        /*lint -restore */
                        if (ulong_arg) {
                            arg_sign = 1;
                        }
                        break;
                    default:
                        break;
                    }
                }
                str_arg = tmp;
                str_arg_len = (size_t) 0;
                if (format_spec == 'd') {
                    if (force_sign && (arg_sign >= 0)) {
                        tmp[str_arg_len++] = space_for_positive ? ' ' : '+';
                    }
                } else if (alternate_form) {
                    if ((arg_sign != 0) && ((format_spec == 'x') || (format_spec == 'X'))) {
                        tmp[str_arg_len++] = '0';
                        tmp[str_arg_len++] = format_spec;
                    }
                } else {
                    /* Nothing to do */
                }
                zero_padding_insertion_ind = str_arg_len;
                if (!precision_specified) {
                    precision = 1u;
                }
                if ((precision == 0u) && (arg_sign == 0)) {
                } else {
                    char            f[5];
                    int             f_l = 0;
                    f[f_l++] = '%';
                    if (!length_modifier) {
                    } else if (length_modifier == '2') {
                        f[f_l++] = 'l';
                        f[f_l++] = 'l';
                    } else {
                        f[f_l++] = length_modifier;
                    }
                    f[f_l++] = format_spec;
                    f[f_l++] = '\0';
                    if (format_spec == 'p') {
                        str_arg_len += (size_t) sprintf(tmp + str_arg_len, f, ptr_arg);
                    } else if (format_spec == 'd') {
                        switch (length_modifier) {
                        case '\0':
                        case 'h':
                            str_arg_len += (size_t) sprintf(tmp + str_arg_len, f, int_arg);
                            break;
                        case 'l':
                            str_arg_len += (size_t) sprintf(tmp + str_arg_len, f, long_arg);
                            break;
                        default:
                            break;
                        }
                    } else {
                        switch (length_modifier) {
                        case '\0':
                        case 'h':
                            str_arg_len += (size_t) sprintf(tmp + str_arg_len, f, uint_arg);
                            break;
                        case 'l':
                            str_arg_len += (size_t) sprintf(tmp + str_arg_len, f, ulong_arg);
                            break;
                        default:
                            break;
                        }
                    }
                    if ((zero_padding_insertion_ind < str_arg_len) && (tmp[zero_padding_insertion_ind] == '-')) {
                        zero_padding_insertion_ind++;
                    }
                    if (((zero_padding_insertion_ind + 1) < str_arg_len) && (tmp[zero_padding_insertion_ind] == '0') && ((tmp[zero_padding_insertion_ind + 1] == 'x') || (tmp[zero_padding_insertion_ind + 1] == 'X'))) {
                        zero_padding_insertion_ind += (size_t) 2;
                    }
                }
                {
                    size_t          num_of_digits = str_arg_len - zero_padding_insertion_ind;
                    if (alternate_form && (format_spec == 'o') && !((zero_padding_insertion_ind < str_arg_len) && (tmp[zero_padding_insertion_ind] == '0'))) {
                        if (!precision_specified || (precision < (num_of_digits + 1))) {
                            precision = num_of_digits + 1;
                            precision_specified = 1;
                        }
                    }
                    if (num_of_digits < precision) {
                        number_of_zeros_to_pad = precision - num_of_digits;
                    }
                }
                if (!justify_left && zero_padding) {
                    int             n = min_field_width - (str_arg_len + number_of_zeros_to_pad);
                    if (n > 0) {
                        number_of_zeros_to_pad += n;
                    }
                }
                break;
            }
            default:
                zero_padding = 0;
                justify_left = 1;
                min_field_width = 0;
                str_arg = p;
                str_arg_len = 0;
                if (*p) {
                    str_arg_len++;
                }
                break;
            }
            if (*p) {
                p++;
            }
            if (!justify_left) {
                int             n = min_field_width - (str_arg_len + number_of_zeros_to_pad);
                if (n > 0) {
                    if (str_len < max_len) {
                        size_t          avail = max_len - str_len;
                        FAST_MEMSET(s + str_len, (zero_padding ? '0' : ' '), MIN((size_t)n, avail));
                    }
                    str_len += n;
                }
            }
            if (number_of_zeros_to_pad != 0) {
                int             n = (int) zero_padding_insertion_ind;
                if (n > 0) {
                    if (str_len < max_len) {
                        size_t          avail = max_len - str_len;
                        FAST_MEMCPY(s + str_len, str_arg, MIN((size_t)n, avail));
                    }
                    str_len += n;
                }
                n = number_of_zeros_to_pad;
                if (n > 0) {
                    if (str_len < max_len) {
                        size_t          avail = max_len - str_len;
                        FAST_MEMSET(s + str_len, '0', MIN((size_t)n, avail));
                    }
                    str_len += n;
                }
            } else {
                zero_padding_insertion_ind = (size_t) 0;
            }
            {
                int             n = str_arg_len - (int) zero_padding_insertion_ind;
                if (n > 0) {
                    if (str_len < max_len) {
                        size_t          avail = max_len - str_len;
                        FAST_MEMCPY(s + str_len, str_arg + zero_padding_insertion_ind, MIN((size_t)n, avail));
                    }
                    str_len += n;
                }
            }
            if (justify_left) {
                int             n = min_field_width - (str_arg_len + number_of_zeros_to_pad);
                if (n > 0) {
                    if (str_len < max_len) {
                        size_t          avail = max_len - str_len;
                        FAST_MEMSET(s + str_len, ' ', MIN((size_t)n, avail));
                    }
                    str_len += n;
                }
            }
        }
    }
    if (max_len > 0) {
        s[(str_len <= (max_len - 1)) ? str_len : (max_len - 1)] = '\0';
    }
    return (int) str_len;
}

/*******************************************************************************
 *
 *  Function Name : Corestrnlen
 *  Description   : Find the length of the input string
 *
 *  Parameters    : const char *s      -> text to be copied
 *                : int count          -> length of the buffer
 *
 *  Changes       :
 *  Returns       : string length
 *
 ******************************************************************************/
USHORT Corestrnlen(const char *s, int count)
{
    const char     *p = s;
    while (*p && (count > 0)) {
        p++;
        count--;
    }
    return p - s;
}


void CoreDebug(const char *msg_str, ...)
{
    static ULONG log_counter = 0;
    char error_buffer[256];
    va_list argptr;

    /* Time stamp */
    strcpy(error_buffer, "MDM:");
    sprintf(&error_buffer[4], " 0x%08ld ",  log_counter);

    /* Error message */
    va_start(argptr, msg_str);
    (void)Corevsnprintf(&error_buffer[16], 240, msg_str, argptr);
    va_end(argptr);

    /* RS232 TX */
    printf("%s\n", error_buffer);

    log_counter++;
}

