
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>
#include <errno.h>
#include <signal.h>

/* system includes */
#include <semaphore.h>
#include <pthread.h>
#include <ucos.h>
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
#include "storage_LongLong.h"
#include "memman_api.h"

/*MHC includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_test_internal.h"

#define MHC_MOCK_CMCF_MAX_COMP_NAME_ARRAY   (10)    /* Maximum number of DIAG component names that can be registered */
#define MHC_MOCK_CMCF_MAX_COMP_NAME_LENGTH  (15)    /* Maximum DIAG component name length */

typedef void *MEMORY_TAG;
typedef void* PARTITION_TAG;
typedef void (*ALARM_CALLBACK_FN)(void *);

/* Array to store component names for DIAG prints */
static char f_mhc_mock_cmcf_diag_info[MHC_MOCK_CMCF_MAX_COMP_NAME_ARRAY][MHC_MOCK_CMCF_MAX_COMP_NAME_LENGTH];

extern OS_EVENT * g_mhc_debug_sem;

static ALARM_CALLBACK_FN f_mhc_mock_cmcf_alarm_cb;

OS_STATUS OSAddTask(void (* task)(void * pd), UBYTE priority, ULONG * stack_start, USHORT stack_size)
{
    pthread_attr_t attr;
    pthread_t thread1;
    int pthread_status = 0;

    MHC_TEST_UNREFERENCED_PARAMETER(priority);
    MHC_TEST_UNREFERENCED_PARAMETER(stack_start);
    MHC_TEST_UNREFERENCED_PARAMETER(stack_size);

    pthread_status = pthread_attr_init(&attr);
    if (pthread_status != 0) printf("ERROR: OSAddTask(): pthread_attr_init() ==> %d\n", pthread_status);
    pthread_status = pthread_create(&thread1, &attr, (void * (*)(void *))task, 0);
    if (pthread_status != 0) printf("ERROR: OSAddTask(): pthread_create() ==> %d\n", pthread_status);
    return (0);
}
UBYTE OSGetTaskID (void)
{
    int i = (int)pthread_self();
    return ((UBYTE)(i & 0xFF));
}

STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    MHC_TEST_UNREFERENCED_PARAMETER(nds_time);
    return (OK);
}
STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
    MHC_TEST_UNREFERENCED_PARAMETER(nds_time);
    MHC_TEST_UNREFERENCED_PARAMETER(ansi_time_t);

    return(OK);
}

static void alarm_handler(int signal)
{
    if (signal == SIGALRM)
    {
        f_mhc_mock_cmcf_alarm_cb((void *) 1);
    }
}

TAG CORE_SetAlarm(ULONG delay, ALARM_CALLBACK_FN AlarmCallback)
{
    uint32_t timeout = (delay/100u);

    signal(SIGALRM, alarm_handler);

    f_mhc_mock_cmcf_alarm_cb = AlarmCallback;

    alarm(timeout);

    return((TAG)1);
}
void CORE_CancelAlarm(TAG handle)
{
    MHC_TEST_UNREFERENCED_PARAMETER(handle);
    alarm(0);
    return;
}

STATUS APIPartitionRequest(PARTITION_TAG * p_tag, size_t  size, void *base_addr)
{
    STATUS status  = OK;

    MHC_TEST_UNREFERENCED_PARAMETER(p_tag);
    MHC_TEST_UNREFERENCED_PARAMETER(size);
    MHC_TEST_UNREFERENCED_PARAMETER(base_addr);

    return status;
}
STATUS APIPartitionRelease(PARTITION_TAG p_tag)
{
    STATUS status  = OK;
    MHC_TEST_UNREFERENCED_PARAMETER(p_tag);
    return status;
}
STATUS APIMemoryRequestInPartition(PARTITION_TAG p_tag,  MEMORY_TAG *m_tag, UBYTE   discard,  size_t  size)
{
   STATUS status = OK;
   MHC_TEST_UNREFERENCED_PARAMETER(p_tag);
   MHC_TEST_UNREFERENCED_PARAMETER(m_tag);
   MHC_TEST_UNREFERENCED_PARAMETER(discard);
   *m_tag = malloc(size);
   //printf("APIMemoryRequestInPartition() for size: %d *m_tag: %p\n", size, *m_tag);
   return status;
}
STATUS APIMemoryLockInPartition(PARTITION_TAG p_tag, MEMORY_TAG tag_in, void **point)
{
    STATUS status  = OK;

    MHC_TEST_UNREFERENCED_PARAMETER(p_tag);

    *point = tag_in;
    //printf("APIMemoryLockInPartition() for tag_in: %p *point: %p\n", tag_in, *point);
    return status;
}
STATUS APIMemoryUnlockInPartition( PARTITION_TAG p_tag, MEMORY_TAG tag_in)
{
    STATUS status  = OK;

    MHC_TEST_UNREFERENCED_PARAMETER(p_tag);
    MHC_TEST_UNREFERENCED_PARAMETER(tag_in);

    return status;
}
STATUS APIMemoryReleaseInPartition(PARTITION_TAG p_tag,  MEMORY_TAG m_tag)
{
    STATUS status  = OK;

    //printf("APIMemoryReleaseInPartition() for m_tag: %p\n", m_tag);
    MHC_TEST_UNREFERENCED_PARAMETER(p_tag);

    free(m_tag);
    return status;
}
void *APIPseudoMalloc(size_t size)
{
    return(malloc(size));
}
void APIPseudoFree(void *ptr)
{
    free(ptr);
}


