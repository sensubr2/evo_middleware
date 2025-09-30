/*
	nf_webdatamanager_serialize.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libnf.h>

/* -----------
 * serialize
 ------------ */

/* serializable utility */
#define SLIM_WEBDATA_VERSION_MODULE	SLIM_T("WebDataManager")
#define SLIM_WEBDATA_VERSION_MAJOR	(1)
#define SLIM_WEBDATA_VERSION_MINOR	(0)
#define SLIM_WEBDATA_VERSION_PATCH	(0)

struct TWebDataSerializeUnit_
{
	slim_pix text_pix, pass_pix;
	slim_int pass_to_text;
	slim_int count;
};
typedef struct TWebDataSerializeUnit_ TWebDataSerializeUnit;

static void
WebDataManager_VersionInfo(TSerializable *in_self, TSerializeVersionInfo *out_info)
{
	out_info->fBase.fModule = SLIM_WEBDATA_VERSION_MODULE;
	out_info->fBase.fMajor = SLIM_WEBDATA_VERSION_MAJOR;
	out_info->fBase.fMinor = SLIM_WEBDATA_VERSION_MINOR;
	out_info->fBase.fPatch = SLIM_WEBDATA_VERSION_PATCH;
}

static void
WebDataManager_CancelSerializableUnit(TSerializable *in_self, slim_opaque in_unit)
{
	TWebDataManager *self = (TWebDataManager *)in_self->fImplement;
	TWebDataIterator *itr = (TWebDataIterator *)self->fSerializationCtx;

	if(in_unit == slim_nil)
		return;

	TWebDataIterator_Finalize(itr);
	slim_memory_free(in_unit);
	in_unit = slim_nil;
	self->fSerializationCtx = slim_nil;
}

static slim_int
WebDataManager_NextSerializableUnit(TSerializable *in_self, slim_opaque *inout_unit)
{
	TWebDataManager *self = (TWebDataManager *)in_self->fImplement;
	TWebDataIterator *itr = (TWebDataIterator *)self->fSerializationCtx;
	TWebDataSerializeUnit *unit;

	if(itr != slim_nil){
		while(TWebDataIterator_Next(itr)){
			if(!TWebDataIterator_IsVolatile(itr))
				return SLIM_E_OK;
		}
		/* no more entries */
		WebDataManager_CancelSerializableUnit(in_self, *inout_unit);
		*inout_unit = slim_nil;
		return SLIM_E_EOF;
	}

	/* first */
	if(self->fSerializationCtx){
		/* another serialization is running */
		return SLIM_E_GENERIC;
	}

	itr = TWebDataManager_Iterator(self, self->fLRUFirstPix, SLIM_WEBDATA_FLAG_LRU, slim_nil, 0);
	if(!itr)
		return SLIM_E_NOMEM;
	while(TWebDataIterator_IsVolatile(itr)){/* LRU first item is volatile */
		if(!TWebDataIterator_Next(itr)){
			TWebDataIterator_Finalize(itr);
			return SLIM_E_EOF;
		}
	}
	unit = (TWebDataSerializeUnit *)slim_memory_alloc(sizeof(TWebDataSerializeUnit));
	if(!unit)
		return SLIM_E_NOMEM;
	unit->count = -1;
	unit->pass_to_text = 0;
	unit->pass_pix = slim_pix_nil;
	unit->text_pix = slim_pix_nil;
	self->fSerializationCtx = (slim_opaque)itr;
	*inout_unit = (slim_opaque)unit;
	return SLIM_E_OK;
}

