#define MODULE_DEBUG

#include "xdebug_ng.h"
#include "xdb.h"

XDEBUG_DEFINE_FILE(__FILE__, XDB)

#define TRANS_MAX_DATA 1024*10

typedef struct _trans {
	TRANS_INIT	*init;
	FIFO		*fifo;
	XULONG		start_offset;	/* offset of the start of the oldest trans in FIFO */
	XULONG		total_len;		/* length of completed transactions in FIFO */
	XCHAR		buffer[TRANS_MAX_DATA];
} TRANS;

static XSTATUS TransWrite(
	TRANS		*trans,
	TRANS_ENTRY	*entry,
	XULONG		*_offset,
	XBOOL		use_offset
)
{
	XSTATUS		status;
	XULONG		offset;
	FIFO_FLAGS	flags;

	offset = *_offset;

	if (use_offset) {
		flags = FIFO_USE_OFFSET | FIFO_RETURN_NEXT_OFFSET;
	} else {
		flags = FIFO_RETURN_LAST_OFFSET;
	}

	status = FIFO_Write(
					trans->fifo,
					(XCHAR *)&(entry->flags),
					sizeof(entry->flags),
					&offset,
					flags);

	*_offset = offset;

	if (entry->flags & TRANS_ENTRY_WRITE) {
		if (!status)
			status = FIFO_Write(
					trans->fifo,
					(XCHAR *)&(entry->db_id),
					sizeof(entry->db_id),
					&offset,
					flags);
		if (!status)
			status = FIFO_Write(
					trans->fifo,
					(XCHAR *)&(entry->recnum),
					sizeof(entry->recnum),
					&offset,
					flags);
		if (!status)
			status = FIFO_Write(
					trans->fifo,
					(XCHAR *)&(entry->cache_index),
					sizeof(entry->cache_index),
					&offset,
					flags);
		if (!status)
			status = FIFO_Write(
					trans->fifo,
					(XCHAR *)&(entry->len),
					sizeof(entry->len),
					&offset,
					flags);
		if (!status)
			status = FIFO_Write(
					trans->fifo,
					(XCHAR *)entry->data,
					entry->len,
					&offset,
					flags);
	}
	return (status);
}

static XSTATUS TransRead(
	TRANS		*trans,
	TRANS_ENTRY	*entry,
	XULONG		offset,
	XBOOL		use_offset
)
{
	XSTATUS		status;
	FIFO_FLAGS	flags;

	if (use_offset) {
		flags = FIFO_USE_OFFSET | FIFO_RETURN_NEXT_OFFSET;
	} else {
		flags = 0;
	}

	status = FIFO_Read(
					trans->fifo,
					(XCHAR *)&(entry->flags),
					sizeof(entry->flags),
					&offset,
					flags);

	if (entry->flags & TRANS_ENTRY_WRITE) {
		if (!status)
			status = FIFO_Read(
					trans->fifo,
					(XCHAR *)&(entry->db_id),
					sizeof(entry->db_id),
					&offset,
					flags);
		if (!status)
			status = FIFO_Read(
					trans->fifo,
					(XCHAR *)&(entry->recnum),
					sizeof(entry->recnum),
					&offset,
					flags);
		if (!status)
			status = FIFO_Read(
					trans->fifo,
					(XCHAR *)&(entry->cache_index),
					sizeof(entry->cache_index),
					&offset,
					flags);
		if (!status)
			status = FIFO_Read(
					trans->fifo,
					(XCHAR *)&(entry->len),
					sizeof(entry->len),
					&offset,
					flags);
		if (!status)
			status = FIFO_ReadPtr(
					trans->fifo,
					&(entry->data),
					entry->len,
					&offset,
					flags,
					trans->buffer);
	}
	return (status);
}

