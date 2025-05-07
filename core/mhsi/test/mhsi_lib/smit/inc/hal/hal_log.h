/*******************************************************************************
* Copyright (C), 2003-2011, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_log.h
* Author:       xbli
* Version:      1.0
* Date:         2011-08-27
* Description:  SM1670 HAL driver log header
* History:
*               xbli 2011-08-27  v1.0 created
*******************************************************************************/

#ifndef __HAL_LOG_H__
#define __HAL_LOG_H__

#include <cyg/infra/diag.h>

#include <hal_module.h>

#ifdef __cplusplus
extern "C"
{
#endif /*__cplusplus*/

//define level log
#define LOG_LEVEL_DEFAULT                 LOG_LEVEL_ERROR
#define LOG_LEVEL_SILENT                  0x08
#define LOG_LEVEL_DECLARE                 0x08
#define LOG_LEVEL_CRITICAL                0x07
#define LOG_LEVEL_ERROR                   0x06
#define LOG_LEVEL_WARN                    0x05
#define LOG_LEVEL_INFO                    0x04
#define LOG_LEVEL_DEBUG                   0x03
#define LOG_LEVEL_VERBOSE                 0x02

//define bitmap log
#define LOG_BITMAP_ISR                    0x10
#define LOG_BITMAP_DSR                    0x20
#define LOG_BITMAP_ENTRY                  0x40
#define LOG_BITMAP_RETURN                 0x80

//define prompting message
#define LOG_PROMPT_CRITICAL               "CRI"
#define LOG_PROMPT_ERROR                  "ERR"
#define LOG_PROMPT_WARN                   "WRN"
#define LOG_PROMPT_INFO                   "INF"
#define LOG_PROMPT_DEBUG                  "DBG"
#define LOG_PROMPT_VERBOSE                "VBS"
#define LOG_PROMPT_DUMP                   "DMP"


#define LOG_PREFIX_FORMAT                 "[%s:%s] "

typedef struct
{
    unsigned int    module_id;
    unsigned int    level;
} hal_log_module_t;

int   hal_log_setlevel(hal_log_module_t* list, unsigned int num);
int   hal_log_limit(unsigned int module_id, unsigned int level);


/*
在使用此日志系统时，每个模块的头文件或C文件需增加下列代码:
#ifdef MODULE_ID
#undef MODULE_ID
#endif    //#ifdef MODULE_ID
#define MODULE_ID      MODULE_ID_COMMON //must define in hal_module.h

#ifdef MODULE_NAME
#undef MODULE_NAME
#endif    //#ifdef MODULE_NAME
#define MODULE_NAME      "Common"
*/

#ifdef _DEBUG

//#define HAL_LOG_USED_STDIO          /*used stdio from libc*/

#ifdef HAL_LOG_USED_STDIO
#define HAL_LOG_PRINTF(...)             printf(__VA_ARGS__)
#else
#define HAL_LOG_PRINTF(...)             diag_printf(__VA_ARGS__)
#endif

//base function define
#define HAL_LOG_LIMIT(m, l)             hal_log_limit(m, l)
#define HAL_LOG_SETLEVEL(ptr, num)      hal_log_setlevel(ptr, num)

//HAL_LOG
#define HAL_LOG(lvl, ...)                                               \
    do {                                                                \
        if (!HAL_LOG_LIMIT(MODULE_ID, (lvl)))                           \
        {                                                               \
            HAL_LOG_PRINTF(__VA_ARGS__);                                \
        }                                                               \
    } while (0)

//HAL_LOG_DUMP
#define HAL_LOG_DUMP(lvl, msg, data, size)                              \
    do {                                                                \
        if (!HAL_LOG_LIMIT(MODULE_ID, (lvl)))                           \
        {                                                               \
            unsigned int _index__ = 0;                                         \
            HAL_LOG_PRINTF("[%s:%d] %s[%d]:", MODULE_NAME, __LINE__, msg ,(size)); \
            while (_index__ < (size))                                          \
            {                                                           \
                HAL_LOG_PRINTF("%02X ", (data)[_index__++]);                   \
                if (!(_index__ & 0x0F))                                        \
                    HAL_LOG_PRINTF("\n");                               \
            }                                                           \
            if (_index__ & 0x0F)                                               \
                HAL_LOG_PRINTF("\n");                                   \
        }                                                               \
    } while (0)

//HAL_LOG_DECLARE
#define HAL_LOG_DECLARE(...)                                            \
           HAL_LOG(LOG_LEVEL_DECLARE, __VA_ARGS__)

//HAL_LOG_CRITICAL
#define HAL_LOG_CRITICAL(fmt, ...)                                      \
           HAL_LOG(LOG_LEVEL_CRITICAL,LOG_PREFIX_FORMAT fmt, MODULE_NAME, LOG_PROMPT_CRITICAL, __VA_ARGS__)

//HAL_LOG_ERROR
#define HAL_LOG_ERROR(fmt, ...)                                         \
           HAL_LOG(LOG_LEVEL_ERROR,LOG_PREFIX_FORMAT fmt, MODULE_NAME, LOG_PROMPT_ERROR, __VA_ARGS__)

//HAL_LOG_WARN
#define HAL_LOG_WARN(fmt, ...)                                          \
           HAL_LOG(LOG_LEVEL_WARN,LOG_PREFIX_FORMAT fmt, MODULE_NAME, LOG_PROMPT_WARN, __VA_ARGS__)

//HAL_LOG_INFO
#define HAL_LOG_INFO(fmt, ...)                                          \
           HAL_LOG(LOG_LEVEL_INFO,LOG_PREFIX_FORMAT fmt, MODULE_NAME, LOG_PROMPT_INFO, __VA_ARGS__)

//HAL_LOG_DEBUG
#define HAL_LOG_DEBUG(fmt, ...)                                         \
           HAL_LOG(LOG_LEVEL_DEBUG,LOG_PREFIX_FORMAT fmt, MODULE_NAME, LOG_PROMPT_DEBUG, __VA_ARGS__)

//HAL_LOG_VERBOSE
#define HAL_LOG_VERBOSE(fmt, ...)                                       \
           HAL_LOG(LOG_LEVEL_VERBOSE,LOG_PREFIX_FORMAT fmt, MODULE_NAME, LOG_PROMPT_VERBOSE, __VA_ARGS__)

//HAL_LOG_ENTRY
#define HAL_LOG_ENTRY(fmt, ...)                                          \
           HAL_LOG(LOG_BITMAP_ENTRY, "[%s] %s() Entry: " fmt, MODULE_NAME, __func__, __VA_ARGS__)

//HAL_LOG_RETURN
#define HAL_LOG_RETURN(fmt, ...)                                         \
           HAL_LOG(LOG_BITMAP_RETURN, "[%s] %s() Return: " fmt, MODULE_NAME, __func__, __VA_ARGS__)

#ifndef HAL_LOG_USED_STDIO
//HAL_LOG_ISR
#define HAL_LOG_ISR(...)                                                 \
           HAL_LOG(LOG_BITMAP_ISR, __VA_ARGS__)

//HAL_LOG_DSR
#define HAL_LOG_DSR(...)                                                  \
           HAL_LOG(LOG_BITMAP_DSR, __VA_ARGS__)
#else
//HAL_LOG_ISR
#define HAL_LOG_ISR(...)

//HAL_LOG_DSR
#define HAL_LOG_DSR(...)
#endif

//HAL_LOG_DUMP_CRITICAL
#define HAL_LOG_DUMP_CRITICAL(msg, data, size)                           \
           HAL_LOG_DUMP(LOG_LEVEL_CRITICAL, msg, data, size)

//HAL_LOG_DUMP_ERROR
#define HAL_LOG_DUMP_ERROR(msg, data, size)                              \
           HAL_LOG_DUMP(LOG_LEVEL_ERROR, msg, data, size)

//HAL_LOG_DUMP_WARN
#define HAL_LOG_DUMP_WARN(msg, data, size)                               \
           HAL_LOG_DUMP(LOG_LEVEL_WARN, msg, data, size)

//HAL_LOG_DUMP_INFO
#define HAL_LOG_DUMP_INFO(msg, data, size)                               \
           HAL_LOG_DUMP(LOG_LEVEL_INFO, msg, data, size)

//HAL_LOG_DUMP_DEBUG
#define HAL_LOG_DUMP_DEBUG(msg, data, size)                              \
           HAL_LOG_DUMP(LOG_LEVEL_DEBUG, msg, data, size)

//HAL_LOG_DUMP_VERBOSE
#define HAL_LOG_DUMP_VERBOSE(msg, data, size)                            \
           HAL_LOG_DUMP(LOG_LEVEL_VERBOSE, msg, data, size)

#else     //#ifdef _DEBUG

#define HAL_LOG_PRINTF(...)

#define HAL_LOG_LIMIT(m, l)
#define HAL_LOG_SETLEVEL(ptr, num)

#define HAL_LOG(lvl,fmt, ...)
#define HAL_LOG_DUMP(lvl, msg, data, size)

#define HAL_LOG_DECLARE(...)
#define HAL_LOG_CRITICAL(fmt, ...)
#define HAL_LOG_ERROR(fmt, ...)
#define HAL_LOG_WARN(fmt, ...)
#define HAL_LOG_INFO(fmt, ...)
#define HAL_LOG_DEBUG(fmt, ...)
#define HAL_LOG_VERBOSE(fmt, ...)

#define HAL_LOG_ENTRY(fmt, ...)
#define HAL_LOG_RETURN(fmt, ...)
#define HAL_LOG_ISR(...)
#define HAL_LOG_DSR(...)

//#define HAL_LOG_BYTES_DUMP(msg, data, size)
#define HAL_LOG_DUMP_CRITICAL(msg, data, size)
#define HAL_LOG_DUMP_ERROR(msg, data, size)
#define HAL_LOG_DUMP_WARN(msg, data, size)
#define HAL_LOG_DUMP_INFO(msg, data, size)
#define HAL_LOG_DUMP_DEBUG(msg, data, size)
#define HAL_LOG_DUMP_VERBOSE(msg, data, size)


#endif    //#ifdef _DEBUG

#ifdef __cplusplus
extern "C"
}
#endif /*__cplusplus*/
#endif /*__HAL_LOG_H__*/

