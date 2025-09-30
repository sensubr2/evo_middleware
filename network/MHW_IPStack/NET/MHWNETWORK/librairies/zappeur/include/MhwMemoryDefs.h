#ifndef  _MHWMEMORYDEFS_H_
#define  _MHWMEMORYDEFS_H_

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

/*! \file MhwMemory.h
  \brief Memory Manager public interfaces 
  \author Hassan TALEB
  \date 1998-2001
 */
/*!\addtogroup MEMORY
 * Memory management interfaces
 * @{
 */

/* Errors for module MhwMemory */
#define ERR_MEMORY_NONE 0
#define ERR_MEMORY_UNKNOWN -1
#define _ERR_MEMORY_FIRST -100

enum
{
  ERR_MEMORY_SYSTEM = _ERR_MEMORY_FIRST, /**<*/
  ERR_MEMORY_UNINITIALIZED, /**<*/
  ERR_MEMORY_INVALID_PARAMETER, /**<*/
  ERR_MEMORY_NULL_POINTER, /**<*/
  ERR_MEMORY_BAD_ALIGNMENT, /**<*/
  ERR_MEMORY_TOO_MANY_MARK_FCT, /**<*/
  ERR_MEMORY_NOT_HANDLE, /**<*/
  ERR_MEMORY_NOT_BLOCK, /**<*/
  ERR_MEMORY_NOT_ALLOCATOR_ELEM, /**<*/
  ERR_MEMORY_CORRUPTED, /**<*/
  ERR_MEMORY_NO_MORE_HANDLE, /**<*/
  ERR_MEMORY_NO_MORE_BLOCK, /**<*/
  ERR_MEMORY_BLOCK_LOCKED, /**<*/
  ERR_MEMORY_NOT_FREE, /**<*/
  ERR_MEMORY_ALREADY_FREE, /**<*/
  ERR_MEMORY_INVALID_MARKER, /**<*/
  ERR_MEMORY_ALREADYDONE   /**<*/
};

/*
 * Use the following macro to create a new handle type to a
 * specific object TYPE.
 * Use it in conjunction with the macro MHW_MEM_OBJECT_OF(handle).
 */
typedef   struct   _MhwMemAllocator   MhwMemAllocator;

#define   MHW_MEM_TYPEDEF_HANDLE(BASETYPE, HANDLETYPE)   \
typedef struct { BASETYPE object; void *methodTable; } HANDLETYPE