static slim_int
WebDataManager_Serialize(TSerializable *in_self, slim_opaque in_unit, TSerializeOutput *in_output)
{
	TWebDataManager *self = (TWebDataManager *)in_self->fImplement;
	TWebDataIterator *itr = (TWebDataIterator *)self->fSerializationCtx;
	TWebDataSerializeUnit *unit = (TWebDataSerializeUnit *)in_unit;
	slim_int err, type, buf_len;
	slim_byte *buf;
	TFixedString fstr;
	TString tstr;
	TURLString url;
	slim_bool need_crypt;

	need_crypt = (!TWebDataIterator_IsCrypted(itr) && self->fMasterKey);
	if(need_crypt){
		TWebDataIterator_Flag(itr) |= SLIM_WEBDATA_FLAG_CRYPTED;
	}
	TSerializeOutput_StartWrite(in_output);

	if(unit->count <0){/* first */
		err = TSerializeOutput_WriteBool(in_output, (self->fMasterHash != slim_nil));
		if(err == SLIM_E_OK && self->fMasterHash){
			buf_len = slim_handle_size(self->fMasterHash);
			buf = slim_handle_lock(self->fMasterHash);
			err = TSerializeOutput_WriteBytes(in_output, buf, buf_len);
			slim_handle_unlock(self->fMasterHash);
		}
		if(err != SLIM_E_OK){
			goto exit;
		}
		unit->count = 0;
	}

	url = TWebDataIterator_URL(itr);
	err = TSerializeOutput_WriteBool(in_output, (url != slim_nil));
	if(err == SLIM_E_OK && url) {
		err = TSerializeOutput_WriteBytes(in_output, TURLString_Lock(url), TURLString_Length(url));
		TURLString_Unlock(url);
		if(err != SLIM_E_OK)
			goto exit;
	}

	fstr = TWebDataIterator_Realm(itr);
	err = TSerializeOutput_WriteBool(in_output, (fstr != slim_nil));
	if(err == SLIM_E_OK && fstr){
		err = TSerializeOutput_WriteBytes(in_output, TFixedString_Lock(fstr), TFixedString_Length(fstr));
		TFixedString_Unlock(fstr);
	}
	if(err != SLIM_E_OK)
		goto exit;

	type = (slim_int)TWebDataIterator_Type(itr);
	err = TSerializeOutput_WriteInt(in_output, type);
	if(err != SLIM_E_OK)
		goto exit;

	err = TSerializeOutput_WriteInt(in_output, (slim_int)TWebDataIterator_Flag(itr));
	if(err != SLIM_E_OK)
		goto exit;

	switch (type) {
	case SLIM_WEBDATA_TYPE_HTTP:
		if(need_crypt){
			tstr = TWebDataManager_Encode(self, TWebDataIterator_User(itr));
		}else{
			tstr = TWebDataIterator_User(itr);
		}
		err = TSerializeOutput_WriteBool(in_output, (tstr != slim_nil));
		if(err == SLIM_E_OK && tstr){
			err = TSerializeOutput_WriteBytes(in_output, TString_Lock(tstr), TString_Length(tstr));
			TString_Unlock(tstr);
		}
		if(need_crypt && tstr){
			TString_Delete(tstr);
		}
		if(err != SLIM_E_OK)
			goto exit;

		if(need_crypt){
			tstr = TWebDataManager_Encode(self, TWebDataIterator_Pass(itr));
		}else{
			tstr = TWebDataIterator_Pass(itr);
		}
		err = TSerializeOutput_WriteBool(in_output, (tstr != slim_nil));
		if(err == SLIM_E_OK && tstr){
			err = TSerializeOutput_WriteBytes(in_output, TString_Lock(tstr), TString_Length(tstr));
			TString_Unlock(tstr);
		}
		if(need_crypt && tstr){
			TString_Delete(tstr);
		}
		if(err != SLIM_E_OK)
			goto exit;
		break;
	
	case SLIM_WEBDATA_TYPE_FORM:
		fstr = TWebDataIterator_FormName(itr);
		err = TSerializeOutput_WriteBool(in_output, (fstr != slim_nil));
		if(err == SLIM_E_OK && fstr){
			err = TSerializeOutput_WriteBytes(in_output, TFixedString_Lock(fstr), TFixedString_Length(fstr));
			TFixedString_Unlock(fstr);
		}
		if(err != SLIM_E_OK)
			goto exit;

		fstr = TWebDataIterator_FormID(itr);
		err = TSerializeOutput_WriteBool(in_output, (fstr != slim_nil));
		if(err == SLIM_E_OK && fstr){
			err = TSerializeOutput_WriteBytes(in_output, TFixedString_Lock(fstr), TFixedString_Length(fstr));
			TFixedString_Unlock(fstr);
		}
		if(err != SLIM_E_OK)
			goto exit;

		if(need_crypt){
			tstr = TWebDataManager_Encode(self, TWebDataIterator_Value(itr));
		}else{
			tstr = TWebDataIterator_Value(itr);
		}
		err = TSerializeOutput_WriteBool(in_output, (tstr != slim_nil));
		if(err == SLIM_E_OK && tstr){
			err = TSerializeOutput_WriteBytes(in_output, TString_Lock(tstr), TString_Length(tstr));
			TString_Unlock(tstr);
		}
		if(need_crypt && tstr){
			TString_Delete(tstr);
		}
		if(err != SLIM_E_OK)
			goto exit;
		if(itr->fInfo.uForm.fNextFormPix){
			TWebDataIterator *tmp_itr;
			slim_int count;
			slim_bool ok = slim_false;	

			unit->pass_pix = itr->fInfo.uForm.fNextFormPix;
			tmp_itr = TWebDataManager_Iterator(self, itr->fInfoPix, SLIM_WEBDATA_FLAG_LRU, slim_nil, 0);
			if(tmp_itr){
				for(count=1; TWebDataIterator_Prev(tmp_itr); count++){
					if(tmp_itr->fInfoPix == unit->pass_pix){
						ok = slim_true;
						break;
					}
				}
				if(ok)
					unit->pass_to_text = count;
				TWebDataIterator_Finalize(tmp_itr);
			}
		}/* if(itr->fInfo.uForm.fNextFormPix) */
		err = TSerializeOutput_WriteInt(in_output, unit->pass_to_text);
		if(err != SLIM_E_OK)
			goto exit;
		unit->pass_to_text = 0;
		break;

	default:
		break;
	}/* switch(type) */

exit:
	switch(err){
	case SLIM_E_OK:
		TSerializeOutput_EndWrite(in_output);
		break;
	default:
		if(err != SLIM_E_NOMEM)
			err = SLIM_E_GENERIC;
		/* fall through */
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		TSerializeOutput_CancelWrite(in_output);
		break;
	}
	return err;
}

