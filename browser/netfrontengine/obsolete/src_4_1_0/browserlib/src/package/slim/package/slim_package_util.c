/*
	slim_package_util.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: /SpinningWheel/package/slim/package/slim_package_util.c 40    05/12/28 12:03 Someya $ */

#include <slim/libwww.h>
#include <slim/package/pkgutil.h>

static slim_int
StrForeach_CheckNonASCII(TI18NChar *in_ch, slim_opaque in_arg)
{
	slim_bool *non_ascii = (slim_bool *)in_arg;
	if(in_ch->fType != SLIM_I18NCHAR_TYPE_ASCII && in_ch->fType != SLIM_I18NCHAR_TYPE_CTRL){
		*non_ascii = slim_true;
		return SLIM_POLL_BREAK;
	}
	return SLIM_POLL_CONTINUE;
}

slim_bool
PkgUtil_IsAllASCII(slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	slim_bool non_ascii = slim_false;
	TI18NString str;
	TI18NString_Init(&str, in_s, in_len, in_charset);
	TI18NString_Foreach(&str, StrForeach_CheckNonASCII, (slim_opaque)&non_ascii);
	return !non_ascii;
}

static slim_bool
PkgUtil_CType_IsTelNum(slim_int in_c)
{
	return slim_isdigit(in_c) || in_c == SLIM_C('#') || in_c == SLIM_C('*');
}

static slim_bool
PkgUtil_CType_IsTelDelim(slim_int in_c)
{
	switch(in_c){
	case SLIM_C('-'):
	case SLIM_C('('):
	case SLIM_C(')'):
	case SLIM_C('.'):
	case SLIM_C(' '):
		return slim_true;
	}
	return slim_false;
}

static slim_bool
PkgUtil_CType_IsTelNum1st(slim_int in_c)
{
	return PkgUtil_CType_IsTelNum(in_c) || PkgUtil_CType_IsTelDelim(in_c) || in_c == SLIM_C('+');
}

slim_int
PkgUtil_CountTelNums(slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	slim_split_ss ss;
	slim_int nums;

	if (in_len <= 0) {
		return 0;
	}

	SLIM_SPLIT_SS_SET(ss, in_s, in_len);

	if (ss.s[0] == SLIM_C('+')) {
		nums = 1;
		SLIM_SS_INC(ss.s, ss.len);
	} else {
		nums = 0;
	}

	while(ss.len > 0){
		if(PkgUtil_CType_IsTelNum(ss.s[0]))
			nums++;
		SLIM_SS_INC(ss.s, ss.len);
	}
	return nums;
}

/* Output:
 * inout_ss[0] : trailing string
 * inout_ss[1] : phone number (exclude scheme)
 * inout_ss[2] : preceding string (include scheme) 
 */
static slim_bool
PkgUtil_SplitTelNum(slim_split_ss *inout_ss)
{
	slim_split_ss ss[2];

	ss[0] = inout_ss[0];
	inout_ss[2] = ss[0];
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	if(slim_ss_iprefix_cs(ss[0].s, ss[0].len, SLIM_T("tel:")) || slim_ss_iprefix_cs(ss[0].s, ss[0].len, SLIM_T("tel-av:")) ){
		slim_splafter_char(ss, SLIM_C(':'));
	}
	if(slim_splbefore_delim_ctype_proc(ss, PkgUtil_CType_IsTelNum1st)){
		inout_ss[2].len = ss[0].s - inout_ss[2].s;
	}else{
		inout_ss[0].len = inout_ss[1].len = 0;
		return slim_false;
	}

	inout_ss[1] = ss[0];
	if(ss[0].s[0] == SLIM_C('+'))
		SLIM_SS_INC(ss[0].s, ss[0].len);
	while(ss[0].len > 0){
		if(!slim_splbefore_span_ctype_proc(ss, PkgUtil_CType_IsTelNum))
			break;
		
		if(!PkgUtil_CType_IsTelDelim(ss[0].s[0]) 
		   || (ss[0].len > 1 && PkgUtil_CType_IsTelDelim(ss[0].s[1])))
			break;
		SLIM_SS_INC(ss[0].s, ss[0].len);
	}
	inout_ss[1].len = ss[0].s - inout_ss[1].s;
	inout_ss[0] = ss[0];

	return slim_true;
}


