/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/*

	NOTES:

	TBD

	1) Figure out how ReadStream should look for persistent FIFO
	Perhaps FIFO Init should contain a buffer size for streaming?

	2) How to keep head/tail info in persistent FIFO without extra SEEKs
	Perhaps the head/tail can be recovered from the data itself ?
	No alternative but to update the disk on every read? Need to consider specific case.

*/

#define MAGIC_NUM	0x01020304UL
#define MODULE_TEST

#include "xdebug_ng.h"
#include "xdb.h"


XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_XDB_FIFO_FILE_ID, "FIFO");


typedef struct _fifo {
	FIFO_INIT	*init;
	XCHAR		*data;			//
	FILE		*fifo_file;		//
	XULONG		read_offset;	// read position
	XULONG		len;			// bytes in fifo
} FIFO;

/*	Header for persistent FIFOs	 */

typedef struct _fifo_header {
	XULONG		magic;
	XULONG		read_offset;	// read position
	XULONG		len;			// bytes in fifo
} FIFO_HEADER;

#define READ_OFFSET(fifo) (fifo->read_offset)
#define WRITE_OFFSET(fifo) ((fifo->read_offset + fifo->len) % fifo->init->size)

static XBOOL valid(
	FIFO		*fifo,
	XULONG		offset,
	XULONG		len
)
{
	XBOOL valid;

	valid =		(offset >= fifo->read_offset)
			&&  ((offset+len) <= (fifo->read_offset+fifo->len));
	return (valid);
}

static XSTATUS ToFifo(
	FIFO		*fifo,
	XULONG		offset,
	XCHAR		*data,
	XULONG		len
)
{
	XSTATUS status = X_OK;

	if (fifo->fifo_file) {
		fseek(fifo->fifo_file, sizeof(FIFO_HEADER)+offset, 0);
		fwrite(data, len, 1, fifo->fifo_file);
	} else {
		memcpy(fifo->data + offset, data, len);
	}

	return (status);
}

static XSTATUS FromFifo(
	FIFO		*fifo,
	XCHAR		*data,
	XULONG		offset,
	XULONG		len
)
{
	XSTATUS status = X_OK;

	if (fifo->fifo_file) {
		fseek(fifo->fifo_file, sizeof(FIFO_HEADER)+offset, 0);
		fread(data, len, 1, fifo->fifo_file);
	} else {
		memcpy(data, fifo->data + offset, len);
	}

	return (status);
}


static XSTATUS WriteTo(
	FIFO		*fifo,
	XCHAR		*data,
	XULONG		len,
	XULONG		*_offset,
	FIFO_FLAGS	flags
)
{
	XDEBUG_DEFINE_FUNC(WriteTo)

	XSTATUS status = X_OK;
	XULONG	write_bytes;
	XULONG  wrap_bytes = 0;
	XBOOL	add = !(flags & FIFO_RETAIN_BYTES);
	XULONG	offset;

	XDEBUG_ASSERT(fifo && data);

	if (flags & ( FIFO_RETURN_LAST_OFFSET |	FIFO_RETURN_NEXT_OFFSET | FIFO_USE_OFFSET ) )
		XDEBUG_ASSERT (_offset);

	if (flags &	FIFO_USE_OFFSET) {
		offset = *_offset;
	} else {
		offset = WRITE_OFFSET(fifo);
	}

	if ( offset > fifo->init->size )
		offset %= fifo->init->size;

	if (flags & FIFO_RETURN_LAST_OFFSET) {
		*_offset = offset;
	}

	if (flags & FIFO_RETURN_NEXT_OFFSET) {
		*_offset = (offset + len) % fifo->init->size;
	}

	if ( add && ((fifo->len + len) > fifo->init->size) )
		status = E_FIFO_OVERRUN;


	if ( !add && !valid(fifo, offset, len))
		status = E_FIFO_RANGE;

	if (!status) {

		write_bytes = len;

		if ( (offset + len) > fifo->init->size )	{
			wrap_bytes = (offset + len) - fifo->init->size;
			write_bytes -= wrap_bytes;
		}

		status = ToFifo(fifo, offset, data, write_bytes);
		if (wrap_bytes && !status) {
			status = ToFifo(fifo, 0, data + write_bytes, wrap_bytes);
		}

		if (add)
			fifo->len += len;
	}
	return (status);
}