/* serializable */
static void
TWebDataManager_GetSerializable(TWebDataManager *self, TSerializable *out_serializable)
{
	out_serializable->fImplement = (slim_opaque)self;
	out_serializable->fVersionInfo = WebDataManager_VersionInfo;
	out_serializable->fNextUnit = WebDataManager_NextSerializableUnit;
	out_serializable->fCancelUnit = WebDataManager_CancelSerializableUnit;
	out_serializable->fSerialize = WebDataManager_Serialize;
}

/* buffer write utility */
static slim_int
WebDataManager_WriteSerializedData(slim_opaque in_ctx, slim_byte *in_buf, slim_int in_buf_len, slim_int *out_written_len)
{
	slim_split_ss *buf = (slim_split_ss *)in_ctx;

	if(buf->s == slim_nil){
		*out_written_len = in_buf_len;
		return SLIM_E_OK;
	}
	
	SLIM_ASSERT(buf->len >= in_buf_len);
	if(buf->len == 0)
		return SLIM_E_NOMEM;
	*out_written_len = SLIM_MIN(buf->len, in_buf_len);
	slim_memcpy(buf->s, in_buf, *out_written_len);

	SLIM_SS_FORWARD(buf->s, buf->len, *out_written_len);
	return SLIM_E_OK;
}

/* serialize API */
SLIM_API slim_int
TWebDataManager_Serialize(TWebDataManager *self, void *out_buf, slim_int in_buf_len)
{
	TSerializer serializer;
	TSerializable obj;
	TSerializeOutput output;
	TPackedDataWriter writer;
	slim_split_ss buf;
	slim_int err, written_len;

	TWebDataManager_GetSerializable(self, &obj);


	SLIM_SPLIT_SS_SET(buf, out_buf, in_buf_len);
	if(!TPackedDataWriter_Initialize(&writer, WebDataManager_WriteSerializedData, (slim_opaque)&buf))
		return 0;
	TPackedDataWriter_GetSerializeOutput(&writer, &output);

	if(!TSerializer_Initialize(&serializer, &obj, &output)){
		TPackedDataWriter_Finalize(&writer);
		return 0;
	}

	SLIM_LOG_FUNCENTER(TSerializer, Progress, &serializer, (""));
	err = TSerializer_Progress(&serializer, -1);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
	written_len = TPackedDataWriter_TotalLength(&writer);

	TSerializer_Finalize(&serializer);
	TPackedDataWriter_Finalize(&writer);

	if(err != SLIM_E_OK)
		return 0;
	return written_len;
}

