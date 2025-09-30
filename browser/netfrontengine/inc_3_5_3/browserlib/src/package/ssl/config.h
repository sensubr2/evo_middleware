/*
	config.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CONFIG_H
#define SLIM_CONFIG_H

/*                 */
/* compiler config */
/*                 */

#pragma warning(disable:4127 4699 4705 4100 4018 4701 4206 4786)
	/*
		4127:	conditional expression is constant
		4699:	Note: pre-compiled header usage information message
		4705:	statement has no effect
		4100:	'identifier' : unreferenced formal parameter
		4701:	local variable 'name' may be used without having been initialized
		4206:	nonstandard extension used : translation unit is empty
	*/

#ifdef __cplusplus
#define SLIM_CONFIG_CC_NIL (0)
#else
#define SLIM_CONFIG_CC_NIL ((void *)0)
#endif
#define SLIM_CONFIG_CC_UI8JUST unsigned char
#define SLIM_CONFIG_CC_SI8 signed char
#define SLIM_CONFIG_CC_SI16 short
#define SLIM_CONFIG_CC_UI16 unsigned short
#define SLIM_CONFIG_CC_SI32 int
#define SLIM_CONFIG_CC_UI32 unsigned int
#define SLIM_CONFIG_CC_UIADDR unsigned int
#define SLIM_CONFIG_CC_UICPU unsigned int
#define SLIM_CONFIG_CC_UICPU_BITS 32
#define SLIM_CONFIG_CC_CONST const
#define SLIM_CONFIG_CC_STRUCTALIGN	4
#define SLIM_CONFIG_CC_DOUBLE double

#define SLIM_CONFIG_CC_PEEK_16_NE_AL(a) (*(unsigned short *)(a))
#define SLIM_CONFIG_CC_PEEK_16_NE_UA(a) (*(unsigned short *)(a))
#define SLIM_CONFIG_CC_PEEK_16_LE_AL(a) (*(unsigned short *)(a))
#define SLIM_CONFIG_CC_PEEK_16_LE_UA(a) (*(unsigned short *)(a))
#define SLIM_CONFIG_CC_PEEK_16_BE_AL(a) (((*(unsigned char *)(a)) << 8) | (*((unsigned char *)(a) + 1)))
#define SLIM_CONFIG_CC_PEEK_16_BE_UA(a) (((*(unsigned char *)(a)) << 8) | (*((unsigned char *)(a) + 1)))
#define SLIM_CONFIG_CC_PEEK_32_NE_AL(a) (*(unsigned int *)(a))
#define SLIM_CONFIG_CC_PEEK_32_NE_UA(a) (*(unsigned int *)(a))
#define SLIM_CONFIG_CC_PEEK_32_LE_AL(a) (*(unsigned int *)(a))
#define SLIM_CONFIG_CC_PEEK_32_LE_UA(a) (*(unsigned int *)(a))
#define SLIM_CONFIG_CC_PEEK_32_BE_AL(a)											\
	(((*(unsigned char *)(a)) << 24) | ((*((unsigned char *)(a) + 1)) << 16)	\
		| ((*((unsigned char *)(a) + 2)) << 8) | (*((unsigned char *)(a) + 3)))
#define SLIM_CONFIG_CC_PEEK_32_BE_UA(a)											\
	(((*(unsigned char *)(a)) << 24) | ((*((unsigned char *)(a) + 1)) << 16)	\
		| ((*((unsigned char *)(a) + 2)) << 8) | (*((unsigned char *)(a) + 3)))