static XSTATUS ReadFrom(
	FIFO		*fifo,
	XCHAR		*data,
	XULONG		len,
	XULONG		*_offset,
	FIFO_FLAGS	flags
)
{
	XDEBUG_DEFINE_FUNC(ReadFrom)

	XSTATUS status = X_OK;
	XULONG  wrap_bytes = 0;
	XULONG  read_bytes;
	XBOOL	deduct = !(flags & FIFO_RETAIN_BYTES);
	XULONG	offset;

	XDEBUG_ASSERT(fifo);

	if (flags & ( FIFO_RETURN_LAST_OFFSET |	FIFO_RETURN_NEXT_OFFSET | FIFO_USE_OFFSET ) )
		XDEBUG_ASSERT (_offset);

	if (flags &	FIFO_USE_OFFSET) {
		offset = *_offset;
	} else {
		offset = READ_OFFSET(fifo);
	}

	if ( offset > fifo->init->size )
		offset %= fifo->init->size;

	if (flags & FIFO_RETURN_LAST_OFFSET) {
		*_offset = offset;
	}

	if (flags & FIFO_RETURN_NEXT_OFFSET) {
		*_offset = (offset + len) % fifo->init->size;
	}

	if ( deduct && (fifo->len < len) )
		status = E_FIFO_UNDERRUN;

	if ( !deduct && !valid(fifo, offset, len))
		status = E_FIFO_RANGE;

	if (!status) {

		read_bytes = len;

		if ( (offset + len) > fifo->init->size )	{
			wrap_bytes = (offset + len) - fifo->init->size;
			read_bytes -= wrap_bytes;
		}

		if (data)
			status = FromFifo(fifo, data, offset, read_bytes);

		if (deduct)
			fifo->read_offset = (fifo->read_offset + read_bytes) % fifo->init->size;

		if (wrap_bytes && !status) {

			if (data)
				status = FromFifo(fifo, data + read_bytes, 0, wrap_bytes);

			if (deduct)
				fifo->read_offset = wrap_bytes;
		}

		if (deduct)
			fifo->len -= len;
	}

	return (status);
}

XSTATUS FIFO_Init(
	FIFO		**fifo,
	FIFO_INIT	*init		/* NOTE: Init values are copied */
)
{
	XDEBUG_DEFINE_FUNC(FIFO_Init)

	XSTATUS		status = X_OK;
	FIFO_HEADER header;
	int			retval;

	XDEBUG_ASSERT(fifo && init);

	(*fifo)			 = (FIFO *)DBPORT_Calloc(sizeof(FIFO), 1);
	(*fifo)->init	 = (FIFO_INIT *)DBPORT_Calloc(sizeof(FIFO_INIT), 1);
	memcpy((*fifo)->init, init, sizeof(FIFO_INIT));

	if (init->file_name) {
		(*fifo)->data = NULL;
		(*fifo)->fifo_file = fopen(init->file_name, "r+bR");
		if (!(*fifo)->fifo_file)
			(*fifo)->fifo_file = fopen(init->file_name, "w+bR");
		retval = fread(&header, sizeof(FIFO_HEADER), 1, (*fifo)->fifo_file);
		if (retval && (header.magic == MAGIC_NUM)) {
			(*fifo)->len = header.len;
			(*fifo)->read_offset = header.read_offset;
		}
	} else {
		(*fifo)->fifo_file = NULL;
		(*fifo)->data = (XCHAR *)DBPORT_Calloc(init->size, 1);
	}

	return (status);
}

XSTATUS FIFO_Term(
	FIFO		*fifo
)
{
	XSTATUS status = X_OK;

	return (status);
}

XSTATUS FIFO_Clear(
	FIFO		*fifo
)
{
	XSTATUS status = X_OK;

	fifo->len = 0;
	return (status);
}


XSTATUS FIFO_GetInit(
	FIFO		*fifo,
	FIFO_INIT	**init
)
{
	XDEBUG_DEFINE_FUNC(FIFO_GetInit)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (fifo && init);
	*init = fifo->init;

	return (status);
}

XSTATUS FIFO_Write(
	FIFO		*fifo,
	XCHAR		*data,
	XULONG		len,
	XULONG		*offset,
	FIFO_FLAGS	flags
)
{
	XSTATUS status;

	status = WriteTo(fifo, data, len, offset, flags);

	return (status);
}

XSTATUS FIFO_Read(
	FIFO		*fifo,
	XCHAR		*data,
	XULONG		len,
	XULONG		*offset,
	FIFO_FLAGS	flags
)
{
	XSTATUS status;

	status = ReadFrom(fifo, data, len, offset, flags);

	return (status);
}

XSTATUS FIFO_ReadPtr(
	FIFO		*fifo,
	XCHAR		**data,
	XULONG		len,
	XULONG		*_offset,
	FIFO_FLAGS	flags,
	XCHAR		*buffer
)
{
	XDEBUG_DEFINE_FUNC(FIFO_ReadPtr)

	XSTATUS status;
	XULONG	offset;

	XDEBUG_ASSERT (fifo && data);

	if ( flags & FIFO_USE_OFFSET ) {
		offset = *_offset;
	} else {
		offset = READ_OFFSET(fifo);
	}

	/* if it's a wrap around, use a standard read */

	if ( (offset + len) > fifo->init->size ) {
		XDEBUG_ASSERT (buffer);
		*data = buffer;
		status = FIFO_Read(fifo, buffer, len, _offset, flags);
	} else {
		*data = fifo->data + offset;
		status = FIFO_Read(fifo, NULL, len, _offset, flags);
	}

	return (status);
}

