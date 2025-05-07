/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _ERRNO_H_
#define _ERRNO_H_

typedef enum {
    UWE_OK              =  0,
    UWE_NOTSTARTED      =  1,
    UWE_INPROGRESS      =  2,
    UWE_PERM            =  3,
    UWE_NOENT           =  4,
    UWE_IO              =  5,
    UWE_NXIO            =  6,
    UWE_NOMEM           =  7,
    UWE_BUSY            =  8,
    UWE_NODEV           =  9,
    UWE_INVAL           = 10,
    UWE_NOTSUP          = 11,
    UWE_TIMEDOUT        = 12,
    UWE_SUSPENDED       = 13,
    UWE_UNKNOWN         = 14,
    UWE_TEST_FAILED     = 15,
    UWE_STATE           = 16,
    UWE_STALLED         = 17,
    UWE_PARAM           = 18,
    UWE_ABORTED         = 19,
    UWE_SHORT           = 20,

    UWE_ALREADY         = 22,

    UWE_MSGSIZE         = 43,
    UWE_PROTO           = 55

} result_t;

char *uwe_str(result_t rc);

#endif
