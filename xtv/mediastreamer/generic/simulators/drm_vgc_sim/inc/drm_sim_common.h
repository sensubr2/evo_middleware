#ifdef LOCAL_TEST
#include <stdio.h>
#include <assert.h>
#else
#include "ms_xdebug.h"
#endif

#ifdef LOCAL_TEST
#define E_XDEBUG_MS_DRM_SIM_SERVER_FILE_ID 0x0
#define E_XDEBUG_MS_DRM_SIM_CLIENT_FILE_ID 0x1

#define DRM_PRINT_DEFINE_FILE(a, b)  static const char * __DRM_PRINT_FILE_NAME__ = b 
#define DRM_PRINT_DEFINE_FUNC(a)  static const char * __DRM_PRINT_FUNC_NAME__ = a 

#define DRM_PRINT1_0(a) printf("<%s,%s,%d>: " a "\n",\
	       __DRM_PRINT_FILE_NAME__, __DRM_PRINT_FUNC_NAME__, __LINE__)

#define DRM_PRINT1_X(a, ...) printf("<%s,%s,%d>: " a "\n",		\
					__DRM_PRINT_FILE_NAME__, __DRM_PRINT_FUNC_NAME__, __LINE__, __VA_ARGS__)

#define DRM_PRINT1_1(a, ...) DRM_PRINT1_X(a, __VA_ARGS__)
#define DRM_PRINT1_2(a, ...) DRM_PRINT1_X(a, __VA_ARGS__)
#define DRM_PRINT1_3(a, ...) DRM_PRINT1_X(a, __VA_ARGS__)
#define DRM_PRINT1_4(a, ...) DRM_PRINT1_X(a, __VA_ARGS__)
#define DRM_PRINT1_5(a, ...) DRM_PRINT1_X(a, __VA_ARGS__)
#define DRM_PRINT1_6(a, ...) DRM_PRINT1_X(a, __VA_ARGS__)
#define DRM_PRINT1_7(a, ...) DRM_PRINT1_X(a, __VA_ARGS__)

#define DRM_SIM_ASSERT(a)      assert(a)

#else

#define DRM_PRINT_DEFINE_FILE(a, b)  XDEBUG_DEFINE_FILE_INFO(a,b) 
#define DRM_PRINT_DEFINE_FUNC(a)  XDEBUG_DEFINE_FUNC_INFO(a) 

#define DRM_PRINT1_0(a)      XDEBUG_TRACE1_0(a)
#define DRM_PRINT1_1(a, ...) XDEBUG_TRACE1_1(a, __VA_ARGS__)
#define DRM_PRINT1_2(a, ...) XDEBUG_TRACE1_2(a, __VA_ARGS__)
#define DRM_PRINT1_3(a, ...) XDEBUG_TRACE1_3(a, __VA_ARGS__)
#define DRM_PRINT1_4(a, ...) XDEBUG_TRACE1_4(a, __VA_ARGS__)
#define DRM_PRINT1_5(a, ...) XDEBUG_TRACE1_5(a, __VA_ARGS__)
#define DRM_PRINT1_6(a, ...) XDEBUG_TRACE1_6(a, __VA_ARGS__)
#define DRM_PRINT1_7(a, ...) XDEBUG_TRACE1_7(a, __VA_ARGS__)

#define DRM_SIM_ASSERT(a)      XDEBUG_ASSERT(a)
#endif
