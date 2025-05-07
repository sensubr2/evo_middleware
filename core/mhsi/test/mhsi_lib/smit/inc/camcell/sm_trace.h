/*---------------------------------------------------------------------------
//
//  Copyright(C) SMIT Corporation, 2000-2010.
//
//  File    :   sm_trace.h
//  Purpose :
//  History :
//              2004-09-10 created by pmy.
//
---------------------------------------------------------------------------*/

#ifndef __SM_TRACE_H
#define __SM_TRACE_H

#include <assert.h>
#include <cyg/kernel/diag.h>

#ifdef __cplusplus
extern "C"{
#endif

typedef enum               //trace module ids
{
    TRMOD_SCARD = 1,
    TRMOD_PCMCIA,
    TRMOD_CI,
    TRMOD_DEMUX,
    TRMOD_TSB,
    TRMOD_SDHOST,
    TRMOD_KL,
    TRMOD_KL3,
    TRMOD_FLASH,
    TRMOD_COMMON,
    TRMOD_ICAM,
    TRMOD_CC,              // add for CI+ content control, by yang xiaoming
    TRMOD_APPMMI,          // add for application mmi, by yang xiaoming
    TRMOD_PROFILE,

    TRMOD_HLC,             // add for host language and country requry
    TRMOD_SAS,
    TRMOD_HRC,
    TRMOD_PVR,             // add for pvr function
    TRMOD_LSC,
    TRMOD_CAMUPGRADE,
    TRMOD_DATETIME,
    TRMOD_MMI,
    TRMOD_HC,
    TRMOD_CP,              //add for cp rescramble, by jiangchufa
    TRMOD_CRYPTO,
    TRMOD_ISSUE,
    TRMOD_FPGA,
    TRMOD_ZLIB,
    TRMOD_SHA,             //add for SHA1&256
    TRMOD_RSA,
    TRMOD_AES,
    TRMOD_DES,

    TRMOD_OTP,
    TRMOD_DMA,
    TRMOD_EBI,
    TRMOD_RTIC,
    TRMOD_RNG,
    TRMOD_UART,
    TRMOD_I2C,
    TRMOD_CIOVERUSB,
    TRMOD_TSOVERUSB,
    TRMOD_USB,
    TRMOD_NSK2,

    TRMOD_CAPCOMMON,

    TRMOD_WM,
    TRMOD_RESERVED0,
    TRMOD_RESERVED1,
    TRMOD_RESERVED2,
    TRMOD_RESERVED3,
    TRMOD_RESERVED4,
    TRMOD_RESERVED5,
    TRMOD_RESERVED6,
    TRMOD_RESERVED7,
    TRMOD_RESERVED8,
    TRMOD_RESERVED9,

    TRMOD_USR0,
    TRMOD_USR1,
    TRMOD_USR2,
    TRMOD_USR3,
    TRMOD_USR4,
    TRMOD_USR5,
    TRMOD_USR6,
    TRMOD_USR7,
    TRMOD_USR8,
    TRMOD_USR9,

    TRMOD_USR10,
    TRMOD_USR11,
    TRMOD_USR12,
    TRMOD_USR13,
    TRMOD_USR14,
    TRMOD_USR15,
    TRMOD_USR16,
    TRMOD_USR17,
    TRMOD_USR18,
    TRMOD_USR19,

    TRMOD_COUNT
}trace_module_t;

typedef enum  trace_level_s//trace level
{
    TRLEV_NONE      = 1,
    TRLEV_CRITICAL  = 2,
    TRLEV_ERROR     = 3,
    TRLEV_NOTIFY    = 4,
    TRLEV_INFO      = 5,
    TRLEV_CALL      = 9,
    TRLEV_ISR       = 0x10,
    TRLEV_DSR       = 0x20,
}trace_level_t;

void virtualTrace(unsigned long mod, const char*, ...);
void diag_printf_bytes(const char* prefix, const unsigned char* buf, unsigned long size);
void diag_printf_speclev(unsigned long mod, unsigned long level, const char *fmt, ...);
void diag_printf_bytes_speclev(unsigned long mod, unsigned long level,
                               const char* prefix, const unsigned char* buf,
                               unsigned long size);
void diag_printf_critical(unsigned long mod, const char *fmt, ...);
void diag_printf_error(unsigned long mod, const char *fmt, ...);
void diag_printf_notify(unsigned long mod, const char *fmt, ...);
void diag_printf_info(unsigned long mod, const char *fmt, ...);
void diag_printf_call(unsigned long mod, const char *fmt, ...);

int sm_trace_set_level(trace_module_t i_module, trace_level_t i_level);

#ifdef _DEBUG
    #ifndef TRACE_ALL_ENABLE
        #define TRACE_ALL_ENABLE                        1
    #endif

    #if TRACE_ALL_ENABLE
        #undef TRACE_ERROR_ENABLE
        #undef TRACE_NOTIFY_ENABLE
        #undef TRACE_INFO_ENABLE
        #undef TRACE_CALL_ENABLE

        #define TRACE_ERROR_ENABLE                      1
        #define TRACE_NOTIFY_ENABLE                     1
        #define TRACE_INFO_ENABLE                       1
        #define TRACE_CALL_ENABLE                       1
    #endif //TRACE_ALL_ENABLE

    #define SM_TRACE_SET_LEVEL                           sm_trace_set_level
    #define SM_TRACE_SPECLEV                             diag_printf_speclev
    #define SM_TRACE_BYTES                               diag_printf_bytes_speclev

    #define SM_TRACE_CRITICAL                            diag_printf_critical

    #if TRACE_ERROR_ENABLE
        #define SM_TRACE_ERROR                           diag_printf_error
    #else
        #define SM_TRACE_ERROR                           1 ? (void)0 : virtualTrace
    #endif

    #if TRACE_NOTIFY_ENABLE
        #define SM_TRACE_NOTIFY                          diag_printf_notify
    #else
        #define SM_TRACE_NOTIFY                          1 ? (void)0 : virtualTrace
    #endif

    #if TRACE_INFO_ENABLE
        #define SM_TRACE_INFO                            diag_printf_info
    #else
        #define SM_TRACE_INFO                            1 ? (void)0 : virtualTrace
    #endif

    #if TRACE_CALL_ENABLE
        #define SM_TRACE_ENTRY                           diag_printf_call
        #define SM_TRACE_RETURN                          diag_printf_call
    #else
        #define SM_TRACE_ENTRY                           1 ? (void)0 : virtualTrace
        #define SM_TRACE_RETURN                          1 ? (void)0 : virtualTrace
    #endif

    #define SM_ASSERT(expression)\
            {if (!expression)\
                diag_printf("ASSERT:%s%d\r\n",__FILE__,__LINE__);\
            assert(expression);}

#else   //!_DEBUG
    void virtual_diag_printf_speclev(unsigned long mod, unsigned long level, const char *fmt, ...);

    #define SM_TRACE_SET_LEVEL(mod, level)
    #define SM_TRACE_SPECLEV                             1 ? (void)0 : virtual_diag_printf_speclev
    #define SM_TRACE_BYTES(mod, level, prefix, buf,size)
    #define SM_TRACE_CRITICAL                            1 ? (void)0 : virtualTrace
    #define SM_TRACE_ERROR                               1 ? (void)0 : virtualTrace
    #define SM_TRACE_NOTIFY                              1 ? (void)0 : virtualTrace
    #define SM_TRACE_INFO                                1 ? (void)0 : virtualTrace
    #define SM_TRACE_ENTRY                               1 ? (void)0 : virtualTrace
    #define SM_TRACE_RETURN                              1 ? (void)0 : virtualTrace
    #define SM_ASSERT(expression)
#endif // end !_DEBUG

#ifdef __cplusplus
}
#endif

#endif // __SM_TRACE_H
