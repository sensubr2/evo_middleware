/*                                                                        */
/* EBS.H  - EBS header file                Version 2.5                    */
/*                                                                        */
/*   EBS - RTIP                                                           */
/*                                                                        */
/*   Copyright Peter Van Oudenaren , 1993                                 */
/*   All rights reserved.                                                 */
/*   This code may not be redistributed in source or linkable object form */
/*   without the consent of its author.                                   */
/*                                                                        */
/*    Module description:                                                 */
/*        This file contains prototypes constants and structure           */
/*        declarations required to build RTIP and RTFS libraries and      */
/*        applications.                                                   */
/*        There should be no need to change values in this file.          */
/*                                                                        */
#ifndef __EBS__
#define __EBS__ 1

#ifdef __cplusplus
#define RTIP_CDECL(X)  extern "C" {X}
#else
#define RTIP_CDECL(X)  X
#endif

#ifdef _UCOS
#define INCLUDE_TASK_ISRS 0
#else
#include "osint.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif



#if (KS_USE_ASCII_LIB)
/* *********************************************************************   */
/* ******           Maros for use of standard ANSII library ************   */
/* *********************************************************************   */

#define tc_strcpy(A,B)      strcpy((A),(B))
#define tc_strlen(A)        strlen((A))
#define tc_strcat(A,B)      strcat((A),(B))
#define tc_sprintf          sprintf
#define tc_vsprintf(LEN, A,B,C)  vsprintf((A),(B),(C))

#define tc_strncpy(A,B,C)   strncpy((A),(B),(size_t)(C))
#define tc_memmove(A,B,C)   memmove((A),(B),(size_t)(C))
#define tc_strncat(A,B,C)   strncat((A),(B),(size_t)(C))
#define tc_strcmp(A,B)      strcmp((A),(B))
#define tc_strncmp(A,B,C)   strncmp((A),(B),(size_t)(C))
/* #define tc_stricmp(A,B)     stricmp((A),(B)) */
/* #define tc_strnicmp(A,B,C)  strnicmp((A),(B),(C)) */
#define tc_strstr(A,B)      strstr((A),(B))
#define tc_strchr(A,B)      strchr((A),(B))
#define tc_strrchr(A,B)     strrchr((A),(B))
/*#define tc_stristr            stristr   */
/* #if (!NET186)                          */
#define tc_toupper(A)       toupper((A))
#define tc_isupper(A)       isupper((A))
#define tc_tolower(A)       tolower((A))
#define tc_isdigit(A)       isdigit((A))
#endif

/* *********************************************************************   */
/* ******           Function prototypes common to rtip/rtfs ************   */
/* *********************************************************************   */

/* CALLBACKS   */
void aos_wr_screen_string(PFCCHAR in_string, BOOLEAN from_interrupt);
void aos_wr_interrupt_string(void);
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
void raw_mode_in_char(byte c);
#endif
#if (defined(INCLUDE_PPP) || INCLUDE_SLIP)
void rs232_connection_lost(int iface_no);
#endif

/* File OSPORT.C   */
void         ks_sleep(word);
dword        ks_get_ticks(void);
#ifndef _UCOS
	int          ks_kernel_init(void);
	void         ks_kernel_run(void);
	BOOLEAN      os_spawn_task(int task_class, PEBS_TASKENTRY entry_point, 
	                           PFVOID v0, PFVOID v1, PFVOID v2, PFVOID v3);
	BOOLEAN      ks_hook_interrupt(int irq, PFVOID piface, RTIPINTFN_POINTER c_strategy, RTIPINTFN_POINTER c_interrupt, int c_arg);
	void         ks_mask_isr_on(int irq);
	void         ks_mask_isr_off(int irq);
#endif	/* ifndef _UCOS */

int          ks_get_task_index(void);

/* File OSENV.C   */
/* see rtip.h for list of prototypes */

/* File OSINT.C   */

/* File TASKS.c   */
#ifndef _UCOS
void tc_timer_main(void);
#endif	/* ifndef _UCOS */

/* File TOOLS.c   */
#if (KS_ARGSUSED == ARGSUSED_FUNC)
void      argsused_pvoid(PFVOID p);  /* Use these to keep the compiler happy  */
void      argsused_int(int i);       /* in a few places */
#endif

int       set_errno(int error);

/* !KS_USE_ASCII_LIB   */
#ifndef tc_strlen
int       tc_strlen(PFCCHAR string);
#endif
#ifndef tc_strcpy
PFCHAR    tc_strcpy(PFCHAR targ, PFCCHAR src);
#endif
#ifndef tc_strcat
PFCHAR    tc_strcat(PFCHAR targ, PFCCHAR src);
#endif
#ifndef tc_strncat
PFCHAR    tc_strncat(PFCHAR targ, PFCCHAR src, const int n);
#endif
#ifndef tc_strncpy
int       tc_strncpy(PFCHAR targ, PFCCHAR src, const int n);
#endif
#ifndef tc_strcmp
int       tc_strcmp(PFCCHAR s1, PFCCHAR s2);
#endif
#ifndef tc_stricmp
int       tc_stricmp(PFCCHAR s1, PFCCHAR s2);
#endif
#ifndef tc_strncmp
int       tc_strncmp(PFCCHAR s1, PFCCHAR s2, const int n);
#endif
#ifndef tc_strnicmp
int       tc_strnicmp(PFCCHAR s1, PFCCHAR s2, const int n);
#endif
#ifndef tc_stristr
PFCHAR tc_stristr(PFCHAR str, PFCCHAR find_str);
#endif
#ifndef tc_strstr
PFCHAR    tc_strstr(PFCCHAR str, PFCCHAR find_str);
#endif
#ifndef tc_strchr
PFCHAR    tc_strchr(PFCCHAR str, const char find_chr);
#endif
#ifndef tc_isdigit
int       tc_isdigit(char ch);
#endif
#ifndef tc_memmove
void      tc_memmove(PFVOID to, PFCVOID fr, int n);
#endif
#ifndef tc_sprintf
int       tc_sprintf(PFCHAR wh, const char * f, ...);
#endif
#ifndef tc_atoi
int       tc_atoi(PFCHAR s);
#endif
#ifndef tc_atol
long      tc_atol(PFCHAR s);
#endif
#ifndef tc_ltoa
PFCHAR    tc_ltoa(long int num, PFCHAR dest, int  base);
#endif
#ifndef tc_itoa
PFCHAR    tc_itoa(int  num, PFCHAR dest, int  base);
#endif
#ifndef tc_ultoa
PFCHAR    tc_ultoa(unsigned long value, PFCHAR string, int radix);
#endif


#ifdef __cplusplus
}
#endif


#endif /* __EBS__ */