static slim_bool
PkgUtil_CType_IsCTI(slim_int in_c)
{
	return slim_isdigit(in_c) || in_c == SLIM_C(',') || in_c == SLIM_C('/')
		|| in_c == SLIM_C('*') || in_c == SLIM_C('#');
}

/* Output:
 * inout_ss[0] : trailing string (i.e. invalid characters)
 * inout_ss[1] : cti string
 * inout_ss[2] : preceding string
 */
static slim_bool
PkgUtil_SplitCTI(slim_split_ss *inout_ss)
{
	slim_split_ss ss[2];
	ss[0] = inout_ss[0];
	if(!slim_splbefore_delim_ctype_proc(ss, PkgUtil_CType_IsCTI)){
		ss[0] = ss[1];
		ss[1].len = 0;
	}
	inout_ss[2] = ss[1];
	slim_splbefore_span_ctype_proc(ss, PkgUtil_CType_IsCTI);
	inout_ss[1] = ss[1];
	inout_ss[0] = ss[0];
	return slim_true;
}

/* Output:
 * inout_ss[0] : trailing string (i.e. invalid characters)
 * inout_ss[1] : cti string
 * inout_ss[2] : phone number (exclude tel:)
 * inout_ss[3] : preceding string (include tel:)
 */
slim_bool
PkgUtil_SplitTelSchemeX(slim_split_ss *inout_ss, slim_int in_charset, slim_int in_flag)
{
	slim_split_ss ss[2], cti_ss[3], tel_ss[3];
	ss[0] = inout_ss[0];
	slim_splbefore_char(ss, SLIM_C('/'));
	cti_ss[0] = ss[0];
	tel_ss[0] = ss[1];
	if(!PkgUtil_SplitTelNum(tel_ss) || tel_ss[0].len > 0)
		return slim_false;
	if(!PkgUtil_SplitCTI(cti_ss) || cti_ss[2].len > 0)
		return slim_false;
	inout_ss[3] = tel_ss[2];
	inout_ss[2] = tel_ss[1];
	inout_ss[1] = cti_ss[1];
	inout_ss[0] = cti_ss[0];

	if(in_flag & SLIM_PKGUTIL_SPLTEL_ALLOW_NONASCII)
		return slim_true;
	return PkgUtil_IsAllASCII(inout_ss[2].s, inout_ss[2].len, in_charset) && PkgUtil_IsAllASCII(inout_ss[1].s, inout_ss[1].len, in_charset);
}


TURLString
PkgUtil_MakeAbsoluteURL(TBrowserPane *in_pane, slim_char *in_s, slim_int in_len)
{
	slim_int err;
	TURLString url;
	TNetDoc *netdoc = &in_pane->fNetDocChain.fFirstNetDoc;
	
	err = slim_www_make_html_url(TNetDoc_BaseURL(netdoc), in_s, in_len, TPageOutline_ContentStringCharSet(&netdoc->fPageOutline), &in_pane->fClass->fBrowser->fURLSchemeInfoClass, in_pane, &url, slim_nil);
	if(err != SLIM_E_OK)
		return slim_nil;
	return url;
}


/*
 * ObjectParams
 */

SLIM_API slim_int
TObjectParams_GetIndex(TObjectParams *self, slim_char *in_name, slim_int in_len, slim_bool in_ignore_case)
{
	slim_int i;
	slim_bool found;
	slim_char *name;
	for(i=0; i < self->fLength; i++){
		name = TObjectParams_GetName(self, i);
		if(name != slim_nil){
			if(in_ignore_case){
				found = slim_ss_istreq_cs(in_name, in_len, name);
			}else{
				found = slim_ss_streq_cs(in_name, in_len, name);
			}
			if(found){
				return i;
			}
		}
	}
	return -1;
}

