
/*
	slim_multicontent_mimemp.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

/*
 * MIMEMPContentReviver
 */
/* private */
static slim_int
MIMEMPContentReviver_New(TMultiContentReviverClass *in_class, iTMultiContent *in_content, TMultiContentReviver *out_reviver)
{
	slim_int err;
	iTMIMEMPContent *icont = (iTMIMEMPContent *)in_content;
	TContentRequest req;

	SLIM_ASSERT(TContent_MultiContent(icont->fSrcContent) == slim_nil);
	
	err = TContentRequest_InitializeByContent(&req, SLIM_FLAG_NONE, icont->fSrcContent);
	if(err != SLIM_E_OK)
		return err;

	if (req.fRefererContent != slim_nil) {
		/*
		 * We have to abort the referrer content to stop to retrieving data
		 * because TContentRequest_InitializeByContent duplicates icont->fSrcContent
		 * and set it to req.fRefererContent.
		 */
		TContent_Abort(req.fRefererContent);
	}

	err = MIMEMPContentReviver_NewWithRequest((TMIMEMPContentReviverClass *)in_class, &req, out_reviver);
	TContentRequest_Finalize(&req);
	return err;
}

static slim_bool
iTMIMEMPContentReviver_Equal(iTMultiContentReviver *base, iTMultiContentReviver *in_another)
{
	iTMIMEMPContentReviver *self = (iTMIMEMPContentReviver *)base;
	iTMIMEMPContentReviver *another = (iTMIMEMPContentReviver *)in_another;

	return TContentRequest_IsSame(&self->fReq, &another->fReq, SLIM_FLAG_NONE);
}

