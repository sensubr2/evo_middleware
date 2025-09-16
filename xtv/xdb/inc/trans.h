#ifndef TRANS_H
#define TRANS_H

typedef struct _trans_init {
	FIFO_INIT	fifo_init;
} TRANS_INIT;

/************************************************************************************/
/************************************************************************************/
/**										-------									   **/
/**										WARNING									   **/
/**										-------									   **/
/**			THE FOLLOWING FUNCTIONS ARE INTERNAL TO XDB.   DO NOT USE!!			   **/
/************************************************************************************/
/************************************************************************************/

#define E_TRANS_TOO_BIG  1
#define E_TRANS_NOT_OPEN 2

struct _trans;
typedef struct _trans TRANS;

typedef enum _trans_entry_flags {
	TRANS_ENTRY_FLAG_START = 0x01,
	TRANS_ENTRY_FLAG_END   = 0x02,
	TRANS_ENTRY_WRITE	   = 0x04
} TRANS_ENTRY_FLAGS;

typedef struct _trans_entry {
	TRANS_ENTRY_FLAGS	flags;
	XUSHORT				db_id;			/* a persistent UID for a database          */
	XUSHORT				recnum;			/* the record number in the database        */
	XUSHORT				cache_index;	/* a pointer to a corresponding cache entry */
	XCHAR				*data;			/* pointer to data to be written            */
	XUSHORT				len;			/* length of the data to be written         */
} TRANS_ENTRY;

XSTATUS TRANS_Init(
	TRANS		**trans, 
	TRANS_INIT	*init		/* NOTE: Init values are copied */
);

XSTATUS TRANS_Term(
	TRANS		*trans
);

XSTATUS TRANS_GetInit(
	TRANS		*trans,
	TRANS_INIT	**init
);

XSTATUS TRANS_Open(
	TRANS		*trans
);

XSTATUS TRANS_Close(
	TRANS		*trans
);

XSTATUS TRANS_Rollback(
	TRANS		*trans
);

XSTATUS TRANS_Flush(
	TRANS		*trans
);

XSTATUS TRANS_Write(
	TRANS		*trans,
	TRANS_ENTRY	*entry,
	XULONG		*offset
);

XSTATUS TRANS_Read(
	TRANS		*trans,
	TRANS_ENTRY	*entry
);

XSTATUS TRANS_WriteAt(
	TRANS		*trans,
	XULONG		offset,
	TRANS_ENTRY	*entry
);

XSTATUS TRANS_ReadFrom(
	TRANS		*trans,
	XULONG		offset,
	TRANS_ENTRY	*entry
);

#endif
