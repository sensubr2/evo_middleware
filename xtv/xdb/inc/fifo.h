#ifndef FIFO_H
#define FIFO_H

typedef struct _fifo_init {
	XULONG		size;
	XCHAR		*file_name;		/* FILE to use for persistent FIFO, RAM based otherwise */
} FIFO_INIT;

/************************************************************************************/
/************************************************************************************/
/**										-------									   **/
/**										WARNING									   **/
/**										-------									   **/
/**			THE FOLLOWING FUNCTIONS ARE INTERNAL TO XDB.   DO NOT USE!!			   **/
/************************************************************************************/
/************************************************************************************/

#define E_FIFO_PARM		1
#define E_FIFO_OVERRUN  2
#define E_FIFO_UNDERRUN 3
#define E_FIFO_RANGE	4

typedef enum _fifo_flags {
	FIFO_RETURN_LAST_OFFSET =0x01,		/* return offset of the data was just read/written in offset */
	FIFO_RETURN_NEXT_OFFSET	=0x02,		/* return offset of the data after what was just read/written in offset */
	FIFO_RETAIN_BYTES		=0x04,		/* don't remove data just read from the head of the queue */
	FIFO_USE_OFFSET			=0x08|0x04	/* read or write to offset instead of queue head/tail */
} FIFO_FLAGS;

typedef XSTATUS (*FIFO_STREAM_FUNC)(
	struct _fifo	*fifo, 
	XCHAR			*data,
	XULONG			len,
	XBOOL			fini
);

struct _fifo;
typedef struct _fifo FIFO;

XSTATUS FIFO_Init(
	FIFO		**fifo, 
	FIFO_INIT	*init			/* NOTE: Init values are copied */
);

XSTATUS FIFO_Term(
	FIFO		*fifo
);

XSTATUS FIFO_GetInit(
	FIFO		*fifo,
	FIFO_INIT	**init
);

XSTATUS FIFO_Clear(
	FIFO		*fifo
);

XSTATUS FIFO_Write(
	FIFO		*fifo,
	XCHAR		*data,
	XULONG		len,
	XULONG		*offset,
	FIFO_FLAGS	flags
);

XSTATUS FIFO_Read(
	FIFO		*fifo,
	XCHAR		*data,
	XULONG		len,
	XULONG		*offset,
	FIFO_FLAGS	flags
);

XSTATUS FIFO_GetLen(
	FIFO		*fifo,
	XULONG		*len
);


/*  Provided for optimization, allows a FIFO READ to retrieve a pointer into the FIFO instead of 
	a copy of the FIFO data. The data must be used immediately to prevent it being overwritten.
	A buffer is supplied but is only used to copy out information if the data wraps around.  */

XSTATUS FIFO_ReadPtr(
	FIFO		*fifo,
	XCHAR		**data,
	XULONG		len,
	XULONG		*offset,
	FIFO_FLAGS	flags,
	XCHAR		*buffer
);

XSTATUS FIFO_ReadStream(
	FIFO				*fifo,
	XULONG				len,
	XULONG				max_block,
	FIFO_STREAM_FUNC	stream_func,
	XBOOL				retain
);

/*	Provided for persistent FIFOs, persists the current head/tail of the FIFO. This call 
	necesitates a synchronous disk write and should not be used frequently. */

XSTATUS	FIFO_BlockPoint(
	FIFO				*fifo
);


#endif
