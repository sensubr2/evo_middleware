#ifndef _PCDB_DIRECT_DEBUG_H_
#define _PCDB_DIRECT_DEBUG_H_
#include "xdebug_ng.h"


typedef struct _XDEBUG_PCDB_FILE_COMP_NAME {
       char *fileName;
       char *compName;
       void *dummy;
} XDEBUG_PCDB_FILE_COMP_NAME;

typedef struct _XDEBUG_PCDB_FUNC_NAME {
    char *funcName;
    void *dummy;
} XDEBUG_PCDB_FUNC_NAME;

#if(XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_NONE)

#define XDEBUG_CONFIG_DIRECT_PRINTF printf

#ifdef XDEBUG_DEFINE_VAR
#undef XDEBUG_DEFINE_VAR
#endif

#define XDEBUG_DEFINE_VAR(comp) 

    /* USER: Define this once per source file */
#ifdef XDEBUG_DEFINE_FILE
#undef XDEBUG_DEFINE_FILE
#endif
#define XDEBUG_DEFINE_FILE(file,comp) \
    static XDEBUG_PCDB_FILE_COMP_NAME _XDEBUG_PCDB_FILE_COMP_NAME={file,#comp,(void *)&_XDEBUG_PCDB_FILE_COMP_NAME}; \
    static volatile unsigned char _XDEBUG_ABORT_FAILURE_VAR = 5;

    /* USER: Define this once per function (or once per file globally...) */
#ifdef XDEBUG_DEFINE_FUNC
#undef XDEBUG_DEFINE_FUNC
#endif

#define XDEBUG_DEFINE_FUNC(func) \
    static XDEBUG_PCDB_FUNC_NAME _XDEBUG_PCDB_FUNC_NAME={#func, (void *)&_XDEBUG_PCDB_FUNC_NAME};

#ifdef XDEBUG_REGISTER
#undef XDEBUG_REGISTER
#define XDEBUG_REGISTER(comp,enabled,default_level,version_string,unit_test) 0
#endif

#ifdef XDEBUG_FATAL_0
#undef XDEBUG_FATAL_0
#undef XDEBUG_FATAL_1
#undef XDEBUG_FATAL_2
#undef XDEBUG_FATAL_3
#undef XDEBUG_FATAL_4
#undef XDEBUG_FATAL_5
#undef XDEBUG_FATAL_6
#undef XDEBUG_FATAL_7
#undef XDEBUG_FATAL_8
#undef XDEBUG_FATAL_9
#undef XDEBUG_FATAL_10

#define XDEBUG_FATAL_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__), XDEBUG_ASSERT_ZERO("Fatal error message!")
#define XDEBUG_FATAL_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1), XDEBUG_ASSERT_ZERO("Fatal error message!")
#define XDEBUG_FATAL_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2), XDEBUG_ASSERT_ZERO("Fatal error message!")
#define XDEBUG_FATAL_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3), XDEBUG_ASSERT_ZERO("Fatal error message!")
#define XDEBUG_FATAL_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4), XDEBUG_ASSERT_ZERO("Fatal error message!")
#define XDEBUG_FATAL_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5), XDEBUG_ASSERT_ZERO("Fatal error message!")
#define XDEBUG_FATAL_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6), XDEBUG_ASSERT_ZERO("Fatal error message!")
#define XDEBUG_FATAL_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7), XDEBUG_ASSERT_ZERO("Fatal error message!")
#define XDEBUG_FATAL_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8), XDEBUG_ASSERT_ZERO("Fatal error message!")
#define XDEBUG_FATAL_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9), XDEBUG_ASSERT_ZERO("Fatal error message!")
#define XDEBUG_FATAL_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10), XDEBUG_ASSERT_ZERO("Fatal error message!")

#endif                       /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#ifdef XDEBUG_ERROR_0
#undef XDEBUG_ERROR_0
#undef XDEBUG_ERROR_1
#undef XDEBUG_ERROR_2
#undef XDEBUG_ERROR_3
#undef XDEBUG_ERROR_4
#undef XDEBUG_ERROR_5
#undef XDEBUG_ERROR_6
#undef XDEBUG_ERROR_7
#undef XDEBUG_ERROR_8
#undef XDEBUG_ERROR_9
#undef XDEBUG_ERROR_10

#define XDEBUG_ERROR_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_ERROR_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_ERROR_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_ERROR_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_ERROR_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_ERROR_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_ERROR_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_ERROR_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_ERROR_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_ERROR_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_ERROR_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif                       /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#ifdef XDEBUG_WARNING_0
#undef XDEBUG_WARNING_0
#undef XDEBUG_WARNING_1
#undef XDEBUG_WARNING_2
#undef XDEBUG_WARNING_3
#undef XDEBUG_WARNING_4
#undef XDEBUG_WARNING_5
#undef XDEBUG_WARNING_6
#undef XDEBUG_WARNING_7
#undef XDEBUG_WARNING_8
#undef XDEBUG_WARNING_9
#undef XDEBUG_WARNING_10

#define XDEBUG_WARNING_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_WARNING_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_WARNING_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_WARNING_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_WARNING_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_WARNING_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_WARNING_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_WARNING_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_WARNING_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_WARNING_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_WARNING_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif                       /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#ifdef XDEBUG_CAUTION_0
#undef XDEBUG_CAUTION_0
#undef XDEBUG_CAUTION_1
#undef XDEBUG_CAUTION_2
#undef XDEBUG_CAUTION_3
#undef XDEBUG_CAUTION_4
#undef XDEBUG_CAUTION_5
#undef XDEBUG_CAUTION_6
#undef XDEBUG_CAUTION_7
#undef XDEBUG_CAUTION_8
#undef XDEBUG_CAUTION_9
#undef XDEBUG_CAUTION_10

#define XDEBUG_CAUTION_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_CAUTION_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_CAUTION_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_CAUTION_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_CAUTION_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_CAUTION_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_CAUTION_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_CAUTION_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_CAUTION_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_CAUTION_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_CAUTION_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif                      

#ifdef XDEBUG_MILESTONE_0
#undef XDEBUG_MILESTONE_0
#undef XDEBUG_MILESTONE_1
#undef XDEBUG_MILESTONE_2
#undef XDEBUG_MILESTONE_3
#undef XDEBUG_MILESTONE_4
#undef XDEBUG_MILESTONE_5
#undef XDEBUG_MILESTONE_6
#undef XDEBUG_MILESTONE_7
#undef XDEBUG_MILESTONE_8
#undef XDEBUG_MILESTONE_9
#undef XDEBUG_MILESTONE_10

#define XDEBUG_MILESTONE_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_MILESTONE_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_MILESTONE_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_MILESTONE_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_MILESTONE_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_MILESTONE_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_MILESTONE_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_MILESTONE_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_MILESTONE_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_MILESTONE_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_MILESTONE_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif                       /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#ifdef XDEBUG_LOW_REPORT_0
#undef XDEBUG_LOW_REPORT_0
#undef XDEBUG_LOW_REPORT_1
#undef XDEBUG_LOW_REPORT_2
#undef XDEBUG_LOW_REPORT_3
#undef XDEBUG_LOW_REPORT_4
#undef XDEBUG_LOW_REPORT_5
#undef XDEBUG_LOW_REPORT_6
#undef XDEBUG_LOW_REPORT_7
#undef XDEBUG_LOW_REPORT_8
#undef XDEBUG_LOW_REPORT_9
#undef XDEBUG_LOW_REPORT_10

#define XDEBUG_LOW_REPORT_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_LOW_REPORT_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_LOW_REPORT_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_LOW_REPORT_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_LOW_REPORT_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_LOW_REPORT_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_LOW_REPORT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_LOW_REPORT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_LOW_REPORT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_LOW_REPORT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_LOW_REPORT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif                       /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#ifdef XDEBUG_HIGH_REPORT_0
#undef XDEBUG_HIGH_REPORT_0
#undef XDEBUG_HIGH_REPORT_1
#undef XDEBUG_HIGH_REPORT_2
#undef XDEBUG_HIGH_REPORT_3
#undef XDEBUG_HIGH_REPORT_4
#undef XDEBUG_HIGH_REPORT_5
#undef XDEBUG_HIGH_REPORT_6
#undef XDEBUG_HIGH_REPORT_7
#undef XDEBUG_HIGH_REPORT_8
#undef XDEBUG_HIGH_REPORT_9
#undef XDEBUG_HIGH_REPORT_10

#define XDEBUG_HIGH_REPORT_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_HIGH_REPORT_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_HIGH_REPORT_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_HIGH_REPORT_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_HIGH_REPORT_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_HIGH_REPORT_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_HIGH_REPORT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_HIGH_REPORT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_HIGH_REPORT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_HIGH_REPORT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_HIGH_REPORT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif                       /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#ifdef XDEBUG_API_0
#undef XDEBUG_API_0
#undef XDEBUG_API_1
#undef XDEBUG_API_2
#undef XDEBUG_API_3
#undef XDEBUG_API_4
#undef XDEBUG_API_5
#undef XDEBUG_API_6
#undef XDEBUG_API_7
#undef XDEBUG_API_8
#undef XDEBUG_API_9
#undef XDEBUG_API_10

#undef XDEBUG_APIENTER_0
#undef XDEBUG_APIENTER_1
#undef XDEBUG_APIENTER_2
#undef XDEBUG_APIENTER_3
#undef XDEBUG_APIENTER_4
#undef XDEBUG_APIENTER_5
#undef XDEBUG_APIENTER_6
#undef XDEBUG_APIENTER_7
#undef XDEBUG_APIENTER_8
#undef XDEBUG_APIENTER_9
#undef XDEBUG_APIENTER_10

#undef XDEBUG_APIEXIT_0
#undef XDEBUG_APIEXIT_1
#undef XDEBUG_APIEXIT_2
#undef XDEBUG_APIEXIT_3
#undef XDEBUG_APIEXIT_4
#undef XDEBUG_APIEXIT_5
#undef XDEBUG_APIEXIT_6
#undef XDEBUG_APIEXIT_7
#undef XDEBUG_APIEXIT_8
#undef XDEBUG_APIEXIT_9
#undef XDEBUG_APIEXIT_10

#define XDEBUG_API_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_API_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", \
	_XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_API_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_API_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_API_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_API_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_API_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_API_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_API_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_API_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_API_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_APIENTER_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_APIENTER_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_APIENTER_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_APIENTER_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_APIENTER_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_APIENTER_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_APIENTER_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_APIENTER_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_APIENTER_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_APIENTER_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_APIENTER_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_APIEXIT_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_APIEXIT_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_APIEXIT_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_APIEXIT_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_APIEXIT_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_APIEXIT_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_APIEXIT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_APIEXIT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_APIEXIT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_APIEXIT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_APIEXIT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", \
    _XDEBUG_PCDB_FILE_COMP_NAME.compName, _XDEBUG_PCDB_FILE_COMP_NAME.fileName, _XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif                       /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#undef XDEBUG_CHECK1
#undef XDEBUG_CHECK2 
#undef XDEBUG_CHECK_P
#undef XDEBUG_IF_CHECK 
#undef XDEBUG_CHECK_ABORT
#undef XERR_GO 
#undef XJMP_GO
#undef XERR_GO_P
#undef XJMP_GO_P
#undef XERR_GO_S
#undef XJMP_GO_S
#undef XERR_CHECK_RAISE
#undef XERR_CHECK_RAISE_S
#undef XERR_CHECK_RAISE_P
#undef XERR_AB
#undef XERR_AB_P
#undef XERR_RAISE
#undef XERR_RECOVER

#undef XDEBUG_CONFIG_ASSERT_CALL
#define XDEBUG_CONFIG_ASSERT_CALL (void) 0u

#undef SKIP_HALT
#define SKIP_HALT(file,func,line,expr,expr_str) (0u)

#undef HALT
#define HALT(do_abort) if(do_abort) XDEBUG_ERROR_0(0u, "***** XDEBUG_HALT*****"); 

#undef ABORT_FUNC
#define ABORT_FUNC(do_abort, text, filename, linenum, expression) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("**** XDEBUG_ASSERT failed in file %s, L:%d on %s\n",filename,linenum,expression)

#undef XDEBUG_ASSERT
#undef XDEBUG_ASSERT_ZERO

#define XDEBUG_ASSERT(expression) \
((expression) \
 ? (void) 1u \
 : ((XDEBUG_CONFIG_ASSERT_CALL),\
 (void) ABORT_FUNC(1u, "**** XDEBUG_ASSERT failed on:", __FILE__,  __LINE__, #expression) \
   ) \
)


    /* Error Checking Macros */
    /* XDEBUG_ASSERT will test the given condition, and continue if it's true. If it's false, it will trigger an Abort */

    /* XDEBUG_CHECK1 and _CHECK2 will test the given condition, and continue silently if it's true. If it's false, it will print an error. */
    /* These can be used in statements [if (XDEBUG_CHECK1(foo==bar)) { ... } else { ... } ], or on their own [XDEBUG_CHECK1(foo==bar);]. If used as a standalone statement, it will evaluate to a statement with no side effects; prefix with (void) to prevent the Lint warning [(void) XDEBUG_CHECK1(foo==bar);] */
    /*lint -save -e522 */
#define XDEBUG_CHECK1(expression)	((expression) ? 1u : (XDEBUG_ERROR_1(0u, "***** XDEBUG_CHECK failed on: %s", #expression), 0u))
    /*lint -restore */
    /* CHECK1_P takes two parameters, and tests if they're equal. If not, it prints a warning, with their values */
    /*lint -save -e960 *//* Allow multiple quotations */
#define XDEBUG_CHECK_P(p1,p2)	(((p1)==(p2)) ? 1u : (XDEBUG_ERROR_6(0u, "***** XDEBUG_CHECK_P %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) p1, (int) p1, (int) p2, (int) p2), 0u))
    /*lint -restore */

#define XDEBUG_CHECK2 XDEBUG_CHECK1
#define XDEBUG_IF_CHECK XDEBUG_CHECK1
#define XDEBUG_CHECK_ABORT(expression) ((expression) ? 1u : \
    (ABORT_FUNC(SKIP_HALT(_XDEBUG_PCDB_FILE_COMP_NAME.fileName,\
	_XDEBUG_PCDB_FUNC_NAME.funcName,__LINE__,expression, #expression),\
	"**** XDEBUG_ASSERT failed on:", __FILE__,  __LINE__, #expression), 0u))

    /* XERR_GO will test the given condition, and jump to the exit point if it fails */
#define XERR_GO(expression) \
    do { \
	if (!(expression)) { \
	    XDEBUG_ERROR_1(0u, "**** XERR_GO: %s failed", #expression); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
#define XJMP_GO(expression) \
    do { \
	if (!(expression)) { \
	    XDEBUG_API_1(0u, "**** XJMP_GO: %s failed", #expression); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
    /*lint -save -e960 *//* Allow multiple quotations */
#define XERR_GO_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    XDEBUG_ERROR_6(0u, "***** XERR_GO_P: %s != %s (%d/0x%X != %d/0x%X)",\
		#p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
#define XJMP_GO_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    XDEBUG_API_6(0u, "***** XJMP_GO_P: %s != %s (%d/0x%X != %d/0x%X)", \
		#p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
#define XERR_GO_S(expression) \
    do { \
	if (!(expression)) { \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
#define XJMP_GO_S(expression) XERR_GO_S(expression)
#define XERR_CHECK_RAISE(expression,stat,err) \
    do { \
	if (!(expression)) { \
	    XDEBUG_ERROR_1(0u, "**** XERR_CHECK_RAISE: %s failed", #expression); \
	    stat = (err); \
	    XDEBUG_ERROR_2(0u, "**** XERR_CHECK_RAISE: Setting %s to %s", #stat, #err); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
#define XERR_CHECK_RAISE_S(expression,stat,err) \
    do { \
	if (!(expression)) { \
	    stat = (err); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
#define XERR_CHECK_RAISE_P(p1,p2,stat,err) \
    do { \
	if (!((p1) == (p2))) { \
	    XDEBUG_API_6(0u, "***** XERR_CHECK_RAISE_P: %s != %s (%d/0x%X != %d/0x%X)",\
		#p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    stat = (err); \
	    XDEBUG_ERROR_2(0u, "**** XERR_CHECK_RAISE: Setting %s to %s", #stat, #err); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
    /*lint -restore */

    /* XERR_AB is like XERR_GO, but attempts to halt on an assert. If the assert is disabled, it still jumps to the exit point */
    /*lint -save -e960 *//* Allow multiple quotations */
#define XERR_AB(expression) \
    do { \
	if (!(expression)) { \
	    XDEBUG_ERROR_1(0u, "**** XERR_AB: %s failed", #expression); \
	    (void) ABORT_FUNC(!(SKIP_HALT(_XDEBUG_PCDB_FILE_COMP_NAME.fileName,\
		_XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__, expression, #expression)),\
		"**** XERR_AB failed!", __FILE__,  __LINE__, #expression); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)

#define XERR_AB_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    XDEBUG_ERROR_6(0u, "***** XERR_AB_P: %s != %s (%d/0x%X != %d/0x%X)",\
		#p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    (void) ABORT_FUNC(!(SKIP_HALT(_XDEBUG_PCDB_FILE_COMP_NAME.fileName, \
		_XDEBUG_PCDB_FUNC_NAME.funcName, __LINE__, (p1) == (p2), #p1 "==" #p2)),\
		"**** XERR_AB_P failed!", __FILE__,  __LINE__, #p1 "==" #p2 ); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
    /*lint -restore */

    /* XERR_RAISE will set the given variable to the given error code, and jump to the exit point. */
    /*lint -save -e960 *//* Allow multiple quotations */
#define XERR_RAISE(stat, err) \
    do { \
	stat = (err); \
	XDEBUG_ERROR_2(0u, "**** XERR_RAISE: Setting %s to %s", #stat, #err); \
	goto __XDEBUG_EXIT_LABEL; \
    } while (0)
    /*lint -restore */
    /* XERR_RECOVER(stat) resets the given variable to XSTATUS_OK. */
#define XERR_RECOVER(stat) \
    do { \
	stat = XSTATUS_OK; \
	XDEBUG_ERROR_1(0u, "**** XERR_RECOVER: Resetting %s", #stat); \
    } while (0)
#endif

#endif /*_PCDB_DIRECT_DEBUG_H_*/
