/*
	(public) tmtank.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PUBLIC_MEMORY_TANK_H_MODULE
#define SLIM_PUBLIC_MEMORY_TANK_H_MODULE
SLIM_BEGIN_C_LINKAGE

/*
 * This file defines tank memory specific APIs and types.
 */

/* Tank Peer Procs (platform dependent memory allocator) */

typedef void *(*TankPeerAllocProc)(slim_int in_size);
typedef void *(*TankPeerReallocProc)(void *in_mem, slim_int in_size);
typedef void (*TankPeerFreeProc)(void *in_mem);

struct TTankPeerProcs_ {
    TankPeerAllocProc fTankPeerAllocProc;
    TankPeerReallocProc fTankPeerRellocProc;
    TankPeerFreeProc fTankPeerFreeProc;
};
typedef struct TTankPeerProcs_ TTankPeerProcs;

/* Tank Information */

struct TTankInfo_ {
    slim_int fMaxTotalBytes;
    slim_int fMinSubTankBytes;
	slim_bool fAutoExtend;
};
typedef struct TTankInfo_ TTankInfo;

/* Attach tanks */

typedef slim_opaque TAttachTank;

/*
 * MemNode
 */

struct TTankMemNode_ {
	slim_handle *fHandles;
	slim_int fHandleSize;
	slim_int fUsedPages;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_int fFrom;
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	slim_int fID;
#endif /* defined(SLIM_CONFIG_MEMNODE_DEBUG) */
};
typedef struct TTankMemNode_ TTankMemNode;

#ifdef SLIM_CONFIG_POINTER_MEMNODE

struct TPtrMemNode_ {
	slim_handle *fHandles;
	slim_byte **fPtrs;
	slim_int fHandleSize;
	slim_int fUsedPages;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_int fFrom;
#endif
#ifdef SLIM_CONFIG_PTRMEMNODE_DEBUG
	slim_int fID;
#endif
};
typedef struct TPtrMemNode_ TPtrMemNode;

#endif /* SLIM_CONFIG_POINTER_MEMNODE */

/* Prototypes */

/* Common API. */
#ifdef SLIM_CONFIG_MEMORY_DEBUG
/* not SLIM_API */ void *slim_tank_memory_debug_memory_to_tank(void *in_address);
/* not SLIM_API */ void *slim_tank_memory_debug_next_tank(void *in_tank);
/* not SLIM_API */ slim_bool slim_tank_memory_debug_get_tanknum(void *in_tank, slim_int *out_tanknum, slim_int *out_alltanknum);
/* not SLIM_API */ slim_int slim_tank_memory_test(slim_int in_count);
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

SLIM_END_C_LINKAGE
#endif /* !defined(SLIM_PUBLIC_MEMORY_TANK_H_MODULE) */