XSTATUS TRANS_Init(
	TRANS		**trans,
	TRANS_INIT	*init		/* NOTE: Init values are copied */
)
{
	XSTATUS status = X_OK;

	XDB_ASSERT(trans && init);

	*trans			 = (TRANS *)DBPORT_Calloc(sizeof(TRANS), 1);
	(*trans)->init	 = (TRANS_INIT *)DBPORT_Calloc(sizeof(TRANS_INIT), 1);
	memcpy((*trans)->init, init, sizeof(TRANS_INIT));
	status = FIFO_Init(&((*trans)->fifo), &(init->fifo_init));

	return (status);
}

XSTATUS TRANS_Term(
	TRANS		*trans
)
{
	XSTATUS status = X_OK;

	return (status);
}

XSTATUS TRANS_GetInit(
	TRANS		*trans,
	TRANS_INIT	**init
)
{
	XSTATUS status = X_OK;

	XDB_ASSERT (trans && init);
	*init = trans->init;

	return (status);
}

XSTATUS TRANS_Write(
	TRANS		*trans,
	TRANS_ENTRY	*entry,
	XULONG		*offset
)
{
	XSTATUS status;

	status = TransWrite ( trans, entry, offset, XFALSE );
	return (status);
}

XSTATUS TRANS_Read(
	TRANS		*trans,
	TRANS_ENTRY	*entry
)
{
	XSTATUS status;

	status = TransRead ( trans, entry, 0, XFALSE );
	return (status);
}

XSTATUS TRANS_WriteAt(
	TRANS		*trans,
	XULONG		offset,
	TRANS_ENTRY	*entry
)
{
	XSTATUS status;

	status = TransWrite ( trans, entry, &offset, XTRUE );
	return (status);
}

XSTATUS TRANS_ReadFrom(
	TRANS		*trans,
	XULONG		offset,
	TRANS_ENTRY	*entry
)
{
	XSTATUS status;

	status = TransRead ( trans, entry, offset, XTRUE );
	return (status);
}

XSTATUS TRANS_Open(
	TRANS		*trans
)
{
	XSTATUS		status;
	TRANS_ENTRY	entry;
	XULONG		offset;

	entry.flags = TRANS_ENTRY_FLAG_START;
	status = TRANS_Write( trans, &entry, &offset );

	if (trans->total_len==0) {
		trans->start_offset = offset;
	}

	return (status);
}

XSTATUS TRANS_Close(
	TRANS		*trans
)
{
	XSTATUS		status;
	TRANS_ENTRY	entry;

	entry.flags = TRANS_ENTRY_FLAG_END;
	status = TRANS_Write( trans, &entry, NULL );

	if (!status)
		status = FIFO_GetLen( trans->fifo, &(trans->total_len) );

	return (status);
}

XSTATUS TRANS_Rollback(
	TRANS		*trans
)
{
	XSTATUS	status = X_OK;

	return (status);
}

XSTATUS TRANS_Flush(
	TRANS		*trans
)
{
	XSTATUS	status = X_OK;

	return (status);
}


#define MODULE_TEST
#ifdef MODULE_TEST

int TRANS_Test() {

	XSTATUS		status;
	TRANS_INIT	init = {{100}};
	TRANS		*trans;
	TRANS_ENTRY	entry;
	XULONG		off[2];

	TRANS_Init ( &(trans), &init);

	entry.flags = TRANS_ENTRY_WRITE;
	entry.db_id = 1;
	entry.recnum = 2;
	entry.cache_index = 3;
	entry.data = "Hello World";
	entry.len = strlen(entry.data)+1;
	status = TRANS_Write(trans, &entry, off+0);

	entry.flags = TRANS_ENTRY_WRITE;
	entry.db_id = 4;
	entry.recnum = 5;
	entry.cache_index = 6;
	entry.data = "Shoot Me Now!";
	entry.len = strlen(entry.data)+1;
	status = TRANS_Write(trans, &entry, off+1);

	status = TRANS_ReadFrom(trans, off[0], &entry);
	entry.data = "Silly Joker";
	entry.cache_index = 100;
	status = TRANS_WriteAt(trans, off[0], &entry);

	memset(&entry,0,sizeof(entry));
	status = TRANS_Read(trans, &entry);
	status = TRANS_Read(trans, &entry);

	return (0);

}

#endif

