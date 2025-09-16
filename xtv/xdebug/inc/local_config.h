/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Per-platform configuration options for XDEBUG
  Defines that are per-platform belong here, not in the makefile

  \*****************************************************************************/
#ifndef _LOCAL_CONFIG_H_
#define _LOCAL_CONFIG_H_

/* FIXME Ugly hack pt 2 -- see the explanation in xdebug_api.h */
#undef XDEBUG_MAX_MSG_LEN

/* Special Cases (which really ought to be fixed...) */
#ifdef XDEBUG_CONFIG_POST_MORTEM_BROKEN_FOXTEL_PVR2
extern XULONG   XDEBUG_post_mortem_ULONG_buf[];
extern XULONG   XDEBUG_post_mortem_ULONG_buf_size;
#define XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE  (XDEBUG_post_mortem_ULONG_buf_size*sizeof(unsigned long))
#define XDEBUG_CONFIG_POST_MORTEM_ADDRESS    ((XUCHAR *)&XDEBUG_post_mortem_ULONG_buf)
#ifdef NO_SUPPORT_FOR_POST_MORTEM_BUFFER
#undef XDEBUG_CONFIG_POST_MORTEM_STANDARD
#undef XDEBUG_CONFIG_POST_MORTEM_ADDRESS
#undef XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE
#define XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE (130u*1024u)
#endif
#endif



#ifdef XDEBUG_CONFIG_POST_MORTEM_BROKEN_FOXTEL_IQ2
extern XULONG   XDEBUG_post_mortem_ULONG_buf[];
extern XULONG   XDEBUG_post_mortem_ULONG_buf_size;
/* For IQ2 Pace provide the size is in characters */
#define XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE  (XDEBUG_post_mortem_ULONG_buf_size)
/* For IQ2 the Pace variable contains the address of the buffer */
#define XDEBUG_CONFIG_POST_MORTEM_ADDRESS      ((XUCHAR *)XDEBUG_post_mortem_ULONG_buf[0])
#ifdef NO_SUPPORT_FOR_POST_MORTEM_BUFFER
#undef XDEBUG_CONFIG_POST_MORTEM_STANDARD
#undef XDEBUG_CONFIG_POST_MORTEM_ADDRESS
#undef XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE
#define XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE (130u*1024u)
#endif
#endif


#ifndef XDEBUG_CONFIG_MAX_MSG_LEN
#define XDEBUG_MAX_MSG_LEN 253u
#else
#define XDEBUG_MAX_MSG_LEN XDEBUG_CONFIG_MAX_MSG_LEN
#endif /* !XDEBUG_CONFIG_MAX_MSG_LEN */


/* Sanity checks and general definitions */
#ifdef XDEBUG_CONFIG_POST_MORTEM_STANDARD
#ifdef XDEBUG_CONFIG_POST_MORTEM_ADDRESS
#error Cannot use Standard Post Mortem with a hard coded address!
#endif
extern unsigned long _post_mortem_start;
extern unsigned long _post_mortem_end;
#define XDEBUG_CONFIG_POST_MORTEM_ADDRESS      ((XUCHAR *)_post_mortem_start)
#define XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE  (_post_mortem_end - _post_mortem_start)
#endif

#if defined(XDEBUG_CONFIG_POST_MORTEM_POSIX_SHMEM) || defined(XDEBUG_CONFIG_POST_MORTEM_LINUX)
#if defined(XDEBUG_CONFIG_POST_MORTEM_ADDRESS) || defined(XDEBUG_CONFIG_POST_MORTEM_STANDARD)
#error Cannot use POSIX Post Mortem with either Standard or an address
#endif
#define XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
extern XUCHAR  *XDEBUG_post_mortem_p;
#define XDEBUG_CONFIG_POST_MORTEM_ADDRESS ((XULONG)XDEBUG_post_mortem_p)
#endif

#ifndef XDEBUG_CONFIG_PRINTF
#error Please define XDEBUG_CONFIG_PRINTF with a console print function
#endif

#ifdef XDEBUG_CONFIG_POST_MORTEM_ADDRESS
#define XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
#endif



#ifdef NO_SUPPORT_FOR_POST_MORTEM_BUFFER
#undef XDEBUG_CONFIG_POST_MORTEM_STANDARD
#undef XDEBUG_CONFIG_POST_MORTEM_ADDRESS
#undef XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
extern XUCHAR  *XDEBUG_post_mortem_p;
#define XDEBUG_CONFIG_POST_MORTEM_ADDRESS ((XULONG)XDEBUG_post_mortem_p)
#endif

/* Default size is 66KB */
#ifndef XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE
#define XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE ((2u*1024u)+(2u*(32u*1024u)))
#endif /* !XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE */

#ifndef XDEBUG_CONFIG_POST_MORTEM_ADDRESS
extern XUCHAR  *XDEBUG_post_mortem_p;
#define XDEBUG_CONFIG_POST_MORTEM_ADDRESS ((XULONG)XDEBUG_post_mortem_p)
#endif

#ifdef XDEBUG_LEVEL_FATAL_ENABLED
#define	XDEBUG_SERIAL_OUT(format) do {if(XDEBUG_uart_ready) {(void) XDEBUG_CONFIG_PRINTF(format);}}while(0)
#ifdef XDEBUG_CONFIG_PRINTF_RECEIVES_ARGUMENTS
#define	XDEBUG_SERIAL_OUT1(format, p1)  do {if(XDEBUG_uart_ready) {(void) XDEBUG_CONFIG_PRINTF(format, p1);}} while(0)
#define	XDEBUG_SERIAL_OUT2(format, p1, p2)  do {if(XDEBUG_uart_ready) {(void) XDEBUG_CONFIG_PRINTF(format, p1, p2);}} while(0)
#else
#define	XDEBUG_SERIAL_OUT1(format, p1) do {if(XDEBUG_uart_ready) {xsnprintf(XDEBUG_Tmp_Buf,300,format, p1); (void) XDEBUG_CONFIG_PRINTF(XDEBUG_Tmp_Buf);}} while(0)
#define	XDEBUG_SERIAL_OUT2(format, p1, p2) do { if(XDEBUG_uart_ready) {xsnprintf(XDEBUG_Tmp_Buf,300,format, p1, p2); (void) XDEBUG_CONFIG_PRINTF(XDEBUG_Tmp_Buf);}} while(0)
#endif

#else												 /* nondebug */

#define XDEBUG_SERIAL_OUT(format)
#define	XDEBUG_SERIAL_OUT1(format, p1)
#define	XDEBUG_SERIAL_OUT2(format, p1, p2)

#endif											 /* nondebug */

#define XMW_Printf_Wrapper(str) XMW_Printf((XUCHAR *) str)

#endif											 /* _LOCAL_CONFIG_H_ */
