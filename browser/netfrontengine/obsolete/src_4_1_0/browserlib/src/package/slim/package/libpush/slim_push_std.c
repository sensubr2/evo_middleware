/*
	slim_push_std.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/push/libpush.h>

static void TPushStandard_DeleteCur(TPushStandard *self); /* Ugh! */

/* prototype for store and standard */
static slim_bool TPushStandard_DumpIndex(TPushStandard *self, TPushStore *in_store, slim_int in_desc);
static slim_bool TPushStandard_HasValidCreated(TPushStandard *self, slim_pix in_pix);
static slim_bool TPushStandard_IsActionDelete(TPushStandard * self, slim_pix in_a);
static slim_bool TPushStandard_IsOlder(TPushStandard *self, slim_pix in_me, slim_pix in_other);


/* TPushStore related */

#define FILENAME_BUF 8
#define TPushStore_IndexName(self) SLIM_T("index.d")

/*
 nnn.xxx
 ex: 003.jpg 
 In this case, we suppose US-ASCII
 */


enum {
	SLIM_E_PUSH_STORE_DORMANT,
	SLIM_E_PUSH_STORE_PROGRESS,
	SLIM_E_PUSH_STORE_DONE,
	SLIM_E_PUSH_STORE_ERROR
};


void
TPushStore_Initialize(TPushStore *self, slim_opaque in_userdata)
{
	slim_int i;

	SLIM_ASSERT(PUSH_STORE_MAX_FILE_NUM <= 999);
	self->fDataNum = 0;
	self->fUserData = in_userdata;

	for(i=0;i < PUSH_STORE_MAX_FILE_NUM; i++){
		self->fDataTable[i].fMimeID = -1;
	}
	self->fCurDesc = -1;
	self->fCurData = slim_nil;
	self->fState = SLIM_E_PUSH_STORE_DORMANT;
	self->fWrittenLen = 0;
}

#if 0
static slim_bool
TPushStore_CanCreateNewFile(TPushStore *self)
{
	return (self->fDataNum < PUSH_STORE_MAX_FILE_NUM);
}
#endif

static slim_int
TPushStore_SearchEmptyIndex(TPushStore *self)
{
	slim_int i;

	SLIM_ASSERT(self->fDataNum < PUSH_STORE_MAX_FILE_NUM);
	for(i = 0; i < PUSH_STORE_MAX_FILE_NUM; i++){
		if(self->fDataTable[i].fMimeID == -1){
			return i;
		}
	}
	SLIM_ASSERT(slim_false);
	return -1;
}