/* -----------
 * deserialize
 ------------ */
/* utility */
static slim_bool
TWebDataManager_IsSupportedVersion(TWebDataManager *self, TVersionInfo *in_info)
{
	if(!slim_ss_streq_cs(SLIM_WEBDATA_VERSION_MODULE, slim_strlen(SLIM_WEBDATA_VERSION_MODULE), in_info->fModule))
		return slim_false;
	if(SLIM_WEBDATA_VERSION_MAJOR != in_info->fMajor)
		return slim_false;
	if(SLIM_WEBDATA_VERSION_MINOR < in_info->fMinor)
		return slim_false;
	SLIM_ASSERT(SLIM_WEBDATA_VERSION_PATCH >= in_info->fPatch);

	return slim_true;
}

enum {
	SLIM_WEBDATA_DSRLZ_ST_VERSION_CHECK = 1,
	SLIM_WEBDATA_DSRLZ_ST_HASH_DESERIALIZE,
	SLIM_WEBDATA_DSRLZ_ST_DESERIALIZE,
	SLIM_WEBDATA_DSRLZ_STs
};

#define SLIM_WEBDATA_DSRLZ_APPENDs 5
#define SLIM_WEBDATA_DSRLZ_FSTRs (SLIM_WEBDATA_DSRLZ_APPENDs -1)
#define SLIM_WEBDATA_DSRLZ_TSTRs 2
#define SLIM_WEBDATA_DSRLZ_SSs SLIM_WEBDATA_DSRLZ_FSTRs

/* deserializable */
static slim_int
WebDataManager_NewDeserializableUnit(TDeserializable *in_self, slim_opaque *inout_unit)
{
	TWebDataManager *self = (TWebDataManager *)in_self->fImplement;
	TWebDataSerializeUnit *unit;
	if(*inout_unit == slim_nil){
		/* first */
		if(self->fSerializationCtx != slim_nil){
			/* another serialization is running */
			return SLIM_E_GENERIC;
		}
		unit = (TWebDataSerializeUnit *)slim_memory_alloc(sizeof(TWebDataSerializeUnit));
		if(unit == slim_nil)
			return SLIM_E_NOMEM;
		unit->count = 0;
		unit->pass_to_text = 0;
		unit->pass_pix = slim_pix_nil;
		unit->text_pix = slim_pix_nil;
		*inout_unit = (slim_opaque)unit;
		self->fSerializationCtx = (slim_opaque)SLIM_WEBDATA_DSRLZ_ST_VERSION_CHECK;
	}
	return SLIM_E_OK;
}