static slim_int
iTMIMEMPContentReviver_Revive(iTMultiContentReviver *base, TMultiContent *out_content)
{
	iTMIMEMPContentReviver *self = (iTMIMEMPContentReviver *)base;
	TContent cont;
	slim_int err;

	err = Content_Open(base->fClass->fMultiContentClass->fContentClass, &self->fReq, &cont);
	if(err != SLIM_E_OK)
		return err;
	
	*out_content = (TMultiContent)MIMEMPContent_New((TMIMEMPContentClass *)base->fClass->fMultiContentClass, cont);
	TContent_Close(cont);
	if(!*out_content)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static void
iTMIMEMPContentReviver_Tidy(iTMultiContentReviver *base)
{
	iTMIMEMPContentReviver *self = (iTMIMEMPContentReviver *)base;
	TContentRequest_Finalize(&self->fReq);
}

/* public */
slim_int
MIMEMPContentReviver_NewWithRequest(TMIMEMPContentReviverClass *in_class, TContentRequest *in_req, TMultiContentReviver *out_reviver)
{
	iTMIMEMPContentReviver *irev;
	
	*out_reviver = MultiContentReviver_New0(sizeof(*irev));
	if(!*out_reviver)
		return SLIM_E_NOMEM;
	irev = TMultiContentReviver_Lock(*out_reviver);
	iTMultiContentReviver_Init(&irev->fBase, &in_class->fBase);
	TContentRequest_Move(&irev->fReq, in_req);
	TMultiContentReviver_Unlock(*out_reviver);
	return SLIM_E_OK;
}

void
MIMEMPContentReviver_Initialize(TMIMEMPContentReviverClass *in_class, TMIMEMPContentClass *in_psvcontcls)
{
	MultiContentReviver_Initialize(&in_class->fBase, &in_psvcontcls->fBase);
	in_class->fBase.fNew = MIMEMPContentReviver_New;
	in_class->fBase.fEqual = iTMIMEMPContentReviver_Equal;
	in_class->fBase.fRevive = iTMIMEMPContentReviver_Revive;
	in_class->fBase.fTidy = iTMIMEMPContentReviver_Tidy;
}

/*
 * MIMEMPContent
 */
/** private **/

#define iTMIMEMPContent_SetPollFlag(self,flag) (((self)->fFlag &= ~SLIM_POLL_BITMASK),((self)->fFlag |= ((flag)&SLIM_POLL_BITMASK)))
#define iTMIMEMPContent_Class(self) ((TMIMEMPContentClass *)(self)->fBase.fClass)

#define TMIMEMPContent_Content(self) ((TContent)TMultiContent_PeekPtr((self),SLIM_OFFSETOF(iTMIMEMPContent,fContent)))

static void
iTMIMEMPContent_InitItem(iTMIMEMPContent *self, TMIMEMPContentItem *in_item)
{
	iTMultiContent_InitItem(&self->fBase, &in_item->fBase);
	in_item->fLocation = in_item->fCID = slim_nil;
	in_item->fFlag = SLIM_FLAG_NONE;
	in_item->fHeader.off = in_item->fHeader.len = -1;
	in_item->fBody.off = in_item->fBody.len = -1;
	in_item->fNextOff = 0;
	in_item->fDepth = 0;
	in_item->fMIMEType = SLIM_MIME_UNCERTAIN;
}

static slim_int
iTMIMEMPContent_ParseSrcContentType(iTMIMEMPContent *self)
{
	slim_int err;
	TString header;
	slim_offlen cont_type;
	slim_split_ss ss[SLIM_IMTKNZ_SS_ARRAY_MAX];

	header = TContent_HTTPHeader(self->fSrcContent);
	if(!header)
		return SLIM_E_WOULDBLOCK;
	
	if(!TContent_FindHTTPHeaderByID(self->fSrcContent, SLIM_TKID_HPHDR_Content_Type_, &cont_type))
		return SLIM_E_NOTFOUND;

	SLIM_SPLIT_SS_SET(ss[0], TString_Lock(header) + cont_type.off, cont_type.len);

	err = SLIM_E_OK;
	while(ss[0].len > 0){
		if(!slim_inet_split_header_params(ss))
			continue;
		if(slim_ss_istreq_cs(ss[2].s, ss[2].len, SLIM_T("boundary"))){
			if(ss[1].len <= 0){
				err = SLIM_E_NOTFOUND;
				break;
			}
			if(!TInetMsgTokenizer_PushBoundary(&self->fTokenizer, ss[1].s, ss[1].len)){
				err = SLIM_E_NOMEM;
				break;
			}
			TInetMsgTokenizer_SetNoMsgHeader(&self->fTokenizer);
			self->fFlag |= SLIM_MIMEMPCONT_FLAG_NOMSGHEADER;
		}
	}
	
	TString_Unlock(header);
	return err;
}

#define TMIMEMPContentItem_SetEncoding(self,enc) (((self)->fFlag &= ~SLIM_MIMEMPCONTITEM_ENCMASK), ((self)->fFlag |= ((enc) & SLIM_MIMEMPCONTITEM_ENCMASK)))
#define TMIMEMPContentItem_Encoding(self) ((self)->fFlag & SLIM_MIMEMPCONTITEM_ENCMASK)

static void
iTMIMEMPContent_CloseItem(iTMIMEMPContent *iself, TMIMEMPContentItem *in_item, slim_int in_off)
{
	if (in_item->fLocation == slim_nil) {
		in_item->fLocation = URLString_NewUS(TContent_URL(iself->fSrcContent));
	}

	if (in_item->fFlag & SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE) {
		return;
	}
		
	if (in_item->fHeader.off < 0) {
		/* there's no part header */
		in_item->fHeader.off = in_off;
		in_item->fHeader.len = 0;
		in_item->fFlag |= SLIM_MIMEMPCONTITEM_FLAG_HEADER_DONE;
	}
	if (in_item->fBody.off < 0){
		/* there's no part body */
		in_item->fBody.off = in_off;
		in_item->fFlag |= SLIM_MIMEMPCONTITEM_FLAG_BODY_AVAIL;
	}
	in_item->fBody.len = in_off - in_item->fBody.off;
	SLIM_ASSERT(in_item->fHeader.off >= 0);
	SLIM_ASSERT(in_item->fHeader.len >= 0);
	SLIM_ASSERT(in_item->fBody.off >= (in_item->fHeader.off + in_item->fHeader.len));
	SLIM_ASSERT(in_item->fBody.len >= 0);
}

static void
iTMIMEMPContent_CloseLastItem(iTMIMEMPContent *self, slim_int in_off)
{
	slim_pix pix;
	TMIMEMPContentItem *item;

	pix = iTMultiContent_LastItem(&self->fBase);
	if (pix == slim_pix_nil) {
		return;
	}

	item = iTMultiContent_LockItem(&self->fBase, pix);
	iTMIMEMPContent_CloseItem(self, item, in_off);
	if ((item->fFlag & SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE) != SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE) {
		if (item->fDepth == TInetMsgTokenizer_CurrentBoundaryDepth(&self->fTokenizer)) {
			item->fFlag |= SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE;
		} else if (self->fContainerPix == slim_pix_nil) {
			self->fContainerPix = pix;
		}
	}
	iTMultiContent_UnlockItem(&self->fBase, pix);
}

static slim_pix
iTMIMEMPContent_CloseContainerItem(iTMIMEMPContent *iself, slim_pix in_pix, slim_int in_end)
{
	slim_bool do_break;
	slim_pix pix;
	iTMultiContent *ibase;
	TMIMEMPContentItem *item;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(in_end > 0);

	if (iself->fContainerPix == slim_pix_nil) {
		/* no container */
		return slim_pix_nil;
	}

	ibase = &iself->fBase;

	do_break = slim_false;
	pix = in_pix;
	while (pix != slim_pix_nil) {
		item = iTMultiContent_LocateItem(ibase, pix);
		if ((item->fFlag & SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE) != SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE) {
			item->fBody.len = in_end - item->fBody.off;
			item->fFlag |= SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE;
			do_break = slim_true;
			if (pix == iself->fContainerPix) {
				iself->fContainerPix = slim_pix_nil;
			}
		}
		iTMultiContent_UnlocateItem(ibase, pix);
		if (do_break) {
			break;
		}
		pix = iTMultiContent_PrevItem(ibase, pix);
	}

	if (pix == slim_pix_nil || iself->fContainerPix == slim_pix_nil) {
		SLIM_ASSERT(iself->fContainerPix == slim_pix_nil);
		return slim_pix_nil;
	}

	return iTMultiContent_PrevItem(ibase, pix);
}

static void
iTMIMEMPContent_CloseAllItems(iTMIMEMPContent *iself, slim_int in_end)
{
	slim_pix pix;
	TMIMEMPContentItem *item;

	pix = iTMultiContent_LastItem(&iself->fBase);
	if (pix == slim_pix_nil) {
		return;
	}

	item = iTMultiContent_LockItem(&iself->fBase, pix);
	iTMIMEMPContent_CloseItem(iself, item, in_end);
	item->fFlag |= SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE;
	iTMultiContent_UnlockItem(&iself->fBase, pix);

	pix = iTMultiContent_PrevItem(&iself->fBase, pix);
	while (pix != slim_pix_nil) {
		pix = iTMIMEMPContent_CloseContainerItem(iself, pix, in_end);
	}
}

static slim_int
MIMEMPContent_HandleToken(TTokenHandler *base, TxxToken *in_token, slim_opaque in_arg)
{
	iTMIMEMPContent *self = ((TMIMEMPTokenHandler *)base)->fContent;
	slim_int err, off, end, id;
	slim_pix pix;
	slim_split_ss ss[SLIM_IMTKNZ_SS_ARRAY_MAX];
	TMIMEMPContentItem *item, new_item;
	slim_bool found;
	slim_offlen valol;
	TString header;
	slim_char *s;

	pix = iTMultiContent_LastItem(&self->fBase);
	off = TReaderInput_OffsetOf(&self->fInput, in_token->fWhole.s);
	end = off + in_token->fWhole.len;
	SLIM_ASSERT(off >= 0);
	err = SLIM_TKHNDL_E_OK;
	switch(in_token->fType){
	case SLIM_MIMEMSGTKN_TYPE_CLOSE_DELIMITER:
		SLIM_ASSERT(pix != slim_pix_nil);
		if (pix != slim_pix_nil) {
			iTMIMEMPContent_CloseLastItem(self, off);
			iTMIMEMPContent_CloseContainerItem(self, pix, end);
		}
		break;
	case SLIM_MIMEMSGTKN_TYPE_DELIMITER:
		if(pix){
			iTMIMEMPContent_CloseLastItem(self, off);
		}
		/* create item for next part */
		iTMIMEMPContent_InitItem(self, &new_item);
		pix = iTMultiContent_AppendItem(&self->fBase, &new_item.fBase, sizeof(new_item));
		if(!pix){
			err = SLIM_TKHNDL_E_NOMEM;
			break;
		}
		item = iTMultiContent_LocateItem(&self->fBase, pix);
		item->fDepth = TInetMsgTokenizer_CurrentBoundaryDepth(&self->fTokenizer);
		iTMultiContent_UnlocateItem(&self->fBase, pix);
		break;
	case SLIM_MIMEMSGTKN_TYPE_FIELD:
	case SLIM_MIMEMSGTKN_TYPE_LAST_FIELD:
		if(!pix){
			/* must be message header */
			SLIM_ASSERT(!(self->fFlag & SLIM_MIMEMPCONT_FLAG_NOMSGHEADER));
			iTMIMEMPContent_InitItem(self, &new_item);
			pix = iTMultiContent_AppendItem(&self->fBase, &new_item.fBase, sizeof(new_item));
			if(!pix){
				err = SLIM_TKHNDL_E_NOMEM;
				break;
			}
		}
		item = iTMultiContent_LocateItem(&self->fBase, pix);
		if(item->fHeader.off < 0){
			/* beginning of part header */
			item->fHeader.off = off;
		}
		item->fHeader.len = (off - item->fHeader.off) + in_token->fWhole.len;
		iTMultiContent_UnlocateItem(&self->fBase, pix);

		item = iTMultiContent_LockItem(&self->fBase, pix);
		/* parse header */
		ss[0] = in_token->fWhole;
		if(ss[0].len > 0 && slim_inet_split_headers(ss)){
			THTTPHeaderInfo *info;
			info = HTTPHeaderInfo_FindSS(ss[2].s, ss[2].len + 1 /* ":" */);

			if(info == SLIM_TOKEN_HPHDR_Content_Location_ && item->fLocation == slim_nil){
				slim_int id;
				err = URLString_MakeAbsoluteURL(TContent_URL(self->fSrcContent) /* Ugh!: consider Content-Base: */,
					ss[1].s, ss[1].len, self->fBase.fClass->fContentClass->fURLSchemeInfoClass, &item->fLocation, &id);
				if(err == SLIM_E_NOMEM)
					err = SLIM_TKHNDL_E_NOMEM;
				else
					err = SLIM_TKHNDL_E_OK;
			}else if(info == SLIM_TOKEN_HPHDR_Content_Type_ && item->fMIMEType == SLIM_MIME_UNCERTAIN){
				MIMEInfo_ReadContentTypeHeader(self->fBase.fClass->fContentClass->fMIMEInfoClass,
							    ss[1].s, ss[1].len, &item->fMIMEType, slim_nil);
			}else if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("content-id"), 10) && item->fCID == slim_nil){
				item->fCID = URLString_NewSS(ss[1].s, ss[1].len);
				if(!item->fCID){
					err = SLIM_TKHNDL_E_NOMEM;
				}
			}else if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("content-transfer-encoding"), 25) && TMIMEMPContentItem_Encoding(item) == SLIM_FLAG_NONE){
				slim_splbefore_delim(&ss[1], SLIM_T(" \t\r;"));
				if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("base64"), 6)){
					TMIMEMPContentItem_SetEncoding(item, SLIM_MIMEMPCONTITEM_ENC_BASE64);
				}else if(slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("quoted-printable"), 16)){
					TMIMEMPContentItem_SetEncoding(item, SLIM_MIMEMPCONTITEM_ENC_QP);
				}else{
					/* Ugh!: */
					TMIMEMPContentItem_SetEncoding(item, SLIM_MIMEMPCONTITEM_ENC_BINARY);
				}
			}
		}
		if(err != SLIM_TKHNDL_E_OK){
			iTMultiContent_UnlockItem(&self->fBase, pix);
			break;
		}
		if(in_token->fType == SLIM_MIMEMSGTKN_TYPE_LAST_FIELD){
			/* end of part header */
			SLIM_ASSERT(pix != slim_pix_nil);
			SLIM_ASSERT(item->fHeader.off >= 0);
			SLIM_ASSERT(item->fHeader.len >= 0);
			SLIM_ASSERT(item->fBody.off < 0);
			SLIM_ASSERT(item->fBody.len < 0);
			item->fFlag |= SLIM_MIMEMPCONTITEM_FLAG_HEADER_DONE;

			if(!item->fLocation){
				found = TContent_FindHTTPHeaderByID(self->fSrcContent, SLIM_TKID_HPHDR_Content_Location_, &valol);
				if(found){
					header = TContent_HTTPHeader(self->fSrcContent);
					SLIM_ASSERT(header != slim_nil);
					s = TString_Lock(header);
					err = URLString_MakeAbsoluteURL(TContent_URL(self->fSrcContent) /* Ugh!: consider Content-Base: */,
													s + valol.off, valol.len, self->fBase.fClass->fContentClass->fURLSchemeInfoClass, &item->fLocation, &id);
					if(err == SLIM_E_NOMEM)
						err = SLIM_TKHNDL_E_NOMEM;
					else
						err = SLIM_TKHNDL_E_OK;
					TString_Unlock(header);
				}else{
					/* Ugh!: consider Content-Base: */
					item->fLocation = URLString_NewUS(TContent_URL(self->fSrcContent));
				}
			}
		}
		iTMultiContent_UnlockItem(&self->fBase, pix);
		break;
	case SLIM_MIMEMSGTKN_TYPE_BODY:
		SLIM_ASSERT(pix != slim_pix_nil);
		item = iTMultiContent_LocateItem(&self->fBase, pix);
		if(item->fBody.off < 0){
			SLIM_ASSERT(item->fFlag & SLIM_MIMEMPCONTITEM_FLAG_HEADER_DONE);
			/* beginning of part body */
			item->fFlag |= SLIM_MIMEMPCONTITEM_FLAG_BODY_AVAIL;
			item->fBody.off = off;
		}
		item->fBody.len = (off - item->fBody.off) + in_token->fWhole.len;
		iTMultiContent_UnlocateItem(&self->fBase, pix);
		break;
	case SLIM_MIMEMSGTKN_TYPE_PREAMBLE:
	case SLIM_MIMEMSGTKN_TYPE_EPILOGUE:
		/* do nothing */
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_TKHNDL_E_NOTFOUND;
		break;
	}
	return err;
}