SLIM_API slim_char *
TObjectParams_GetX(TObjectParams *self, slim_int in_idx, slim_int in_which)
{
	slim_int off;

	if(in_idx < 0 || self->fLength <= in_idx)
		return slim_nil;
	switch(in_which){
	case SLIM_OBJPARA_SETGET_NAME:
		off = self->fItem[in_idx].fName;
		break;
	case SLIM_OBJPARA_SETGET_VALUE:
		off = self->fItem[in_idx].fValue;
		break;
	case SLIM_OBJPARA_SETGET_VALUETYPE:
		off = self->fItem[in_idx].fValueType;
		break;
	default:
		return slim_nil;
	}

	if(off < 0)
		return slim_nil;

	SLIM_ASSERT(TExpandingBuf_PtrType(&self->fStringTable) == SLIM_EXPBUF_PTRTYPE_MEMORY);
	/* no need to unlock */
	return (slim_char *)TExpandingBuf_Lock(&self->fStringTable) + off;
}

#define TObjectParams_SetOutlinePix(self,i,pix) ((self)->fItem[(i)].fOutlinePix = (pix))

#define TObjectParams_SetName(self,i,pane,s,len) TObjectParams_SetX((self),(i),(pane),(s),(len),SLIM_OBJPARA_SETGET_NAME)
#define TObjectParams_SetValue(self,i,pane,s,len) TObjectParams_SetX((self),(i),(pane),(s),(len),SLIM_OBJPARA_SETGET_VALUE)
#define TObjectParams_SetValueType(self,i,pane,s,len) TObjectParams_SetX((self),(i),(pane),(s),(len),SLIM_OBJPARA_SETGET_VALUETYPE)

static slim_bool
TObjectParams_SetX(TObjectParams *self, slim_int in_idx, TBrowserPane *in_pane, slim_char *in_s, slim_int in_len, slim_int in_which)
{
	slim_int off, chset, len;
	slim_char *ptr, *nocdata;
	if(in_idx < 0 || self->fLength <= in_idx)
		return slim_true;
	if(in_len < 0 || (!in_s && in_len > 0))
		return slim_true;

	if(!TExpandingBuf_Ensure(&self->fStringTable, self->fStringTableOff + in_len + 1))
		return slim_false;

	chset = TPageOutline_ContentStringCharSet(TBrowserPane_PageOutline(in_pane));
	nocdata = slim_www_make_html_cdata_memory(in_s, in_len, in_pane, chset, chset, SLIM_CDATAFMT_CASE_GENERIC);
	if(!nocdata)
		return slim_false;
	len = slim_strlen(nocdata);

	off = self->fStringTableOff;

	SLIM_ASSERT(TExpandingBuf_PtrType(&self->fStringTable) == SLIM_EXPBUF_PTRTYPE_MEMORY);
	/* no need to unlock */
	ptr = (slim_char *)TExpandingBuf_Lock(&self->fStringTable) + off;

	slim_memcpy(ptr, nocdata, len);
	*(ptr + len) = 0;
	self->fStringTableOff += len + 1;
	
	switch(in_which){
	case SLIM_OBJPARA_SETGET_NAME:
		self->fItem[in_idx].fName = off;
		break;
	case SLIM_OBJPARA_SETGET_VALUE:
		self->fItem[in_idx].fValue = off;
		break;
	case SLIM_OBJPARA_SETGET_VALUETYPE:
		self->fItem[in_idx].fValueType = off;
		break;
	default:
		self->fStringTableOff = off; /* revert */
		break;
	}
	slim_memory_free(nocdata);
	return slim_true;
}

#define SLIM_PKGUTIL_OBJPRM_MIN_BUFLEN 256

static slim_bool
TObjectParams_Init(TObjectParams *self, slim_int in_length)
{
	slim_int i;
	self->fLength = SLIM_MAX(0, in_length);
	if(!TExpandingBuf_Initialize(&self->fStringTable, SLIM_PKGUTIL_OBJPRM_MIN_BUFLEN, SLIM_EXPBUF_PTRTYPE_MEMORY))
		return slim_false;
	self->fStringTableOff = 0;
	for(i=0; i < self->fLength; i++){
		self->fItem[i].fName = self->fItem[i].fValue = self->fItem[i].fValueType = -1;
		self->fItem[i].fOutlinePix = slim_pix_nil;
	}
	return slim_true;
}

static void
TObjectParams_Tidy(TObjectParams *self)
{
	TExpandingBuf_Finalize(&self->fStringTable);
}

#define ObjectParams_ObjectSize(items) (((items)-1) * sizeof(TObjectParamItem) + sizeof(TObjectParams))