static slim_int
WebDataManager_Deserialize(TDeserializable *in_self, slim_opaque in_unit, TDeserializeInput *in_input)
{
	TWebDataManager *self = (TWebDataManager *)in_self->fImplement;
	TWebDataSerializeUnit *unit = (TWebDataSerializeUnit *)in_unit;
	TWebDataInput input;
	TURLString url_str;
	TFixedString f_str[SLIM_WEBDATA_DSRLZ_FSTRs];
	TString t_str[SLIM_WEBDATA_DSRLZ_TSTRs];
	slim_handle h;
	slim_int i, err, info_type, flag;
	slim_bool has_item, ok;
	slim_split_ss url, master_hash, ss[SLIM_WEBDATA_DSRLZ_SSs];
	slim_pix pix;
	slim_byte *tmp_byte;

	if((slim_int)self->fSerializationCtx == SLIM_WEBDATA_DSRLZ_ST_VERSION_CHECK){
		TSerializeVersionInfo version;
		TDeserializeInput_VersionInfo(in_input, &version);
		if(!TWebDataManager_IsSupportedVersion(self, &version.fBase))
			return SLIM_E_GENERIC;
		self->fSerializationCtx = (slim_opaque)SLIM_WEBDATA_DSRLZ_ST_HASH_DESERIALIZE;
	}

	TDeserializeInput_StartRead(in_input);

	url.len = master_hash.len =0;
	url.s = master_hash.s = slim_nil;
	url_str = slim_nil;
	h = slim_nil;
	for(i=0; i<SLIM_WEBDATA_DSRLZ_SSs; i++){
		ss[i].len = 0;
		ss[i].s = slim_nil;
	}
	for(i=0; i<SLIM_WEBDATA_DSRLZ_FSTRs; i++){
		f_str[i] = slim_nil;
	}
	for(i=0; i<SLIM_WEBDATA_DSRLZ_TSTRs; i++){
		t_str[i] = slim_nil;
	}

	if((slim_int)self->fSerializationCtx == SLIM_WEBDATA_DSRLZ_ST_HASH_DESERIALIZE){
		err = TDeserializeInput_ReadBool(in_input, &has_item);
		if(err != SLIM_E_OK)
			goto exit;
		if(has_item){
			err = TDeserializeInput_ReadBytes(in_input, &master_hash.s, &master_hash.len);
			if(err != SLIM_E_OK)
				goto exit;
			h = slim_handle_alloc(master_hash.len);
			if(!h){
				err = SLIM_E_NOMEM;
				goto exit;
			}
			tmp_byte = slim_handle_locate(h);
			slim_memcpy(tmp_byte, master_hash.s, master_hash.len);
			slim_handle_unlocate(h);
			self->fMasterHash = h;
		}
		self->fSerializationCtx = (slim_opaque)SLIM_WEBDATA_DSRLZ_ST_DESERIALIZE;
	}

	/* url */
	err = TDeserializeInput_ReadBool(in_input, &has_item);
	if(err != SLIM_E_OK)
		goto exit;
	if(has_item){
		err = TDeserializeInput_ReadBytes(in_input, &url.s, &url.len);
		if(err != SLIM_E_OK)
			goto exit;
	}
	/* realm */
	err = TDeserializeInput_ReadBool(in_input, &has_item);
	if(err != SLIM_E_OK)
		goto exit;
	if(has_item){
		err = TDeserializeInput_ReadBytes(in_input, &ss[0].s, &ss[0].len);
		if(err != SLIM_E_OK)
			goto exit;
	}
	/* info_type */
	err = TDeserializeInput_ReadInt(in_input, &info_type);
	if(err != SLIM_E_OK)
		goto exit;
	/* flag */
	err = TDeserializeInput_ReadInt(in_input, &flag);
	if(err != SLIM_E_OK)
		goto exit;

	/* user or form name */
	err = TDeserializeInput_ReadBool(in_input, &has_item);
	if(err != SLIM_E_OK)
		goto exit;
	if(has_item){
		err = TDeserializeInput_ReadBytes(in_input, &ss[1].s, &ss[1].len);
		if(err != SLIM_E_OK)
			goto exit;
	}
	/* pass or form id */
	err = TDeserializeInput_ReadBool(in_input, &has_item);
	if(err != SLIM_E_OK)
		goto exit;
	if(has_item){
		err = TDeserializeInput_ReadBytes(in_input, &ss[2].s, &ss[2].len);
		if(err != SLIM_E_OK)
			goto exit;
	}
	switch (info_type) {
	case SLIM_WEBDATA_TYPE_FORM:
		/* value */
		err = TDeserializeInput_ReadBool(in_input, &has_item);
		if(err != SLIM_E_OK)
			goto exit;
		if(has_item){
			err = TDeserializeInput_ReadBytes(in_input, &ss[3].s, &ss[3].len);
			if(err != SLIM_E_OK)
				goto exit;
		}
		err = TDeserializeInput_ReadInt(in_input, &unit->pass_to_text);
		if(err != SLIM_E_OK)
			goto exit;

		break;
	case SLIM_WEBDATA_TYPE_HTTP:
	default:
		break;
	}

	/* url */
	if(url.s){
		url_str = URLString_NewSS(url.s, url.len);
		if(!url_str){
			err = SLIM_E_NOMEM;
			goto exit;
		}
	}
	/* realm */
	if(ss[0].s){
		f_str[0] = FixedString_NewSS(ss[0].s, ss[0].len);
		if(!f_str[0]){
			err = SLIM_E_NOMEM;
			goto exit;
		}
	}

	switch (info_type) {
	case SLIM_WEBDATA_TYPE_HTTP:
		/* user */
		if(ss[1].s){
			t_str[0] = String_NewSS(ss[1].s, ss[1].len);
			if(!t_str[0]){
				err = SLIM_E_NOMEM;
				goto exit;
			}
		}
		/* password */
		if(ss[2].s){
			t_str[1] = String_NewSS(ss[2].s, ss[2].len);
			if(!t_str[1]){
				err = SLIM_E_NOMEM;
				goto exit;
			}
		}
		break;
	case SLIM_WEBDATA_TYPE_FORM:
		/* form name */
		if(ss[1].s){
			f_str[1] = FixedString_NewSS(ss[1].s, ss[1].len);
			if(!f_str[1]){
				err = SLIM_E_NOMEM;
				goto exit;
			}
		}
		/* form id */
		if(ss[2].s){
			f_str[2] = FixedString_NewSS(ss[2].s, ss[2].len);
			if(!f_str[2]){
				err = SLIM_E_NOMEM;
				goto exit;
			}
		}
		/* input value */
		if(ss[3].s){
			t_str[0] = String_NewSS(ss[3].s, ss[3].len);
			if(!t_str[0]){
				err = SLIM_E_NOMEM;
				goto exit;
			}
		}
		break;
	}

	ok = TWebDataInput_Initialize(&input, SLIM_WEBDATA_DSRLZ_APPENDs +1);
	if(!ok)
		goto exit;
	input.fInfoType = (slim_short)info_type;
	ok = TWebDataInput_Append(&input, (slim_opaque)url_str, SLIM_WEBDATA_TYPE_URL);
	if(!ok)
		goto exit2;
	ok = TWebDataInput_Append(&input, (slim_opaque)f_str[0], SLIM_WEBDATA_TYPE_REALM);
	if(!ok)
		goto exit2;
	switch (info_type) {
	case SLIM_WEBDATA_TYPE_HTTP:
		if(t_str[0]) {
			ok = TWebDataInput_Append(&input, (slim_opaque)t_str[0], SLIM_WEBDATA_TYPE_USER);
			if(!ok)
				goto exit2;
		}
		if(t_str[1]) {
			ok = TWebDataInput_Append(&input, (slim_opaque)t_str[1], SLIM_WEBDATA_TYPE_PASS);
			if(!ok)
				goto exit2;
		}
		break;
	case SLIM_WEBDATA_TYPE_FORM:
		if(f_str[1]) {
			ok = TWebDataInput_Append(&input, (slim_opaque)f_str[1], SLIM_WEBDATA_TYPE_FORMNAME);
			if(!ok)
				goto exit2;
		}
		if(f_str[2]) {
			ok = TWebDataInput_Append(&input, (slim_opaque)f_str[2], SLIM_WEBDATA_TYPE_FORMID);
			if(!ok)
				goto exit2;
		}
		if(t_str[0]) {
			ok = TWebDataInput_Append(&input, (slim_opaque)t_str[0], SLIM_WEBDATA_TYPE_VALUE);
			if(!ok)
				goto exit2;
		}
		break;
	default:
		break;
	}

	ok = TWebDataManager_Append(self, &input);
	if(!ok) {
		err = SLIM_E_GENERIC;
		goto exit2;
	}
	pix = self->fLRULastPix;
	if(pix == slim_pix_nil) {
		err = SLIM_E_GENERIC;
		goto exit2;
	}
	ok = TWebDataManager_SetFlag(self, pix, (slim_short)flag);
	if(!ok) {
		err = SLIM_E_GENERIC;
		goto exit2;
	}

	if(info_type == SLIM_WEBDATA_TYPE_FORM && unit->pass_to_text > 0){
		TWebDataIterator *itr;
		slim_int i;

		itr = TWebDataManager_Iterator(self, self->fLRULastPix, SLIM_WEBDATA_FLAG_LRU, slim_nil, 0);
		if(!itr) {
			err = SLIM_E_NOMEM;
			goto exit2;
		}
		unit->text_pix = pix;
		for(i=0; i<unit->pass_to_text; i++) {
			if(!TWebDataIterator_Prev(itr)){
				TWebDataIterator_Finalize(itr);
				err = SLIM_E_GENERIC;
				goto exit2;
			}
		}
		unit->pass_pix = itr->fInfoPix;
		TWebDataManager_ChainFormItem(self, unit->text_pix, unit->pass_pix);
		TWebDataIterator_Finalize(itr);
	}

exit2:
	TWebDataInput_Finalize(&input);
exit:
	if(url_str)
		TURLString_Delete(url_str);
	for(i=0; i<SLIM_WEBDATA_DSRLZ_FSTRs; i++) {
		if(f_str[i])
			TFixedString_Delete(f_str[i]);
	}
	for(i=0; i<SLIM_WEBDATA_DSRLZ_TSTRs; i++) {
		if(t_str[i])
			TString_Delete(t_str[i]);
	}
	switch(err){
	case SLIM_E_OK:
		TDeserializeInput_EndRead(in_input);
		break;
	default:
		if(err != SLIM_E_NOMEM)
			err = SLIM_E_GENERIC;
		/* fall through */
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		TDeserializeInput_CancelRead(in_input);
		break;
	}
	return err;
}