STATUS APIGetXConnectionByType(uint32_t *xconnection, uint32_t conn_type)
{
    STATUS status;

    MHC_TEST_UNREFERENCED_PARAMETER(conn_type);

    *xconnection = 1;
    return status;
}

OS_EVENT * OSSemCreate(USHORT cnt)
{
    sem_t * new_sema = (sem_t *)malloc(sizeof(sem_t));
    int sem_status = sem_init(new_sema, 0, cnt);
    if (sem_status != 0) printf("ERROR: OSSemCreate(): sem_init() ==> %d\n", sem_status);
    return (OS_EVENT *)new_sema;
}
OS_STATUS OSSemPost(OS_EVENT *pevent)
{
    int sem_status = sem_post((sem_t *)pevent);
    if (sem_status != 0) printf("ERROR: OSSemPost(): sem_post() ==> %d\n", sem_status);
    return((OS_STATUS)sem_status);
}

void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    struct timespec ts;
    int             sem_status;
    time_t          seconds;
    long            nano_seconds;

    if (timeout == 0)
    {
        sem_status = sem_wait((sem_t *)pevent);
        *err = (UBYTE)sem_status;
    }
    else
    {
        if (clock_gettime(CLOCK_REALTIME, &ts) == 0)
        {
            /* Adjust timeout */
            if ((timeout % 1000) == 0u)
            {
                seconds = timeout/1000;
            }
            else
            {
                seconds = (timeout/1000);

                nano_seconds = ((timeout%1000) * 1000000);
                ts.tv_nsec += nano_seconds;

                if ((ts.tv_nsec/1000000000) != 0)
                {
                    ts.tv_nsec = (ts.tv_nsec % 1000000000);
                    seconds++;
                }
            }
            ts.tv_sec += seconds;

            sem_status = sem_timedwait((sem_t *)pevent, &ts);
            if (0 != sem_status)
            {
                if (ETIMEDOUT == errno)
                {
                    *err = OS_TIMEOUT;
                }
            }
            else
            {
                *err = OS_NO_ERR;
            }
        }
    }
}

void OSFreeMsgBuffer (OSMsg *msg)
{
    MHC_TEST_UNREFERENCED_PARAMETER(msg);
}

void *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    void * msg = NULL;

    MHC_TEST_UNREFERENCED_PARAMETER(pevent);
    MHC_TEST_UNREFERENCED_PARAMETER(timeout);
    MHC_TEST_UNREFERENCED_PARAMETER(err);

    return(msg);
}

void OSTimeDly(USHORT ticks)
{
    usleep(ticks * 10000);
}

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

USHORT CMCF_Corestrnlen(const char *s, int count)
{
    const char     *p = s;
    while (*p && (count > 0)) {
        p++;
        count--;
    }
    return p - s;
}

