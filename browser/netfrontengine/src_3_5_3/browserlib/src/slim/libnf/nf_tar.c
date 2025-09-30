/*
	nf_tar.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libnf.h>


#define TarArchive_New0() (TTarArchive)slim_handle_zeroalloc(sizeof(iTarArchive))
#define TTarArchive_Delete0(self) slim_handle_free((slim_handle)(self))
#define TTarArchive_Lock(self) slim_handle_lock((slim_handle)(self))
#define TTarArchive_Locate(self) slim_handle_lock((slim_handle)(self))
#define TTarArchive_Unlock(self) slim_handle_unlock((slim_handle)(self))
#define TTarArchive_Unlocate(self) slim_handle_unlock((slim_handle)(self))
#define TTarArchive_Peek(self, off) slim_handle_peek_ptr((slim_handle)(self), (off))

#define TarDesc_New0() (TTarDesc)slim_handle_zeroalloc(sizeof(iTarDesc))
#define TTarDesc_Delete0(self) slim_handle_free((slim_handle)(self))
#define TTarDesc_Lock(self) slim_handle_lock((slim_handle)(self))
#define TTarDesc_Unlock(self) slim_handle_unlock((slim_handle)(self))
#define TTarDesc_Locate(self) slim_handle_locate((slim_handle)(self))
#define TTarDesc_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define TTarDesc_PeekSize(self) slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTarDesc, fSize))


#define iTarDesc_LockArchive(iself) TTarArchive_Lock((iself)->fArchive)
#define iTarDesc_UnlockArchive(iself) TTarArchive_Unlock((iself)->fArchive)
#define iTarDesc_PeekStream(iself) TTarArchive_Peek((slim_handle)(iself)->fArchive, SLIM_OFFSETOF(iTarArchive, fStream))
#define iTarDesc_Current(iself) ((iself)->fHead + HEADER_SIZE + (iself)->fCurrent)


static slim_int TTarArchive_SearchHead(TTarArchive self, slim_char *in_fname, slim_int in_len);
static slim_bool iTarDesc_SetHead(iTarDesc *iself, slim_int in_head);
static slim_int iTarDesc_GetNextHead(iTarDesc *iself);
static slim_bool iTarArchive_Initialize(iTarArchive *iself, THStream in_stream);


#define SIZE_OFF 124
#define SIZE_LEN 12
#define HEADER_SIZE 512
#define BLOCK_SIZE 512
#define NAME_SIZE 100


void
TTarDesc_Release(TTarDesc self)
{
	TTarDesc_Delete0(self);
}

static slim_int
iTarDesc_Read(iTarDesc *iself, slim_byte *out_byte, slim_int in_len, slim_int *out_read_len)
{
	THStream stream;
	slim_int err, pos, len, res_len;

	if(iself->fSize == iself->fCurrent){
		*out_read_len = 0;
		return SLIM_STREAM_E_EOF;
	}

	stream = iTarDesc_PeekStream(iself);
	err = THStream_SeekR(stream, iTarDesc_Current(iself), SLIM_SEEK_SET, &pos);
	if(err != SLIM_STREAM_E_OK){
		*out_read_len = 0;
		return err;
	}

	len = SLIM_MIN(in_len, iself->fSize - iself->fCurrent);
	err = THStream_Read(stream, out_byte, in_len, &res_len);
	iself->fCurrent += len;
	*out_read_len = len;
	return err;
}

slim_int
TTarDesc_Read(TTarDesc self, slim_byte *out_byte, slim_int in_len, slim_int *out_read_len)
{
	slim_int err;
	err = iTarDesc_Read(TTarDesc_Lock(self), out_byte, in_len, out_read_len);
	TTarDesc_Unlock(self);
	return err;
}

/* internal API  */

slim_bool
TTarDesc_Rewind(TTarDesc self)
{
	iTarDesc *iself;
	iself = TTarDesc_Locate(self);
	iself->fCurrent = 0;
	TTarDesc_Unlocate(self);

	return slim_true;
}

slim_int
TTarDesc_GetSize(TTarDesc self)
{
	return TTarDesc_PeekSize(self);
}

slim_int
TTarDesc_GetNextHead(TTarDesc self)
{
	iTarDesc *iself;
	slim_int res;
	iself = TTarDesc_Lock(self);
	res = iTarDesc_GetNextHead(iself);
	TTarDesc_Unlock(self);
	return res;
}

