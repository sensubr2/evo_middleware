/* ---------------------------------------------------------------------------
             Copyright (c) 1998, OpenTV, Inc.
 -----------------------------------------------------------------------------

                 Mountain View.  July 06, 1998

 -----------------------------------------------------------------------------

 FILENAME:      custom.h REVISION:1.3
 LAST MODIFIED: 06/14/99 at 14:35:07

 ----------------------------------------------------------------------------*/
#ifndef __CUSTOM_H__
#define __CUSTOM_H__

#ifndef __mips__
#define __mips__
#define __BIG_ENDIAN__
#define __LONG_INT__
#define __LONG_ALIGN__
#define __FLAT__
#define inline __inline
#endif /* __mips__ */

#include <stddef.h>

typedef unsigned long	opentv_pid_t;
typedef unsigned long	semaphore_id_t;
typedef unsigned long	kernel_state;
 
/* extern kernel_state critical_start(void); */
/* extern void critical_stop(kernel_state state); */

/*
//typedef unsigned long	UI32;
//typedef unsigned char 	UI8;
//typedef UI8	MMAC_BOOL; 
 */

typedef struct
{
	void *addr;
   size_t size;
	unsigned char builtin;
}segment;

typedef struct
{
	segment	mem;
	void *next;
} segList;
 
extern int  OTV_is_memprot(void *address);
extern void OTV_memprot(void *address);
extern void OTV_should_stay_in_same_segment(void *fp1, size_t size);
extern void Set_C0_SR(unsigned long);
extern unsigned long Get_C0_SR(void);

extern segList OcodeApp;
extern unsigned long directSegmentSize;
extern int numFarSegments;

__inline kernel_state critical_start(void) {volatile unsigned long mask; \
	mask = 	Get_C0_SR(); Set_C0_SR(mask & 0xFFFF00FE); return mask;}
#define critical_stop(previous_state) Set_C0_SR(previous_state)

/* __inline is_memprot( voidF address ) {\ */
/* 	if (address >= OcodeApp.mem.addr && address <= (void *)((UI32)OcodeApp.mem.addr + OcodeApp.mem.size))\ */
/* 	{return FALSE;}OTV_is_memprot(address);} */
__inline void (memprot)(void* address ) {\
	if (address	>= OcodeApp.mem.addr && address <= (void *)((unsigned long)OcodeApp.mem.addr + OcodeApp.mem.size))\
	{return;}OTV_memprot(address);}
/* __inline void should_stay_in_same_segment( voidF fp1, size_t offset )	{\ */
/* 	if (fp1 >= OcodeApp.mem.addr && \ */
/* 		(void*)((UI32)fp1 + offset - 1) <= (void*)((UI32)OcodeApp.mem.addr + OcodeApp.mem.size))\ */
/* 	{return;}OTV_should_stay_in_same_segment(fp1, offset);} */


#endif /* __CUSTOM_H__ */

