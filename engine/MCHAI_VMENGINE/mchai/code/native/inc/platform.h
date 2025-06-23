/*
   (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

   The contents of this software are proprietary and confidential to
   the Hewlett-Packard Company. Use of this information is to be in
   accordance with the terms of the license agreement you entered
   into with Hewlett-Packard. Individuals having access to this
   software are responsible for maintaining the confidentiality of
   the content and for keeping the software secure when not in use.
   Transfer to any party is strictly forbidden other than as expressly
   permitted in writing by Hewlett-Packard Company.  Unauthorized
   transfer to or possession by any unauthorized party may be a
   criminal offense.

   HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED,
   INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
   SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT
   OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.

                HEWLETT-PACKARD COMPANY
                3000 Hanover St.
                Palo Alto, CA  94304
*/

#ifndef __pd_platform_h__
#define __pd_platform_h__

#include <stddef.h> /* JCW (NDS) added. I _HATE_ this. However, platform.h gets
                       included into the auto generated native code.... doh! */

#ifdef ENABLE_LP64_SUPPORT
typedef int i32;
typedef unsigned int u32;
#else
typedef long int i32;
typedef unsigned long int u32;
#endif /* ENABLE_LP64_SUPPORT */
typedef short int i16;
typedef unsigned short int u16;
typedef signed char i8;
typedef unsigned char u8;

#ifdef _WIN32
/* Only enable profiling support on Windows iADK */
#define JAVA_PROFILE
#define NAME_TREES
#define FEATURE_JAVA_REFLECTION
#endif

#ifdef FEATURE_MCHAI_DEBUGGER
#define NAME_TREES
#endif

/*Mala (NDS) Commented the below line */
/*#undef  HAVE_THREADS     JCW(NDS) added for uchai 1.2 : UNDEFed by SJC(NDS) */

#if defined(WIN32) && defined(_DEBUG)
/* Only win32 in debug mode offers a sensible platform for trapping memory leaks! */
#define MEM_DEBUG 1
#else
#define MEM_DEBUG 0
#endif

#define LOG_FILE_NAME (const char *)"VMEngine.log"

#define PROFILE_FILE_NAME (const char *)"VMEngine_profile.log"

#if MEM_DEBUG
    extern void * __cdecl _malloc_dbg(size_t,int,const char *,int);
    extern void __cdecl _free_dbg(void *,int);
    #define _NORMAL_BLOCK (1)
    #define PDalloc(size) _malloc_dbg(size,_NORMAL_BLOCK,__FILE__,__LINE__)
    #define PDfree(mem) _free_dbg(mem,_NORMAL_BLOCK);
#else /* !MEM_DEBUG */
    extern void *PDalloc(u32 num_bytes);
    extern void PDfree(void *mem);
#endif /* MEM_DEBUG */

/*
  During execution of the VM it calls the following platform dependent
  functions. Each platform needs to define these!
*/
extern void PDdbg_msg(const char *, ...);
extern void PDdbg_out_string(const char *msg);
extern void PDabort(const char *msg);
extern void PDget_curr_time(void *, u32 *psec, u32 *pusec);
extern void PDget_calendar_time(void *, u32 *psec, u32 *pusec);
extern void PDyield (i32 sec, i32 usec);
extern void PDstartup(void);
extern const char *platform_GetErrorString( u16 code );

extern i32 PDget_timezone(i32 *offset);

extern u8 *PDget_base_FD_file(void);

extern u8 *PDget_data_file(u8 *fname, u32 *fsize);

extern void PDwrite_log_file(const char *, ...);
extern void PDclose_log_file(void);
extern void PDstart_logging(void);
extern void PDstop_logging(void);

#if defined JAVA_PROFILE
/* ONLY used by the iADK on a PC to get accurate profiling times */

extern u8 gbProfilingEnabled;
extern u8 gbDumpProfile;

void PDget_profiling_time(i32 *psec, i32 *pusec);

void PDmethod_called(u8 *cls_name, u8 *meth_name, u8 *meth_desc,
				     i32 time_sec, i32 time_usec);
void PDdump_profile();
#endif /* JAVA_PROFILE */

void *memcpy(void *dst, const void *src, size_t len);
void *memmove(void *dst, const void *src, size_t len);
void *memset(void *dst, int ch, size_t len);


#define PDmemmove				memmove
#define PDmemcpy				memcpy
#define PDmemset				memset

/* Length of static string buffer to use in PDdbg_msg routine */
#define DEBUG_STR_LEN (512)

/* extended error checks */
#define CONSISTENCY_CHECKS

/* uncomment this to test simulated long support */
/* JCW un-commented */
#define USE_SIMULATED_LONG

#ifndef USE_SIMULATED_LONG

#ifdef _MSC_VER
typedef __int64 i64;
typedef unsigned __int64 u64;
#else
typedef signed long long i64;
typedef unsigned long long u64;
#endif

#else

typedef
struct _long {
	u32 lo;
	u32 hi;
} i64;


typedef struct _long u64;

i64 I64_MAKE(u32 lo, u32 hi);
i32 I64_HI(i64 l);
i32 I64_LO(i64 l);
i64 I64_ADD(i64 a, i64 b);
i64 I64_SUB(i64 a, i64 b);
i64 I64_MUL(i64 a, i64 b);
i64 I64_DIV(i64 a, i64 b);
i64 I64_REM(i64 a, i64 b);
i64 I64_NEG(i64 a);

i64 I64_SHL(i64 a, i32 b);
i64 I64_USHR(i64 a, i32 b);
i64 I64_AND(i64 a, i64 b);
i64 I64_OR(i64 a, i64 b);
i64 I64_XOR(i64 a, i64 b);
i64 I64_SHR(i64 a, i32 b);
i32 I64_CMP(i64 a, i64 b);
i32 I64_CMPZ(i64 a);


#endif  /* USE_SIMULATED_LONG */

/* NDS STB Platforms
 * ST20 - Leave off since we know this is safe.
 * MIPS - Essential this is on
 * M5   - Best keep it on for this in the interests of safety !
 * X86  - Leave on
 */
#ifndef _ICC
#define DIVISION_OVERFLOW_CHECK
/*Pentium throws division exception
when dividing the smallest negative integer by -1,
but Java spec 15.17.2 says that despite overflow
Java should not throw an exception, but result is
the same as the dividend. Therefore, im mchai.c
we must check for the for dividend == 0x80000000
and divisor == -1 in "opc_idiv" and "opc_irem"
instructions.*/
#endif /* ! _ICC */

/* Print Memory Status */
extern void PDPrintMemoryStatus(void);

#endif  /* __pd_platform_h__ */