static void
WebDataManager_EndCancelDeserialize(TDeserializable *in_self, slim_opaque in_unit, slim_int in_which)
{
	TWebDataManager *self = (TWebDataManager *)in_self->fImplement;
	slim_memory_free(in_unit);
	in_unit = slim_nil;
	self->fSerializationCtx = slim_nil;
	return;
}

static void
TWebDataManager_GetDeserializable(TWebDataManager *self, TDeserializable *out_deserializable)
{
	out_deserializable->fImplement = (slim_opaque)self;
	out_deserializable->fNewUnit = WebDataManager_NewDeserializableUnit;
	out_deserializable->fDeserialize = WebDataManager_Deserialize;
	out_deserializable->fEndCancel = WebDataManager_EndCancelDeserialize;
}

/* deserialize */
static slim_int
WebDataManager_ReadSerializedData(slim_opaque in_ctx, slim_byte *out_buf, slim_int in_buf_len, slim_int *out_read_len)
{
	slim_split_ss *buf = (slim_split_ss *)in_ctx;

	if(buf->len == 0)
		return SLIM_E_EOF;
	*out_read_len = SLIM_MIN(buf->len, in_buf_len);
	slim_memcpy(out_buf, buf->s, *out_read_len);

	SLIM_SS_FORWARD(buf->s, buf->len, *out_read_len);
	return SLIM_E_OK;
}