static slim_int
iTMIMEMPContent_ParseMultipart(iTMIMEMPContent *self)
{
	/* NOTE: DO NOT return POLL_BREAK if fContent has been done */

	slim_int err;

	if(!(self->fFlag & SLIM_MIMEMPCONT_FLAG_HEADER_DONE)){
		err = iTMIMEMPContent_ParseSrcContentType(self);
		if(err != SLIM_E_OK){
			if(err == SLIM_E_WOULDBLOCK)
				err = SLIM_POLL_BREAK;
			else
				err = SLIM_POLL_ERROR;
			goto finish;
		}
		self->fFlag |= SLIM_MIMEMPCONT_FLAG_HEADER_DONE;
	}
	
	err = TReader_Parse(&self->fReader, &self->fInput, iTMIMEMPContent_Class(self)->fMaxStayTime);
	switch(err){
	case SLIM_READER_E_EOF:
		err = SLIM_POLL_DONE;
		break;
	case SLIM_READER_E_WOULDBLOCK:
	case SLIM_READER_E_IOSLEEP:
		err = SLIM_POLL_BREAK;
		break;
	case SLIM_READER_E_NOMEM:
	case SLIM_READER_E_GENERIC:
	default:
		err = SLIM_POLL_ERROR;
		break;
	}
	
finish:
	if(err == SLIM_POLL_BREAK && TContent_CheckDone(self->fSrcContent)){
		SLIM_ASSERT(slim_false);
		err = SLIM_POLL_ERROR;
	}
	return err;
}