static TObjectParams *
ObjectParams_New(slim_int in_length)
{
	slim_int size;
	TObjectParams *self;
	size = ObjectParams_ObjectSize(in_length);
	self = slim_memory_alloc(size);
	if(!self)
		return slim_nil;
	if(!TObjectParams_Init(self, in_length)){
		slim_memory_free(self);
		return slim_nil;
	}
	return self;
}

SLIM_API void
TObjectParams_Delete(TObjectParams *self)
{
	TObjectParams_Tidy(self);
	slim_memory_free(self);
}

static TObjectParams *
ObjectParams_Build(TPtrList *in_list, TBrowserPane *in_pane)
{
	TObjectParams *params;
	TOutlineNameID *nameID;
	slim_pix *pix, attr_pix;
	slim_int i, listlen;
	slim_bool ok;
	slim_split_ss ss;
	TListVisit visit;
	TPageOutline *outline;
	TOutlineAttributesReader reader;

	outline = TBrowserPane_PageOutline(in_pane);

	listlen = TPtrList_Length(in_list);
	params = ObjectParams_New(listlen);
	if(!params)
		return slim_nil;

	if(listlen < 1)
		return params;

	TPtrList_BeginVisit(in_list, slim_pix_nil, &visit);
	pix = (slim_pix *)TPtrList_VisitFirst(in_list, &visit);
	i = 0;
	ok = slim_true;
	while(pix){
		TObjectParams_SetOutlinePix(params, i, *pix);
		attr_pix = TPageOutline_ElementAttrPix(outline, *pix);
		TOutlineAttributesReader_Start(&reader, outline, attr_pix);
		while(TOutlineAttributesReader_Next(&reader, &nameID, &ss.s, &ss.len)){
			if(TOutlineNameID_MatchBySS(nameID, SLIM_T("name"), 4, SLIM_xxML_ANON, slim_false)){
				ok = TObjectParams_SetName(params, i, in_pane, ss.s, ss.len);
			}else if(TOutlineNameID_MatchBySS(nameID, SLIM_T("value"), 5, SLIM_xxML_ANON, slim_false)){
				ok = TObjectParams_SetValue(params, i, in_pane, ss.s, ss.len);
			}else if(TOutlineNameID_MatchBySS(nameID, SLIM_T("valuetype"), 9, SLIM_xxML_ANON, slim_false)){
				ok = TObjectParams_SetValueType(params, i, in_pane, ss.s, ss.len);
			}
			if(!ok)
				break;
		}
		TOutlineAttributesReader_End(&reader);
		if(!ok)
			break;
		pix = (slim_pix *)TPtrList_VisitNext(in_list, &visit);
		i++;
	}
	TPtrList_EndVisit(in_list, &visit);
	
	if(!ok){
		TObjectParams_Delete(params);
		return slim_nil;
	}
	return params;
}

SLIM_API TObjectParams *
TBrowserPane_PkgUtil_GetObjectParams(TBrowserPane *self, slim_pix in_pix)
{
	TPageOutline *outline;
	TPageOutlineTraverse trav;
	slim_int dir;
	TObjectParams *params;
	TOutlineItem *item;
	slim_bool ok;
	slim_pix pix;
	TPtrList list;

	if (in_pix == slim_pix_nil)
		return slim_nil;
	outline = TBrowserPane_PageOutline(self);
	item = TPageOutline_LocateItem(outline, in_pix);
	ok = ((item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
			|| item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT)
	      && TOutlineNameID_MatchBySS(&item->uSimpleElement.fNameID, SLIM_T("object"), 6, SLIM_xxML_ANON, slim_true));
	TPageOutline_UnlocateItem(outline, in_pix);
	if(!ok)
		return slim_nil;

	if(!TPtrList_Initialize(&list))
		return slim_nil;

	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageOutline_LockItem(outline, pix);
			if(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
				|| item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT) {
				if (TOutlineNameID_MatchBySS(&item->uSimpleElement.fNameID, SLIM_T("param"), 5, SLIM_xxML_ANON, slim_true)){
					ok = (TPtrList_Append(&list, pix) != slim_pix_nil);
				} else if (TOutlineNameID_MatchBySS(&item->uSimpleElement.fNameID, SLIM_T("object"), 6, SLIM_xxML_ANON, slim_true)){
					TPageOutlineTraverse_SkipDescendants(&trav);
				}
			}
			TPageOutline_UnlockItem(outline, pix);
			if(!ok){
				TPtrList_Finalize(&list);
				return slim_nil;
			}
		}
	}

	params = ObjectParams_Build(&list, self);
	TPtrList_Finalize(&list);
	return params;
}

