/*
	slim_util.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/*
 * Initialize/Finalize
 */
SLIM_API slim_bool
slim_lib_initialize(void *in_heap, slim_int in_heap_size)
{
	if (!slim_init_global_variables())
		return slim_false;
	if (!slim_memory_initialize(in_heap, in_heap_size)) {
		slim_tidy_global_variables();
		return slim_false;
	}
	slim_clib_initialize();
	FixedString_Initialize();
	Region_Initialize();
	if (!slim_i18n_init())
		goto error_exit;
#ifdef SLIM_CONFIG_DEBUG_LOG
	if (!slimLogInitializePeer()) {
		slim_i18n_tidy();
		goto error_exit;
	}
#endif
	return slim_true;

error_exit:
	Region_Finalize();
	FixedString_Finalize();
	slim_clib_finalize();
	slim_memory_finalize();
	slim_tidy_global_variables();
	return slim_false;
}

SLIM_API void
slim_lib_finalize(void)
{
#ifdef SLIM_CONFIG_DEBUG_LOG
	slimLogFinalizePeer();
#endif
	slim_i18n_tidy();
	Region_Finalize();
	FixedString_Finalize();
	slim_clib_finalize();
	slim_memory_finalize();
	slim_tidy_global_variables();
}

/*
 * multi byte integer (for WAP)
 */
slim_int
slim_read_multibyteinteger(slim_byte *in_buf, slim_int in_buf_len, slim_int *out_integer)
{
	slim_split_ss ss;
	slim_bool found = slim_false;

	SLIM_SPLIT_SS_SET(ss, in_buf, in_buf_len);
	(*out_integer) = 0;
	while(ss.len > 0){
		(*out_integer) = ((*out_integer) << 7) | (ss.s[0] & 0x7F);
		if((ss.s[0] & 0x80) == 0)
			found = slim_true;
		SLIM_SS_INC(ss.s, ss.len);
		if(found)
			break;
	}
	return found ? ss.s - in_buf : -1;
}

/* returns calculated offset */
slim_int
slim_generic_seek(slim_int in_head, slim_int in_tail, slim_int *inout_cur_off, slim_int in_off, slim_int in_whence)
{
	slim_int new_off;

	SLIM_ASSERT(in_head >= 0);
	SLIM_ASSERT(in_head <= in_tail);
	SLIM_ASSERT(in_head <= *inout_cur_off && *inout_cur_off <= in_tail);

	switch(in_whence){
	case SLIM_SEEK_SET:
		new_off = in_off;
		break;
	case SLIM_SEEK_CUR:
		new_off = *inout_cur_off + in_off;
		break;
	case SLIM_SEEK_END:
		new_off = in_tail + in_off;
		break;
	default:
		SLIM_ASSERT(slim_false);
		new_off = *inout_cur_off;
		break;
	}

	*inout_cur_off = SLIM_MAX(0, SLIM_MIN(in_tail, new_off));
	return new_off;
}

/*
 * IOBuffer
 */
slim_int
TIOBuffer_ReadSeek(TIOBuffer *self, slim_int in_off, slim_int in_whence)
{
	slim_int new_off;

	new_off = slim_generic_seek(0, self->fWriteOff, &self->fReadOff, in_off, in_whence);
	SLIM_ASSERT(new_off == self->fReadOff);
	return self->fReadOff;
}

slim_int
TIOBuffer_WriteSeek(TIOBuffer *self, slim_int in_off, slim_int in_whence)
{
	slim_int new_off;

	new_off = slim_generic_seek(self->fReadOff, self->fLength, &self->fWriteOff, in_off, in_whence);
	SLIM_ASSERT(new_off == self->fWriteOff);
	return self->fWriteOff;
}

slim_bool
TIOBuffer_SetBufferX(TIOBuffer *self, slim_byte *in_buf, slim_int in_len, slim_bool in_reset)
{
	SLIM_ASSERT(in_buf != slim_nil && in_len >= 0);
	if(!in_buf || in_len < 0)
		return slim_false;

	self->fBuffer = in_buf;
	self->fLength = in_len;
	if(in_reset){
		self->fWriteOff = self->fReadOff = 0;
	}else{
		SLIM_ASSERT(self->fReadOff <= self->fWriteOff && self->fWriteOff <= in_len);
		if(self->fWriteOff > in_len)
			self->fWriteOff = in_len;
		if(self->fReadOff > self->fWriteOff)
			self->fReadOff = self->fWriteOff;
	}
	return slim_true;
}

void
TIOBuffer_Initialize(TIOBuffer *self)
{
	self->fBuffer = slim_nil;
	self->fWriteOff = self->fReadOff = self->fLength = 0;
}

void
TIOBuffer_Finalize(TIOBuffer *self)
{
}

/*
 * RingBuffer
 */
void
TRingBuffer_Consume(TRingBuffer *self)
{
	slim_int read_off, remain;
	read_off = TRingBuffer_ReadOffset(self);
	if(read_off == 0)
		return;
	remain = TRingBuffer_ReadRemain(self);
	slim_memmove(TRingBuffer_Head(self), TRingBuffer_ReadPtr(self), remain);
	TRingBuffer_ReadSeek(self, -read_off, SLIM_SEEK_CUR);
	SLIM_ASSERT(TRingBuffer_ReadOffset(self) == 0);
	TRingBuffer_WriteSeek(self, -read_off, SLIM_SEEK_CUR);
	SLIM_ASSERT(TRingBuffer_ReadRemain(self) == remain);
}

void
TRingBuffer_Initialize(TRingBuffer *self)
{
	TIOBuffer_Initialize(&self->fBase);
}

void
TRingBuffer_Finalize(TRingBuffer *self)
{
	TIOBuffer_Finalize(&self->fBase);
}

/*
 * ElasticBuf
 */

slim_bool
TElasticBuf_Ensure(TElasticBuf *self, slim_int in_req_len)
{
	slim_int new_size;

	new_size = SLIM_ROUNDUP_P2(in_req_len, self->fBlockSize);
	if(new_size <= self->fLength){
		if((new_size * 2) < self->fLength){
			/* shrink */
			new_size = new_size * 3 / 2;
			new_size = SLIM_ROUNDUP_P2(new_size, self->fBlockSize);
		}else{
			return slim_true;
		}
	}

	if(!(*self->fRealloc)(self->fUserData, new_size))
		return slim_false;

	self->fLength = new_size;
	return slim_true;
}

slim_bool
TElasticBuf_Initialize(TElasticBuf *self, slim_opaque in_userdata, ElasticBuf_LockUnlockProc in_lockunlock, ElasticBuf_ReallocProc in_realloc, slim_int in_buflen, slim_int in_blocksize)
{
	if(!in_userdata || !in_lockunlock || !in_realloc || in_blocksize < 1)
		return slim_false;

	self->fUserData = in_userdata;
	self->fLockUnlock = in_lockunlock;
	self->fRealloc = in_realloc;
	self->fLength = in_buflen;
	TElasticBuf_SetBlockSize(self, in_blocksize);
	return slim_true;
}

void
TElasticBuf_Finalize(TElasticBuf *self)
{
}

/* for slim_memory */
static void *
ElasticBuf_MemLockUnlock(slim_opaque in_userdata, slim_bool in_lock)
{
	return *(void **)in_userdata;
}

static slim_bool
ElasticBuf_MemRealloc(slim_opaque in_userdata, slim_int in_len)
{
	void **ptr = (void **)in_userdata;
	void *new_ptr;

	new_ptr = slim_memory_realloc(*ptr, in_len);
	if(!new_ptr)
		return slim_false;
	*ptr = new_ptr;
	return slim_true;
}

slim_bool
TElasticBuf_InitWithMemory(TElasticBuf *self, void **in_bufptr, slim_int in_buflen, slim_int in_blocksize)
{
	return TElasticBuf_Initialize(self, (slim_opaque)in_bufptr, ElasticBuf_MemLockUnlock,
		ElasticBuf_MemRealloc, in_buflen, in_blocksize);
}

/* for slim_vhandle */
static void *
ElasticBuf_VhLockUnlock(slim_opaque in_userdata, slim_bool in_lock)
{
	slim_vhandle vh = (slim_vhandle)in_userdata;
	if(in_lock){
		return slim_vhandle_lock(vh);
	}else{
		slim_vhandle_unlock(vh);
		return slim_nil;
	}
}

static slim_bool
ElasticBuf_VhRealloc(slim_opaque in_userdata, slim_int in_len)
{
	return slim_vhandle_realloc((slim_vhandle)in_userdata, in_len);
}

slim_bool
TElasticBuf_InitWithVhandle(TElasticBuf *self, slim_vhandle in_vh, slim_int in_blocksize)
{
	return TElasticBuf_Initialize(self, (slim_opaque)in_vh, ElasticBuf_VhLockUnlock,
		ElasticBuf_VhRealloc, slim_vhandle_size(in_vh), in_blocksize);
}

/*
 * ExpandingBuf
 */