slim_int
iTMIMEMPContent_WritePartBody(iTMIMEMPContent *self, TMIMEMPContentItem *in_item, TContentSpec inout_spec)
{
	slim_int written_len, read_len, len, enctype, err;
	slim_vhandle msg_vh;
	slim_split_ss buf, msg, ss[2];

	SLIM_ASSERT(in_item->fBody.len >= 0);
	msg.len = in_item->fBody.len - in_item->fNextOff;
	buf.s = TContentSpec_WriteStart(inout_spec, msg.len, &buf.len);
	if(!buf.s){
		TContentSpec_WriteEnd(inout_spec, 0);
		return SLIM_E_NOMEM;
	}

	msg_vh = TContent_Content(self->fSrcContent);
	msg.s = slim_vhandle_lock(msg_vh);
	msg.s += in_item->fBody.off + in_item->fNextOff;
	written_len = 0;
	enctype = TMIMEMPContentItem_Encoding(in_item);
	err = SLIM_E_OK;
	switch(enctype){
	case SLIM_MIMEMPCONTITEM_ENC_BINARY:
		len = SLIM_MIN(msg.len, buf.len);
		slim_memcpy(buf.s, msg.s, len);
		written_len += len;
		in_item->fNextOff += len;
		break;
	case SLIM_MIMEMPCONTITEM_ENC_QP:
	case SLIM_MIMEMPCONTITEM_ENC_BASE64:
		if(!(in_item->fFlag & SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE)){
			ss[0] = msg;
			if(!slim_rsplbefore_char(ss, SLIM_MIME_LF))
				break;
			msg = ss[0];
		}
		while(buf.len > 0 && msg.len > 0){
			if(enctype == SLIM_MIMEMPCONTITEM_ENC_QP)
				read_len = slim_quotedprintable_decode_oneline(msg.s, msg.len, buf.s, &len);
			else
				read_len = slim_base64_decode_oneline(msg.s, msg.len, buf.s, &len);
			if(read_len == 0){
				if(in_item->fFlag & SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE){
					len = SLIM_MIN(msg.len, buf.len);
					slim_memcpy(buf.s, msg.s, len);
					written_len += len;
					in_item->fNextOff = in_item->fBody.len;
				}
				break;
			}
			SLIM_ASSERT(buf.len >= len);
			SLIM_SS_FORWARD(buf.s, buf.len, len);
			written_len += len;

			SLIM_SS_FORWARD(msg.s, msg.len, read_len);
			in_item->fNextOff += read_len;
		}
		break;
	}
	slim_vhandle_unlock(msg_vh);
	TContentSpec_WriteEnd(inout_spec, written_len);
	return err;
}

enum {
	SLIM_MIMEMP_FIARG_BY_URL,
	SLIM_MIMEMP_FIARG_BY_CID,
	SLIM_MIMEMP_FIARG_BY_MIMETYPE
};

struct TMIMEMPContentFindItemArg {
	slim_int fType;
	TURLSchemeInfoClass *fSchemeClass;
	TURLString fURI;
	slim_int fMIMEType;
	slim_int fStartDepth;
};

static slim_int
MIMEMPContent_ForeachFindItem(slim_pix in_pix, TMultiContentItem *in_item, slim_opaque in_arg)
{
	TMIMEMPContentItem *item = (TMIMEMPContentItem *)in_item;
	slim_bool found;
	struct TMIMEMPContentFindItemArg *arg = (struct TMIMEMPContentFindItemArg *)in_arg;
	slim_split_ss item_cid, req_cid;

	if(arg->fType == SLIM_MIMEMP_FIARG_BY_URL){
		if (item->fLocation &&
			URLSchemeInfo_CompareURL(arg->fSchemeClass, item->fLocation, arg->fURI, SLIM_URLSS_CMP_ALL))
			return SLIM_FOREACH_E_BREAK;
		return SLIM_FOREACH_E_CONTINUE;
	}else if(arg->fType == SLIM_MIMEMP_FIARG_BY_MIMETYPE){
		if(item->fDepth == arg->fStartDepth + 1 &&
		   item->fMIMEType == arg->fMIMEType){
			return SLIM_FOREACH_E_BREAK;
		}
		if(item->fDepth <= arg->fStartDepth){
			/* skip rest item */
			arg->fStartDepth = SLIM_INT_MIN;
		}
		return SLIM_FOREACH_E_CONTINUE;
	}

	SLIM_ASSERT(arg->fType == SLIM_MIMEMP_FIARG_BY_CID);
	if(!item->fCID)
		return SLIM_FOREACH_E_CONTINUE;

	SLIM_SPLIT_SS_SET(req_cid, TURLString_Locate(arg->fURI), TURLString_Length(arg->fURI));
	SLIM_ASSERT(slim_ss_iprefix_cs(req_cid.s, req_cid.len, SLIM_T("cid:")));
	SLIM_SS_FORWARD(req_cid.s, req_cid.len, 4);

	SLIM_SPLIT_SS_SET(item_cid, TURLString_Locate(item->fCID), TURLString_Length(item->fCID));
	SLIM_ASSERT(item_cid.len > 2 && item_cid.s[0] == SLIM_C('<') && item_cid.s[item_cid.len - 1] == SLIM_C('>'));
	/* remove < and > */
	SLIM_SS_INC(item_cid.s, item_cid.len);
	item_cid.len--;
	found = slim_ss_streq_ss(req_cid.s, req_cid.len, item_cid.s, item_cid.len);
	TURLString_Unlocate(item->fCID);

	TURLString_Unlocate(arg->fURI);
	if(found)
		return SLIM_FOREACH_E_BREAK;
	return SLIM_FOREACH_E_CONTINUE;
}