SLIM_API slim_int
TWebDataManager_Deserialize(TWebDataManager *self, void *in_buf, slim_int in_buf_len)
{
	TDeserializeInput input;
	TDeserializer deserializer;
	TPackedDataReader reader;
	TDeserializable obj;
	slim_int err, read_len;
	slim_split_ss buf;

	if(!PackedDataReader_IsPackedData(in_buf, in_buf_len))
		return 0;

	TWebDataManager_GetDeserializable(self, &obj);

	SLIM_ASSERT(PackedDataReader_IsPackedData(in_buf, in_buf_len));

	SLIM_SPLIT_SS_SET(buf, in_buf, in_buf_len);
	if(!TPackedDataReader_Initialize(&reader, WebDataManager_ReadSerializedData, (slim_opaque)&buf))
		return 0;
	TPackedDataReader_GetDeserializeInput(&reader, &input);

	if(!TDeserializer_Initialize(&deserializer, &obj, &input)){
		TPackedDataReader_Finalize(&reader);
		return 0;
	}

	SLIM_LOG_FUNCENTER(TDeserializer, Progress, &deserializer, (""));
	err = TDeserializer_Progress(&deserializer, -1);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
	read_len = TPackedDataReader_TotalLength(&reader);

	TDeserializer_Finalize(&deserializer);
	TPackedDataReader_Finalize(&reader);

	if(err != SLIM_E_OK)
		return 0;
	return read_len;
}