#define SLIM_CONFIG_CC_POKE_16_NE_AL(a,v) (*(unsigned short *)(a) = (v))
#define SLIM_CONFIG_CC_POKE_16_NE_UA(a,v) (*(unsigned short *)(a) = (v))
#define SLIM_CONFIG_CC_POKE_16_LE_AL(a,v) (*(unsigned short *)(a) = (v))
#define SLIM_CONFIG_CC_POKE_16_LE_UA(a,v) (*(unsigned short *)(a) = (v))
#define SLIM_CONFIG_CC_POKE_16_BE_AL(a,v) (*(unsigned short *)(a) = ((((v) >> 8) & 0x00FF) | (((v) << 8) & 0xFF00)))
#define SLIM_CONFIG_CC_POKE_16_BE_UA(a,v) (*(unsigned short *)(a) = ((((v) >> 8) & 0x00FF) | (((v) << 8) & 0xFF00)))
#define SLIM_CONFIG_CC_POKE_32_NE_AL(a,v) (*(unsigned int *)(a) = (v))
#define SLIM_CONFIG_CC_POKE_32_NE_UA(a,v) (*(unsigned int *)(a) = (v))
#define SLIM_CONFIG_CC_POKE_32_LE_AL(a,v) (*(unsigned int *)(a) = (v))
#define SLIM_CONFIG_CC_POKE_32_LE_UA(a,v) (*(unsigned int *)(a) = (v))
#define SLIM_CONFIG_CC_POKE_32_BE_AL(a,v)	\
	(*(unsigned int *)(a) =					\
	((((v) >> 24) & 0x000000FF) | (((v) >> 8) & 0x0000FF00) | (((v) << 8) & 0x00FF0000) | (((v) << 24) & 0xFF000000)))
#define SLIM_CONFIG_CC_POKE_32_BE_UA(a,v)	\
	(*(unsigned int *)(a) =					\
	((((v) >> 24) & 0x000000FF) | (((v) >> 8) & 0x0000FF00) | (((v) << 8) & 0x00FF0000) | (((v) << 24) & 0xFF000000)))

/* color */
#define SLIM_CONFIG_COLOR_RGB

/*                 */
/* behavior config */
/*                 */
/* #define SLIM_CONFIG_DUMP */
/* #define SLIM_CONFIG_DEBUG */
/* #define SLIM_CONFIG_MEMORY_DEBUG */
/* #define SLIM_CONFIG_MEMORY_CHECKOW_DEBUG */
/* #define SLIM_CONFIG_MEMNODE_DEBUG */
#define SLIM_CONFIG_MORESPEED
#define SLIM_CONFIG_NOMULTITHREAD
	/* Do not undefine this configuration. Multi-threading will be supported some time or other */
#undef SLIM_CONFIG_OBJ_USEBAG
/* #define SLIM_CONFIG_MEMORY_ALTERNATIVE */
/* #include <slim/basis/memory_a.h> */
#undef SLIM_CONFIG_MEMORY_PROTECT_DEBUG
	/* add slim_memory_protect.c to makefile */

/* do not touch below */

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
#define SLIM_CONFIG_MEMORY_NOALTERNATIVE
#else
#undef SLIM_CONFIG_MEMORY_DEBUG
#undef SLIM_CONFIG_MEMNODE_DEBUG
#endif
#ifndef SLIM_CONFIG_DEBUG
#define SLIM_CONFIG_NODEBUG
#endif
#ifndef SLIM_CONFIG_MEMORY_DEBUG
#define SLIM_CONFIG_MEMORY_NODEBUG
#endif
#ifndef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
#define SLIM_CONFIG_MEMORY_CHECKOW_NODEBUG
#endif
#ifndef SLIM_CONFIG_MEMNODE_DEBUG
#define SLIM_CONFIG_MEMNODE_NODEBUG
#undef SLIM_CONFIG_MEMNODE_DEBUG_ID
#endif
#ifndef SLIM_CONFIG_MEMNODE_DEBUG_ID
#define SLIM_CONFIG_MEMNODE_NODEBUG_ID
#endif
#ifndef SLIM_CONFIG_MORECOMPACT
#define SLIM_CONFIG_MORESPEED
#endif
#ifndef SLIM_CONFIG_NOMULTITHREAD
#define SLIM_CONFIG_MULTITHREAD
#endif
#ifndef SLIM_CONFIG_OBJ_USEBAG
#define SLIM_CONFIG_OBJ_NOUSEBAG
#endif

#define SLIM_FROM_PUSH(from)		{}
#define SLIM_FROM_POP()				{}
#define SLIM_FROM_SAVE(from, save)	{}
#define SLIM_FROM_RESTORE(arg)		{}


#endif