XSTATUS FIFO_GetLen(
	FIFO		*fifo,
	XULONG		*len
)
{
	XDEBUG_ASSERT (fifo && len);

	*len = fifo->len;
	return (X_OK);
}

XSTATUS FIFO_ReadStream(
	FIFO				*fifo,
	XULONG				len,
	XULONG				max_block,
	FIFO_STREAM_FUNC	stream_func,
	XBOOL				retain
)
{
	XDEBUG_DEFINE_FUNC(FIFO_ReadStream)

	XSTATUS status = X_OK;
	XULONG  initial_len;
	XULONG  initial_offset;
	XULONG  l;
	XCHAR	*ptr;

	XDEBUG_ASSERT ( fifo );

	if (len > fifo->len) {
		status = E_FIFO_UNDERRUN;
	}

	/* remember the state in case it is to be retained */

	if (retain) {
		initial_len = fifo->len;
		initial_offset = fifo->read_offset;
	}

	while (len && !status) {
		l = XMIN(len, max_block);
		l = XMIN(l, (fifo->init->size - fifo->read_offset));
		len -= l;
		status = FIFO_ReadPtr(fifo, &ptr, l, NULL, 0, NULL);
		if (!status)
			stream_func(fifo, ptr, l, (XBOOL)(len==0));
	}

	if (retain) {
		fifo->len = initial_len;
		fifo->read_offset = initial_offset;
	}

	return (status);
}

static int SeekWriteAtomic
(
	FILE	*file_handle,
	size_t	offset,
	void    *data,
	size_t	len
)
{
	int retval;

	retval = fseek(file_handle, offset, SEEK_SET);
	retval = fwrite(data, len, 1, file_handle);

#ifdef WIN32
	fflush(file_handle);
#endif

	return (retval);
}


XSTATUS	FIFO_BlockPoint(
	FIFO				*fifo
)
{
	XSTATUS		status = X_OK;
	FIFO_HEADER	header;

	header.magic = MAGIC_NUM;
	header.len = fifo->len;
	header.read_offset = fifo->read_offset;

	SeekWriteAtomic(fifo->fifo_file, 0, &header, sizeof(FIFO_HEADER));

	return (status);
}

#ifdef MODULE_TEST

XSTATUS stream_func (
	FIFO			*fifo,
	XCHAR			*data,
	XULONG			len,
	XBOOL			fini
)
{
	XULONG i;

	for (i=0; i<len; i++)
		printf("%c",data[i]);
	if (fini)
		printf("\n");

	return (X_OK);
}

XSTATUS FIFO_Test()
{
	XCHAR ch;
	XULONG o[2], len;
	FIFO *fifo;
	FIFO_INIT init = { 4, "FiFo.tmp" };
	XSTATUS	status;

	FIFO_Init(&fifo, &init);

	FIFO_GetLen(fifo, &len);

	printf("CONTENTS AT FIFO OPEN: [");
	for ( ;len; len--) {
		FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	}
	printf("]\n");

	FIFO_Write(fifo, "P", 1, NULL, 0);
	FIFO_Write(fifo, "A", 1, NULL, 0);
	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	FIFO_Write(fifo, "S", 1, NULL, 0);
	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	FIFO_Write(fifo, "S", 1, NULL, 0);
	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	FIFO_Write(fifo, "P", 1, NULL, 0);
	FIFO_Write(fifo, "A", 1, NULL, 0);
	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	printf("\n");

	FIFO_Write(fifo, "S", 1, NULL, 0);
	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	FIFO_Write(fifo, "S", 1, NULL, 0);
	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	printf("\n");

	FIFO_Clear(fifo);

	FIFO_Write(fifo, "P", 1, NULL, 0);
	FIFO_Write(fifo, "O", 1, o, FIFO_RETURN_LAST_OFFSET);
	FIFO_Write(fifo, "S", 1, NULL, 0);
	FIFO_Write(fifo, "S", 1, NULL, 0);

	status = FIFO_Write(fifo, "A", 1, o, FIFO_USE_OFFSET);

	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	FIFO_Read(fifo, &ch, 1, NULL, 0); printf("%c",ch);
	printf("\n");

	printf("Leaving PASS in the FIFO for next execution\n");

	FIFO_Write(fifo, "P", 1, NULL, 0);
	FIFO_Write(fifo, "A", 1, NULL, 0);
	FIFO_Write(fifo, "S", 1, NULL, 0);
	FIFO_Write(fifo, "S", 1, NULL, 0);

	FIFO_BlockPoint(fifo);

	return (X_OK);
}

#endif