static slim_pix
iTMIMEMPContent_FindItemByURL(iTMIMEMPContent *self, slim_pix in_start_pix, TURLString in_url,
							  TURLSchemeInfoClass *in_scheme_class)
{
	struct TMIMEMPContentFindItemArg arg;

	arg.fSchemeClass = in_scheme_class;
	arg.fURI = in_url;
	if(TURLString_IsSameScheme(arg.fURI, SLIM_T("cid:"), 4)){
		arg.fType = SLIM_MIMEMP_FIARG_BY_CID;
	}else{
		arg.fType = SLIM_MIMEMP_FIARG_BY_URL;
	}
	return iTMultiContent_ForeachItem(&self->fBase, in_start_pix, MIMEMPContent_ForeachFindItem, (slim_opaque)&arg);
}

static slim_pix
iTMIMEMPContent_FindItemByMIMEType(iTMIMEMPContent *self, slim_pix in_start_pix, slim_int in_mimetype)
{
	TMIMEMPContentItem *item;
	slim_pix pix;
	struct TMIMEMPContentFindItemArg arg;
	if(in_mimetype < 0)
		return slim_pix_nil;
	arg.fType = SLIM_MIMEMP_FIARG_BY_MIMETYPE;
	arg.fMIMEType = in_mimetype;

	if(in_start_pix){
		item = iTMultiContent_LocateItem(&self->fBase, in_start_pix);
		arg.fStartDepth = item->fDepth;
		pix = iTMultiContent_NextItem(&self->fBase, in_start_pix);
		iTMultiContent_UnlocateItem(&self->fBase, in_start_pix);
	}else{
		arg.fStartDepth = 0;
		pix = slim_pix_nil;
	}

	return iTMultiContent_ForeachItem(&self->fBase, pix, MIMEMPContent_ForeachFindItem, (slim_opaque)&arg);
}

static slim_int
iTMIMEMPContent_NewContentSpecByPix(iTMIMEMPContent *self, slim_pix in_pix, TContentSpec *out_spec)
{
	iTMultiContent *base = &self->fBase;
	TMIMEMPContentItem *item;
	TContentSpec spec;
	slim_int err;

	SLIM_UNINITIALIZE(spec = slim_nil);

	item = iTMultiContent_LockItem(base, in_pix);
	err = SLIM_E_OK;
	if(item->fBase.fContentSpec){
		spec = item->fBase.fContentSpec;
		TContentSpec_Use(spec);
	}else{
		if(item->fFlag & SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE){
			item->fBase.fContentSpec = Content_NewContentSpec(base->fClass->fContentClass, slim_nil);
			if(!item->fBase.fContentSpec){
				err = SLIM_E_NOMEM;
			}else{
				spec = item->fBase.fContentSpec;
				SLIM_ASSERT(item->fLocation);
				if(!item->fLocation){
					/* Ugh!: */
					item->fLocation = URLString_NewUS(TContent_URL(self->fSrcContent));
				}
				TContentSpec_SetURL(spec, URLString_NewUS(item->fLocation));
				TContentSpec_Use(spec);
			}
		}else{
			err = SLIM_E_WOULDBLOCK;
		}
	}
	iTMultiContent_UnlockItem(base, in_pix);

	if(err != SLIM_E_OK)
		return err;

	err = iTMultiContent_UpdateContentSpec(base, spec);
	if(err != SLIM_E_OK && err != SLIM_E_WOULDBLOCK){
		TContentSpec_Disuse(spec);
		return err;
	}
	*out_spec = spec;
	return SLIM_E_OK;
}

#define iTMIMEMPContent_NewPendingItemByIndex(self,i) iTMIMEMPContent_NewPendingItemX((self),(i),SLIM_MIME_UNKNOWN,slim_nil,slim_pix_nil)
#define iTMIMEMPContent_NewPendingItemByMIMEType(self,m,pix) iTMIMEMPContent_NewPendingItemX((self),-1,(m),slim_nil,(pix))
#define iTMIMEMPContent_NewPendingItemByURL(self,url,pix) iTMIMEMPContent_NewPendingItemX((self),-1,SLIM_MIME_UNKNOWN,(url),(pix))

static slim_pix
iTMIMEMPContent_NewPendingItemX(iTMIMEMPContent *self, slim_int in_index, slim_int in_mimetype, TURLString in_url, slim_pix in_start_pix)
{
	slim_int err;
	slim_pix pix;
	TMIMEMPContentPendItem item;

	if((in_index < 0 && in_mimetype < 0 && in_url == slim_nil) ||
	   (in_index >= 0 && in_mimetype >= 0 && in_url)){
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
	}
		
	err = iTMultiContent_NewPendingContentSpec(&self->fBase, slim_nil, &item.fBase.fContentSpec);
	if(err != SLIM_E_OK)
		return slim_pix_nil;

	item.fIndex = in_index;
	item.fMIMEType = in_mimetype;
	if (in_url){
		item.fURL = URLString_NewUS(in_url);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		TContentSpec_SetURL(item.fBase.fContentSpec, item.fURL);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
		URLString_NewUS(in_url);
#else
		item.fURL = URLString_NewUS(in_url);
#endif
#else
		if (item.fURL){
			TContentSpec_SetURL(item.fBase.fContentSpec, item.fURL);
			item.fURL = URLString_NewUS(in_url);
		}
		if(!item.fURL){
			TContentSpec_Disuse(item.fBase.fContentSpec);
			return slim_pix_nil;
		}
#endif
	}else{
		item.fURL = slim_nil;
	}
	item.fStartPix = in_start_pix;

	pix = iTMultiContent_AppendItemX(&self->fBase, &item.fBase, sizeof(item), slim_true);
	if(!pix){
		TContentSpec_Disuse(item.fBase.fContentSpec);
		return slim_pix_nil;
	}

	return pix;
}