#define   MHW_MEM_DEFINE_HANDLE_TO(TYPE)   \
MHW_MEM_TYPEDEF_HANDLE(TYPE *, H##TYPE)

MHW_MEM_TYPEDEF_HANDLE(void *, MhwMemHandle); 

/*!
\hideinitializer
\brief  Points to the data zone relative to the handle
*/
#define   MHW_MEM_OBJECT_OF(HANDLE)      ((HANDLE)->object)

/*!
\hideinitializer
\brief  Points to the methods field relative to the Java object 
*/
#define   MHW_MEM_METHODS_OF(HANDLE)   ((HANDLE)->methodTable)

/* Define a basic handle to anything */
MHW_MEM_DEFINE_HANDLE_TO(void);


/*!
\hideinitializer
\brief  Points to the data zone relative to the handle
*/
#define   unhand(HANDLE)   MHW_MEM_OBJECT_OF(HANDLE)

#define   HandleTo(TYPE)   \
     typedef struct H##TYPE { Class##TYPE *object; void *methodTable; } H##TYPE


extern int check_option;
extern int check_method;
extern int check_value;
/*#define DEBUG_CHECK_BLOCK */

#ifdef DEBUG_CHECK_BLOCK 

#undef PTRACE_EXIT
#   define   PTRACE_EXIT(LEVEL, MESSAGE, EXIT)    \
MhwMemCheckFreeList(1),EXIT

#undef PTRACE_ENTER
#   define   PTRACE_ENTER(LEVEL, MESSAGE)   \
MhwMemCheckFreeList(0)

#undef PTRACE_VOID_EXIT
#   define   PTRACE_VOID_EXIT(LEVEL, MESSAGE)   \
MhwMemCheckFreeList(1)
#endif 

#define DEBUG_CHECK_FREE_MAGIC 1
#define DEBUG_CHECK_FREE_LIST 2
#define DEBUG_CHECK_HANDLE_BLOCK 3
#define DEBUG_CHECK_MEMORY 4
#define DEBUG_CHECK_STAT 5
#define DEBUG_CHECK_SPEC_POOL 6

/*McmFlafgs, to be used as MhwMemCheckMemory parameter.*/
 /* Value from 0 to 15 reserved
  * For backward compatibility.*/

enum
{
  mcmStatus   =    0x00000010,
  mcmPoolSize   =  0x00000020,
  mcmUsedHandle  =   0x00000040,
  mcmUsedMovable  =  0x00000080,
  mcmUsedStatic  =   0x00000100,
  mcmFreeHandle  =   0x00000200,
  mcmFreeHandleList = 0x00000400,
  mcmFreeBlock  =  0x00000800,
  mcmFreeBlockList =  0x00001000,
  mcmFreeBlockListCount =  0x00002000,

  mcmUsed  = (mcmUsedHandle | mcmUsedMovable | mcmUsedStatic),
  mcmFree  = (mcmFreeHandle | mcmFreeBlock),
  mcmLists = (mcmFreeHandleList | mcmFreeBlockListCount |
  mcmFreeBlockList),

  mcmAll = (mcmPoolSize | mcmUsed | mcmFree | mcmLists)
} ;


enum
{
 
  memUsedWriteMagic  = 0x00000001,
  memUsedReadMagic  = 0x00000002,

  memUsedWriteC  =0x00000004,
  memUsedReadC  = 0x00000008,

  memUsedWriteFree  = 0x00000010,
  memUsedReadFree = 0x00000020,

  memUsedWriteRange  = 0x00000040,
  memUsedReadRange = 0x00000080,

  memUsedAllMagic = (0x00000001 | 0x00000002),
  memUsedAllC = (0x00000004 | 0x00000008),
  memUsedAllFree = (0x00000010 | 0x00000020),
  memUsedAllRange = (0x00000080 | 0x00000040),

  memAll = (memUsedAllFree | memUsedAllC | memUsedAllMagic | memUsedAllRange)
} ;

	typedef struct _MemPtrInfos MemPtrInfos;
	struct _MemPtrInfos
	{
		int			poolNumber;
		int			offset;
		int			isUsed;
		int			isLocked;
		int			isCorrupted;
		MhwMemHandle	                  *objectHandle;
		/* Keep it last to allow check of changes in the struct */
		void			*ptr;
	};

	typedef	struct _MemPartitionStruct	MemPartitionStruct;
	struct _MemPartitionStruct
	{
		unsigned int		nbBuffers;
		unsigned int		bufferSize;
	};

	typedef	struct _MemPoolStruct	MemPoolStruct;
	struct _MemPoolStruct
	{
		unsigned int		numberPool;
		unsigned int		size;
		unsigned int		numberObject;
	};

	typedef	struct _MemStaticPoolStruct	MemStaticPoolStruct;
	struct _MemStaticPoolStruct
	{
		unsigned int	numberPool;
		unsigned int	size;
		unsigned int	numberObject;
	};

	typedef   struct   _MhwMemAllocatorPool   MhwMemAllocatorPool;
	struct	_MhwMemAllocatorPool
	{
		MhwMemAllocatorPool *nextAllocator;
		unsigned int	elemUnitSize;
		unsigned int	elemSize;
		unsigned int  	elemNumber;
		unsigned int 	totalFree;
		unsigned int	firstFreeIndex; /* The index of the first free bloc */
		unsigned int	allocatedCount; /* The number of allocated blocs */
		unsigned int  	max_alloc;
		char		data[1];
	};


#endif /*_MHWMEMORYDEFS_H_*/