/* return CString */
static slim_bool
TPushStore_FileNameStd(TPushStore *self, slim_int in_id, slim_char *out_buf, slim_int in_len)
{
	slim_int trave;

	if(in_id < 0 || in_id >= 1000 || in_len < 6){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	if(in_id >= 0 && in_id < 10){
		trave = 1;
	}else if(in_id >= 10 && in_id < 100){
		trave = 2;
	}else {
		trave = 3;
	}
	if(trave == 1) {
		slim_format_int(out_buf, 0);
		slim_format_int(out_buf+1, 0);
		slim_format_int(out_buf+2, in_id);
	}else if(trave == 2){
		slim_format_int(out_buf, 0);
		slim_format_int(out_buf +1, in_id);
	}else if(trave == 3){
		slim_format_int(out_buf, in_id);
	}
	slim_format_ss(out_buf+3, SLIM_T(".p"), 3); /* we need null terminate */
	return slim_true;
}

static slim_bool
TPushStore_FileName(TPushStore *self, slim_int in_id, slim_char *out_buf, slim_int in_len)
{
	return TPushStore_FileNameStd(self, in_id, out_buf, in_len); /* for future */
}

slim_int
TPushStore_GetDesc(TPushStore *self, slim_int in_id)
{
	slim_char fname[FILENAME_BUF];
	slim_int desc/*, res*/;
	if(!TPushStore_FileName(self, in_id, fname, FILENAME_BUF)){
		return -1;
	}
	desc = slimFileOpenPeer(fname, SLIM_STREAM_READ);
	if(-1 == desc){
		return -1;
	}
#if 0
	res  = slimFileReadPeer(desc, out_mime, sizeof(slim_int));
	if(res != sizeof(slim_int)){
		slimFileClosePeer(desc);
		return -1;
	}
	res  = slimFileReadPeer(desc, out_charset, sizeof(slim_int));
	if(res != sizeof(slim_int)){
		slimFileClosePeer(desc);
		return -1;
	}
#endif
	return desc;
}

slim_bool
TPushStore_StartStore(TPushStore *self, slim_byte *in_data, slim_int in_len, slim_int in_mime_id, slim_int in_charset)
{
	slim_int i;
	slim_char fname[FILENAME_BUF];

	if(self->fCurDesc != -1 ||
	   self->fCurData != slim_nil){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	if(self->fDataNum >= PUSH_STORE_MAX_FILE_NUM){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	i = TPushStore_SearchEmptyIndex(self);
	if(i == -1)
		return slim_false;

	self->fCurID = i;
	self->fDataTable[i].fMimeID = in_mime_id;
	if(!TPushStore_FileName(self, i, fname, FILENAME_BUF)){
		self->fDataTable[i].fMimeID = -1;
		return slim_false;
	}
	
	self->fCurDesc = slimFileOpenPeer(fname, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
	if(self->fCurDesc == -1){
		self->fDataTable[i].fMimeID = -1;
		return slim_false;
	}
	self->fCurData = slim_memory_alloc(in_len /* +sizeof(slim_int)*2 */); 
	if(!self->fCurData){
		slimFileClosePeer(self->fCurDesc);
		if(SLIM_E_OK != slimFileDeletePeer(fname)){
			SLIM_ASSERT(slim_false);
		}
		self->fCurDesc = -1;
		return slim_false;
	}

#if 0
	slim_memcpy(self->fCurData, &in_mime_id, sizeof(slim_int));
	slim_memcpy(self->fCurData+sizeof(slim_int), &in_charset, sizeof(slim_int));
	slim_memcpy(self->fCurData+sizeof(slim_int)*2, in_data, in_len);
#else
	slim_memcpy(self->fCurData, in_data, in_len);
#endif
	self->fDataNum++;
	self->fState= SLIM_E_PUSH_STORE_PROGRESS;
	self->fWrittenLen = 0;
	self->fCurDataLen = in_len /* +2*sizeof(slim_int) */;
	return slim_true;
}

static slim_bool
TPushStore_DeleteFile(TPushStore *self, slim_int in_id)
{
	slim_char fname[FILENAME_BUF];
	if(in_id < 0 || in_id >= PUSH_STORE_MAX_FILE_NUM
	   || self->fDataTable[in_id].fMimeID == -1)
		return slim_false;
	if(!TPushStore_FileName(self, in_id, fname, FILENAME_BUF))
		return slim_false;
	self->fDataTable[in_id].fMimeID = -1;
	self->fDataNum--;
	if(SLIM_E_OK != slimFileDeletePeer(fname))
		return slim_false;
	return slim_true;
}

static TString
TPushStore_GetFilename(TPushStore *self, slim_int in_id)
{
	slim_char fname[FILENAME_BUF];
	if(!TPushStore_FileName(self, in_id, fname, FILENAME_BUF))
		return slim_false;
	return String_NewCS(fname);
}

void
TPushStore_Abort(TPushStore *self)
{
	self->fWrittenLen = 0;
	if(self->fCurDesc != -1){
		slimFileClosePeer(self->fCurDesc);
		TPushStore_DeleteFile(self, self->fCurID);
		self->fCurDesc = -1;
	}
	self->fCurID = -1;
	if(self->fCurData){
		slim_memory_free(self->fCurData);
		self->fCurData = slim_nil;
	}
	self->fState = SLIM_E_PUSH_STORE_DORMANT;
}

static slim_bool
TPushStore_DumpIndex(TPushStore *self)
{
	/* ugh! temporary */
	slim_int desc;
	slim_bool res;
	desc = slimFileOpenPeer(TPushStore_IndexName(self),  SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
	if(desc == -1)
		return slim_false;
	res = TPushStandard_DumpIndex((TPushStandard*)self->fUserData, self, desc);
	slimFileClosePeer(desc);
	return res;
}

static slim_int
TPushStore_Done(TPushStore *self)
{
	self->fState = SLIM_E_PUSH_STORE_DORMANT;
	slimFileClosePeer(self->fCurDesc);
	self->fCurDesc = -1;
	self->fCurID = -1;
	SLIM_ASSERT(self->fCurData);
	slim_memory_free(self->fCurData);
	self->fCurData = slim_nil;

	return SLIM_POLL_DONE;
}

static slim_int
TPushStore_StoreProgress(TPushStore *self)
{
	slim_int res;
	res = slimFileWritePeer(self->fCurDesc, self->fCurData+self->fWrittenLen, self->fCurDataLen - self->fWrittenLen);
	if(res >= 0){
		self->fWrittenLen += res;
		if(self->fWrittenLen == self->fCurDataLen){
			self->fState = SLIM_E_PUSH_STORE_DONE;
			return SLIM_POLL_CONTINUE;
		}
		return SLIM_POLL_CONTINUE;
	}else{
		return SLIM_POLL_ERROR;
	}
}



slim_int
TPushStore_Progress(TPushStore *self)
{
	if(self->fState == SLIM_E_PUSH_STORE_DORMANT)
		return SLIM_POLL_DONE;
	switch(self->fState){
	case SLIM_E_PUSH_STORE_DONE:
		return TPushStore_Done(self);
	case SLIM_E_PUSH_STORE_PROGRESS:
		return TPushStore_StoreProgress(self);
	case SLIM_E_PUSH_STORE_ERROR:
		TPushStore_Abort(self);
		return SLIM_POLL_ERROR;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_POLL_DONE;
	}
}

void
TPushStore_Finalize(TPushStore *self)
{
	TPushStore_Abort(self);
}


/* TPushStandard related */

#define TPushStandard_ListInitialize(self) TPushStandardList_Initialize(&(self)->fItemList)
#define TPushStandard_ListFinalize(self) TPushStandardList_Finalize(&(self)->fItemList)
#define TPushStandard_MakeEmpty(self) TPushStandardList_MakeEmpty(&(self)->fItemList)
#define TPushStandard_Nth(self, n) TPushStandardList_Nth(&(self)->fItemList, n)
#define TPushStandard_Prepend(self, item) TPushStandardList_Prepend(&(self)->fItemList, item)
#define TPushStandard_InsertBefore(self, pix, item) TPushStandardList_InsertBefore(&(self)->fItemList, pix, item)
#define TPushStandard_InsertAfter(self, pix, item) TPushStandardList_InsertAfter(&(self)->fItemList, pix, item)
#define TPushStandard_Append(self, item) TPushStandardList_Append(&(self)->fItemList, (item))
#define TPushStandard_Remove(self, pix) TPushStandardList_Remove(&(self)->fItemList, (pix))
#define TPushStandard_ChainLast(self, pix) TPushStandardList_ChainLast(&(self)->fItemList, (pix))
#define TPushStandard_Unchain(self, pix)   TPushStandardList_Unchain(&(self)->fItemList, (pix))
#define TPushStandard_IsNewItem(self, pix) TPushStandardList_IsChained(&(self)->fItemList, (pix))

static void
TPushStandardItem_DebugDump( TPushStandardItem *self, TPushStandard *in_pm)
{
/*	TSIItem *item; */
	slim_char *s;
	switch(self->uCommonItem.fMimeID){
	case SLIM_E_WAP_CONTENT_TYPE_SL:
	case SLIM_E_WAP_CONTENT_TYPE_SLC:
		if(self->uCommonItem.fLoaded){
			s = TURLString_Lock(self->uSLItem.fURL);
			SLIM_DP(("type=%d %.*s", self->uSLItem.fAction, TURLString_Length(self->uSLItem.fURL), s));
			SLIM_DP((""));
			TURLString_Unlock(self->uSLItem.fURL);
		}else {
			SLIM_DP(("not loaded\n"));
		}
		break;
	case SLIM_E_WAP_CONTENT_TYPE_SI:
	case SLIM_E_WAP_CONTENT_TYPE_SIC:
		SLIM_DP(("-- Service Indication --"));
		if(self->uCommonItem.fLoaded){
			SLIM_DP(("href=%.*s", TURLString_Length(self->uSIItem.fURL), TURLString_Lock(self->uSIItem.fURL)));
			TURLString_Unlock(self->uSIItem.fURL);
		}else {
			SLIM_DP(("not loaded\n"));
		}
#if 0 /* fPix is not valid now */
		item = TSIManager_LockItem(&in_pm->fSIManager, self->uSIItem.fPix);
		TSIItem_DebugDump(item);
		TSIManager_UnlockItem(&in_pm->fSIManager, self->uSIItem.fPix);
#endif
		break;
	case SLIM_E_WAP_CONTENT_TYPE_CUSTOM:
		SLIM_DP(("-- Custom Message --"));
		break;

	default:
		SLIM_DP(("do not support yet"));
		break;
	}
}

static void
TPushStandardItem_Finalize( TPushStandardItem *self, TPushStandard *in_pm)
{
	if(self->uCommonItem.fFrom)
		TFixedString_Delete(self->uCommonItem.fFrom);

	switch(self->uCommonItem.fMimeID){
	case SLIM_E_WAP_CONTENT_TYPE_SL:
	case SLIM_E_WAP_CONTENT_TYPE_SLC:
		if(self->uSLItem.fURL)
			TURLString_Delete(self->uSLItem.fURL);
		break;
	case SLIM_E_WAP_CONTENT_TYPE_SI:
	case SLIM_E_WAP_CONTENT_TYPE_SIC:
		if(self->uSIItem.fURL)
			TURLString_Delete(self->uSIItem.fURL);
		if(self->uSIItem.fSubject)
			TString_Delete(self->uSIItem.fSubject);
		if(self->uSIItem.fSIID)
			TFixedString_Delete(self->uSIItem.fSIID);
		break;
	case SLIM_E_WAP_CONTENT_TYPE_CUSTOM:
		/* nothing to do */
		break;
	case SLIM_E_WAP_CONTENT_TYPE_MMS_MESSAGE:
		/* nothing to do */
		break;
	default:
		SLIM_DP(("do not support yet"));
		break;
	}
}

static void
TPushStandardItem_FormatIndex( TPushStandardItem *self, TPushStandard *in_ps, slim_char *out_buf)
{
	TPushStandardRawIndex *index;

	/* Clear */
	index = (TPushStandardRawIndex *)out_buf;
	slim_memset(index, 0, sizeof(TPushStandardRawIndex));

	/* Common Fields */
	index->fID       = self->uCommonItem.fID;
	index->fMimeID   = self->uCommonItem.fMimeID;
	index->fCharset  = self->uCommonItem.fCharset;
	index->fUserData = self->uCommonItem.fFlag;
	slim_memcpy(&index->fArrivalTime, &self->uCommonItem.fArrivalTime, sizeof(slim_time));
	if(self->uCommonItem.fFrom){
		slim_memcpy(index->fFrom, TFixedString_Lock(self->uCommonItem.fFrom),
					SLIM_MIN(TFixedString_Length(self->uCommonItem.fFrom), ONE_FIELD_LEN));
		TFixedString_Unlock(self->uCommonItem.fFrom);
	}

	/* Aux Fields */
	switch(self->uCommonItem.fMimeID){
	case SLIM_E_WAP_CONTENT_TYPE_SL:
	case SLIM_E_WAP_CONTENT_TYPE_SLC:
		/* no aux data */
		break;
	case SLIM_E_WAP_CONTENT_TYPE_SI:
	case SLIM_E_WAP_CONTENT_TYPE_SIC:
		slim_memcpy(&(index->fAux.uSI.fCreatedTime), &(self->uSIItem.fCreated), sizeof(slim_time));
		slim_memcpy(&(index->fAux.uSI.fExpireTime), &(self->uSIItem.fExpire), sizeof(slim_time));
		if(self->uSIItem.fSubject){
			slim_memcpy(index->fAux.uSI.fSubject,
						TString_Lock(self->uSIItem.fSubject),
						SLIM_MIN(TString_Length(self->uSIItem.fSubject), ONE_FIELD_LEN));
			TString_Unlock(self->uSIItem.fSubject);
		}
		if(self->uSIItem.fSIID){
			slim_memcpy(index->fAux.uSI.fSIID,
						TFixedString_Lock(self->uSIItem.fSIID),
						SLIM_MIN(TFixedString_Length(self->uSIItem.fSIID), ONE_FIELD_LEN));
			TFixedString_Unlock(self->uSIItem.fSIID);
		}else{
			SLIM_ASSERT(slim_false);
		}
		break;
	case SLIM_E_WAP_CONTENT_TYPE_CUSTOM:
		/* nothing to do */
		break;
	default:
		SLIM_DP(("do not support yet"));
		break;
	}
}

#ifdef SLIM_CONFIG_USE_HTTPD
static slim_int
THTTPDEntityHandler_PostEntityWrapper(THTTPDStream *self, slim_int in_type, slim_opaque in_userdata)
{
	TPushStandard *pm = (TPushStandard*)in_userdata;
	THTTPDEntityHandler *handler = &pm->fPush.fEntityHandler; 
	TFixedString from;
	slim_offlen offlen;
	slim_int res;
	slim_char *s, *s2;
	if(in_type == SLIM_HTTPD_STREAM_ST_REQ_ENTITY_RECEIVED){
		offlen = THTTPDStream_Initiator(self);
		if(offlen.len > 0){
			s2 = THTTPDStream_LockVHandleString(self, offlen.off);
			from  = FixedString_NewSS(s2, SLIM_MIN(offlen.len, offlen.len));
			THTTPDStream_UnlockVHandleString(self);
			if(from == slim_nil){
				return SLIM_E_NOMEM;
			}
			
		}else{
			SLIM_ASSERT(offlen.off < 0);
			SLIM_ASSERT(offlen.len == 0);
			from = FixedString_NewSS(SLIM_T(""),0);
			if(from == slim_nil){
				return SLIM_E_NOMEM;
			}
		}
		s = THTTPDStream_LockVHandleString(self, THTTPDRequest_EntityOff(self->fRequest));
		res = THTTPDEntityHandler_PostEntity(handler, s, THTTPDRequest_EntityLen(self->fRequest), from);
		THTTPDStream_UnlockVHandleString(self);
		TFixedString_Delete(from);
		return res;
	}
	else if(in_type == SLIM_HTTPD_STREAM_ST_CLOSE){
		if(!TPushStandard_PostNotifyConnectionState(pm, SLIM_PUSH_CONNECTION_ST_CLOSE)){
			/* ugh! */
		}
	}
	return SLIM_E_OK;
}
#endif


static void
TPushStandard_SLCallback(TSLContentHandler *self, slim_char *in_s, slim_int in_len, slim_int in_type)
{
	TPushStandard *pm = (TPushStandard*)TSLContentHandler_GetUserData(self);
	TPushStandardItem *cur;

	cur = TPushStandard_LockItem(pm, pm->fCurPix);
	cur->uSLItem.fAction = in_type;

	switch(in_type){
	case SLIM_E_SL_LOW:
	case SLIM_E_SL_HIGH:
		if(in_len < 0){
			SLIM_ASSERT_MSG(slim_false, "no way to return error now");
			break;
		}
		if(cur->uSLItem.fURL != slim_nil){
			/* usually because of multiple SL elements */
			SLIM_ASSERT(slim_false);
			TURLString_Delete(cur->uSLItem.fURL);
		}
		cur->uSLItem.fURL = URLString_NewSS(in_s, in_len);
		if(cur->uSLItem.fURL == slim_nil){
			SLIM_ASSERT_MSG(slim_false, "no way to return error now");
			break;
		}
		break;
	case SLIM_E_SL_CACHE:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPushStandard_UnlockItem(pm, pm->fCurPix);

	if (in_type == SLIM_E_SL_CACHE) {
		/* This code crashes if SL elements with action="cache"
		   appears more than once */
		TPushStandard_DeleteCur(pm);
	}
}

static void
TPushStandard_SICallback(TSIManager *self, slim_pix in_pix, slim_opaque in_userdata)
{
	TPushStandard *pm = (TPushStandard*)TSIManager_GetUserData(self);
	TPushStandardItem *cur;
	TSIItem *item;
	slim_char *s;
	slim_offlen offlen;
	slim_pix indication_pix;
	slim_pix pix;
	TSIBox *box;
	/* slim_time current_time; */

	cur = TPushStandard_LockItem(pm, pm->fCurPix);
	SLIM_ASSERT(cur->uSIItem.fPix == slim_nil);
	cur->uSIItem.fPix = in_pix;

	item = TSIManager_LockItem(self, in_pix);
	indication_pix = TSIItem_IndicationPix(item);
	if(indication_pix){
		if(cur->uSIItem.fURL == slim_nil){
			if(TSIItem_FindAttributeX(item, indication_pix, SLIM_E_SI_ATTR_HREF, &offlen.off, &offlen.len) && offlen.len > 0){
				s = TSIItem_LockContentString(item, offlen.off);
				cur->uSIItem.fURL = URLString_NewSS(s, offlen.len);
				if(!cur->uSIItem.fURL){
					/* ugh! */
					SLIM_ASSERT_MSG(slim_false, "no way to return error now");
				}
				TSIItem_UnlockContentString(item);
			}
		}
		if(cur->uSIItem.fSIID == slim_nil){
			if(TSIItem_FindAttributeX(item, indication_pix, SLIM_E_SI_ATTR_SI_ID, &offlen.off, &offlen.len)){
				s = TSIItem_LockContentString(item, offlen.off);
				cur->uSIItem.fSIID = FixedString_NewSS(s, offlen.len);
				if(!cur->uSIItem.fSIID){
					/* ugh! */
					SLIM_ASSERT_MSG(slim_false, "no way to return error now");
				}
				TSIItem_UnlockContentString(item);
			}else{
				cur->uSIItem.fSIID = FixedString_NewSS(SLIM_T(""),0);
				if(!cur->uSIItem.fSIID){
					/* ugh! */
					SLIM_ASSERT_MSG(slim_false, "no way to return error now");
				}
			}
		}
		box = TSIItem_LockItem(item, indication_pix); 

		if(TSIItem_FindAttributeX(item, indication_pix, SLIM_E_SI_ATTR_ACTION, &offlen.off, &offlen.len)){
			slim_char * none = SLIM_T("signal-none");
			slim_char * low = SLIM_T("signal-low");
			slim_char * med = SLIM_T("signal-medium");
			slim_char * high = SLIM_T("signal-high");
			slim_char * del = SLIM_T("delete");
			s = TSIItem_LockContentString(item, offlen.off);
			if(slim_ss_streq_ss(s, offlen.len, none, slim_strlen(none))){
				cur->uSIItem.fAction = SLIM_E_SI_ACTION_NONE;
			}else if(slim_ss_streq_ss(s, offlen.len, low, slim_strlen(low))){
				cur->uSIItem.fAction = SLIM_E_SI_ACTION_LOW;
			}else if(slim_ss_streq_ss(s, offlen.len, med, slim_strlen(med))){
				cur->uSIItem.fAction = SLIM_E_SI_ACTION_MEDIUM;
			}else if(slim_ss_streq_ss(s, offlen.len, high, slim_strlen(high))){
				cur->uSIItem.fAction = SLIM_E_SI_ACTION_HIGH;
			}else if(slim_ss_streq_ss(s, offlen.len, del, slim_strlen(del))){
				cur->uSIItem.fAction = SLIM_E_SI_ACTION_DELETE;
			}else{
				SLIM_ASSERT(slim_false);
			}
			TSIItem_UnlockContentString(item);
		}
		if(TSIItem_FindAttributeX(item, indication_pix, SLIM_E_SI_ATTR_CREATED, &offlen.off, &offlen.len)){
			slim_time created_time;
			s = TSIItem_LockContentString(item, offlen.off);
			if(!slim_time_iso8601_parse(s, offlen.len, &created_time)){
				SLIM_ASSERT_MSG(slim_false, "no way to return error now");
				created_time.day = SLIM_INT_MAX;
				created_time.msec = 0;
			}
			TSIItem_UnlockContentString(item);
			slim_memcpy(&(cur->uSIItem.fCreated), &created_time, sizeof(slim_time));
		}else{
			slim_time created_time;
			created_time.day = SLIM_INT_MAX;
			created_time.msec = 0;
			slim_memcpy(&(cur->uSIItem.fCreated), &created_time, sizeof(slim_time));
		}
		if(TSIItem_FindAttributeX(item, indication_pix, SLIM_E_SI_ATTR_SI_EXPIRES, &offlen.off, &offlen.len)){
			slim_time expire_time;
			s = TSIItem_LockContentString(item, offlen.off);
			if(!slim_time_iso8601_parse(s, offlen.len, &expire_time)){
				SLIM_ASSERT_MSG(slim_false, "no way to return error now");
				expire_time.day = SLIM_INT_MAX;
				expire_time.msec = 0;
			}
			TSIItem_UnlockContentString(item);
			slim_memcpy(&(cur->uSIItem.fExpire), &expire_time, sizeof(slim_time));
		}else{
			slim_time expire_time;
			expire_time.day = SLIM_INT_MAX;
			expire_time.msec = 0;
			slim_memcpy(&(cur->uSIItem.fExpire), &expire_time, sizeof(slim_time));
		}
		if(box->uIndication.fContentOfflen.len > 0){
			s = TSIItem_LockContentString(item, box->uIndication.fContentOfflen.off);
			if(cur->uSIItem.fSubject == slim_nil){
				cur->uSIItem.fSubject = String_NewSS(s, SLIM_MIN(box->uIndication.fContentOfflen.len, ONE_FIELD_LEN -1));
			}
			if(!cur->uSIItem.fSubject){
				/* ugh! */
				SLIM_ASSERT_MSG(slim_false, "no way to return error now");
			}
			TSIItem_UnlockContentString(item);
		}
		TSIItem_UnlockItem(item, indication_pix);
	}
	TSIManager_UnlockItem(self, in_pix);
	TPushStandard_UnlockItem(pm, pm->fCurPix);
	TSIManager_DeleteItem(self, in_pix);

	if(pm->fLoading)
		return;

	/* signal-none */
	if(TPushStandard_SIAction(pm, pm->fCurPix) == SLIM_E_SI_ACTION_NONE){
		TPushStandard_DeleteItem(pm, pm->fCurPix);
		pm->fCurPix = slim_pix_nil;
		/* NotifyDeleted ? */
		return;
	}

	/* Operation Figure 2 in WAP-167-Servicelnd-200010731-a */

#if 0 /* UI matter */
	/* (1) */
	slim_time_current_time(&current_time);
	if(TPushStandard_IsExpired(pm, pm->fCurPix, &current_time)){
		TPushStandard_DeleteItem(pm, pm->fCurPix);
		pm->fCurPix = slim_pix_nil;
	}
#endif

	if(!TPushStandard_HasValidCreated(pm, pm->fCurPix)){
		/* Ugh! delete Current Item ? */
		goto is_delete;
	}

	pix = TPushStandard_First(pm);
	while(pix != slim_pix_nil){
		if(pix != pm->fCurPix &&
		   TPushStandard_HasValidCreated(pm, pix)){
			if(TPushStandard_AreEqual(pm, pix, pm->fCurPix)){
				break;
			}
		}
		pix = TPushStandard_Next(pm, pix);
	}
	if(pix != slim_pix_nil){
		SLIM_ASSERT(TPushStandard_HasValidCreated(pm, pix));
		if(TPushStandard_IsOlder(pm, pm->fCurPix, pix)){
			/* (2) Yes */
			TPushStandard_DeleteItem(pm, pm->fCurPix);
			pm->fCurPix = slim_pix_nil;
			TPushStandard_PostNotifyDeleted(pm, slim_pix_nil);
			return;
		}else{
			/* (3) Yes (include same age) */
			TPushStandard_DeleteItem(pm, pix);
		}
	}
is_delete:
	/* (4) */
	if(TPushStandard_IsActionDelete(pm, pm->fCurPix)){
		TPushStandard_DeleteItem(pm, pm->fCurPix);
		pm->fCurPix = slim_pix_nil;
		TPushStandard_PostNotifyDeleted(pm, slim_pix_nil);
	}
}

static slim_int
TPushStandard_NotifyState(TPushStandard *self, slim_int in_state)
{
	if(TPushStandard_NotifyStateProc(self)){
		return (TPushStandard_NotifyStateProc(self))(self, in_state, self->fUserData);
	}
	return SLIM_E_OK;
}

static slim_bool
TPushStandard_IsFull(TPushStandard *self)
{
	if(TPushStandard_Length(self) < PUSH_STORE_MAX_FILE_NUM){ /* Ugh! */
		return slim_false;
	}else{
		return slim_true;
	}
}

static slim_int
TPushStandard_PostData(TPushStandard *self, slim_char *in_s, slim_int in_len, slim_int in_mimeid, slim_int *out_id)
{
	slim_int res;
	slim_int max;

	/* size check */
	switch(in_mimeid){
	case SLIM_E_WAP_CONTENT_TYPE_SI:
	case SLIM_E_WAP_CONTENT_TYPE_SIC:
		max = SLIM_PUSHSTD_MAX_SI_SIZE;
		break;
	case SLIM_E_WAP_CONTENT_TYPE_SL:
	case SLIM_E_WAP_CONTENT_TYPE_SLC:
		max = SLIM_PUSHSTD_MAX_SL_SIZE;
		break;
	case SLIM_E_WAP_CONTENT_TYPE_MMS_MESSAGE:
		max = SLIM_PUSHSTD_MAX_MMS_MESSAGE_SIZE;
		break;
	case SLIM_E_WAP_CONTENT_TYPE_CUSTOM:
	default: /* ugh! */
		max = SLIM_PUSHSTD_MAX_CUSTOM_SIZE;
		break;
	}
	if( in_len > max)
		return SLIM_E_GENERIC;
	
	if(TPushStandard_IsFull(self)){
		/* SLIM_ASSERT_MSG(slim_false, "must checked before here"); */
		res = TPushStandard_NotifyState(self, SLIM_PUSHSTD_NOTIFY_STOREFULL);
		if(res != SLIM_E_OK)
			return SLIM_E_GENERIC;

		if(TPushStandard_IsFull(self)){
			return SLIM_E_GENERIC;
		}
		/* Can Create ! */
	}
	if(!TPushStore_StartStore(&self->fStore, in_s, in_len, in_mimeid, SLIM_CHARSET_US_ASCII)){
		SLIM_ASSERT(slim_false);
		return SLIM_E_NOMEM;
	}
	*out_id = TPushStore_CurID(&self->fStore);
	do{
		res = TPushStore_Progress(&self->fStore); /* block one file */
	}while(res == SLIM_POLL_CONTINUE);

	switch(res){
	case SLIM_POLL_DONE:
		return SLIM_E_OK;
	case SLIM_POLL_ERROR:
		return SLIM_E_GENERIC;
	case SLIM_POLL_SLEEP:
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}

static slim_int
TPushStandard_NewItem(TPushStandard *self, TWAPReader in_reader)
{
	TPushStandardItem item;
	TFixedString from;
	slim_char *s;
	SLIM_ASSERT(self->fCurPix == slim_pix_nil);

	slim_memset(&item, 0, sizeof(TPushStandardItem));
	/* item.uCommonItem.fID = id; */
	item.uCommonItem.fID = -1;
	/* item.uCommonItem.fLoaded = slim_true; */
	item.uCommonItem.fLoaded = slim_false;
	item.uCommonItem.fMimeID = TWAPReader_HandlerID(in_reader);
	item.uCommonItem.fCharset = TWAPReader_ContentCharset(in_reader);
	item.uCommonItem.fFlag = SLIM_FLAG_NONE;
	from = TWAPReader_ContentParam(in_reader);
	if(from){
		s = TFixedString_Lock(from);
		item.uCommonItem.fFrom = FixedString_NewSS(s, SLIM_MIN(TFixedString_Length(from), ONE_FIELD_LEN-1));
		TFixedString_Unlock(from);
		if(!item.uCommonItem.fFrom){
			return SLIM_E_NOMEM;
		}
	}
	if(! slim_time_currenttime(&item.uCommonItem.fArrivalTime)){
		/* Ugh! */
		SLIM_ASSERT_MSG(slim_false,"Can't get current time");
	}
	self->fCurPix = TPushStandard_Append(self, &item);
	if(!self->fCurPix) {
		TPushStandardItem_Finalize(&item, self);
		return SLIM_E_NOMEM;
	}
	TPushStandard_Unchain(self, self->fCurPix);
	return SLIM_E_OK;
}

static slim_int
TPushStandard_StoreDataProc(TPushStandard *self, TWAPReader in_reader)
{
	slim_char *s;
	slim_int res, id;
	TPushStandardItem *cur;
	
	SLIM_ASSERT(!self->fLoading);

	s = TWAPReader_LockContent(in_reader);
	res = TPushStandard_PostData(self, s, TWAPReader_ContentLen(in_reader), TWAPReader_HandlerID(in_reader), &id);
	TWAPReader_UnlockContent(in_reader);

	if(res != SLIM_E_OK){
		return SLIM_E_GENERIC; /* IO Error ? */
	}
	cur = TPushStandard_LockItem(self, self->fCurPix);
	cur->uCommonItem.fID = id;
	cur->uCommonItem.fLoaded = slim_true;
    cur->uCommonItem.fCharset = TWAPReader_ContentCharset(in_reader);
	TPushStandard_UnlockItem(self, self->fCurPix);
	TPushStandard_ChainLast(self, self->fCurPix);

	if(!TPushStore_DumpIndex(&self->fStore)){
		res = SLIM_E_GENERIC;
	}
	return res;
}

#if 0
static slim_int
TPushStandard_PrePostCheck_SI(TPushStandard *self)
{
	TPushStandardItem *cur;
	slim_pix pix;

	cur = TPushStandard_LockItem(self, self->fCurPix);
	pix = TPushStandard_First(self);
	while(pix != slim_pix_nil){
		SLIM_ASSERT(pix != self->fCurPix);
		if(TPushStandard_AreEqual(self, pix, self->fCurPix)){
			break;
		}
		pix = TPushStandard_Next(self, pix);
	}
	if(pix != slim_pix_nil){
		if(TPushStandard_IsOlder(self, pix, self->fCurPix)){
			if(TPushStandard_IsActionDelete(self, pix)){
				TPushStandard_DeleteItem(self, pix);
			}
			TPushStandardItem_Finalize(cur, self);
			TPushStandard_UnlockItem(self, self->fCurPix);
			TPushStandard_Remove(self, self->fCurPix);
			self->fCurPix = slim_nil;
			return SLIM_E_GENERIC;
		}else{
			TPushStandard_DeleteItem(self, pix);
		}
	}
	return SLIM_E_OK;
}
#endif

static slim_int
PushStandard_WAPReader_NotifyStateProc(TWAPReader in_reader, slim_int in_state, slim_opaque in_userdata)
{
	TPushStandard *pm = (TPushStandard*)in_userdata;
	slim_int result = SLIM_E_OK;	
	TPushStandardItem *cur;

	if(pm->fLoading)
		return SLIM_E_OK;
	
	switch(in_state){
	case SLIM_E_WAP_CONTENT_STATE_END_GUESS:
		result = TPushStandard_NewItem(pm, in_reader);
		if(result != SLIM_E_OK){
			TWAPReader_Abort(in_reader);
		}
		break;

	case SLIM_E_WAP_CONTENT_STATE_DONE:
		switch (TWAPReader_HandlerID(in_reader)){
		case SLIM_E_WAP_CONTENT_TYPE_SI:
		case SLIM_E_WAP_CONTENT_TYPE_SL:
		case SLIM_E_WAP_CONTENT_TYPE_SIC:
		case SLIM_E_WAP_CONTENT_TYPE_SLC:
#ifdef SLIM_CONFIG_USE_PUSH_CUSTOM
		case SLIM_E_WAP_CONTENT_TYPE_CUSTOM:
#endif
			if(pm->fCurPix != slim_pix_nil){
				result = TPushStandard_StoreDataProc(pm, in_reader);
				SLIM_ASSERT(pm->fCurPix != slim_pix_nil);
				if(result != SLIM_E_OK){
					TPushStandard_DeleteCur(pm);
					/* TWAPReader_Abort(in_reader); */
					break;
				}
				cur = TPushStandard_LockItem(pm, pm->fCurPix);
				TPushStandard_PostNotifyArrival(pm, pm->fCurPix, cur->uCommonItem.fMimeID);
				TPushStandard_UnlockItem(pm, pm->fCurPix);
			}
			break;
		default:
			TPushStandard_PostNotifyArrivalExternal(pm, TWAPReader_LockContent(in_reader), TWAPReader_ContentLen(in_reader), TWAPReader_HandlerID(in_reader), TWAPReader_ContentCharset(in_reader));
			TWAPReader_UnlockContent(in_reader);
			if (pm->fCurPix != slim_pix_nil){
				TPushStandard_DeleteCur(pm);
			}
			break;
		}
		pm->fCurPix = slim_pix_nil;
		break;

	case SLIM_E_WAP_CONTENT_STATE_ERROR:
		
		TPushStandard_DeleteCur(pm);
		break;

	default:
		break;
	}
	return result;
}


SLIM_API slim_bool
TPushStandard_Initialize(TPushStandard *self, slim_opaque in_userdata)
{
	slim_pix pix, pix2;

	if(!TPushStandard_ListInitialize(self))
		return slim_false;
	if(!TPushCmdQueue_Initialize(&self->fCmdQueue)){
		TPushStandard_ListFinalize(self);
		return slim_false;
	}
	if(!TPush_Initialize(&self->fPush, (slim_opaque)self, PushStandard_WAPReader_NotifyStateProc)){
		TPushStandard_ListFinalize(self);
		TPushCmdQueue_Finalize(&self->fCmdQueue);
		return slim_false;
	}
#ifdef SLIM_CONFIG_USE_HTTPD
	THTTPD_SetNotifyStateProc(&self->fPush.fHTTPD, THTTPDEntityHandler_PostEntityWrapper, (slim_opaque)self);
#endif

	if(!TSIManager_Initialize(&self->fSIManager,TPushStandard_SICallback, slim_nil, (slim_opaque)self)){
		TPushStandard_ListFinalize(self);
		TPush_Finalize(&self->fPush);
		return slim_false;
	}
	SLContentHandler_Initialize(&self->fSLHandlerClass, TPushStandard_SLCallback);
	TSLContentHandler_Init(&self->fSLHandler, &self->fSLHandlerClass, (slim_opaque)self);

	/* wbxml related */
	SITokenResolver_Initialize(&self->fSITokenResolverClass);
	TSITokenResolver_Init(&self->fSITokenResolver, &self->fSITokenResolverClass, slim_nil);
	SLTokenResolver_Initialize(&self->fSLTokenResolverClass);
	TSLTokenResolver_Init(&self->fSLTokenResolver, &self->fSLTokenResolverClass, slim_nil);

	pix2 = TPush_RegisterHandlers(&self->fPush, &self->fSLHandler.fBase, slim_nil, slim_nil, slim_nil, SLIM_E_WAP_CONTENT_TYPE_SL, &pix);
	if(pix2)
		pix2 = TPush_RegisterHandlers(&self->fPush, &self->fSLHandler.fBase, slim_nil, slim_nil, &self->fSLTokenResolver.fBase, SLIM_E_WAP_CONTENT_TYPE_SLC, &pix);
	if(pix2)
		pix2 = TPush_RegisterHandlers(&self->fPush, TSIManager_ContentHandler(&self->fSIManager), slim_nil, slim_nil, slim_nil, SLIM_E_WAP_CONTENT_TYPE_SI, &pix);
	if(pix2)
		pix2 = TPush_RegisterHandlers(&self->fPush, TSIManager_ContentHandler(&self->fSIManager), slim_nil, slim_nil, &self->fSITokenResolver.fBase, SLIM_E_WAP_CONTENT_TYPE_SIC, &pix);

	if(!pix2){
		SITokenResolver_Finalize(&self->fSITokenResolverClass);
		SLTokenResolver_Finalize(&self->fSLTokenResolverClass);
		TSIManager_Finalize(&self->fSIManager);
		TSLContentHandler_Tidy(&self->fSLHandler);
		SLContentHandler_Finalize(&self->fSLHandlerClass);
		TPush_Finalize(&self->fPush);
		TPushStandard_ListFinalize(self);
		return slim_false;
	}
	TPushStore_Initialize(&self->fStore, (slim_opaque)self);
	TPushStandard_Restore(self);
	self->fCurPix = slim_pix_nil;
	self->fUserData = in_userdata;
	self->fLoading = slim_false;
	return slim_true;
}

SLIM_API slim_bool
TPushStandard_SetTerminalID(TPushStandard *self, slim_char *in_id)
{
#ifdef SLIM_CONFIG_USE_HTTPD
	return TPush_SetTerminalIdSS(&self->fPush, in_id, slim_strlen(in_id));
#else
	return slim_true;
#endif
}

SLIM_API slim_int
TPushStandard_StartListening(TPushStandard *self)
{
	return TPush_StartListening(&self->fPush);
}

SLIM_API void
TPushStandard_SetPort(TPushStandard *self, slim_int in_port)
{
	TPush_SetPort(&self->fPush, in_port);
}

SLIM_API slim_bool
TPushStandard_Restore(TPushStandard *self)
{
	TPushStandardItem item;
	TPushStandardRawIndex *index;
	slim_int desc, len;
	slim_char *buf; /*, *p;*/
	desc = slimFileOpenPeer(TPushStore_IndexName(&self->fStore), SLIM_STREAM_READ);
	if(desc == -1)
		return slim_true; /* do nothing */
	buf = slim_memory_alloc(sizeof(TPushStandardRawIndex));
	if(!buf){
		slimFileClosePeer(desc);
		return slim_false;
	}
	index = (TPushStandardRawIndex*)buf;
	/* ugh! would block! */
	len = slimFileReadPeer(desc, buf, sizeof(TPushStandardRawIndex));

	self->fStore.fDataNum = 0;/* Overwrites all data */
	while(len > 0){
		/* Common Fields */
		slim_memset(&item, 0, sizeof(TPushStandardItem));
		item.uCommonItem.fID = index->fID;
		item.uCommonItem.fMimeID = index->fMimeID;
		self->fStore.fDataTable[index->fID].fMimeID = index->fMimeID;/*Ugh!*/
		item.uCommonItem.fCharset = index->fCharset;
		item.uCommonItem.fLoaded = slim_false;
		slim_memcpy(&item.uCommonItem.fArrivalTime, &index->fArrivalTime, sizeof(slim_time));
		item.uCommonItem.fFlag = index->fUserData;
		item.uCommonItem.fFrom = FixedString_NewCS(index->fFrom);
		if(item.uCommonItem.fFrom == slim_nil){
			goto error_exit;
		}
		/* Aux Fields */
		switch(index->fMimeID){
		case SLIM_E_WAP_CONTENT_TYPE_SL:
		case SLIM_E_WAP_CONTENT_TYPE_SLC:
			/* no aux data */
			break;
		case SLIM_E_WAP_CONTENT_TYPE_SI:
		case SLIM_E_WAP_CONTENT_TYPE_SIC:
			slim_memcpy(&(item.uSIItem.fCreated), &(index->fAux.uSI.fCreatedTime), sizeof(slim_time));
			slim_memcpy(&(item.uSIItem.fExpire), &(index->fAux.uSI.fExpireTime), sizeof(slim_time));
			item.uSIItem.fSubject = String_NewCS(index->fAux.uSI.fSubject);
			if(item.uSIItem.fSubject == slim_nil)
				goto error_exit2;
			item.uSIItem.fSIID = FixedString_NewCS(index->fAux.uSI.fSIID);
			if(item.uSIItem.fSIID == slim_nil){
				TString_Delete(item.uSIItem.fSubject);
				item.uSIItem.fSubject = slim_nil;
				goto error_exit2;
			}
			break;
		case SLIM_E_WAP_CONTENT_TYPE_CUSTOM:
			/* nothing to do */
			break;
		default:
			SLIM_ASSERT_MSG(slim_false,"do not support yet");
			break;
		}
		if(!TPushStandard_Append(self, &item)){
			/* do we have to emptize? */
			goto error_exit;
		}
		self->fStore.fDataNum++;
		/* ugh! would block! */
		len = slimFileReadPeer(desc, buf, sizeof(TPushStandardRawIndex));
	}
	slim_memory_free(buf);
	slimFileClosePeer(desc);
	return slim_true;

error_exit2:
	TFixedString_Delete(item.uCommonItem.fFrom);
error_exit:
	slim_memory_free(buf);
	slimFileClosePeer(desc);
	return slim_false;
}

static slim_vhandle
PushStandard_FileReadToBuffer(slim_int in_desc, slim_int *out_buflen)
{
	slim_char /* *buf,*/ *b;
	slim_int fd, num, buflen, l;
	slim_int incsize = SLIM_MEMORY_BSIZE / 2 - 8;
	slim_int /*readsize,*/ oldbuflen;
	slim_vhandle vh;

	fd = in_desc;

	/* buf = slim_memory_zeroalloc(buflen); */
	buflen = incsize;
	vh = slim_vhandle_alloc(incsize);
	if (vh == slim_nil) {
		slimFileClosePeer(fd);
		return slim_nil;
	}

	b = slim_vhandle_lock(vh);
	l = buflen;
	while(slim_true){
		num = slimFileReadPeer(fd, b, l);
		if(num == 0){
			slim_vhandle_unlock(vh);
			buflen -= l;
			slim_vhandle_realloc(vh, buflen);
			break;
		}
		if(num == SLIM_E_WOULDBLOCK){
			continue;
		}
		if(num < 0){
			slim_vhandle_free(vh);
			slimFileClosePeer(fd);
			return slim_nil;
		}
		b += num;
		l -= num;
		if(l == 0){
			slim_vhandle_unlock(vh);
			oldbuflen = buflen;
			buflen += incsize;
			if(!slim_vhandle_realloc(vh, buflen)){
				slim_vhandle_free(vh);
				slimFileClosePeer(fd);
				return slim_nil;
			}
			b = slim_vhandle_lock(vh);
			b += oldbuflen;
			l = incsize;
		}
	}
	*out_buflen = buflen;
	return vh;
}

SLIM_API slim_int
TPushStandard_LoadData(TPushStandard *self, slim_pix in_pix)
{
	TPushStandardItem *item;
	TPushHandler *handler;
	slim_int res, len, sleep;
	slim_vhandle vhandle;
	slim_byte *bytes;
	slim_int desc;
	slim_int charset;
	slim_int mime_id;

	handler = TPushStandard_PushHandler(self);
	if(self->fCurPix != slim_pix_nil)
		return SLIM_E_WOULDBLOCK;

	if(!TPushHandler_AllDone(handler))
		return SLIM_E_WOULDBLOCK;

	if(!TPushStandard_IsValidItem(self, in_pix))
		return SLIM_E_INVAL;

	item = TPushStandard_LockItem(self, in_pix);
	if(item->uCommonItem.fLoaded){
		TPushStandard_UnlockItem(self, in_pix);
		return SLIM_E_OK;
	}
	self->fCurPix = in_pix;
	self->fLoading = slim_true;

	desc = TPushStore_GetDesc(&self->fStore, item->uCommonItem.fID);
	if(desc == -1){
		TPushStandard_UnlockItem(self, in_pix);
		SLIM_DP(("file open error"));
		self->fLoading = slim_false;
		self->fCurPix = slim_pix_nil;
		return SLIM_E_GENERIC;
	}
	mime_id = item->uCommonItem.fMimeID;
	charset = item->uCommonItem.fCharset;
	vhandle = PushStandard_FileReadToBuffer(desc, &len);
	slimFileClosePeer(desc);
	if(!vhandle){
		TPushStandard_UnlockItem(self, in_pix);
		self->fLoading = slim_false;
		self->fCurPix = slim_pix_nil;
		return SLIM_E_NOMEM;
	}
	bytes = slim_vhandle_lock(vhandle);
	
	res = TPushHandler_PostContent(handler, bytes, len, charset, mime_id, item->uCommonItem.fFrom);
	SLIM_ASSERT_MSG(res == SLIM_E_OK, "Alwaly SLIM_E_OK in this case");

	slim_vhandle_unlock(vhandle);
	slim_vhandle_free(vhandle);

	TPushStandard_UnlockItem(self, in_pix);

	/* ugh! blocking now */
	do{
		res = TPushHandler_Progress(handler, &sleep, 5000);
	}while (res == SLIM_POLL_CONTINUE);
	if(res != SLIM_POLL_DONE){
		self->fLoading = slim_false;
		self->fCurPix = slim_pix_nil;
		return SLIM_E_GENERIC;
	}
	self->fLoading = slim_false;
	self->fCurPix = slim_pix_nil;

	item = TPushStandard_LockItem(self, in_pix);
	item->uCommonItem.fLoaded = slim_true;
	TPushStandard_UnlockItem(self, in_pix);
	return SLIM_E_OK;
}

SLIM_API TString
TPushStandard_GetItemFilename(TPushStandard *self, slim_pix in_pix)
{
	TPushStandardItem *item;
	slim_int id;

	if(!TPushStandard_IsValidItem(self, in_pix))
	   return slim_nil;

	item = TPushStandard_LockItem(self, in_pix);
	id = item->uCommonItem.fID;
	TPushStandard_UnlockItem(self, in_pix);

	return TPushStore_GetFilename(&self->fStore, id);
}

SLIM_API slim_bool 
TPushStandard_UpdateIndex(TPushStandard * self)
{
	return TPushStore_DumpIndex(&((self)->fStore));
}


static void
TPushStandard_DeleteCur(TPushStandard *self)
{
	if(self->fCurPix){
		TPushStandard_DeleteItem(self, self->fCurPix);
		self->fCurPix = slim_pix_nil;
	}
}

SLIM_API void
TPushStandard_DeleteItem(TPushStandard *self, slim_pix in_pix)
{
	TPushStandardItem *item;

	if(!TPushStandard_IsValidItem(self, in_pix) &&
	   self->fCurPix == slim_pix_nil)
		return;

	item = TPushStandard_LockItem(self, in_pix);
#if 0
	switch(item->uCommonItem.fMimeID){
	case SLIM_E_WAP_CONTENT_TYPE_SL:
		SLIM_DP(("do not support yet"));
		break;
	case SLIM_E_WAP_CONTENT_TYPE_SI:
		SLIM_DP(("do not support yet"));
		break;
	case SLIM_E_WAP_CONTENT_TYPE_CUSTOM:
		SLIM_DP(("do not support yet"));
		break;
	default:
		SLIM_DP(("do not support yet"));
		break;
	}
#endif
	if(item->uCommonItem.fID != -1){
		if(!TPushStore_DeleteFile(&self->fStore, item->uCommonItem.fID)){
			SLIM_DP(("I/O Error: File delete"));
		}
	}
	TPushStandardItem_Finalize(item, self);
	TPushStandard_UnlockItem(self, in_pix);
	TPushStandard_Remove(self, in_pix);
	if(!TPushStore_DumpIndex(&self->fStore)){
		/* result = SLIM_E_GENERIC; */
		SLIM_DP(("I/O Error: DumpIndex"));
	}
}

void
TPushStandard_ItemsFinalize(TPushStandard *self)
{
	TPushStandardListVisit visit;
	TPushStandardItem *item;
	if(TPushStandard_BeginVisit(self, slim_pix_nil, &visit)){
		item = TPushStandard_VisitFirst(self, &visit);
		while(item){
#if 0
			TPushStore_DeleteFile(&self->fStore, item->uCommonItem.fID);
#endif
			TPushStandardItem_Finalize(item, self);
			item = TPushStandard_VisitNext(self, &visit);
		}
		TPushStandard_EndVisit(self, &visit);
	}
}


SLIM_API slim_bool
TPushStandard_PostSIR(TPushStandard *self, slim_byte *in_data, slim_int in_len)
{
	slim_bool ret;
	ret = TPush_PostSIR(&self->fPush, in_data, in_len);
	if(ret){
		if(!TPushStandard_PostNotifyConnectionState(self, SLIM_PUSH_CONNECTION_ST_OPEN_OK)){
			/* Ugh! */
		}
	}
	return ret;
}

SLIM_API void
TPushStandard_Abort(TPushStandard *self)
{
	/* */
}

SLIM_API void
TPushStandard_Finalize(TPushStandard *self)
{
	TPushStandard_Abort(self);

	TPushStandard_DeleteCur(self);
	TPushStandard_ItemsFinalize(self);
	TSLContentHandler_Tidy(&self->fSLHandler);
	SITokenResolver_Finalize(&self->fSITokenResolverClass);
	SLTokenResolver_Finalize(&self->fSLTokenResolverClass);
	SLContentHandler_Finalize(&self->fSLHandlerClass);
	TSIManager_Finalize(&self->fSIManager);
	TPush_Finalize(&self->fPush);
	TPushCmdQueue_Finalize(&self->fCmdQueue);
	TPushStandard_ListFinalize(self);
	TPushStore_Finalize(&self->fStore);
}

SLIM_API slim_int
TPushStandard_AllProgress(TPushStandard *self, slim_int in_max_stay)
{
	return TPush_AllProgress(&self->fPush, in_max_stay);
}

SLIM_API slim_bool
TPushStandard_IsValidItem(TPushStandard *self, slim_pix in_pix)
{
	slim_pix pix;
	
	if (in_pix == slim_pix_nil){
		return slim_false;
	}
	pix = TPushStandard_First(self);
	while(pix){
		if(pix == in_pix)
			return slim_true;
		pix = TPushStandard_Next(self, pix);
	}
	return slim_false;
}

SLIM_API slim_bool
TPushStandard_Reload(TPushStandard *self)
{
	TPushStandard_Finalize(self);
	return TPushStandard_Initialize(self, self->fUserData);
}

SLIM_API TPushStandardItem*
TPushStandard_LockItem(TPushStandard *self, slim_pix pix)
{
	return TPushStandardList_LockItem(&self->fItemList, pix);
}

SLIM_API void
TPushStandard_UnlockItem(TPushStandard *self, slim_pix pix)
{
	TPushStandardList_UnlockItem(&self->fItemList, pix);
}

SLIM_API slim_int
TPushStandard_Length(TPushStandard *self)
{
	return TPushStandardList_Length(&self->fItemList);
}

SLIM_API slim_bool
TPushStandard_IsEmpty(TPushStandard *self)
{
	return TPushStandardList_IsEmpty(&self->fItemList);
}

SLIM_API slim_pix
TPushStandard_First(TPushStandard *self)
{
	return TPushStandardList_First(&self->fItemList);
}

SLIM_API slim_pix
TPushStandard_Last(TPushStandard *self)
{
	return TPushStandardList_Last(&self->fItemList);
}

SLIM_API slim_pix
TPushStandard_Next(TPushStandard *self, slim_pix in_pix)
{
	return TPushStandardList_Next(&self->fItemList, in_pix);
}

SLIM_API slim_pix
TPushStandard_Prev(TPushStandard *self, slim_pix in_pix)
{
	return TPushStandardList_Prev(&self->fItemList, in_pix);
}

SLIM_API slim_bool 
TPushStandardSIItem_HasURL(TPushStandardSIItem * self)
{
	return (slim_bool)(self->fURL);
}

SLIM_API slim_bool 
TPushStandardSIItem_HasSubject(TPushStandardSIItem * self)
{
	return (slim_bool)(self->fSubject);
}

SLIM_API slim_int 
TPushStandardSIItem_LockURL(TPushStandardSIItem * self, slim_char ** out_s)
{
	SLIM_ASSERT(out_s);
	if(!(self->fURL)){
		if(out_s)
			*out_s = slim_nil;
		return 0;
	}
	*out_s = TURLString_Lock(self->fURL);
	return TURLString_Length(self->fURL);
}

SLIM_API void
TPushStandardSIItem_UnlockURL(TPushStandardSIItem * self)
{
	if(!self->fURL){
		SLIM_ASSERT(slim_false);
		return ;
	}
	TURLString_Unlock(self->fURL);
}

SLIM_API slim_int 
TPushStandardSIItem_LockSubject(TPushStandardSIItem * self, slim_char ** out_s)
{
	if(!self->fSubject){
		*out_s = slim_nil;
		return 0;
	}
	*out_s = TString_Lock(self->fSubject);
	return TString_Length(self->fSubject);
}

SLIM_API void 
TPushStandardSIItem_UnlockSubject(TPushStandardSIItem * self)
{
	TString_Unlock(self->fSubject);
}

SLIM_API slim_bool
PushStandardSIItem_Time(slim_time *in_time, slim_time *out_time)
{
	if (in_time->day != SLIM_INT_MAX && in_time->day > 0 &&
		in_time->msec >= 0) {
		slim_memcpy(out_time, in_time, sizeof (slim_time));
		return slim_true;
	}
	return slim_false;
}

SLIM_API slim_bool 
TPushStandard_HasSubject(TPushStandard * self, slim_pix in_pix)
{
	TPushStandardItem * item;
	slim_bool ret;

	if(!TPushStandard_IsValidItem(self, in_pix))
		return slim_false;
	item = TPushStandard_LockItem(self, in_pix);

	switch(item->uCommonItem.fMimeID){
		case SLIM_E_WAP_CONTENT_TYPE_SI:
		case SLIM_E_WAP_CONTENT_TYPE_SIC:
			ret = TPushStandardSIItem_HasSubject((TPushStandardSIItem*)item);
			break;
		default:
			ret = slim_false;
	}
	TPushStandard_UnlockItem(self, in_pix);
	return ret;
}

SLIM_API slim_int 
TPushStandard_LockSubject(TPushStandard * self, slim_pix in_pix, slim_char ** out_s)
{
	TPushStandardItem * item;

	if(!TPushStandard_IsValidItem(self, in_pix))
		return 0;

	item = TPushStandard_LockItem(self, in_pix);
	SLIM_ASSERT(TPushStandardItem_MIMEID(item) == SLIM_E_WAP_CONTENT_TYPE_SI || TPushStandardItem_MIMEID(item) == SLIM_E_WAP_CONTENT_TYPE_SIC);
	return TPushStandardSIItem_LockSubject(&item->uSIItem, out_s);
}

SLIM_API void 
TPushStandard_UnlockSubject(TPushStandard * self, slim_pix in_pix)
{
	TPushStandardItem * item;

	if(!TPushStandard_IsValidItem(self, in_pix))
		return;

	item = TPushStandard_LockItem(self, in_pix);
	TPushStandardSIItem_UnlockSubject(&item->uSIItem);
	TPushStandard_UnlockItem(self, in_pix);
	TPushStandard_UnlockItem(self, in_pix);
}

SLIM_API slim_int 
TPushStandardItem_LockFrom(TPushStandardItem * self, slim_char ** out_s)
{
	if(!self->uCommonItem.fFrom){
		*out_s = slim_nil;
		return 0;
	}
	*out_s = TFixedString_Lock(self->uCommonItem.fFrom);
	return TFixedString_Length(self->uCommonItem.fFrom);
}

SLIM_API void 
TPushStandardItem_UnlockFrom(TPushStandardItem * self)
{
	TFixedString_Unlock(self->uCommonItem.fFrom);
}

SLIM_API slim_bool
TPushStandardItem_ArrivalTime(TPushStandardItem *self, slim_time *out_time)
{
	SLIM_ASSERT(out_time != slim_nil);
	slim_memcpy(out_time, &self->uCommonItem.fArrivalTime, sizeof(slim_time));
	if(out_time->day == 0 && out_time->msec == 0){
		return slim_false;
	}
	return slim_true;
}

SLIM_API slim_bool 
TPushStandard_AreEqual(TPushStandard * self, slim_pix in_a, slim_pix in_b)
{
	TPushStandardItem * a;
	TPushStandardItem * b;
	TPushStandardList * messages;
	slim_bool ret;
	ret = slim_false;

	messages = &(self->fItemList);
	
	a = TPushStandardList_LockItem(messages, in_a);
	if(!a)
		return ret;
	b = TPushStandardList_LockItem(messages, in_b);
	if(!b){
		TPushStandardList_UnlockItem(messages, in_a);
		return ret;
	}
	if(a->uCommonItem.fMimeID != SLIM_E_WAP_CONTENT_TYPE_SI &&
	   a->uCommonItem.fMimeID != SLIM_E_WAP_CONTENT_TYPE_SIC)
		goto exit_funct;
	if(b->uCommonItem.fMimeID != SLIM_E_WAP_CONTENT_TYPE_SI &&
	   b->uCommonItem.fMimeID != SLIM_E_WAP_CONTENT_TYPE_SIC)
		goto exit_funct;
	if(TFixedString_Length(a->uSIItem.fSIID) > 0){
		if(TFixedString_EqualFS(a->uSIItem.fSIID, b->uSIItem.fSIID)){
			ret = slim_true;
			goto exit_funct;
		}
	}
	if((TFixedString_Length(a->uSIItem.fSIID) == 0) && (TFixedString_Length(b->uSIItem.fSIID) == 0)){
		if(TURLString_EqualUS(a->uSIItem.fURL , b->uSIItem.fURL)){
			ret = slim_true;
			goto exit_funct;
		}
	}
	
exit_funct:
	TPushStandardList_UnlockItem(messages, in_a);
	TPushStandardList_UnlockItem(messages, in_b);
	return ret;
}

static slim_bool
TPushStandard_HasValidCreated(TPushStandard *self, slim_pix in_pix)
{
	TPushStandardItem *item;
	slim_bool ret = slim_false;

	item = TPushStandardList_LockItem(&self->fItemList, in_pix);
	if(item->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SI ||
	   item->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SIC){
		if(item->uSIItem.fCreated.day != SLIM_INT_MAX &&
		   item->uSIItem.fCreated.day > 0 &&
		   item->uSIItem.fCreated.msec >= 0){
			ret = slim_true;
		} 
	}
	TPushStandardList_UnlockItem(&self->fItemList, in_pix);
	return ret;
}

static slim_bool
TPushStandard_HasValidExpire(TPushStandard *self, slim_pix in_pix)
{
	TPushStandardItem *item;
	slim_bool ret = slim_false;

	item = TPushStandardList_LockItem(&self->fItemList, in_pix);
	if(item->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SI ||
	   item->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SIC){
		if(item->uSIItem.fExpire.day != SLIM_INT_MAX &&
		   item->uSIItem.fExpire.day > 0 &&
		   item->uSIItem.fExpire.msec >= 0){
			ret = slim_true;
		} 
	}
	TPushStandardList_UnlockItem(&self->fItemList, in_pix);
	return ret;
}

static slim_bool 
TPushStandard_IsOlder(TPushStandard *self, slim_pix in_me, slim_pix in_other)
{
	TPushStandardItem *me;
	TPushStandardItem *other;
	TPushStandardList * messages;
	slim_bool ret;
	ret = slim_false;

	messages = &(self->fItemList);
	
	me = TPushStandardList_LockItem(messages, in_me);
	other = TPushStandardList_LockItem(messages, in_other);
	SLIM_ASSERT(me->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SI || me->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SLC);
	SLIM_ASSERT(other->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SI || other->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SIC);
	ret = slim_time_cmp_less_than(&(me->uSIItem.fCreated), &(other->uSIItem.fCreated));
	TPushStandardList_UnlockItem(messages, in_other);
	TPushStandardList_UnlockItem(messages, in_me);
	return ret;
}

SLIM_API slim_bool 
TPushStandard_IsExpired(TPushStandard *self, slim_pix in_pix, slim_time *in_current_time)
{
	TPushStandardItem *item;
	slim_bool ret = slim_false;

	if(!TPushStandard_HasValidExpire(self, in_pix))
		return slim_false;

	item = TPushStandardList_LockItem(&self->fItemList, in_pix);
	SLIM_ASSERT(item->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SI || item->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SIC);
	ret = slim_time_cmp_less_than(&(item->uSIItem.fExpire), in_current_time);
	TPushStandardList_UnlockItem(&self->fItemList, in_pix);
	return ret;
}

static slim_bool 
TPushStandard_IsActionDelete(TPushStandard * self, slim_pix in_a)
{
	TPushStandardItem * a;
	TPushStandardList * messages;
	slim_bool ret;

	messages = &(self->fItemList);
	
	a = TPushStandardList_LockItem(messages, in_a);
	SLIM_ASSERT(a->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SI || a->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SIC);
	ret = a->uSIItem.fAction == SLIM_E_SI_ACTION_DELETE;
	TPushStandardList_UnlockItem(messages, in_a);
	return ret;
}

SLIM_API slim_int
TPushStandard_SIAction(TPushStandard * self, slim_pix in_a)
{
	TPushStandardItem * a;
	TPushStandardList * messages;
	slim_int ret;

	messages = &(self->fItemList);
	
	a = TPushStandardList_LockItem(messages, in_a);
	SLIM_ASSERT(a->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SI || a->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SIC);
	if(a->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SI ||
	   a->uCommonItem.fMimeID == SLIM_E_WAP_CONTENT_TYPE_SIC){
		ret = a->uSIItem.fAction;
	}else{
		ret = -1;
	}
	TPushStandardList_UnlockItem(messages, in_a);
	return ret;
}


static slim_bool
TPushStandard_DumpIndex(TPushStandard *self, TPushStore *in_store, slim_int in_desc)
{
	TPushStandardListVisit visit;
	TPushStandardItem *item;
	slim_char *buf, *p;
	slim_int res, rest_len;

	buf = slim_memory_alloc(sizeof(TPushStandardRawIndex));
	if(!buf)
		return slim_false;

	if(TPushStandard_BeginVisit(self, slim_pix_nil, &visit)){
		item = TPushStandard_VisitFirst(self, &visit);
		while(item){
			TPushStandardItem_FormatIndex(item, self, buf);
			p = buf;
			rest_len = sizeof(TPushStandardRawIndex);
			do{
				/* ugh! blocking */
				res = slimFileWritePeer(in_desc, p, rest_len);
				if(res > 0){
					p += res;
					rest_len -= res;
				}
			}while(res > 0);
			if(rest_len != 0){
				SLIM_ASSERT_MSG(slim_false, "fatal error");
				slim_memory_free(buf);
				TPushStandard_EndVisit(self, &visit);
				return slim_false;
			}
			item = TPushStandard_VisitNext(self, &visit);
		}
		TPushStandard_EndVisit(self, &visit);
	}
	slim_memory_free(buf);
	return slim_true;
}

/* auto delete related */

struct TX_ {
	slim_pix fPix;
	slim_time fArrival;
};

typedef struct TX_ TX;

static void 
TX_Tidy(TX * self)
{
	self->fPix = slim_pix_nil;
	self->fArrival.day = 0;
	self->fArrival.msec = 0;
}

static void
TX_CmpAndSet(TX *self, slim_time *in_arrival, slim_pix in_pix)
{
	if((self->fPix == slim_pix_nil) ||
	   (slim_time_cmp_less_than(in_arrival, &self->fArrival))){
		self->fPix = in_pix;
		slim_memcpy(&self->fArrival, in_arrival, sizeof(slim_time));
	}
}

SLIM_API slim_int
TPushStandard_AutoDelete(TPushStandard *self)
{
	TPushStandard *std;
	TPushStandardItem *item;
	TX expired;
	TX opened;
	TX oldest;
	slim_time current;
	slim_pix pix;
	slim_bool is_read;

	if(!slim_time_currenttime(&current)){
		return SLIM_E_OK;/* Ugh! do not handling err by core yet */
	}

	TX_Tidy(&expired);
	TX_Tidy(&opened);
	TX_Tidy(&oldest);

	std = self;


	pix = TPushStandard_First(std);
	while(pix != slim_pix_nil){
		item = TPushStandard_LockItem(std, pix);
		if(TPushStandard_IsExpired(std, pix, &current)){
			TX_CmpAndSet(&expired, &item->uCommonItem.fArrivalTime, pix);
			goto next;
		}
		SLIM_ASSERT(item);
		is_read = (TPushStandardItem_Flag(item) & SLIM_PUSHSTD_ITEM_FLAG_READ);
		if(is_read){
			TX_CmpAndSet(&opened, &item->uCommonItem.fArrivalTime, pix);
			goto next;
		}
		TX_CmpAndSet(&oldest, &item->uCommonItem.fArrivalTime, pix);
	next:
		TPushStandard_UnlockItem(std, pix);
		pix = TPushStandard_Next(std, pix);
	}

	if(expired.fPix != slim_pix_nil){
		pix = expired.fPix;
	}else if(opened.fPix != slim_pix_nil){
		pix = opened.fPix;
	}else if(oldest.fPix != slim_pix_nil){
		pix = oldest.fPix;
	}else{
		SLIM_ASSERT(slim_false);
		return SLIM_E_OK;/* Ugh! do not handling err by core yet */
	}
	SLIM_ASSERT(pix != slim_pix_nil);
	TPushStandard_DeleteItem(std, pix);


	return SLIM_E_OK;
}



#ifdef SLIM_CONFIG_DEBUG
void
TPushStandard_DebugAllDump(TPushStandard *self)
{
	TPushStandardListVisit visit;
	TPushStandardItem *item;
	if(TPushStandard_BeginVisit(self, slim_pix_nil, &visit)){
		item = TPushStandard_VisitFirst(self, &visit);
		while(item){
			TPushStandardItem_DebugDump(item, self);
			item = TPushStandard_VisitNext(self, &visit);
		}
		TPushStandard_EndVisit(self, &visit);
	}
}
#endif