static slim_bool
TBrowser_PkgUtil_ReplyToPrKeyEnc(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserCommand_PkgUtil_PrivateKeyEncrypt *cmd;
	TBrowserReply_PkgUtil_PrivateKeyEncrypt *reply;

	cmd = (TBrowserCommand_PkgUtil_PrivateKeyEncrypt *)(in_cmd->u.OEM.fCommand);
	reply = (TBrowserReply_PkgUtil_PrivateKeyEncrypt *)(in_reply);

	SLIM_ASSERT(cmd->fReplyProc);

	(*cmd->fReplyProc)(cmd->fInstance, reply->fBuf, reply->fLen, reply->fResult);

	return slim_true;
}

static void
TBrowserCommand_PkgUtil_TidyPrKeyEnc(TBrowserCommand *self)
{
	TBrowserCommand_PkgUtil_PrivateKeyEncrypt *cmd;

	cmd = (TBrowserCommand_PkgUtil_PrivateKeyEncrypt *)(self->u.OEM.fCommand);

	if (cmd->fBuf)
		slim_handle_free(cmd->fBuf);
	if (cmd->fPrKey)
		slim_handle_free(cmd->fPrKey);

	return;
}

slim_bool
PkgUtil_PrivateKeyEncrypt(slim_opaque in_instance, PkgUtilPrKeyEncReplyProc in_proc,
						  BrowserCommand_OEM_IsMatchedProc in_is_match_proc,
						  slim_byte *in_key, slim_int in_key_len, 
						  slim_byte *in_buf, slim_int in_len, slim_opaque in_aux)
{
	TBrowserCommand_PkgUtil_PrivateKeyEncrypt cmd;
	slim_handle buf;
	slim_handle key;
	slim_byte *p;

	SLIM_ASSERT(in_buf);
	SLIM_ASSERT(in_len > 0);

	if (in_proc == slim_nil)
		return slim_false;

	buf = slim_handle_alloc(in_len);
	if (buf == slim_nil)
		return slim_false;
	key = slim_handle_alloc(in_key_len);
	if (key == slim_nil) {
		slim_handle_free(buf);
		return slim_false;
	}

	p = (slim_byte *)slim_handle_locate(buf);
	slim_memcpy(p, in_buf, in_len);
	slim_handle_unlocate(buf);

	p = (slim_byte *)slim_handle_locate(key);
	slim_memcpy(p, in_key, in_key_len);
	slim_handle_unlocate(key);

	cmd.fInstance = in_instance;
	cmd.fReplyProc = in_proc;
	cmd.fPrKey = key;
	cmd.fPrKeyLen = in_key_len;
	cmd.fBuf = buf;
	cmd.fLen = in_len;

	return TBrowser_PostOEMCommand(
				(TBrowser *)in_aux, 
				SLIM_BRCOMMAND_QUERY_PKGUTIL_PRKEY_ENCRYPT, 0, 
				slim_nil /* abort proc */, 
				TBrowser_PkgUtil_ReplyToPrKeyEnc, 
				TBrowserCommand_PkgUtil_TidyPrKeyEnc,
				in_is_match_proc,
				&cmd, sizeof(TBrowserCommand_PkgUtil_PrivateKeyEncrypt));
}

slim_int
PkgUtil_ReadHeaderDate(slim_char *in_s, slim_int in_len, slim_char *in_name, slim_int in_len_or_id, slim_date *out_date)
{
	slim_split_ss ss[3];
	slim_time tm;
	
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if(!slim_inet_find_http_headerX(ss, in_name, in_len_or_id))
		return SLIM_E_NOTFOUND;
	if(!slim_time_parse(ss[1].s, ss[1].len, SLIM_TIME_YEAR_CORRECT_DYNAMIC|SLIM_TIME_TMZ_CORRECT_GMT, &tm))
		return SLIM_E_INVAL;
	slim_time_utcdate(&tm, out_date);
	return SLIM_E_OK;
}