slim_int
iTMIMEMPContent_NewContentSpec(iTMultiContent *base, TContentRequest *in_req, TContentSpec *out_spec)
{
	iTMIMEMPContent *self = (iTMIMEMPContent *)base;
	TMIMEMPContentClass *mp_class = iTMIMEMPContent_Class(self);
	TMultiContentItem *item;
	slim_int poll, err;
	slim_pix pix;

	SLIM_LOG_FUNCENTER(TMIMEMPContent, Progress, self->fBase.fHandle, (""));
	poll = TMIMEMPContent_Progress((TMIMEMPContent)self->fBase.fHandle);
	SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));
	if(poll == SLIM_POLL_ERROR)
		return SLIM_E_GENERIC;

	if(!in_req){
		/* opening root content is not supported */
		return SLIM_E_GENERIC;
	}

	if(TContentRequest_By(in_req) == SLIM_CONTENT_BY_USER &&
		!(mp_class->fFlag & SLIM_MIMEMPCONT_FAVOR_INT_CONT)){
		/* use channel */
		return SLIM_E_NOTFOUND;
	}
	pix = iTMIMEMPContent_FindItemByURL(self, slim_pix_nil,
		TContentRequest_URL(in_req), TContentRequest_Class(in_req)->fURLSchemeInfoClass);
	if(pix){
		err = iTMIMEMPContent_NewContentSpecByPix(self, pix, out_spec);
		if(err != SLIM_E_WOULDBLOCK){
			return err;
		}
	}
	
	/* requested item is not yet prepared */
	if(poll & SLIM_POLL_DONEBIT){
		/* never found */
		return SLIM_E_NOTFOUND;
	}

	pix = iTMultiContent_FindPendingItemByURL(base, slim_pix_nil, TContentRequest_URL(in_req));
	if(!pix){
		pix = iTMIMEMPContent_NewPendingItemByURL(self, TContentRequest_URL(in_req), slim_pix_nil);
	}
	if(!pix){
		return SLIM_E_NOMEM;
	}
	item = iTMultiContent_LocateItem(base, pix);
	*out_spec = item->fContentSpec;
	TContentSpec_Use(*out_spec);
	iTMultiContent_UnlocateItem(base, pix);
	return SLIM_E_OK;

}

static slim_bool
iTMIMEMPContent_Init(iTMIMEMPContent *self, TMIMEMPContent in_handle, TMIMEMPContentClass *in_class, TContent in_cont)
{
	if(!iTMultiContent_Init(&self->fBase, (TMultiContent)in_handle, &in_class->fBase))
		return slim_false;
	self->fFlag = SLIM_FLAG_NONE;
	self->fContainerPix = slim_pix_nil;
	self->fSrcContent = TContent_Duplicate(in_cont);
	if(!self->fSrcContent){
		iTMultiContent_Tidy(&self->fBase);
		return slim_false;
	}
	TTokenizer_Init(&self->fTokenizer.fBase, &in_class->fTokenizerClass.fBase);
	TTokenHandler_Initialize(&self->fHandler.fBase, &in_class->fHandlerClass);
	self->fHandler.fContent = slim_nil;
	TReader_Initialize(&self->fReader, &self->fTokenizer.fBase, &self->fHandler.fBase, slim_nil);
	TReaderInput_Initialize(&self->fInput, slim_nil, 0, SLIM_CHARSET_UNKNOWN, slim_false);
	return slim_true;
}

void
iTMIMEMPContent_Tidy(iTMultiContent *base)
{
	iTMIMEMPContent *self = (iTMIMEMPContent *)base;

	TReaderInput_Finalize(&self->fInput);
	TTokenizer_Tidy(&self->fTokenizer.fBase);
	if(self->fSrcContent)
		TContent_Close(self->fSrcContent);
	iTMultiContent_Tidy(base);
}

void
iTMIMEMPContent_TidyItem(iTMultiContent *base, TMultiContentItem *in_item, slim_bool in_pending)
{
	if(!in_pending){
		TMIMEMPContentItem *item = (TMIMEMPContentItem *)in_item;

		if(item->fLocation)
			TURLString_Delete(item->fLocation);
		if(item->fCID)
			TURLString_Delete(item->fCID);
	}else{
		TMIMEMPContentPendItem *item = (TMIMEMPContentPendItem *)in_item;

		if(item->fURL)
			TURLString_Delete(item->fURL);
	}
}