LONG CMCF_Corevsnprintf(char *s, size_t max_len, const char *format, va_list args)
{
    size_t          str_len = (size_t) 0;
    const char     *p = format;

    if (!p) {
        p = "";
    }
    while (*p) {
        if (*p != '%') {
            const char     *q = strchr(p + 1, '%');
            size_t          n = !q ? CMCF_Corestrnlen(p, max_len) : ((size_t) q - (size_t) p);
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
                        str_arg_len = CMCF_Corestrnlen(str_arg, max_len);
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
LONG CMCF_Coresnprintf(char *s, size_t n, const char *format, ...)
{
    va_list         args;
    int             ret;

    va_start(args, format);
    ret = CMCF_Corevsnprintf(s, n, format, args);
    va_end(args);
    return ret;
}

#define CORE_LOG_BUFFER_LENGTH      (456)
#define CORE_LOG_HEADER_LENGTH      (200)
#define CORE_XDBG_MAX_LEVELS        (16)
#define CORE_XDBG_MAX_LOG_COUNT     (10000)
#define MW_SERVICES_XDBG_MAX_LOG_COUNT     (10000)
/* Xdebug_levels */
UBYTE *CORE_XDBG_levels[CORE_XDBG_MAX_LEVELS] = {
                                             (UBYTE *)"FTL",     /* CORE_SEVERITY_FATAL          */
                                             (UBYTE *)"ERR",     /* CORE_SEVERITY_CRITICAL       */
                                             (UBYTE *)"WRN",     /* CORE_SEVERITY_WARNING        */
                                             (UBYTE *)"CTN",     /* CORE_SEVERITY_CAUTION        */
                                             (UBYTE *)"MIL",     /* CORE_SEVERITY_MILESTONE      */
                                             (UBYTE *)"LOW",     /* CORE_SEVERITY_LOW_REPORT     */
                                             (UBYTE *)"HI ",     /* CORE_SEVERITY_HIGH_REPORT    */
                                             (UBYTE *)"OLD",     /* CORE_SEVERITY_LEVEL_ALL_OLD  */
                                             (UBYTE *)"MSG",     /* CORE_SEVERITY_LEVEL_MSG      */
                                             (UBYTE *)"API",     /* CORE_SEVERITY_LEVEL_API      */
                                             (UBYTE *)"EVN"      /* CORE_SEVERITY_LEVEL_EVN      */
                                             };

STATUS APIRegisterCompXDebug (const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb)
{
    static bool first_time = false;
    STATUS      status = OK;
    UBYTE       loopvar;

    MHC_TEST_UNREFERENCED_PARAMETER(enabled);
    MHC_TEST_UNREFERENCED_PARAMETER(default_levels);
    MHC_TEST_UNREFERENCED_PARAMETER(version_string);
    MHC_TEST_UNREFERENCED_PARAMETER(unit_test_cb);

    if (false == first_time)
    {
        first_time = true;
        memset(f_mhc_mock_cmcf_diag_info, 0, sizeof(f_mhc_mock_cmcf_diag_info));
    }

    for (loopvar = 0; loopvar < MHC_MOCK_CMCF_MAX_COMP_NAME_ARRAY; loopvar++)
    {
        if (f_mhc_mock_cmcf_diag_info[loopvar][0] == '\0')
        {
            break;
        }
    }

    if (loopvar < MHC_MOCK_CMCF_MAX_COMP_NAME_ARRAY)
    {
        strcpy(&f_mhc_mock_cmcf_diag_info[loopvar][0], comp_name);
        *comp_id = loopvar;
    }

    return status;
}

STATUS APIGetFileName(char *file_name, char *parsed_file_name)
{
    STATUS  return_status = NOT_OK;
    int8_t  file_name_length;
    int8_t  loopvar;

    file_name_length = strlen(file_name);
    if (file_name_length != 0u)
    {
        for (loopvar = (file_name_length-1); loopvar >= 0; loopvar--)
        {
            if ((file_name[loopvar] == '/') ||
                (file_name[loopvar] == '\\'))
            {
                loopvar++;
                break;
            }
        }

        /* Copy the file name */
        memcpy(parsed_file_name, &file_name[loopvar], (file_name_length - loopvar));
        return_status = OK;
    }

    return return_status;
}

STATUS APIDebug (UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG flags, const char *format, ...)
{
    char            core_log_buffer[CORE_LOG_BUFFER_LENGTH] = {0};
    char            parsed_file_name[32];
    struct timespec ts;
    va_list         argptr;
    USHORT          header_length = 0;
    static USHORT   msg_no = 0;
    ULONG           severity = (flags & 0x0000FFFF);
    UBYTE           err;
    UBYTE           task_id;

    /* CQ: 898656 */
    OSSemPend(g_mhc_debug_sem,OS_NO_TIMEOUT,&err);

    task_id = OSGetTaskID();

    clock_gettime(CLOCK_REALTIME, &ts);

    memset(core_log_buffer, 0, CORE_LOG_BUFFER_LENGTH);

    memset(parsed_file_name, 0, 32);
    APIGetFileName(file_name, &parsed_file_name[0]);

    header_length = CMCF_Coresnprintf(core_log_buffer, CORE_LOG_BUFFER_LENGTH, "%04u NDS:^%ld.%ld 0x%02X !%s -%-10s <M: %-30s F: %-50s L: %06ld>",
                                      msg_no,
                                      ts.tv_sec,
                                      ts.tv_nsec,
                                      task_id,
                                      CORE_XDBG_levels[severity],
                                      f_mhc_mock_cmcf_diag_info[comp_id],
                                      parsed_file_name,
                                      func_name,
                                      line);

    msg_no += 1;
    if(msg_no == CORE_XDBG_MAX_LOG_COUNT)
    {
        msg_no = 0;
    }

    /* if the xdebug header string exceeds the size of CORE_LOG_HEADER_LENGTH, truncate it. Add a SPACE at the end */
    if (header_length > (CORE_LOG_HEADER_LENGTH - 1))
    {
        header_length = CORE_LOG_HEADER_LENGTH - 1;
    }
    core_log_buffer[header_length] = ' ';
    header_length += 1;

    va_start(argptr, format);
    (void)CMCF_Corevsnprintf(core_log_buffer + header_length, (CORE_LOG_BUFFER_LENGTH - header_length), format, argptr);
    va_end(argptr);

    printf("%s\n", core_log_buffer);

    OSSemPost(g_mhc_debug_sem);

    return (OK);
}