slim_bool
TExpandingBuf_Initialize(TExpandingBuf *self, slim_int in_blocksize, slim_int in_type)
{
	if(in_blocksize < 1)
		return slim_false;
	self->fType = in_type;
	switch(self->fType){
	case SLIM_EXPBUF_PTRTYPE_MEMORY:
		self->u.Memory = slim_memory_alloc(in_blocksize);
		if(!self->u.Memory)
			return slim_false;
		if(!TElasticBuf_InitWithMemory(&self->fElasticBuf, &self->u.Memory, in_blocksize, in_blocksize)){
			slim_memory_free(self->u.Memory);
			return slim_false;
		}
		break;
	case SLIM_EXPBUF_PTRTYPE_VHANDLE:
		self->u.Vhandle = slim_vhandle_alloc(in_blocksize);
		if(!self->u.Vhandle)
			return slim_false;
		if(!TElasticBuf_InitWithVhandle(&self->fElasticBuf, self->u.Vhandle, in_blocksize)){
			slim_vhandle_free(self->u.Vhandle);
			return slim_false;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

void
TExpandingBuf_Finalize(TExpandingBuf *self)
{
	switch(self->fType){
	case SLIM_EXPBUF_PTRTYPE_MEMORY:
		slim_memory_free(self->u.Memory);
		break;
	case SLIM_EXPBUF_PTRTYPE_VHANDLE:
		slim_vhandle_free(self->u.Vhandle);
		break;
	}
}

/*
 * Variable Length Bit Flag
 */

slim_bool
TVarLenBitFlag_SetClearCheck(TVarLenBitFlag *self, slim_int in_index, slim_int in_which)
{
	slim_int index, mask;
	slim_bool exists;
	if(in_index < 0 || self->fLength <= in_index)
		return slim_false;
	index = in_index / 8;
	mask = 1 << (in_index % 8);
	exists = ((self->fField[index] & mask) != 0);

	switch(in_which){
	case SLIM_VARLENBITFLAG_CHECK:
		return exists;
	case SLIM_VARLENBITFLAG_SET:
		if(exists)
			return slim_false;
		self->fField[index] |= mask;
		return slim_true;
	case SLIM_VARLENBITFLAG_CLEAR:
		if(!exists)
			return slim_false;
		self->fField[index] &= ~mask;
		return slim_true;
	default:
		return slim_false;
	}
}

void
TVarLenBitFlag_Initialize(TVarLenBitFlag *self, slim_byte *in_field, slim_int in_field_bytes)
{
	self->fLength = in_field_bytes * 8;
	self->fField = in_field;
	slim_memset(self->fField, 0, in_field_bytes);
}

/*
 * SerializeVersionInfo
 */

void
TSerializeVersionInfo_Copy(TSerializeVersionInfo *self, TVersionInfo *in_src)
{
	slim_int len;
	self->fBase = *in_src;
	len = slim_strlen(in_src->fModule);
	len = SLIM_MIN(len, SLIM_SRLZVERINFO_MAX_MODULE_LEN);
	slim_memcpy(self->fModuleBuf, in_src->fModule, len);
	self->fModuleBuf[len] = 0;
	self->fBase.fModule = self->fModuleBuf;
}

/*
 * SerializeOutput
 */
slim_int
TSerializeOutput_WriteInt(TSerializeOutput *self, slim_int in_int)
{
	TSerializeReadWriteVal val;
	val.uInt = in_int;
	return (*self->fWriteX)(self, SLIM_SRLZRWVAL_TYPE_INT, &val);
}

slim_int 
TSerializeOutput_WriteBool(TSerializeOutput *self, slim_bool in_bool)
{
	TSerializeReadWriteVal val;
	val.uBool = in_bool;
	return (*self->fWriteX)(self, SLIM_SRLZRWVAL_TYPE_BOOL, &val);
}

slim_int
TSerializeOutput_WriteBytes(TSerializeOutput *self, slim_byte *in_data, slim_int in_len)
{
	TSerializeReadWriteVal val;
	val.uBytes.fData = in_data;
	val.uBytes.fLength = in_len;
	return (*self->fWriteX)(self, SLIM_SRLZRWVAL_TYPE_BYTES, &val);
}

slim_int 
TSerializeOutput_WriteSS(TSerializeOutput *self, slim_char *in_str, slim_int in_len, slim_int in_charset)
{
	TSerializeReadWriteVal val;
	val.uSS.fStr = in_str;
	val.uSS.fLength = in_len;
	val.uSS.fCharSet = in_charset;
	return (*self->fWriteX)(self, SLIM_SRLZRWVAL_TYPE_SS, &val);
}

/*
 * DeserializeInput
 */
slim_int
TDeserializeInput_ReadInt(TDeserializeInput *self, slim_int *out_int)
{
	slim_int err;
	TSerializeReadWriteVal val;
	err = (*self->fReadX)(self, SLIM_SRLZRWVAL_TYPE_INT, &val);
	*out_int = val.uInt;
	return err;
}

slim_int
TDeserializeInput_ReadBool(TDeserializeInput *self, slim_bool *out_bool)
{
	slim_int err;
	TSerializeReadWriteVal val;
	err = (*self->fReadX)(self, SLIM_SRLZRWVAL_TYPE_BOOL, &val);
	*out_bool = val.uBool;
	return err;
}

slim_int
TDeserializeInput_ReadBytes(TDeserializeInput *self, slim_byte **out_data, slim_int *out_len)
{
	slim_int err;
	TSerializeReadWriteVal val;
	err = (*self->fReadX)(self, SLIM_SRLZRWVAL_TYPE_BYTES, &val);
	*out_data = val.uBytes.fData;
	*out_len = val.uBytes.fLength;
	return err;
}

slim_int
TDeserializeInput_ReadSS(TDeserializeInput *self, slim_char **out_str, slim_int *out_len, slim_int *out_chset)
{
	slim_int err;
	TSerializeReadWriteVal val;
	err = (*self->fReadX)(self, SLIM_SRLZRWVAL_TYPE_SS, &val);
	*out_str = val.uSS.fStr;
	*out_len = val.uSS.fLength;
	*out_chset = val.uSS.fCharSet;
	return err;
}

/*
 * Serializer
 */

#define SLIM_SERIALIZER_ST_DONE	0x00000001
#define SLIM_SERIALIZER_ST_NEXTUNIT	0x00000002
#define SLIM_SERIALIZER_ST_STARTUNIT	0x00000003
#define SLIM_SERIALIZER_ST_SERIALIZE	0x00000004
#define SLIM_SERIALIZER_ST_ENDUNIT	0x00000005
#define SLIM_SERIALIZER_ST_OUTPUT	0x00000006
#define SLIM_SERIALIZER_ST_OUTPUT_SU	0x00000007
#define SLIM_SERIALIZER_ST_OUTPUT_EU	0x00000008
#define SLIM_SERIALIZER_ST_MASK	0x0000000F

#define SLIM_SERIALIZER_HAS_EOF	0x00000010

#define TSerializer_State(self) ((self)->fFlag & SLIM_SERIALIZER_ST_MASK)
#define TSerializer_SetState(self,st) ((self)->fFlag &= ~SLIM_SERIALIZER_ST_MASK, (self)->fFlag |= (st) & SLIM_SERIALIZER_ST_MASK)

#define Serializer_NeedBreak(start, stay) ((stay) >= 0 && (slimGetTickCount() - (start)) > (stay))

/* return values:

   SLIM_E_OK
   SLIM_E_WOULDBLOCK
   SLIM_E_IOSLEEP
   SLIM_E_NOMEM
   SLIM_E_GENERIC
*/
slim_int
TSerializer_Progress(TSerializer *self, slim_int in_max_stay)
{
	slim_int start, err;

	if(TSerializer_State(self) == SLIM_SERIALIZER_ST_DONE){
		return SLIM_E_OK;
	}

	start = slimGetTickCount();
	do {
		switch(TSerializer_State(self)){
		case SLIM_SERIALIZER_ST_NEXTUNIT:
			err = TSerializable_NextUnit(self->fSerializable, &self->fUnit);
			if(err != SLIM_E_OK){
				if(err == SLIM_E_EOF){
					TSerializeOutput_WriteEOF(self->fOutput);
					self->fFlag |= SLIM_SERIALIZER_HAS_EOF;
					TSerializer_SetState(self, SLIM_SERIALIZER_ST_OUTPUT);
					break;
				}
				goto err_exit;
			}
			TSerializer_SetState(self, SLIM_SERIALIZER_ST_STARTUNIT);
			/* fallthrough */
		case SLIM_SERIALIZER_ST_STARTUNIT:
			SLIM_ASSERT(self->fUnit != slim_nil);
			err = TSerializeOutput_StartUnit(self->fOutput);
			if(err != SLIM_E_OK){
				if(err == SLIM_E_WOULDBLOCK ||
				   err == SLIM_E_IOSLEEP){
					TSerializer_SetState(self, SLIM_SERIALIZER_ST_OUTPUT_SU);
					break;
				}
				goto err_exit;
			}
			TSerializer_SetState(self, SLIM_SERIALIZER_ST_SERIALIZE);
			/* fall through */
		case SLIM_SERIALIZER_ST_SERIALIZE:
			SLIM_ASSERT(self->fUnit != slim_nil);
			err = TSerializable_Serialize(self->fSerializable, self->fUnit, self->fOutput);
			if(err != SLIM_E_OK){
				if(err == SLIM_E_WOULDBLOCK){
					TSerializer_SetState(self, SLIM_SERIALIZER_ST_OUTPUT);
					break;
				}
				goto err_exit;
			}
			TSerializer_SetState(self, SLIM_SERIALIZER_ST_ENDUNIT);
			/* fall through */
		case SLIM_SERIALIZER_ST_ENDUNIT:
			err = TSerializeOutput_EndUnit(self->fOutput);
			switch(err){
			case SLIM_E_OK:
				TSerializer_SetState(self, SLIM_SERIALIZER_ST_NEXTUNIT);
				break;
			case SLIM_E_WOULDBLOCK:
			case SLIM_E_IOSLEEP:
				TSerializer_SetState(self, SLIM_SERIALIZER_ST_OUTPUT_EU);
				break;
			default:
				goto err_exit;
			}
			break;
		case SLIM_SERIALIZER_ST_OUTPUT:
		case SLIM_SERIALIZER_ST_OUTPUT_SU:
		case SLIM_SERIALIZER_ST_OUTPUT_EU:
			SLIM_LOG_FUNCENTER(TSerializeOutput, Progress, self->fOutput, (""));
			err = TSerializeOutput_Progress(self->fOutput);
			SLIM_LOG_FUNCEXIT(("ret=%d", err));
			switch(err){
			case SLIM_E_OK:
				if(TSerializer_State(self) == SLIM_SERIALIZER_ST_OUTPUT_SU){
					TSerializer_SetState(self, SLIM_SERIALIZER_ST_STARTUNIT);
				}else if(TSerializer_State(self) == SLIM_SERIALIZER_ST_OUTPUT_EU){
					TSerializer_SetState(self, SLIM_SERIALIZER_ST_ENDUNIT);
				}else{
					TSerializer_SetState(self, SLIM_SERIALIZER_ST_SERIALIZE);
				}
				SLIM_ASSERT(!(self->fFlag & SLIM_SERIALIZER_HAS_EOF));
				if(self->fFlag & SLIM_SERIALIZER_HAS_EOF){
					TSerializer_SetState(self, SLIM_SERIALIZER_ST_DONE);
				}
				break;
			case SLIM_E_WOULDBLOCK:
			case SLIM_E_IOSLEEP:
				return err;
			case SLIM_E_EOF:
				SLIM_ASSERT(self->fFlag & SLIM_SERIALIZER_HAS_EOF);
				TSerializer_SetState(self, SLIM_SERIALIZER_ST_DONE);
				return SLIM_E_OK;
			default:
				goto err_exit;
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			goto err_exit;
		}
	}while(!Serializer_NeedBreak(start, in_max_stay));

	return SLIM_E_WOULDBLOCK;

err_exit:
	if(self->fUnit != slim_nil){
		TSerializeOutput_CancelUnit(self->fOutput);
		TSerializable_CancelUnit(self->fSerializable, self->fUnit);
		self->fUnit = slim_nil;
	}
	TSerializer_SetState(self, SLIM_SERIALIZER_ST_DONE);
	if(err != SLIM_E_NOMEM)
		err = SLIM_E_GENERIC;
	return err;
}

void
TSerializer_ForceWriteEOF(TSerializer *self)
{
	SLIM_ASSERT(TSerializer_State(self) == SLIM_SERIALIZER_ST_DONE);
	SLIM_ASSERT(self->fUnit == slim_nil);

	TSerializeOutput_WriteEOF(self->fOutput);
	TSerializer_SetState(self, SLIM_SERIALIZER_ST_OUTPUT);
}

slim_bool
TSerializer_Initialize(TSerializer *self, TSerializable *in_serializable, TSerializeOutput *in_output)
{
	TSerializeVersionInfo version;
	self->fFlag = SLIM_FLAG_NONE;

	self->fSerializable = in_serializable;
	self->fOutput = in_output;
	self->fUnit = slim_nil;
	TSerializer_SetState(self, SLIM_SERIALIZER_ST_NEXTUNIT);

	TSerializable_VersionInfo(self->fSerializable, &version);
	if(!TSerializeOutput_SetVersionInfo(self->fOutput, &version.fBase)){
		return slim_false;
	}

	return slim_true;
}

void
TSerializer_Finalize(TSerializer *self)
{
}

/*
 * Deserializer
 */
#define SLIM_DESERIALIZER_ST_DONE	0x00000001
#define SLIM_DESERIALIZER_ST_NEXTUNIT	0x00000002
#define SLIM_DESERIALIZER_ST_DESERIALIZE	0x00000003
#define SLIM_DESERIALIZER_ST_NEXTUNIT_INPUT	0x00000004
#define SLIM_DESERIALIZER_ST_INPUT	0x00000005
#define SLIM_DESERIALIZER_ST_MASK	0x0000000F

#define SLIM_DESERIALIZER_FLAG_EOF	0x00000010

#define TDeserializer_State(self) ((self)->fFlag & SLIM_DESERIALIZER_ST_MASK)
#define TDeserializer_SetState(self,st) ((self)->fFlag &= ~SLIM_DESERIALIZER_ST_MASK, (self)->fFlag |= (st) & SLIM_DESERIALIZER_ST_MASK)

#define Deserializer_NeedBreak(start, stay) ((stay) >= 0 && (slimGetTickCount() - (start)) > (stay))

/* return values:

   SLIM_E_OK
   SLIM_E_WOULDBLOCK
   SLIM_E_IOSLEEP
   SLIM_E_NOMEM
   SLIM_E_GENERIC
*/
slim_int
TDeserializer_Progress(TDeserializer *self, slim_int in_max_stay)
{
	slim_int start, err;

	if(TDeserializer_State(self) == SLIM_DESERIALIZER_ST_DONE){
		return SLIM_E_OK;
	}

	start = slimGetTickCount();
	do {
		switch(TDeserializer_State(self)){
		case SLIM_DESERIALIZER_ST_NEXTUNIT_INPUT:
		case SLIM_DESERIALIZER_ST_INPUT:
			SLIM_ASSERT((self->fFlag & SLIM_DESERIALIZER_FLAG_EOF) == SLIM_FLAG_NONE);
			SLIM_LOG_FUNCENTER(TDeserializeInput, Progress, self->fInput, (""));
			err = TDeserializeInput_Progress(self->fInput);
			SLIM_LOG_FUNCEXIT(("ret=%d", err));
			switch(err){
			case SLIM_E_EOF:
				self->fFlag |= SLIM_DESERIALIZER_FLAG_EOF;
				/* fall through */
			case SLIM_E_OK:
				if(TDeserializer_State(self) == SLIM_DESERIALIZER_ST_NEXTUNIT_INPUT){
					TDeserializer_SetState(self, SLIM_DESERIALIZER_ST_NEXTUNIT);
				}else{
					TDeserializer_SetState(self, SLIM_DESERIALIZER_ST_DESERIALIZE);
				}
				break;
			case SLIM_E_WOULDBLOCK:
			case SLIM_E_IOSLEEP:
				return err;
			default:
				goto err_exit;
			}
			break;
		case SLIM_DESERIALIZER_ST_NEXTUNIT:
			err = TDeserializeInput_NextUnit(self->fInput);
			switch(err){
			case SLIM_E_EOF:
				TDeserializable_End(self->fDeserializable, self->fUnit);
				self->fUnit = slim_nil;
				TDeserializer_SetState(self, SLIM_DESERIALIZER_ST_DONE);
				return SLIM_E_OK;
			case SLIM_E_OK:
				err = TDeserializable_NewUnit(self->fDeserializable, &self->fUnit);
				switch(err){
				case SLIM_E_OK:
					break;
				default:
					goto err_exit;
				}
				TDeserializer_SetState(self, SLIM_DESERIALIZER_ST_DESERIALIZE);
				break;
			case SLIM_E_WOULDBLOCK:
				if(!(self->fFlag & SLIM_DESERIALIZER_FLAG_EOF)){
					TDeserializer_SetState(self, SLIM_DESERIALIZER_ST_NEXTUNIT_INPUT);
					break;
				}
				SLIM_ASSERT(slim_false);
				err = SLIM_E_GENERIC;
				/* fall through */
			default:
				goto err_exit;
			}
			break;
		case SLIM_DESERIALIZER_ST_DESERIALIZE:
			SLIM_ASSERT(self->fUnit != slim_nil);
			err = TDeserializable_Deserialize(self->fDeserializable, self->fUnit, self->fInput);
			switch(err){
			case SLIM_E_OK:
				TDeserializer_SetState(self, SLIM_DESERIALIZER_ST_NEXTUNIT);
				break;
			case SLIM_E_WOULDBLOCK:
				if(!(self->fFlag & SLIM_DESERIALIZER_FLAG_EOF)){
					TDeserializer_SetState(self, SLIM_DESERIALIZER_ST_INPUT);
					break;
				}
				SLIM_ASSERT(slim_false);
				err = SLIM_E_GENERIC;
				/* fall through */
			default:
				goto err_exit;
			}				
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			goto err_exit;
		}
	}while(!Deserializer_NeedBreak(start, in_max_stay));

	return SLIM_E_WOULDBLOCK;

err_exit:
	if(self->fUnit != slim_nil){
		TDeserializable_Cancel(self->fDeserializable, self->fUnit);
		self->fUnit = slim_nil;
	}
	TDeserializer_SetState(self, SLIM_DESERIALIZER_ST_DONE);
	if(err != SLIM_E_NOMEM)
		err = SLIM_E_GENERIC;
	return err;
}

slim_bool
TDeserializer_Initialize(TDeserializer *self, TDeserializable *in_deserializable, TDeserializeInput *in_input)
{
	self->fFlag = SLIM_FLAG_NONE;

	self->fDeserializable = in_deserializable;
	self->fInput = in_input;
	self->fUnit = slim_nil;
	TDeserializer_SetState(self, SLIM_DESERIALIZER_ST_NEXTUNIT_INPUT);

	return slim_true;
}

void
TDeserializer_Finalize(TDeserializer *self)
{
}

/*
 * Adler-32 checksum
 */

void
slim_adler32_init(slim_word *out_adler32)
{
	*out_adler32 = 1;
}

#define SLIM_ADLER32_PRIM_NUM	65521
#define SLIM_ADLER32_MAX_THIS_LEN	5552

void
slim_adler32_calc(slim_word *inout_adler32, slim_byte *in_buf, slim_int in_len)
{
	slim_int i, rest, this_len;
	slim_word sum[2];
	slim_byte *ptr;

	if(in_buf == slim_nil || in_len <= 0)
		return;

	sum[0] = *inout_adler32 & 0x0000FFFF;
	sum[1] = (*inout_adler32 >> 16) & 0x0000FFFF;

	rest = in_len;
	ptr = in_buf;
	while(rest > 0){
		this_len = SLIM_MIN(rest, SLIM_ADLER32_MAX_THIS_LEN);
		for(i = 0; i < this_len; i++){
			sum[0] += (slim_word)*ptr;
			sum[1] += sum[0];
			ptr++;
		}
		rest -= this_len;
		sum[0] %= SLIM_ADLER32_PRIM_NUM;
		sum[1] %= SLIM_ADLER32_PRIM_NUM;
	}
	*inout_adler32 = (sum[1] << 16) | sum[0];
}

/*
 * PackedData
 */
#define SLIM_PACKEDDATA_MIN_BUFLEN 1024
#define SLIM_PACKEDDATA_HEADER_LEN	16
#define SLIM_PACKEDDATA_MAGIC	SLIM_T("\x00\x00\x00\x00NFPKDDAT")
#define SLIM_PACKEDDATA_MAGIC_LEN	12

#define SLIM_PACKEDDATA_VERINFO_LEN	48

#define SLIM_PACKEDDATA_ITEM_HEADER_LEN	16

#define SLIM_PACKEDDATA_VER_MAJOR	1
#define SLIM_PACKEDDATA_VER_MINOR	0
#define SLIM_PACKEDDATA_VER_PATCH	0


/* PackedData format *

   + 0000	magic number ("\x00\x00\x00\x00NFPKDDAT")
   + 000C	writer version major (byte)
   + 000D	writer version minor (byte)
   + 000E	writer version patch (byte)
   + 000F	reserved (byte)
   + 0010	packed data start

   * packed data format *
   +0000	packed data flag (int)
   +0004	packed data length (int)
   +0008	adler-32 checksum (word)
   +000C	reserved (int)
   +0010	packed data (<packed data length> bytes)

*/

#define SLIM_PACKEDDATA_ITEM_START	0x00000001
#define SLIM_PACKEDDATA_ITEM_LAST	0x00000002
#define SLIM_PACKEDDATA_ITEM_CANCEL	0x00000004

#define SLIM_PACKEDDATA_ITEM_IDMASK	0xFFFF0000
#define SLIM_PACKEDDATA_ITEM_VERINFO	0x00000000
#define SLIM_PACKEDDATA_ITEM_UNIT	0x00010000
#define SLIM_PACKEDDATA_ITEM_STREAM	0x00020000

#define TPackedData_CurOff(self) ((self)->fCurOff)
#define TPackedData_StartOff(self) ((self)->fStartOff)
#define TPackedData_EndOff(self) ((self)->fEndOff)
#define TPackedData_CurLen(self) ((self)->fCurLen)
#define TPackedData_TotalLen(self) ((self)->fTotalLen)
#define TPackedData_DataLen(self) ((self)->fEndOff - (self)->fStartOff)
#define TPackedData_RawDataLen(self) (TPackedData_DataLen((self)) - SLIM_PACKEDDATA_ITEM_HEADER_LEN)
#define TPackedData_RestDataLen(self) ((self)->fEndOff - (self)->fCurOff)
#define TPackedData_RestLen(self) ((self)->fCurLen - (self)->fCurOff)

#ifdef SLIM_CONFIG_DEBUG
static void
TPackedData_CheckOffLen(TPackedData *self)
{
	SLIM_ASSERT(self->fTotalLen >= 0);
	SLIM_ASSERT(self->fCurLen >= 0 && self->fCurLen <= self->fTotalLen);
	SLIM_ASSERT(self->fStartOff <= self->fEndOff);
	SLIM_ASSERT(self->fCurOff >= 0 && self->fCurOff <= self->fCurLen);
}
#else
#define TPackedData_CheckOffLen(self) ((void)0)
#endif

#define TPackedData_ShrinkDataLen(self, off) ((self)->fEndOff = (off), TPackedData_CheckOffLen((self)))

#define TPackedData_LockBuffer(self) (TExpandingBuf_Lock(&(self)->fBuf))
#define TPackedData_UnlockBuffer(self) (TExpandingBuf_Unlock(&(self)->fBuf))

static slim_bool
TPackedData_Seek(TPackedData *self, slim_int in_off, slim_int in_whence)
{
	slim_int new_off;
	switch(in_whence){
	case SLIM_SEEK_SET:
		new_off = in_off;
		break;
	case SLIM_SEEK_CUR:
		new_off = self->fCurOff + in_off;
		break;
	case SLIM_SEEK_END:
		new_off = self->fCurLen + in_off;
		break;
	default:
		SLIM_ASSERT(slim_false);
		new_off = 0;
		break;
	}
	if(new_off < 0)
		new_off = 0;

	if(new_off > self->fCurLen){
		if(!TExpandingBuf_Ensure(&self->fBuf, new_off + SLIM_PACKEDDATA_ITEM_HEADER_LEN)){
			return slim_false;
		}
		self->fTotalLen += new_off - self->fCurLen;
		self->fCurLen = new_off;
	}
	self->fCurOff = new_off;
	TPackedData_CheckOffLen(self);
	return slim_true;
}

#define TPackedData_PeekItemHeader(self, oh) TPackedData_PeekItemHeaderX((self),(oh),slim_false)
#define TPackedData_PeekNextItemHeader(self, oh) TPackedData_PeekItemHeaderX((self),(oh),slim_true)

static slim_bool
TPackedData_PeekItemHeaderX(TPackedData *self, TPackedDataItemHdr *out_header, slim_bool in_next)
{
	slim_int off;
	slim_byte *buf;

	if(in_next){
		if(self->fEndOff > self->fCurLen)
			return slim_false;
		off = self->fEndOff;
	}else{
		if(self->fStartOff < 0)
			return slim_false;
		off = self->fStartOff;
	}
	if((self->fCurLen - off) < SLIM_PACKEDDATA_ITEM_HEADER_LEN)
		return slim_false;

	buf = TExpandingBuf_Lock(&self->fBuf);
	buf += off;
	out_header->fFlag = SLIM_PEEK_32_LE_UA(buf);
	buf += 4;
	out_header->fLength = SLIM_PEEK_32_LE_UA(buf);
	buf += 4;
	out_header->fAdler32 = SLIM_PEEK_32_LE_UA(buf);
	buf += 4;
	TExpandingBuf_Unlock(&self->fBuf);

	return slim_true;
}

static slim_bool
TPackedData_PokeItemHeader(TPackedData *self, TPackedDataItemHdr *in_header)
{
	slim_byte *buf;
	if(self->fStartOff < 0 ||
	   (self->fCurLen - self->fStartOff) < SLIM_PACKEDDATA_ITEM_HEADER_LEN)
		return slim_false;

	buf = TExpandingBuf_Lock(&self->fBuf);
	buf += self->fStartOff;
	SLIM_POKE_32_LE_UA(buf, in_header->fFlag);
	buf += 4;
	SLIM_POKE_32_LE_UA(buf, in_header->fLength);
	buf += 4;
	SLIM_POKE_32_LE_UA(buf, in_header->fAdler32);
	buf += 4;
	TExpandingBuf_Unlock(&self->fBuf);

	return slim_true;
}

static slim_int
TPackedData_Write(TPackedData *self, slim_char *in_buf, slim_int in_len)
{
	slim_int cur_off;
	slim_byte *buf;

	if(in_len == 0)
		return SLIM_E_OK;

	cur_off = self->fCurOff;
	if(!TPackedData_Seek(self, in_len, SLIM_SEEK_CUR))
		return SLIM_E_NOMEM;

	buf = TExpandingBuf_Lock(&self->fBuf);
	buf += cur_off;
	slim_memcpy(buf, in_buf, in_len);
	TExpandingBuf_Unlock(&self->fBuf);

	return SLIM_E_OK;
}

static slim_int
TPackedData_NewItem(TPackedData *self, slim_int in_item_flag)
{
	TPackedDataItemHdr header;

	self->fStartOff = self->fCurOff = self->fEndOff;

	header.fFlag = in_item_flag;
	header.fLength = 0;
	slim_adler32_init(&header.fAdler32);

	if(!TPackedData_Seek(self, SLIM_PACKEDDATA_ITEM_HEADER_LEN, SLIM_SEEK_CUR))
		return SLIM_E_NOMEM;

	if(!TPackedData_PokeItemHeader(self, &header))
		return SLIM_E_GENERIC;
	TPackedData_ShrinkDataLen(self, self->fCurOff);
	TPackedData_CheckOffLen(self);
	return SLIM_E_OK;
}

static slim_int
TPackedData_NextItem(TPackedData *self)
{
	TPackedDataItemHdr header;

	if(!TPackedData_PeekNextItemHeader(self, &header))
		return SLIM_E_WOULDBLOCK;
#ifdef SLIM_CONFIG_USE_HBBTV	
	if(header.fLength < 0)
		return SLIM_E_EOF;
#endif
	self->fStartOff = self->fCurOff = self->fEndOff;

	self->fCurOff += SLIM_PACKEDDATA_ITEM_HEADER_LEN;
	self->fEndOff = self->fCurOff + header.fLength;
	TPackedData_CheckOffLen(self);
	return SLIM_E_OK;
}

static slim_int
TPackedData_Read(TPackedData *self, slim_byte *out_buf, slim_int in_buf_len, slim_int *out_read_len)
{
	slim_int rest, len;
	slim_byte *ptr;

	rest = TPackedData_RestLen(self);
	if(rest == 0)
		return SLIM_E_WOULDBLOCK;

	len = SLIM_MIN(in_buf_len, rest);
	SLIM_ASSERT(len > 0);

	ptr = TExpandingBuf_Lock(&self->fBuf);
	ptr += self->fCurOff;
	slim_memcpy(out_buf, ptr, len);
	TExpandingBuf_Unlock(&self->fBuf);

	self->fCurOff += len;
	*out_read_len = len;

	TPackedData_CheckOffLen(self);
	return SLIM_E_OK;
}


static void
TPackedData_Shrink(TPackedData *self, slim_int in_len)
{
	slim_int len;

	SLIM_ASSERT(in_len <= self->fCurLen);
	len = SLIM_MIN(in_len, self->fCurLen);

	self->fTotalLen -= self->fCurLen - len;
	self->fCurLen = len;
	if(self->fCurOff > self->fCurLen)
		self->fCurOff = self->fCurLen;
	if(self->fEndOff > self->fCurLen)
		self->fEndOff = self->fCurLen;
	if(self->fStartOff > self->fCurOff)
		self->fStartOff = self->fCurOff;
	TPackedData_CheckOffLen(self);
}

static void
TPackedData_Consume(TPackedData *self, slim_int in_len)
{
	slim_int len;
	slim_byte *ptr;

	SLIM_ASSERT(in_len <= self->fCurOff);
	len = SLIM_MIN(in_len, self->fCurOff);
	if(len == 0)
		return;
	
	if(self->fCurLen > len){
		ptr = TExpandingBuf_Lock(&self->fBuf);
		slim_memmove(ptr, ptr + len, self->fCurLen - len);
		TExpandingBuf_Unlock(&self->fBuf);
	}
	self->fCurLen -= len;
	self->fCurOff -= len;
	self->fStartOff -= len;
	self->fEndOff -= len;

	TPackedData_CheckOffLen(self);
}

static slim_int
TPackedData_WriteHeader(TPackedData *self)
{
	slim_byte header[SLIM_PACKEDDATA_HEADER_LEN];
	slim_int err, len;

	if(self->fTotalLen != 0)
		return SLIM_E_GENERIC;

	len = 0;
	slim_memcpy(header, SLIM_PACKEDDATA_MAGIC, SLIM_PACKEDDATA_MAGIC_LEN);
	len += SLIM_PACKEDDATA_MAGIC_LEN;
	header[len] = SLIM_PACKEDDATA_VER_MAJOR;
	header[len+1] = SLIM_PACKEDDATA_VER_MINOR;
	header[len+2] = SLIM_PACKEDDATA_VER_PATCH;
	header[len+3] = 0; /* reserved */
	len += 4;
	SLIM_ASSERT(len <= SLIM_PACKEDDATA_HEADER_LEN); 

	err = TPackedData_Write(self, header, SLIM_PACKEDDATA_HEADER_LEN);
	if(err != SLIM_E_OK)
		return err;

	self->fStartOff = self->fEndOff = self->fCurOff;

	TPackedData_CheckOffLen(self);
	return SLIM_E_OK;
}

static slim_int
TPackedData_ReadHeader(TPackedData *self)
{
	slim_int err, len;
	slim_byte buf[SLIM_PACKEDDATA_HEADER_LEN], *ptr;

	if(self->fTotalLen > self->fCurLen ||
	   self->fCurOff != 0)
		return SLIM_E_GENERIC;

	if(TPackedData_RestLen(self) < SLIM_PACKEDDATA_HEADER_LEN)
		return SLIM_E_WOULDBLOCK;

	err = TPackedData_Read(self, buf, SLIM_PACKEDDATA_HEADER_LEN, &len);
	if(err != SLIM_E_OK)
		return err;
	SLIM_ASSERT(len == SLIM_PACKEDDATA_HEADER_LEN);

	ptr = buf;
	if(!slim_ss_streq_ss(ptr, SLIM_PACKEDDATA_MAGIC_LEN, SLIM_PACKEDDATA_MAGIC, SLIM_PACKEDDATA_MAGIC_LEN))
		return SLIM_E_INVAL;

	ptr += SLIM_PACKEDDATA_MAGIC_LEN;
 
	if(ptr[0] != SLIM_PACKEDDATA_VER_MAJOR)
		return SLIM_E_INVAL;
	if(ptr[1] > SLIM_PACKEDDATA_VER_MINOR)
		return SLIM_E_INVAL;
	SLIM_ASSERT(ptr[2] <= SLIM_PACKEDDATA_VER_PATCH);
	
	self->fStartOff = self->fEndOff = self->fCurOff;

	TPackedData_CheckOffLen(self);
	return SLIM_E_OK;
}

#define SLIM_PACKEDDATA_MIN_BUFLEN 1024

static slim_bool
TPackedData_Initialize(TPackedData *self)
{
	if(!TExpandingBuf_Initialize(&self->fBuf, SLIM_PACKEDDATA_MIN_BUFLEN, SLIM_EXPBUF_PTRTYPE_VHANDLE))
		return slim_false;
	self->fTotalLen = 0;
	self->fCurLen = 0;
	self->fStartOff = 0;
	self->fCurOff = 0;
	self->fEndOff = 0;

	TPackedData_CheckOffLen(self);
	return slim_true;
}

static void
TPackedData_Finalize(TPackedData *self)
{
	TExpandingBuf_Finalize(&self->fBuf);
}

/*
 * PackedDataWriter
 */
#define SLIM_PKDDATWRITER_FLAG_HEADER_DONE	0x00000001
#define SLIM_PKDDATWRITER_FLAG_VERINFO_DONE	0x00000002
#define SLIM_PKDDATWRITER_FLAG_EOF	0x00000004
#define SLIM_PKDDATWRITER_FLAG_WAIT_VERINFO	0x00000008
#define SLIM_PKDDATWRITER_FLAG_STREAM	0x00000010

#ifndef SLIM_PKDDATWRITER_MAX_ITEMSIZE
#define SLIM_PKDDATWRITER_MAX_ITEMSIZE	1024
#endif
#ifndef SLIM_PKDDATWRITER_MAX_BUFLEN
#define SLIM_PKDDATWRITER_MAX_BUFLEN	4096
#endif

static void
TPackedDataWriter_RawCommit(TPackedDataWriter *self)
{
	self->fWritableLen = TPackedData_CurOff(&self->fData);
}


/* public */

void
TPackedDataWriter_SetCheckPoint(TPackedDataWriter *self)
{
	self->fPrevOff = TPackedData_CurOff(&self->fData);
	self->fPrevAdler32 = self->fAdler32;
}

void
TPackedDataWriter_Rollback(TPackedDataWriter *self)
{
	TPackedData_Seek(&self->fData, self->fPrevOff, SLIM_SEEK_SET);
	TPackedData_Shrink(&self->fData, self->fPrevOff);
	self->fAdler32 = self->fPrevAdler32;
}

slim_int
TPackedDataWriter_NewData(TPackedDataWriter *self, slim_int in_item_flag)
{
	slim_int err;

	if(!(self->fFlag & SLIM_PKDDATWRITER_FLAG_HEADER_DONE)){
		err = TPackedData_WriteHeader(&self->fData);
		if(err != SLIM_E_OK)
			return err;
		self->fFlag |= SLIM_PKDDATWRITER_FLAG_HEADER_DONE;
	}

	err = TPackedData_NewItem(&self->fData, in_item_flag);
	if(err != SLIM_E_OK)
		return err;

	slim_adler32_init(&self->fAdler32);
	TPackedDataWriter_SetCheckPoint(self);
	return SLIM_E_OK;
}

slim_int
TPackedDataWriter_Write(TPackedDataWriter *self, slim_byte *in_buf, slim_int in_len)
{
	slim_int err;

	if(!(self->fFlag & SLIM_PKDDATWRITER_FLAG_HEADER_DONE)){
		return SLIM_E_GENERIC;
	}

	if(TPackedData_CurLen(&self->fData) > SLIM_PKDDATWRITER_MAX_BUFLEN){
		if(self->fWritableLen > 0)
			return SLIM_E_WOULDBLOCK;
		else
			return SLIM_E_NOMEM;
	}

	err = TPackedData_Write(&self->fData, in_buf, in_len);
	if(err != SLIM_E_OK)
		return err;
	TPackedData_ShrinkDataLen(&self->fData, TPackedData_CurOff(&self->fData));
	slim_adler32_calc(&self->fAdler32, in_buf, in_len);

	return SLIM_E_OK;
}

void
TPackedDataWriter_Commit(TPackedDataWriter *self, slim_int in_item_flag)
{
	TPackedDataItemHdr header;
	slim_bool ok;

	ok = TPackedData_PeekItemHeader(&self->fData, &header);
	SLIM_ASSERT(ok);

	header.fFlag |= in_item_flag & ~SLIM_PACKEDDATA_ITEM_IDMASK;
	header.fLength = TPackedData_RawDataLen(&self->fData);
	SLIM_ASSERT(header.fLength >= 0);
	header.fAdler32 = self->fAdler32;

	ok = TPackedData_PokeItemHeader(&self->fData, &header);
	SLIM_ASSERT(ok);
	TPackedDataWriter_RawCommit(self);
}

slim_int
TPackedDataWriter_Flush(TPackedDataWriter *self)
{
	slim_int err = SLIM_E_OK, len, total_len;
	slim_byte *buf;

	SLIM_ASSERT(self->fWritableLen >= 0);
	if(self->fWritableLen == 0)
		return SLIM_E_OK;

	total_len = 0;
	buf = TPackedData_LockBuffer(&self->fData);
	while(self->fWritableLen > 0){
		err = (*self->fProc)(self->fUserData, buf, self->fWritableLen, &len);
		if(err != SLIM_E_OK){
			break;
		}
		SLIM_ASSERT(len > 0);
		buf += len;
		total_len += len;
		self->fWritableLen -= len;
	}
	TPackedData_UnlockBuffer(&self->fData);

	TPackedData_Consume(&self->fData, total_len);
	return err;
}

slim_int
TPackedDataWriter_TotalLength(TPackedDataWriter *self)
{
	return TPackedData_TotalLen(&self->fData);
}

slim_bool
TPackedDataWriter_Initialize(TPackedDataWriter *self, PackedDataWriter_WriteProc in_proc, slim_opaque in_arg)
{
	if(!in_proc)
		return slim_false;

	if(!TPackedData_Initialize(&self->fData))
		return slim_false;

	self->fFlag = SLIM_FLAG_NONE;
	self->fProc = in_proc;
	self->fUserData = in_arg;

	self->fWritableLen = 0;
	slim_adler32_init(&self->fAdler32);

	self->fPrevOff = 0;
	self->fPrevAdler32 = self->fAdler32;

	return slim_true;
}

void
TPackedDataWriter_Finalize(TPackedDataWriter *self)
{
	TPackedData_Finalize(&self->fData);
}

/* implements SerializeOutput */

static slim_int
TPackedDataWriter_WriteVersionInfo(TPackedDataWriter *self)
{
	slim_int name_len, len, err;
	slim_byte buf[12];

	if(!(self->fFlag & SLIM_PKDDATWRITER_FLAG_WAIT_VERINFO)){
		err = TPackedDataWriter_NewData(self, SLIM_PACKEDDATA_ITEM_VERINFO | SLIM_PACKEDDATA_ITEM_START);
		if(err != SLIM_E_OK)
			return err;
		self->fFlag |= SLIM_PKDDATWRITER_FLAG_WAIT_VERINFO;
	}

	len = 0;
	SLIM_POKE_32_LE_AL(buf, self->fVersionInfo.fBase.fMajor);
	len += 4;
	SLIM_POKE_32_LE_AL(buf + len, self->fVersionInfo.fBase.fMinor);
	len += 4;
	SLIM_POKE_32_LE_AL(buf + len, self->fVersionInfo.fBase.fPatch);
	len += 4;

	err = TPackedDataWriter_Write(self, buf, len);
	if(err != SLIM_E_OK){
		TPackedDataWriter_Rollback(self);
		return err;
	}

	name_len = slim_strlen(self->fVersionInfo.fBase.fModule);
	SLIM_ASSERT(name_len <= SLIM_SRLZVERINFO_MAX_MODULE_LEN);
	name_len = SLIM_MIN(name_len, SLIM_SRLZVERINFO_MAX_MODULE_LEN);

	SLIM_POKE_32_LE_AL(buf, name_len);
	err = TPackedDataWriter_Write(self, buf, 4);
	if(err == SLIM_E_OK)
		err = TPackedDataWriter_Write(self, self->fVersionInfo.fBase.fModule, name_len);
	if(err != SLIM_E_OK){
		TPackedDataWriter_Rollback(self);
		return err;
	}

	TPackedDataWriter_Commit(self, SLIM_PACKEDDATA_ITEM_LAST);
	return SLIM_E_OK;
}

static slim_bool
PackedDataWriter_SetVersionInfo(TSerializeOutput *in_self, TVersionInfo *in_info)
{
	TPackedDataWriter *self = (TPackedDataWriter *)in_self->fImplement;

	TSerializeVersionInfo_Copy(&self->fVersionInfo, in_info);
	return slim_true;
}

static slim_int
PackedDataWriter_StartEndCancelUnit(TSerializeOutput *in_self, slim_int in_which)
{
	slim_int err;
	TPackedDataWriter *self = (TPackedDataWriter *)in_self->fImplement;
	TPackedDataItemHdr header;

	switch(in_which){
	case SLIM_SRLZOUTPUT_MODE_START:
		if(!(self->fFlag & SLIM_PKDDATWRITER_FLAG_VERINFO_DONE)){
			err = TPackedDataWriter_WriteVersionInfo(self);
			if(err != SLIM_E_OK)
				return err;
			self->fFlag |= SLIM_PKDDATWRITER_FLAG_VERINFO_DONE;
		}

		err = TPackedDataWriter_NewData(self, SLIM_PACKEDDATA_ITEM_UNIT | SLIM_PACKEDDATA_ITEM_START);
		return err;
	case SLIM_SRLZOUTPUT_MODE_END:
		TPackedData_PeekItemHeader(&self->fData, &header);
		SLIM_ASSERT((header.fFlag & SLIM_PACKEDDATA_ITEM_IDMASK) == SLIM_PACKEDDATA_ITEM_UNIT);
		if((header.fFlag & SLIM_PACKEDDATA_ITEM_IDMASK) != SLIM_PACKEDDATA_ITEM_UNIT){
			slim_byte dummy[4];
			TPackedDataWriter_Commit(self, SLIM_PACKEDDATA_ITEM_LAST);
			err = TPackedDataWriter_NewData(self, SLIM_PACKEDDATA_ITEM_UNIT);
			SLIM_ASSERT(err == SLIM_E_OK); /* Ugh!: */
			TPackedDataWriter_Write(self, dummy, 4);
		}
		TPackedDataWriter_Commit(self, SLIM_PACKEDDATA_ITEM_LAST);
		return SLIM_E_OK;
	case SLIM_SRLZOUTPUT_MODE_CANCEL:
		TPackedData_Shrink(&self->fData, TPackedData_StartOff(&self->fData));
		err = TPackedDataWriter_NewData(self, SLIM_PACKEDDATA_ITEM_UNIT | SLIM_PACKEDDATA_ITEM_CANCEL);
		SLIM_ASSERT(err == SLIM_E_OK);
		TPackedDataWriter_Commit(self, SLIM_FLAG_NONE);
		return SLIM_E_OK;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}

static slim_int
PackedDataWriter_StartEndCancelWrite(TSerializeOutput *in_self, slim_int in_which)
{
	TPackedDataWriter *self = (TPackedDataWriter *)in_self->fImplement;
	switch(in_which){
	case SLIM_SRLZOUTPUT_MODE_START:
	case SLIM_SRLZOUTPUT_MODE_END:
		TPackedDataWriter_SetCheckPoint(self);
		return SLIM_E_OK;
	case SLIM_SRLZOUTPUT_MODE_CANCEL:
		TPackedDataWriter_Rollback(self);
		return SLIM_E_OK;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}

static slim_int
PackedDataWriter_WriteX(TSerializeOutput *in_self, slim_int in_type, TSerializeReadWriteVal *in_val)
{
	TPackedDataWriter *self = (TPackedDataWriter *)in_self->fImplement;
	slim_int err, converted_len;
	slim_byte buf[4];
	slim_split_ss ss;
	slim_byte *ss_buf;

	switch(in_type){
	case SLIM_SRLZRWVAL_TYPE_INT:
		SLIM_POKE_32_LE_AL(buf, in_val->uInt);
		err = TPackedDataWriter_Write(self, buf, 4);
		break;
	case SLIM_SRLZRWVAL_TYPE_BOOL:
		SLIM_POKE_32_LE_AL(buf, in_val->uBool ? 1 : 0);
		err = TPackedDataWriter_Write(self, buf, 4);
		break;
	case SLIM_SRLZRWVAL_TYPE_BYTES:
		SLIM_POKE_32_LE_AL(buf, in_val->uBytes.fLength);
		err = TPackedDataWriter_Write(self, buf, 4);
		if(err == SLIM_E_OK)
			err = TPackedDataWriter_Write(self, in_val->uBytes.fData, in_val->uBytes.fLength);
		break;
	case SLIM_SRLZRWVAL_TYPE_SS:
		if(in_val->uSS.fCharSet == SLIM_CHARSET_UTF_8){
			/* no need to convert the charset to UTF-8 */
			SLIM_POKE_32_LE_AL(buf, in_val->uSS.fLength);
			err = TPackedDataWriter_Write(self, buf, 4);
			if(err == SLIM_E_OK)
				err = TPackedDataWriter_Write(self, in_val->uSS.fStr, in_val->uSS.fLength);
		}else{
			/* Ugh!: Now PackedDataWriter converts the charset to UTF-8 */
			SLIM_SPLIT_SS_SET(ss, in_val->uSS.fStr, in_val->uSS.fLength);
			converted_len = CharSet_Convert(slim_nil, &ss, SLIM_CHARSET_UTF_8, in_val->uSS.fCharSet);
			ss_buf = slim_memory_alloc(converted_len);
			if(!ss_buf)
				return SLIM_E_NOMEM;
			converted_len = CharSet_Convert(ss_buf, &ss, SLIM_CHARSET_UTF_8, in_val->uSS.fCharSet);
			SLIM_POKE_32_LE_AL(buf, converted_len);
			err = TPackedDataWriter_Write(self, buf, 4);
			if(err == SLIM_E_OK)
				err = TPackedDataWriter_Write(self, ss_buf, converted_len);
			slim_memory_free(ss_buf);
		}
		break;
	default:
		err = SLIM_E_INVAL;
		break;
	}
	return err;
}

static slim_int
PackedDataWriter_WriteStream(TSerializeOutput *in_self, slim_byte *in_buf, slim_int in_len, slim_bool in_eof, slim_int *out_written_len)
{
	TPackedDataWriter *self = (TPackedDataWriter *)in_self->fImplement;
	slim_int err, rest_len, len;
	slim_byte *ptr;
	TPackedDataItemHdr header;

	if(in_len == 0){
		SLIM_ASSERT(in_len > 0);
		return SLIM_E_GENERIC;
	}

	if(!TPackedData_PeekItemHeader(&self->fData, &header))
		return SLIM_E_GENERIC;
	if((header.fFlag & SLIM_PACKEDDATA_ITEM_IDMASK) != SLIM_PACKEDDATA_ITEM_STREAM){
		TPackedDataWriter_Commit(self, SLIM_FLAG_NONE);
		err = TPackedDataWriter_NewData(self, SLIM_PACKEDDATA_ITEM_STREAM | SLIM_PACKEDDATA_ITEM_START);
		if(err != SLIM_E_OK)
			return err;
	}
	ptr = in_buf;
	rest_len = in_len;
	*out_written_len = 0;

	while(rest_len > 0){
		len = SLIM_MIN(SLIM_PKDDATWRITER_MAX_ITEMSIZE - TPackedData_DataLen(&self->fData), rest_len);
		if(len == 0){
			TPackedDataWriter_Commit(self, SLIM_FLAG_NONE);
			err = TPackedDataWriter_NewData(self, SLIM_PACKEDDATA_ITEM_STREAM);
			if(err != SLIM_E_OK)
				return err;
		}
		
		err = TPackedDataWriter_Write(self, ptr, len);
		if(err != SLIM_E_OK)
			return err;
		ptr += len;
		rest_len -= len;
		*out_written_len += len;

		if(TPackedData_CurLen(&self->fData) > SLIM_PKDDATWRITER_MAX_BUFLEN){
			return SLIM_E_WOULDBLOCK;
		}
	}
	if(in_eof){
		if(!TPackedData_PeekItemHeader(&self->fData, &header))
			return SLIM_E_GENERIC;
		SLIM_ASSERT((header.fFlag & SLIM_PACKEDDATA_ITEM_IDMASK) == SLIM_PACKEDDATA_ITEM_STREAM);
		TPackedDataWriter_Commit(self, SLIM_PACKEDDATA_ITEM_LAST);
		err = TPackedDataWriter_NewData(self, SLIM_PACKEDDATA_ITEM_UNIT);
		if(err != SLIM_E_OK)
			return err;
	}
	return SLIM_E_OK;
}

static void
PackedDataWriter_WriteEOF(TSerializeOutput *in_self)
{
	TPackedDataWriter *self = (TPackedDataWriter *)in_self->fImplement;
	self->fFlag |= SLIM_PKDDATWRITER_FLAG_EOF;
}

static slim_int
PackedDataWriter_Progress(TSerializeOutput *in_self)
{
	TPackedDataWriter *self = (TPackedDataWriter *)in_self->fImplement;
	slim_int err;

	err = TPackedDataWriter_Flush(self);
	if(err == SLIM_E_OK &&
	   (self->fFlag & SLIM_PKDDATWRITER_FLAG_EOF))
		err = SLIM_E_EOF;
	return err;
}

void
TPackedDataWriter_GetSerializeOutput(TPackedDataWriter *self, TSerializeOutput *out_output)
{
	SLIM_ASSERT(!(self->fFlag & SLIM_PKDDATWRITER_FLAG_VERINFO_DONE));

	out_output->fImplement = (slim_opaque)self;
	out_output->fSetVersionInfo = PackedDataWriter_SetVersionInfo;
	out_output->fStartEndCancelUnit = PackedDataWriter_StartEndCancelUnit;
	out_output->fStartEndCancelWrite = PackedDataWriter_StartEndCancelWrite;
	out_output->fWriteX = PackedDataWriter_WriteX;
	out_output->fWriteStream = PackedDataWriter_WriteStream;
	out_output->fWriteEOF = PackedDataWriter_WriteEOF;
	out_output->fProgress = PackedDataWriter_Progress;
}

/*
 * PackedDataReader
 */
#define SLIM_PKDDATREADER_FLAG_HEADER_DONE	0x00000001
#define SLIM_PKDDATREADER_FLAG_VERINFO_DONE	0x00000002
#define SLIM_PKDDATREADER_FLAG_EOF	0x00000004
#define SLIM_PKDDATREADER_FLAG_VALID_DATA	0x00000008
#define SLIM_PKDDATREADER_FLAG_WAIT_VERINFO	0x00000010
#define SLIM_PKDDATREADER_FLAG_WAIT_NEXTDATA	0x00000020
/* private */

static slim_int
TPackedDataReader_ValidateItem(TPackedDataReader *self)
{
	TPackedDataItemHdr header;
	slim_byte *ptr;
	slim_word cur_adler32;

	self->fFlag &= ~SLIM_PKDDATREADER_FLAG_VALID_DATA;

	if(!TPackedData_PeekItemHeader(&self->fData, &header))
		return SLIM_E_GENERIC;

	if(TPackedData_RestDataLen(&self->fData) > TPackedData_RestLen(&self->fData)){
		if(self->fFlag & SLIM_PKDDATREADER_FLAG_EOF)
			return SLIM_E_INVAL;
		return SLIM_E_WOULDBLOCK;
	}

	SLIM_ASSERT(header.fLength == TPackedData_RestDataLen(&self->fData));

	ptr = TPackedData_LockBuffer(&self->fData);
	ptr += TPackedData_CurOff(&self->fData);

	slim_adler32_init(&cur_adler32);
	slim_adler32_calc(&cur_adler32, ptr, header.fLength);

	TPackedData_UnlockBuffer(&self->fData);

	if(cur_adler32 != header.fAdler32)
		return SLIM_E_INVAL;

	self->fFlag |= SLIM_PKDDATREADER_FLAG_VALID_DATA;
	return SLIM_E_OK;
}

/* public */

void
TPackedDataReader_SetCheckPoint(TPackedDataReader *self)
{
	self->fPrevOff = TPackedData_CurOff(&self->fData);
}

void
TPackedDataReader_Rollback(TPackedDataReader *self)
{
	TPackedData_Seek(&self->fData, self->fPrevOff, SLIM_SEEK_SET);
}

void
TPackedDataReader_Consume(TPackedDataReader *self)
{
	self->fConsumableLen = TPackedData_CurOff(&self->fData);
	TPackedDataReader_SetCheckPoint(self);
}

slim_int
TPackedDataReader_NextData(TPackedDataReader *self)
{
	slim_int err;
	if(!(self->fFlag & SLIM_PKDDATREADER_FLAG_HEADER_DONE)){
		err = TPackedData_ReadHeader(&self->fData);
		if(err != SLIM_E_OK)
			return err;
		self->fFlag |= SLIM_PKDDATREADER_FLAG_HEADER_DONE;
	}

	err = TPackedData_NextItem(&self->fData);
	if(err != SLIM_E_OK){
		if(err == SLIM_E_WOULDBLOCK &&
		   (self->fFlag & SLIM_PKDDATREADER_FLAG_EOF)){
			return SLIM_E_EOF;
		}
		self->fFlag |= SLIM_PKDDATREADER_FLAG_WAIT_NEXTDATA;
		return err;
	}
	self->fFlag &= ~SLIM_PKDDATREADER_FLAG_WAIT_NEXTDATA;
	TPackedDataReader_SetCheckPoint(self);
	self->fFlag &= ~SLIM_PKDDATREADER_FLAG_VALID_DATA;
	return SLIM_E_OK;
}

slim_int
TPackedDataReader_Read(TPackedDataReader *self, slim_byte *out_buf, slim_int in_buf_len, slim_int *out_read_len)
{
	slim_int err, rest;

	if(!(self->fFlag & SLIM_PKDDATREADER_FLAG_HEADER_DONE)){
		return SLIM_E_GENERIC;
	}

	if(self->fFlag & SLIM_PKDDATREADER_FLAG_WAIT_NEXTDATA){
		err = TPackedData_NextItem(&self->fData);
		if(err != SLIM_E_OK)
			return err;
		self->fFlag &= ~SLIM_PKDDATREADER_FLAG_WAIT_NEXTDATA;
	}

	if(!(self->fFlag & SLIM_PKDDATREADER_FLAG_VALID_DATA)){
		err = TPackedDataReader_ValidateItem(self);
		if(err != SLIM_E_OK)
			return err;
	}
	rest = TPackedData_RestDataLen(&self->fData);
	if(rest == 0){
		return SLIM_E_EOF;
	}
	rest = SLIM_MIN(TPackedData_RestLen(&self->fData), rest);
	if(rest == 0)
		return SLIM_E_WOULDBLOCK;

	err = TPackedData_Read(&self->fData, out_buf, SLIM_MIN(rest, in_buf_len), out_read_len);
	if(err == SLIM_E_WOULDBLOCK &&
	   (self->fFlag & SLIM_PKDDATREADER_FLAG_EOF)){
		err = SLIM_E_EOF;
	}
	return err;
}


#define SLIM_PKDDATREADER_REFILL_SIZE	SLIM_PKDDATWRITER_MAX_BUFLEN
slim_int
TPackedDataReader_Refill(TPackedDataReader *self)
{
	slim_int len, err, cur_off, cur_len;
	slim_char *buf;

	SLIM_INT_UNINITIALIZE(err);

	if(self->fFlag & SLIM_PKDDATREADER_FLAG_EOF)
		return SLIM_E_EOF;

	if(self->fConsumableLen > 0){
		TPackedData_Consume(&self->fData, self->fConsumableLen);
		self->fConsumableLen = 0;
	}

	len = TPackedData_EndOff(&self->fData) - TPackedData_CurLen(&self->fData);
	len = SLIM_MAX(SLIM_PKDDATREADER_REFILL_SIZE, len);

	cur_off = TPackedData_CurOff(&self->fData);
	cur_len = TPackedData_CurLen(&self->fData);

	if(!TPackedData_Seek(&self->fData, len, SLIM_SEEK_END))
		return SLIM_E_NOMEM;
	/* revert */
	TPackedData_Seek(&self->fData, cur_off, SLIM_SEEK_SET);

	buf = TPackedData_LockBuffer(&self->fData);
	buf += cur_len;
	while(len > 0){
		slim_int read_len;
		err = (*self->fProc)(self->fUserData, buf, len, &read_len);
		if(err != SLIM_E_OK)
			break;
		SLIM_ASSERT(read_len > 0);
		buf += read_len;
		len -= read_len;
		cur_len += read_len;
	}
	TPackedData_UnlockBuffer(&self->fData);

	TPackedData_Shrink(&self->fData, cur_len);

	if(err == SLIM_E_EOF){
		self->fFlag |= SLIM_PKDDATREADER_FLAG_EOF;
	}
	return err;
}

slim_int
TPackedDataReader_TotalLength(TPackedDataReader *self)
{
	return TPackedData_TotalLen(&self->fData);
}

slim_bool
TPackedDataReader_Initialize(TPackedDataReader *self, PackedDataReader_ReadProc in_proc, slim_opaque in_arg)
{
	if(!in_proc)
		return slim_false;
	if(!TPackedData_Initialize(&self->fData))
		return slim_false;

	self->fFlag = SLIM_FLAG_NONE;
	self->fProc = in_proc;
	self->fUserData = in_arg;

	self->fConsumableLen = 0;
	TPackedDataReader_SetCheckPoint(self);
	return slim_true;
}

void
TPackedDataReader_Finalize(TPackedDataReader *self)
{
	TPackedData_Finalize(&self->fData);
}

slim_bool
PackedDataReader_IsPackedData(void *in_buf, slim_int in_len)
{
	if(in_len < SLIM_PACKEDDATA_HEADER_LEN)
		return slim_false;

	return slim_ss_streq_ss(in_buf, SLIM_PACKEDDATA_MAGIC_LEN, SLIM_PACKEDDATA_MAGIC, SLIM_PACKEDDATA_MAGIC_LEN);
}

/* implements DeserializeInput */

static slim_int
TPackedDataReader_ReadVersionInfo(TPackedDataReader *self)
{
	slim_int err, len, read_len, name_len;
	slim_byte buf[16], *ptr;

	if(!(self->fFlag & SLIM_PKDDATREADER_FLAG_WAIT_VERINFO)){
		err = TPackedDataReader_NextData(self);
		if(err != SLIM_E_OK)
			return err;
		self->fFlag |= SLIM_PKDDATREADER_FLAG_WAIT_VERINFO;
	}

	len = 16;
	err = TPackedDataReader_Read(self, buf, len, &read_len);
	if(err != SLIM_E_OK){
		TPackedDataReader_Rollback(self);
		return err;
	}
	SLIM_ASSERT(read_len == len);

	ptr = buf;
	self->fVersionInfo.fBase.fMajor = SLIM_PEEK_32_LE_AL(ptr);
	ptr += 4;
	self->fVersionInfo.fBase.fMinor = SLIM_PEEK_32_LE_AL(ptr);
	ptr += 4;
	self->fVersionInfo.fBase.fPatch = SLIM_PEEK_32_LE_AL(ptr);
	ptr += 4;
	name_len = SLIM_PEEK_32_LE_AL(ptr);
	ptr += 4;

	SLIM_ASSERT(name_len <= SLIM_SRLZVERINFO_MAX_MODULE_LEN);

	err = TPackedData_Read(&self->fData, self->fVersionInfo.fModuleBuf, name_len, &read_len);
	if(err != SLIM_E_OK){
		TPackedDataReader_Rollback(self);
		return err;
	}
	SLIM_ASSERT(read_len == name_len);

	self->fVersionInfo.fModuleBuf[name_len] = 0;
	self->fVersionInfo.fBase.fModule = self->fVersionInfo.fModuleBuf;

	TPackedDataReader_Consume(self);
	return SLIM_E_OK;
}

static void
PackedDataReader_VersionInfo(TDeserializeInput *in_self, TSerializeVersionInfo *out_info)
{
	TPackedDataReader *self = (TPackedDataReader *)in_self->fImplement;

	TSerializeVersionInfo_Copy(out_info, &self->fVersionInfo.fBase);
}

static slim_int
PackedDataReader_NextUnit(TDeserializeInput *in_self)
{
	slim_int err;
	slim_int cur_off;
	TPackedDataReader *self = (TPackedDataReader *)in_self->fImplement;
	TPackedDataItemHdr header;

	if(!(self->fFlag & SLIM_PKDDATREADER_FLAG_VERINFO_DONE)){
		err = TPackedDataReader_ReadVersionInfo(self);
		if(err != SLIM_E_OK)
			return err;
		self->fFlag |= SLIM_PKDDATREADER_FLAG_VERINFO_DONE;
	}
	
	for(;;){
		err = TPackedDataReader_NextData(self);
		if(err != SLIM_E_OK){
			return err;
		}
		TPackedData_PeekItemHeader(&self->fData, &header);
		if((header.fFlag & SLIM_PACKEDDATA_ITEM_START) &&
		   (header.fFlag & SLIM_PACKEDDATA_ITEM_IDMASK) == SLIM_PACKEDDATA_ITEM_UNIT){
			break;
		}
	}

	cur_off = TPackedData_CurOff(&self->fData);
	TPackedData_Seek(&self->fData, TPackedData_StartOff(&self->fData), SLIM_SEEK_SET);
	TPackedDataReader_Consume(self);
	TPackedData_Seek(&self->fData, cur_off, SLIM_SEEK_SET);
	return SLIM_E_OK;
}

static slim_int
PackedDataReader_StartEndCancelRead(TDeserializeInput *in_self, slim_int in_which)
{
	TPackedDataReader *self = (TPackedDataReader *)in_self->fImplement;
	switch(in_which){
	case SLIM_DSRLZINPUT_MODE_START:
		self->fLockedBuf = TPackedData_LockBuffer(&self->fData);
		TPackedDataReader_SetCheckPoint(self);
		return SLIM_E_OK;
	case SLIM_DSRLZINPUT_MODE_CANCEL:
		TPackedDataReader_Rollback(self);
		/* fall through */
	case SLIM_DSRLZINPUT_MODE_END:
		TPackedData_UnlockBuffer(&self->fData);
		return SLIM_E_OK;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}

static slim_int
PackedDataReader_ReadX(TDeserializeInput *in_self, slim_int in_type, TSerializeReadWriteVal *out_val)
{
	TPackedDataReader *self = (TPackedDataReader *)in_self->fImplement;
	slim_byte buf[4];
	slim_int err, len, read_len;

	switch(in_type){
	case SLIM_SRLZRWVAL_TYPE_INT:
		len = 4;
		err = TPackedDataReader_Read(self, buf, len, &read_len);
		if(err != SLIM_E_OK)
			break;
		SLIM_ASSERT(len == read_len);
		out_val->uInt = SLIM_PEEK_32_LE_AL(buf);
		break;
	case SLIM_SRLZRWVAL_TYPE_BOOL:
		len = 4;
		err = TPackedDataReader_Read(self, buf, len, &read_len);
		if(err != SLIM_E_OK)
			break;
		SLIM_ASSERT(len == read_len);
		out_val->uBool = (SLIM_PEEK_32_LE_AL(buf) ? slim_true : slim_false);
		break;
	case SLIM_SRLZRWVAL_TYPE_BYTES:
		len = 4;
		err = TPackedDataReader_Read(self, buf, len, &read_len);
		if(err != SLIM_E_OK)
			break;
		SLIM_ASSERT(len == read_len);
		out_val->uBytes.fLength = SLIM_PEEK_32_LE_AL(buf);
		out_val->uBytes.fData = self->fLockedBuf + TPackedData_CurOff(&self->fData);
		if(TPackedData_RestDataLen(&self->fData) < out_val->uBytes.fLength){
			err = SLIM_E_INVAL;
		}else{
			TPackedData_Seek(&self->fData, out_val->uBytes.fLength, SLIM_SEEK_CUR);
		}
		break;
	case SLIM_SRLZRWVAL_TYPE_SS:
		len = 4;
		err = TPackedDataReader_Read(self, buf, len, &read_len);
		if(err != SLIM_E_OK)
			break;
		SLIM_ASSERT(len == read_len);
		out_val->uSS.fLength = SLIM_PEEK_32_LE_AL(buf);
		out_val->uSS.fStr = self->fLockedBuf + TPackedData_CurOff(&self->fData);
		if(TPackedData_RestDataLen(&self->fData) < out_val->uSS.fLength){
			err = SLIM_E_INVAL;
		}else{
			TPackedData_Seek(&self->fData, out_val->uSS.fLength, SLIM_SEEK_CUR);
		}
		/* Ugh!: Now PackedDataReader reads the ss assuming that the charset is UTF-8 */
		out_val->uSS.fCharSet = SLIM_CHARSET_UTF_8;
		break;
	default:
		err = SLIM_E_INVAL;
		break;
	}
	return err;
}

static slim_int
PackedDataReader_ReadStream(TDeserializeInput *in_self, slim_byte *out_buf, slim_int in_buf_len, slim_int *out_read_len)
{
	TPackedDataReader *self = (TPackedDataReader *)in_self->fImplement;
	slim_int err, rest_len, read_len;
	slim_byte *ptr;
	TPackedDataItemHdr header;

	ptr = out_buf;
	rest_len = in_buf_len;
	*out_read_len = 0;

	if(!TPackedData_PeekItemHeader(&self->fData, &header))
		return SLIM_E_GENERIC;
	if((header.fFlag & SLIM_PACKEDDATA_ITEM_IDMASK) != SLIM_PACKEDDATA_ITEM_STREAM){
		for(;;){
			err = TPackedDataReader_NextData(self);
			if(err != SLIM_E_OK)
				return err;
			if(!TPackedData_PeekItemHeader(&self->fData, &header))
				return SLIM_E_GENERIC;
			if((header.fFlag & SLIM_PACKEDDATA_ITEM_IDMASK) == SLIM_PACKEDDATA_ITEM_STREAM){
				SLIM_ASSERT(header.fFlag & SLIM_PACKEDDATA_ITEM_START);
				break;
			}
		}
	}

	while(rest_len > 0){
		if(!TPackedData_PeekItemHeader(&self->fData, &header))
			return SLIM_E_GENERIC;
		if((header.fFlag & SLIM_PACKEDDATA_ITEM_IDMASK) != SLIM_PACKEDDATA_ITEM_STREAM)
			return SLIM_E_INVAL;

		err = TPackedDataReader_Read(self, ptr, rest_len, &read_len);
		if(err == SLIM_E_EOF){
			TPackedDataReader_Consume(self);
			if(header.fFlag & SLIM_PACKEDDATA_ITEM_LAST)
				return SLIM_E_EOF;
			err = TPackedDataReader_NextData(self);
			if(err == SLIM_E_OK){
				continue;
			}
		}
		if(err != SLIM_E_OK){
			return err;
		}
		*out_read_len += read_len;
		ptr += read_len;
		rest_len -= read_len;
	}
	return SLIM_E_OK;
}

static slim_int
PackedDataReader_Progress(TDeserializeInput *in_self)
{
	TPackedDataReader *self = (TPackedDataReader *)in_self->fImplement;
	
	return TPackedDataReader_Refill(self);
}

void
TPackedDataReader_GetDeserializeInput(TPackedDataReader *self, TDeserializeInput *out_input)
{
	SLIM_ASSERT(!(self->fFlag & SLIM_PKDDATREADER_FLAG_VERINFO_DONE));

	out_input->fImplement = (slim_opaque)self;
	out_input->fVersionInfo = PackedDataReader_VersionInfo;
	out_input->fNextUnit = PackedDataReader_NextUnit;
	out_input->fStartEndCancelRead = PackedDataReader_StartEndCancelRead;
	out_input->fReadX = PackedDataReader_ReadX;
	out_input->fReadStream = PackedDataReader_ReadStream;
	out_input->fProgress = PackedDataReader_Progress;
}

/*
 * TContentString
 */

struct TContentStringFreeBlock_ {
	slim_int fNext;
	slim_int fLen;
};
typedef struct TContentStringFreeBlock_ TContentStringFreeBlock;

#define SLIM_CONTSTR_ALIGN (SLIM_ROUNDUP_P2(sizeof(TContentStringFreeBlock), SLIM_CONFIG_CC_STRUCTALIGN))
#define SLIM_CONTSTR_ROUNDUP(len) (SLIM_ROUNDUP((len), SLIM_CONTSTR_ALIGN))
#define SLIM_CONTSTR_ROUNDDOWN(len) (SLIM_ROUNDDOWN((len), SLIM_CONTSTR_ALIGN))

slim_bool
TContentString_Initialize(TContentString *self, slim_int in_tab_width)
{
	SLIM_FROM_PUSH(SLIM_STRING_FROM_TCONTENTSTRING);
	self->fContentString = slim_vhandle_alloc(SLIM_MEMORY_BSIZE);
	SLIM_FROM_POP();
	if (self->fContentString == slim_nil) {
		return slim_false;
	}
	self->fContentStringLen = 0;
	self->fContentStringCharSet = SLIM_CHARSET_UNKNOWN;
	self->fContentStringCloseLen = 0;
	self->fContentStringFreeList = -1;
	self->fTabWidth = in_tab_width;
	self->fFlag = SLIM_CONTSTR_TEXTFLAG_NONE;
	return slim_true;
}

void
TContentString_Finalize(TContentString *self)
{
	slim_vhandle_free(self->fContentString);
	self->fContentString = slim_nil;
}

void
TContentString_ShrinkByLength(TContentString *self)
{
	slim_vhandle_realloc(self->fContentString, self->fContentStringLen);
}

void
TContentString_EnableFreeList(TContentString *self)
{
	SLIM_ASSERT(!TContentString_IsEnableFreeList(self));
	self->fFlag |= SLIM_CONTSTR_ENABLE_FREELIST;
	self->fContentStringLen = SLIM_CONTSTR_ROUNDUP(self->fContentStringLen);
	self->fContentStringCloseLen = self->fContentStringLen;
	self->fContentStringFreeList = -1;
}

slim_bool
TContentString_ImportContentStringByOfflen(TContentString *self, TContentString *in_src_contstr, slim_int in_off, slim_int in_len, slim_int *out_off, slim_int *out_len)
{
	slim_char *src_str, *dst_str;
	slim_bool ret;

	ret = TContentString_WriteContentStringX(self, slim_nil, in_len, SLIM_FLAG_NONE, out_off, out_len);
	if (!ret) {
		return slim_false;
	}

	SLIM_ASSERT(*out_len == in_len);
	dst_str = TContentString_Locate(self, 0);
	if (self == in_src_contstr) {
		slim_memcpy(dst_str + *out_off, dst_str + in_off, in_len);
	} else {
		src_str = TContentString_Locate(in_src_contstr, 0);
		slim_memcpy(dst_str + *out_off, src_str + in_off, in_len);
		TContentString_Unlocate(in_src_contstr);
	}
	TContentString_Unlocate(self);
	return slim_true;
}

static slim_int
TContentString_FormatPreTabSS(TContentString *self, slim_char *out_p, slim_char *in_s, slim_int in_len, slim_bool in_cdata)
{
	slim_byte *p = out_p;
	slim_int column, column_next;
	slim_bool found_eol, found_tab;
	slim_split_ss ss[3];
	column = 0;  /* Ugh!: should check previous text node */
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (ss[0].len > 0) {
		found_eol = slim_splboth_delim_ctype(ss, SLIM_CLIB_CTYPE_EOL);
		if (in_cdata) {
			if (ss[1].len > 0) {
				slim_memcpy(p, ss[1].s, ss[1].len);
			}
		} else {
			while (ss[1].len > 0) {
				found_tab = slim_splboth_char(&ss[1], 9);
				if (ss[2].len > 0) {
					slim_memcpy(p, ss[2].s, ss[2].len);
					p += ss[2].len;
					column += ss[2].len;
				}
				if (found_tab) {
					column_next = SLIM_ROUNDDOWN_P2(column + self->fTabWidth, self->fTabWidth);
					slim_memset(p, SLIM_C(' '), column_next - column);
					p += column_next - column;
					column = column_next;
				}
			}
		}
		if (!found_eol) {
			p += ss[1].len;
		} else {
			p += ss[1].len + 1;
			p[-1] = SLIM_INTERNAL_NEWLINE;
			if (ss[0].len > 0 && ss[0].s[-1] == 13 && ss[0].s[0] == 10) {
				SLIM_SS_INC(ss[0].s, ss[0].len);
			}
			column = 0;
		}
	}

	return p - out_p;
}

#ifdef SLIM_CONFIG_DEBUG
void
TContentString_DebugCheckFreeList(TContentString *self)
{
	slim_char *p;
	slim_int off;
	TContentStringFreeBlock *block;
	off = self->fContentStringFreeList;
	p = TContentString_Locate(self, 0);
	while (off >= 0) {
		block = (TContentStringFreeBlock*)(p + off);
		SLIM_ASSERT(block->fNext < 0 || off + block->fLen < block->fNext);
		off = block->fNext;
	}
	TContentString_Unlocate(self);
}

void
TContentString_DumpFreeList(TContentString *self)
{
	slim_char *p;
	slim_int off, length = 0, total_of_free = 0;
	TContentStringFreeBlock *block;

	SLIM_DPW(("FreeList: "));
	off = self->fContentStringFreeList;
	p = TContentString_Locate(self, 0);
	while (off >= 0) {
		block = (TContentStringFreeBlock*)(p + off);
		SLIM_DPW(("[%d %d]", off, block->fLen));
		SLIM_ASSERT(block->fNext < 0 || off + block->fLen < block->fNext);
		length++;
		total_of_free += block->fLen;
		off = block->fNext;
	}
	TContentString_Unlocate(self);
	SLIM_DP(("\tFreeListLength = %d, fContentStringLen = %d, total_of_free = %d, used = %d", length, self->fContentStringLen,
		total_of_free, self->fContentStringLen - total_of_free));
}
#endif

slim_bool
TContentString_WriteContentStringX(TContentString *self, slim_char *in_s, slim_int in_len, slim_int in_flag, slim_int *out_off, slim_int *out_len)
{
	slim_int sz, written_len, needed_len, off, alloc_len, prev_off, *prev_next_ptr;
	slim_char *p, *p_start;
	slim_split_ss ss[2];
	slim_bool found;
	TContentStringFreeBlock *block, *block2, found_block;

	prev_off = -1;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&found_block, 0, sizeof(found_block));
#endif
	SLIM_STRUCT_UNINITIALIZE(found_block);

	if (out_off) {
		*out_off = self->fContentStringLen;
	}
	if (out_len) {
		*out_len = 0;
	}
	if (in_len == 0) {
		return slim_true;
	}

	if (!TContentString_IsEnableFreeList(self)) {
		off = -1;
	} else {
		if (in_flag & SLIM_CONTSTR_TEXTFLAG_TAB) {
			alloc_len = in_len * self->fTabWidth;
		} else {
			alloc_len = in_len;
		}
		alloc_len = SLIM_CONTSTR_ROUNDUP(alloc_len);

		off = self->fContentStringFreeList;
		prev_off = -1;
		p = slim_vhandle_locate(self->fContentString);
		while (off >= 0) {
			block = (TContentStringFreeBlock*)(p + off);
			SLIM_ASSERT(off < self->fContentStringLen && block->fLen <= self->fContentStringLen);
			if (block->fLen >= alloc_len) {
				found_block = *block;
				/* found free block */
				break;
			}
			prev_off = off;
			off = block->fNext;
		}
		slim_vhandle_unlocate(self->fContentString);
	}
	if (off < 0) {
		off = self->fContentStringLen;
		if (in_flag & SLIM_CONTSTR_TEXTFLAG_TAB) {
			needed_len = self->fContentStringLen + in_len * self->fTabWidth;
		} else {
			needed_len = self->fContentStringLen + in_len;
		}
		if (TContentString_IsEnableFreeList(self)) {
			needed_len = SLIM_CONTSTR_ROUNDUP(needed_len);
		}
		sz = slim_vhandle_size(self->fContentString);
		if (sz < needed_len) {
			if (!slim_vhandle_realloc(self->fContentString, SLIM_ROUNDUP_P2(needed_len, SLIM_MEMORY_BSIZE))) {
				return slim_false;
			}
		}
	}

	if (in_s) {
		p = (slim_char *)slim_vhandle_locate(self->fContentString) + off;
		if (in_flag & SLIM_CONTSTR_TEXTFLAG_PRE) {
			if (in_flag & SLIM_CONTSTR_TEXTFLAG_TAB) {
				if (in_flag & SLIM_CONTSTR_TEXTFLAG_CDATA) {
					written_len = TContentString_FormatPreTabSS(self, p, in_s, in_len, slim_true);
				} else {
					written_len = TContentString_FormatPreTabSS(self, p, in_s, in_len, slim_false);
				}
			} else {
				p_start = p;
				SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
				while (ss[0].len > 0) {
					found = slim_splboth_delim_ctype(ss, SLIM_CLIB_CTYPE_EOL);
					slim_memcpy(p, ss[1].s, ss[1].len);
					if (!found) {
						p += ss[1].len;
					} else {
						p += ss[1].len + 1;
						p[-1] = SLIM_INTERNAL_NEWLINE;
						if (ss[0].len > 0 && ss[0].s[-1] == 13 && ss[0].s[0] == 10) {
							SLIM_SS_INC(ss[0].s, ss[0].len);
						}
					}
				}
				written_len = p - p_start;
			}
		} else {
			written_len = slim_format_squeeze_white(p, in_s, in_len, slim_false);
		}
		slim_vhandle_unlocate(self->fContentString);
	} else {
		/* only allocate buffer */
		written_len = in_len;
	}

	if (out_off) {
		*out_off = off;
	}
	if (out_len) {
		*out_len = written_len;
	}
	if (!TContentString_IsEnableFreeList(self)) {
		self->fContentStringLen += written_len;
	} else {
#if 0
		SLIM_DPW(("alloc [%d %d]", off, written_len));
#endif
		written_len = SLIM_CONTSTR_ROUNDUP(written_len);
		p = slim_vhandle_locate(self->fContentString);
		prev_next_ptr = (prev_off < 0) ? &self->fContentStringFreeList : &((TContentStringFreeBlock*)(p + prev_off))->fNext;
		if (off >= self->fContentStringLen) {
			SLIM_ASSERT(off == self->fContentStringLen);
			sz = slim_vhandle_size(self->fContentString);
			sz = SLIM_CONTSTR_ROUNDDOWN(sz);
			SLIM_ASSERT(sz >= (off + written_len));
			if (sz > (off + written_len)) {
				/* append free list */
				block = (TContentStringFreeBlock*)(p + off + written_len);
				block->fNext = -1; /* tail */
				block->fLen = sz - (off + written_len);
				SLIM_ASSERT(block->fLen >= SLIM_CONTSTR_ALIGN);
				*prev_next_ptr = off + written_len;
			}
			self->fContentStringLen = sz;
		} else {
			SLIM_ASSERT(off >= self->fContentStringCloseLen);
			SLIM_ASSERT(found_block.fLen >= written_len);
			if (found_block.fLen == written_len) {
				/* remove from free list */
				*prev_next_ptr = found_block.fNext;
			} else {
				/* split free block */
				block2 = (TContentStringFreeBlock*)(p + off + written_len);
				block2->fNext = found_block.fNext;
				block2->fLen = found_block.fLen - written_len;
				SLIM_ASSERT(block2->fLen >= SLIM_CONTSTR_ALIGN && block2->fLen <= self->fContentStringLen);
				*prev_next_ptr = off + written_len;
			}
		}
		slim_vhandle_unlocate(self->fContentString);
	}
	return slim_true;
}

void
TContentString_Free(TContentString *self, slim_int in_off, slim_int in_len)
{
	slim_char *p;
	slim_int *prev_next_ptr, next_off, prev_off;
	TContentStringFreeBlock *block, *next_block, *prev_block;

	if(!TContentString_IsEnableFreeList(self)) {
		return;
	}
	if (in_off < self->fContentStringCloseLen || in_len == 0) {
		return;
	}

	in_len = SLIM_CONTSTR_ROUNDUP(in_len);
	p = slim_vhandle_locate(self->fContentString);
	prev_off = -1;
	prev_block = slim_nil;
	next_off = self->fContentStringFreeList;
	/* found such that prev_off < in_off < next_off */
	while (next_off >= 0) {
		if (next_off > in_off) {
			break;
		}
		next_block = (TContentStringFreeBlock*)(p + next_off);
		SLIM_ASSERT(next_off < self->fContentStringLen && next_block->fLen <= self->fContentStringLen);
		prev_off = next_off;
		next_off = next_block->fNext;
	}
	SLIM_ASSERT(next_off < 0 || (in_off + in_len <= next_off));
	if (prev_off >= 0) {
		prev_block = (TContentStringFreeBlock*)(p + prev_off);
		prev_next_ptr = &prev_block->fNext;
		SLIM_ASSERT(prev_off + prev_block->fLen <= in_off);
	} else {
		prev_next_ptr = &self->fContentStringFreeList;
	}
	if (prev_off >= 0 && prev_off + prev_block->fLen == in_off) {
		if (next_off >= 0 && in_off + in_len == next_off) {
			/* concat prev_block and [in_off in_len] and next_block */
			next_block = (TContentStringFreeBlock*)(p + next_off);
			prev_block->fNext = next_block->fNext;
			prev_block->fLen += in_len + next_block->fLen;
		} else {
			/* concat prev_block and [in_off in_len] */
			prev_block->fLen += in_len;
		}
	} else {
		if (next_off >= 0 && in_off + in_len == next_off) {
			/* concat [in_off in_len] and next_block */
			block = (TContentStringFreeBlock*)(p + in_off);
			next_block = (TContentStringFreeBlock*)(p + next_off);
			block->fNext = next_block->fNext;
			block->fLen = in_len + next_block->fLen;
			*prev_next_ptr = in_off;
		} else {
			/* insert free list */
			block = (TContentStringFreeBlock*)(p + in_off);
			block->fNext = *prev_next_ptr;
			block->fLen = in_len;
			*prev_next_ptr = in_off;
		}
	}
	slim_vhandle_unlocate(self->fContentString);
	SLIM_D(TContentString_DebugCheckFreeList(self));
}

slim_bool
TContentString_Extend(TContentString *self, slim_int in_content_len)
{
	slim_vhandle content;
	content = self->fContentString;
	if (slim_vhandle_size(content) < in_content_len) {
		if (!slim_vhandle_realloc(content, in_content_len)) {
			return slim_false;
		}
	}
	return slim_true;
}