slim_int
iTMIMEMPContent_UpdateContentSpec(iTMultiContent *base, TContentSpec in_spec)
{
	iTMIMEMPContent *self = (iTMIMEMPContent *)base;
	TMIMEMPContentClass *mp_class = iTMIMEMPContent_Class(self);
	TContentClass *contcls;
	TMIMEMPContentItem *item;
	slim_int poll, err, avail_len;
	slim_pix pix, pend_pix;

	if(TContentSpec_IsDone(in_spec)){
		return SLIM_E_OK;
	}

	contcls = TContentSpec_Class(in_spec);

	SLIM_LOG_FUNCENTER(TMIMEMPContent, Progress, self->fBase.fHandle, (""));
	poll = TMIMEMPContent_Progress((TMIMEMPContent)self->fBase.fHandle);
	SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));
	if(poll == SLIM_POLL_ERROR)
		return SLIM_E_GENERIC; /* Ugh!: error code */

	pend_pix = iTMultiContent_FindPendingItemBySpec(base, slim_pix_nil, in_spec);
	if(pend_pix){
		TMIMEMPContentPendItem *pend_item;
		pend_item = iTMultiContent_LocateItem(base, pend_pix);
		if(pend_item->fIndex >= 0){
			pix = iTMultiContent_NthItem(base, pend_item->fIndex);
		}else if(pend_item->fURL){
			pix = iTMIMEMPContent_FindItemByURL(self, pend_item->fStartPix, pend_item->fURL, contcls->fURLSchemeInfoClass);
		}else{
			SLIM_ASSERT(pend_item->fMIMEType >= 0);
			pix = iTMIMEMPContent_FindItemByMIMEType(self, pend_item->fStartPix, pend_item->fMIMEType);
		}
		iTMultiContent_UnlocateItem(base, pend_pix);
		if(pix){
			slim_bool has_location;
			item = iTMultiContent_LockItem(base, pix);
			has_location = (item->fLocation != slim_nil);
			if(has_location){
				TContentSpec_SetURL(in_spec, URLString_NewUS(item->fLocation));
			}
			iTMultiContent_UnlockItem(base, pix);
			if(!has_location){
				pix = slim_pix_nil;
			}
		}

		if(pix){
			iTMultiContent_MovePendingSpec(base, pend_pix, pix);
		}
	}

	pix = iTMultiContent_FindItemBySpec(base, slim_pix_nil, in_spec);
	if(!pix){
		if(poll & SLIM_POLL_DONEBIT){
			/* never found */
			if ((mp_class->fFlag & SLIM_MIMEMPCONT_ALLOW_EXT_CONT) != 0) {
				TContentSpec_SetReopen(in_spec, slim_true);
			}
			return SLIM_E_NOTFOUND;
		}
		return SLIM_E_WOULDBLOCK;
	}

	/* append data to spec */
	err = SLIM_E_OK;

	item = iTMultiContent_LockItem(base, pix);
	avail_len = item->fBody.len - item->fNextOff;
	if((item->fFlag & SLIM_MIMEMPCONTITEM_FLAG_HEADER_DONE) &&
	   TContentSpec_Header(in_spec) == slim_nil){
		slim_vhandle msg_vh;
		slim_char *msg;
		TString header;
		msg_vh = TContent_Content(self->fSrcContent);
		msg = slim_vhandle_lock(msg_vh);
		header = String_NewSS(msg + item->fHeader.off, item->fHeader.len);
		slim_vhandle_unlock(msg_vh);
		if(!header)
			err = SLIM_E_NOMEM;
		else
			TContentSpec_SetHeader(in_spec, header);
	}
	if(err == SLIM_E_OK &&
	   (item->fFlag & SLIM_MIMEMPCONTITEM_FLAG_BODY_AVAIL) &&
	   avail_len > 0){
		if(!TContentSpec_IsWriteOpen(in_spec)){
			TContentSpec_WriteOpen(in_spec, -1);
		}
		err = iTMIMEMPContent_WritePartBody(self, item, in_spec);
		avail_len = (item->fBody.len - item->fNextOff);
		if(!TContentSpec_IsTypeAvail(in_spec))
			TContentSpec_DetermineMIMEType(in_spec);
	}
	if(err == SLIM_E_OK &&
	   (item->fFlag & SLIM_MIMEMPCONTITEM_FLAG_BODY_DONE) &&
	   avail_len <= 0){
		slim_int mimetype;
		SLIM_ASSERT(avail_len == 0);
		if(TContentSpec_IsWriteOpen(in_spec)){
			TContentSpec_WriteClose(in_spec);
		}

		TContentSpec_SetFlag(in_spec, SLIM_CONTENT_DONE, slim_true);
		if(!TContentSpec_IsTypeAvail(in_spec))
			TContentSpec_DetermineMIMEType(in_spec);

		mimetype = TContentSpec_ContentType(in_spec);
		if(TContentSpec_ContentLength(in_spec) <= 0 &&
		   (MIMEInfo_IDIsMultipart(contcls->fMIMEInfoClass, mimetype) ||
		    mimetype == SLIM_MIME_MESSAGE_RFC822)){
			slim_int buf_len;
			/* allocate CoreSpec::fContent */
			TContentSpec_WriteOpen(in_spec, -1);
			TContentSpec_WriteStart(in_spec, 0, &buf_len);
			TContentSpec_WriteEnd(in_spec, 0);
			TContentSpec_WriteClose(in_spec);
		}
	}
	if(err != SLIM_E_OK){
		TContentSpec_WriteClose(in_spec);
		TContentSpec_SetErrorCode(in_spec, err);
	}
	iTMultiContent_UnlockItem(base, pix);

	return err;
}

void
iTMIMEMPContent_Abort(iTMultiContent *ibase)
{
	iTMIMEMPContent *iself;

	iself = (iTMIMEMPContent *)ibase;

	if (iself->fSrcContent != slim_nil) {
		TContent_Abort(iself->fSrcContent);
	}
}

/**
 * Gets information about a multipart content object.
 *
 * @param[in] ibase is a pointer to a base class object of the object.
 * @param[out] out_info is a pointer to TMultiContentInfo.
 *
 * @retval SLIM_E_OK Successful.
 * @retval SLIM_E_NOTFOUND No multipart content.
 */