TTarDesc
TarDesc_New(TTarArchive in_archive, slim_int in_head)
{
	TTarDesc desc;
	iTarDesc *idesc;
	slim_bool res;

	desc = TarDesc_New0();
	if(!desc)
		return slim_nil;

	idesc = TTarDesc_Lock(desc);
	idesc->fArchive = in_archive;
	res = iTarDesc_SetHead(idesc, in_head);
	TTarDesc_Unlock(desc);
	if(!res){
		TTarDesc_Delete0(desc);
		return slim_nil;
	}

	return desc;
}

TTarDesc
TTarArchive_GetDesc(TTarArchive self, slim_char *in_fname, slim_int in_len)
{
	slim_int head;

	head = TTarArchive_SearchHead(self, in_fname, in_len);
	if(head == -1){
		return slim_nil;
	}
	return TarDesc_New(self, head);
}

slim_bool
TTarArchive_Initialize(TTarArchive self, THStream in_stream)
{
	iTarArchive *iself;
	slim_bool res;
	iself = TTarArchive_Lock(self);
	res = iTarArchive_Initialize(iself, in_stream);
	TTarArchive_Unlock(self);
	return res;
}
TTarArchive
TarArchive_New(THStream in_stream)
{
	TTarArchive self;

	self = TarArchive_New0();
	if(!self)
		return slim_nil;

	TTarArchive_Initialize(self, in_stream);
	return self;
}

void
TTarArchive_Delete(TTarArchive self)
{
	TTarArchive_Delete0(self);
}

/* private */

static slim_int
TTarArchive_SearchHead(TTarArchive self, slim_char *in_fname, slim_int in_len)
{
	iTarDesc idescX, *idesc;
	slim_byte *str;
	slim_int head, len, err;
	THStream stream;

	idesc = &idescX;
	idesc->fArchive = self;
	idesc->fCurrent = 0;
	str = slim_memory_alloc(NAME_SIZE);
	if(!str)
		return -1;
	head = 0;
	stream = iTarDesc_PeekStream(idesc);
	while(iTarDesc_SetHead(idesc, head)){
		err = THStream_SeekR(stream, head, SLIM_SEEK_SET, &len);
		if(err != SLIM_STREAM_E_OK){
			slim_memory_free(str);
			return -1;
		}
		err = THStream_Read(stream, str, NAME_SIZE, &len);
		if((err != SLIM_STREAM_E_OK) || (len != NAME_SIZE)){
			slim_memory_free(str);
			return -1;
		}
		if(slim_ss_streq_ss(str, slim_strlen(str), in_fname, in_len)){
			slim_memory_free(str);
			return head;
		}
		head = iTarDesc_GetNextHead(idesc);
	}
	slim_memory_free(str);
	return -1;
}



static slim_bool
iTarArchive_Initialize(iTarArchive *iself, THStream in_stream)
{
	iself->fStream = in_stream;
	return slim_true;
}


static slim_bool
parse_octet(slim_char *in_s, slim_int len, slim_int* out_res)
{
	slim_int res, i;
	res = 0;
	i = 0;
	while(i < len -1 && in_s[i] == SLIM_C(' ')){
		i++;
	}
	while(i < len - 1){ /* len include null terminate */
		res *= 8;
		if(in_s[i] < SLIM_C('0') || in_s[i] > SLIM_C('8'))
			return slim_false;
		res += in_s[i] - SLIM_C('0');
		i++;
	}
	*out_res = res;
	return slim_true;
}

static slim_int
iTarDesc_ReadSize(iTarDesc *iself)
{
	THStream stream;
	slim_int off, err, len, res;
	slim_byte size_buf[SIZE_LEN];

	stream = iTarDesc_PeekStream(iself);
	err = THStream_SeekR(stream, iself->fHead + SIZE_OFF, SLIM_SEEK_SET, &off);
	if(err != SLIM_STREAM_E_OK)
		return -1;

	err = THStream_Read(stream, size_buf, SIZE_LEN, &len);
	if(err != SLIM_STREAM_E_OK)
		return -1;

	if(!parse_octet(size_buf, SIZE_LEN, &res))
		return -1;

	return res;
}

static slim_int
iTarDesc_GetNextHead(iTarDesc *iself)
{
	return iself->fHead + SLIM_ROUNDUP(iself->fSize, BLOCK_SIZE) + HEADER_SIZE;
}

static slim_bool
iTarDesc_SetHead(iTarDesc *iself, slim_int in_head)
{
	iself->fHead = in_head;
	iself->fSize = iTarDesc_ReadSize(iself);
	return iself->fSize != -1;
}

