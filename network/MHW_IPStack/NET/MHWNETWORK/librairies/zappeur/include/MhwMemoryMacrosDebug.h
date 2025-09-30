#ifndef  _MHWMEMORYMACROSDEBUG_H_
#define  _MHWMEMORYMACROSDEBUG_H_

/*
 * Copyright (c) CANAL+ Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
*  be used, copied, modified, distributed or transmitted, in any form or 
*  by any means, without the prior written permission of CANAL+
 Technologies. */



/*
**  PROJET       : MHW+
**  PACKAGE      : Memory
**
**  COMPONENT    : MhwMemory.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwMemory.h,v 1.21 2001/06/08 10:52:44 htaleb Exp
$ ** 
**  CREATION     : 20 Avril 2000 (14:13) 
**  AUTHOR       : Hassan TALEB ** 
**  MODIFICATION : 31 Octobre 2003 (16:33) 
**  BY           : Mathieu GROSS (mgross)
**  EVOLUTION    : 
**  $No-Log: MhwMemory.h,v $ ** ** 
**  COMMENTS     : 
** 
*/

/*
 * When not in OPTIMIZE mode, the functions MhwMemAlloc and MhwMemFree
 * are replaced by the function MhwMemAllocDebug and MhwMemFreeDebug
 * respectively. The later functions call the former then dump some
 * informations in the dump file if it is open.
 * The same for MhwMemAllocStatic and MhwMemFreeStatic.
 * The same for MhwMemAllocMaxStatic.
 */

#ifdef MEMORY_USE_OWNER


#	define	MhwMemAlloc(SIZE, METHODS)		MhwMemAllocDebug( (SIZE), (METHODS), (const char *) 0, __FILE__, __LINE__)
#	define	MhwMemRealloc(SIZE, METHODS)  MhwMemReallocDebug((SIZE), (METHODS), (const char *) 0, __FILE__, __LINE__)
#	define MhwMemFree(HANDLE)				       MhwMemFreeDebug((HANDLE), (const char *) 0, __FILE__,	__LINE__)
#	define	MhwMemAllocStatic(SIZE)		          MhwMemAllocStaticDebug( (SIZE), (const char *) 0, __FILE__,	 __LINE__)
#	define	MhwMemAllocStaticAlign(SIZE, ALIGN)			 MhwMemAllocStaticAlignDebug( (SIZE),(ALIGN), (const char *) 0, __FILE__,   __LINE__)
#	define	MhwMemAllocMaxStatic(SIZE)						  MhwMemAllocMaxStaticDebug((SIZE),  (const char *) 0, __FILE__,	 __LINE__)
#	define	MhwMemReallocStatic(STATIC_BLOC, SIZE)			 MhwMemReallocStaticDebug( (STATIC_BLOC), (SIZE), (const char *) 0, __FILE__,	  __LINE__)
#	define MhwMemFreeStatic(STATIC_BLOC)					  MhwMemFreeStaticDebug((STATIC_BLOC),  (const char *) 0, __FILE__,	 __LINE__)
#	define	MhwMemCreateAllocator(ELEMSIZE, ELEMNUMBER, NUMBERINCREMENT)	 MhwMemCreateAllocatorDebug((ELEMSIZE), (ELEMNUMBER), (NUMBERINCREMENT), (const char *) 0, __FILE__, __LINE__)
#	define	MhwMemAllocElement(ALLOCATOR)	  MhwMemAllocElementDebug((ALLOCATOR), (const char *) 0, __FILE__, __LINE__)
#	define	MhwMemDestroyAllocator(ALLOCATOR)	  MhwMemDestroyAllocatorDebug( (ALLOCATOR), (const char *) 0, __FILE__, __LINE__)


#endif /* MEMORY_USE_OWNER */


#endif /*_MHWMEMORYMACROSDEBUG_H_*/
