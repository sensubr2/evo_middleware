#ifndef __MSM_INDEXER_SIM_COMMON_HPP__
#define __MSM_INDEXER_SIM_COMMON_HPP__
#ifdef MSM_INDEXER_SIM_LOCAL_TEST
#include <stdio.h>
#else /* MSM_INDEXER_SIM_LOCAL_TEST */
#ifdef __cpluplus
#extern "C"
{
#endif
#include "ms_xdebug.h"
#ifdef __cpluplus
}
#endif
#endif /* MSM_INDEXER_SIM_LOCAL_TEST */








#ifdef MSM_INDEXER_SIM_LOCAL_TEST
#define __XDEBUF_FORMAT_SUFFIX__ "\n"
#define __XDEBUF_TRACE_FORMAT_PREFIX__ "INFO: <File:%s, Func:%s, Line:%d> "
#define __XDEBUG_TRACE_FORMAT_STRING__(format)\
    (__XDEBUF_TRACE_FORMAT_PREFIX__ format __XDEBUF_FORMAT_SUFFIX__)

#define __XDEBUF_WARN_FORMAT_PREFIX__ "WARN: <File:%s, Func:%s, Line:%d> "
#define __XDEBUG_WARN_FORMAT_STRING__(format)\
    (__XDEBUF_WARN_FORMAT_PREFIX__ format __XDEBUF_FORMAT_SUFFIX__)


#define __XDEBUF_TRACE_FORMAT_PREFIX__ "INFO: <File:%s, Func:%s, Line:%d> "
#define __XDEBUG_TRACE_FORMAT_STRING__(format)\
    (__XDEBUF_TRACE_FORMAT_PREFIX__ format __XDEBUF_FORMAT_SUFFIX__)



#define XDEBUG_DEFINE_FILE_INFO(a, file) static const char *__XDEBUG_FILE_INFO__ = file
#define XDEBUG_DEFINE_FUNC_INFO(func) static const char *__XDEBUG_FUNC_INFO__ = func
#define XDEBUG_TRACE1_0(format)      printf(__XDEBUG_TRACE_FORMAT_STRING__(format),\
					    __XDEBUG_FILE_INFO__, __XDEBUG_FUNC_INFO__, __LINE__)
#define XDEBUG_TRACE1_X(format, ...) printf(__XDEBUG_TRACE_FORMAT_STRING__(format),\
					    __XDEBUG_FILE_INFO__, __XDEBUG_FUNC_INFO__, __LINE__,\
					    __VA_ARGS__)
#define XDEBUG_TRACE1_1(format, ...) XDEBUG_TRACE1_X(format, __VA_ARGS__)
#define XDEBUG_TRACE1_2(format, ...) XDEBUG_TRACE1_X(format, __VA_ARGS__)
#define XDEBUG_TRACE1_3(format, ...) XDEBUG_TRACE1_X(format, __VA_ARGS__)
#define XDEBUG_TRACE1_4(format, ...) XDEBUG_TRACE1_X(format, __VA_ARGS__)

#define XDEBUG_WARN1_0(format)      printf(__XDEBUG_WARN_FORMAT_STRING__(format),\
					    __XDEBUG_FILE_INFO__, __XDEBUG_FUNC_INFO__, __LINE__)
#define XDEBUG_WARN1_X(format, ...) printf(__XDEBUG_WARN_FORMAT_STRING__(format),\
					    __XDEBUG_FILE_INFO__, __XDEBUG_FUNC_INFO__, __LINE__,\
					    __VA_ARGS__)
#define XDEBUG_WARN1_1(format, ...) XDEBUG_TRACE1_X(format, __VA_ARGS__)
#define XDEBUG_WARN1_2(format, ...) XDEBUG_TRACE1_X(format, __VA_ARGS__)
#define XDEBUG_WARN1_3(format, ...) XDEBUG_TRACE1_X(format, __VA_ARGS__)
#define XDEBUG_WARN1_4(format, ...) XDEBUG_TRACE1_X(format, __VA_ARGS__)
#endif /* MSM_INDEXER_SIM_LOCAL_TEST */

#endif /* __MSM_INDEXER_SIM_COMMON_HPP__ */