slim_int
iTMIMEMPContent_GetInfo(iTMultiContent *ibase, TMultiContentInfo *out_info)
{
	iTMIMEMPContent *iself;

	SLIM_ASSERT(out_info != slim_nil);

	iself = (iTMIMEMPContent *)ibase;

	if (iself->fSrcContent == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	out_info->fURL = TContent_URL(iself->fSrcContent);
	out_info->fCertList = TContent_CertList(iself->fSrcContent);

	return SLIM_E_OK;
}

/** public **/

slim_int
TMIMEMPContent_Progress(TMIMEMPContent self)
{
	slim_int poll, flag;
	iTMIMEMPContent *iself;
	slim_vhandle vh;

	flag = TMIMEMPContent_Flag(self);
	if(flag & SLIM_POLL_DONEBIT)
		return SLIM_POLL_FLAG(flag);

	iself = (iTMIMEMPContent *)TMultiContent_Lock(self);

	poll = SLIM_POLL_CONTINUE;
	if(SLIM_POLL_FLAG(flag) == SLIM_POLL_BREAK){
		SLIM_ASSERT(TReaderInput_Length(&iself->fInput) <= TContent_CurrentLength(iself->fSrcContent));
		if(TReaderInput_Length(&iself->fInput) == TContent_CurrentLength(iself->fSrcContent) &&
		   !TContent_CheckDone(iself->fSrcContent)){
			/* no data has been appended */
			poll = SLIM_POLL_BREAK;
		}
	}
	if(poll != SLIM_POLL_BREAK){
		iself->fHandler.fContent = iself;
		vh = TContent_Content(iself->fSrcContent);
		if(vh){
			TReaderInput_Expand(&iself->fInput, slim_vhandle_lock(vh),
				TContent_CurrentLength(iself->fSrcContent), TContent_CheckDone(iself->fSrcContent));
		}
		poll = iTMIMEMPContent_ParseMultipart(iself);
		if(vh)
			slim_vhandle_unlock(vh);
		iself->fHandler.fContent = slim_nil;
		if(SLIM_POLL_FLAG(poll) & SLIM_POLL_DONEBIT){
			iTMIMEMPContent_CloseAllItems(iself, TReaderInput_Length(&iself->fInput));
		}
	}
	iTMIMEMPContent_SetPollFlag(iself, poll);

	TMultiContent_Unlock(self);
	return poll;
}

slim_int
TMIMEMPContent_OpenRootContentByX(TMIMEMPContent self, TContent in_src_cont, slim_int in_index, slim_int in_mimetype, TURLString in_url, TContent *out_cont)
{
	iTMIMEMPContent *iself;
	TContentSpec spec;
	TMIMEMPContentPendItem *pend_item;
	iTContent *icont;
	slim_pix pix, src_pix;
	slim_int index, err;

	SLIM_UNINITIALIZE(spec = slim_nil);
	SLIM_INT_UNINITIALIZE(index);

	if((in_index < 0 && in_mimetype < 0 && in_url == slim_nil) ||
	   (in_index >= 0 && in_mimetype >= 0 && in_url))
		return SLIM_E_INVAL;

	iself = TMultiContent_Lock((TMultiContent)self);
	
	src_pix = iTMultiContent_FindItemBySpec(&iself->fBase, slim_pix_nil, TContent_ContentSpec(in_src_cont));
	if(in_index >= 0){
		if(src_pix)
			index = iTMultiContent_ItemIndex(&iself->fBase, src_pix) + 1;
		else
			index = 0;
		index += in_index;
		pix = iTMultiContent_NthItem(&iself->fBase, index);
	}else if(in_url){
		pix = iTMIMEMPContent_FindItemByURL(iself, src_pix, in_url, iself->fBase.fClass->fContentClass->fURLSchemeInfoClass);
	}else{
		SLIM_ASSERT(in_mimetype >= 0);
		pix = iTMIMEMPContent_FindItemByMIMEType(iself, src_pix, in_mimetype);
	}
	if(pix){
		err = iTMIMEMPContent_NewContentSpecByPix(iself, pix, &spec);
	}else{
		err = SLIM_E_WOULDBLOCK;
	}
	if(err == SLIM_E_WOULDBLOCK){
		if(in_index >= 0){
			pix = iTMIMEMPContent_NewPendingItemByIndex(iself, index);
		}else if(in_url){
			pix = iTMIMEMPContent_NewPendingItemByURL(iself, in_url, src_pix);
		}else{
			pix = iTMIMEMPContent_NewPendingItemByMIMEType(iself, in_mimetype, src_pix);
		}
		if(!pix){
			err = SLIM_E_NOMEM;
		}else{
			pend_item = iTMultiContent_LocateItem(&iself->fBase, pix);
			spec = pend_item->fBase.fContentSpec;
			TContentSpec_SetContentType(pend_item->fBase.fContentSpec, SLIM_MIME_APPLICATION_X_MULTICONT_PEND_ROOT);
			iTMultiContent_UnlocateItem(&iself->fBase, pix);
			TContentSpec_Use(spec);
			err = SLIM_E_OK;
		}
	}

	if(err == SLIM_E_OK){
		*out_cont = Content_New(iself->fBase.fClass->fContentClass, slim_nil);
		if(*out_cont){
			icont = TContent_Locate(*out_cont);
			icont->fRequestFlag = TContent_RequestFlag(in_src_cont);
			TContent_Unlocate(*out_cont);
			if (TContent_Fragment(in_src_cont)) {
				if (!TContent_SetFragmentTS(*out_cont, TContent_Fragment(in_src_cont), TContent_FragmentCharSet(in_src_cont))) {
					TContent_Close(*out_cont);
					TContentSpec_Disuse(spec);
					TMultiContent_Unlock((TMultiContent)self);
					return SLIM_E_NOMEM;
				}
			}
			TContent_SetContentSpec(*out_cont, spec);
			TContent_SetMultiContent(*out_cont, TMultiContent_Copy((TMultiContent)self));
		}else{
			TContentSpec_Disuse(spec);
			err = SLIM_E_NOMEM;
		}
	}
	TMultiContent_Unlock((TMultiContent)self);
	return err;
	
}

TMIMEMPContent
MIMEMPContent_New(TMIMEMPContentClass *in_class, TContent in_cont)
{
	TMIMEMPContent self;
	iTMIMEMPContent *iself;
	TMultiContent mc;
	slim_bool ok;

	mc = TContent_MultiContent(in_cont);
	if(mc && TMultiContent_ClassID(mc) == SLIM_MULTICONT_CLSID_MIMEMP){
		/* must be nested multipart */
		return (TMIMEMPContent)TMultiContent_Copy(mc);
	}

	self = (TMIMEMPContent)MultiContent_New0(sizeof(iTMIMEMPContent));
	if(!self)
		return slim_nil;
	iself = (iTMIMEMPContent *)TMultiContent_Lock((TMultiContent)self);
	ok = iTMIMEMPContent_Init(iself, self, in_class, in_cont);
	TMultiContent_Unlock((TMultiContent)self);
	if(!ok){
		TMultiContent_Delete0((TMultiContent)self);
		return slim_nil;
	}
	return self;
}

void
MIMEMPContent_Initialize(TMIMEMPContentClass *in_class, TContentClass *in_cont_cls, TDataArena *in_arena, TMultiContentChannelClass *in_channelcls)
{
	MultiContent_Initialize(&in_class->fBase, in_cont_cls, in_arena, in_channelcls);
	in_class->fBase.fClassID = SLIM_MULTICONT_CLSID_MIMEMP;
	in_class->fBase.fTidy = iTMIMEMPContent_Tidy;
	in_class->fBase.fNewContentSpec = iTMIMEMPContent_NewContentSpec;
	in_class->fBase.fTidyItem = iTMIMEMPContent_TidyItem;
	in_class->fBase.fUpdateContentSpec = iTMIMEMPContent_UpdateContentSpec;
	in_class->fBase.fAbort = iTMIMEMPContent_Abort;
	in_class->fBase.fGetInfo = iTMIMEMPContent_GetInfo;
	in_class->fFlag = SLIM_FLAG_NONE;
	in_class->fMaxStayTime = SLIM_INT_MAX;
	InetMsgTokenizer_Initialize(&in_class->fTokenizerClass);

	TokenHandler_Initialize(&in_class->fHandlerClass, MIMEMPContent_HandleToken);

	MIMEMPContentReviver_Initialize(&in_class->fReviverClass, in_class);
	in_class->fBase.fReviverClass = &in_class->fReviverClass.fBase;
}

void
MIMEMPContent_Finalize(TMIMEMPContentClass *in_class)
{
	TokenHandler_Finalize(&in_class->fHandlerClass);
	InetMsgTokenizer_Finalize(&in_class->fTokenizerClass);
	MultiContent_Finalize(&in_class->fBase);
	MIMEMPContentReviver_Finalize(&in_class->fReviverClass);
}
