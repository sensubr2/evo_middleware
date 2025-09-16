#ifndef  CACHE_H
#define  CACHE_H
			 
/*************************************************************************

  NOTE: Accessing the same cache from multiple clients is not supported.
  Eventually it may be supported using a HANDLES library supporting reference
  counting and expiration identification.

**************************************************************************/

#define E_CACHE_BAD_PARAM		(XSTATUS)0x01
#define E_CACHE_BAD_HANDLE		(XSTATUS)0x02
#define CACHE_EOL	0xffff	/* end of list */

typedef XUSHORT CACHE_HANDLE;
typedef XUSHORT CLIENT_HANDLE;

struct _cache;
typedef struct _cache CACHE;

typedef enum _cache_flags {
	CACHE_FLAGS_LRU = 0x01		// use the least-recently-used swap out algorithm
} CACHE_FLAGS;

typedef XSTATUS (*CACHE_SWAPOUTCALLBACK)(
	CACHE		*cache, 
	void			*user_data,
	CACHE_HANDLE	handle
);

typedef XSTATUS (*CACHE_FLUSHCALLBACK)(void);

typedef struct _cache_init {
	CACHE_FLAGS				flags;
	CACHE_SWAPOUTCALLBACK	callback;
	XUSHORT					rec_len;
	XUSHORT					num_recs;
	void					*user_data;
	CACHE_FLUSHCALLBACK		flush_callback;
	XUSHORT					num_records_left;	/* trigger callback if > left undirty */
} CACHE_INIT;


XSTATUS CACHE_Init(
	CACHE			**cache, 
	CACHE_INIT		*init		/* NOTE: Init values are copied */
);

XSTATUS CACHE_ReplaceSwapCB(
	CACHE			**cache, 
	CACHE_SWAPOUTCALLBACK		cb		/* NOTE: Init values are copied */
);

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
XSTATUS CACHE_Term(CACHE		*cache);
#else
XSTATUS CACHE_Term(void);
#endif

XSTATUS CACHE_GetInit(
	CACHE			*cache,
	CACHE_INIT		**init
);

XSTATUS CACHE_Add(
	CACHE			*cache,
	CACHE_HANDLE	*handle,
	XBOOL			is_disk_spin_down
);

XSTATUS CACHE_AddData(
	CACHE			*cache,
	CACHE_HANDLE	*handle,
	XCHAR			*data
);

XSTATUS CACHE_CopyTo(
	CACHE		*cache,
	CACHE_HANDLE handle,
	XUSHORT		offset,
	XCHAR		*src,
	XUSHORT		len
);

XSTATUS CACHE_CopyFrom(
	CACHE		*cache,
	CACHE_HANDLE handle,
	XUSHORT		offset,
	XCHAR		*dest,
	XUSHORT		len
);

XSTATUS CACHE_GetPtr(
	CACHE			*cache,
	CACHE_HANDLE	handle,
	XCHAR			**data
);

XSTATUS CACHE_Remove(
	CACHE			*cache,
	CACHE_HANDLE	handle
);

XSTATUS CACHE_SetClientHandle(
	CACHE			*cache,
	CACHE_HANDLE	handle,
	CLIENT_HANDLE	client_handle
);

XSTATUS CACHE_GetClientHandle(
	CACHE			*cache,
	CACHE_HANDLE	handle,
	CLIENT_HANDLE	*client_handle
);

XSTATUS CACHE_SetDirty(
	CACHE			*cache,
	CACHE_HANDLE	handle,
	XBOOL			dirty
);

XSTATUS CACHE_GetDirty(
	CACHE			*cache,
	CACHE_HANDLE	handle,
	XBOOL			*dirty
);

#endif
