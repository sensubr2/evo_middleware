/*
	slim_svg_depot.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/private/www/ml/svg/svgdepot.h>

#ifdef  SLIM_CONFIG_USE_SVG

/* TLinearArray */

slim_bool
TLinearArray_InitAsString(TLinearArray* self)
{
	slim_bool ok;
	slim_char ch;

	ch = '\0';

	ok = TLinearArray_Initialize(self, sizeof(slim_char));
	if (!ok) { return slim_false; }

	ok = TLinearArray_Append(self, &ch);
	if (!ok) { 
		TLinearArray_Finalize(self);
		return slim_false; 
	}

	return slim_true;
}

static slim_bool
TSVGResourceDepot_NotifyRequestDone(TSVGResourceDepot *self, slim_pix in_pix)
{
	TSVGInclItem* item;
	slim_bool ok;

	ok = slim_true;
	item = TTree_LockItem(self->fAllocator, in_pix);
	if (item->fContext) {
		if (!item->fRequestResponded) {
			item->fRequestResponded = slim_true;
			ok = TSVGResourceDepot_PostNotify(self, SLIM_SVG_DEPOT_NOTIFY_REQUEST_DONE, in_pix);
			SLIM_SVG_TRACE_IF(!ok);
		}
	}
	TTree_UnlockItem(self->fAllocator, in_pix);
	return ok;
}

/* ContentError */
static slim_int
TSVGResourceDepot_PostContentError(TSVGResourceDepot *self, slim_pix in_idx, TSVGContentError *in_error)
{
	slim_bool ok;

	ok = TSVGResourceDepot_NotifyRequestDone(self, in_idx);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	ok = TSVGMessageQueue_Post_NotifyContentError(self->fQueue, slim_svg_index_content(in_idx), in_error);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	ok = TSVGResourceDepot_PostNotify(self, SLIM_SVG_DEPOT_NOTIFY_INVALID_SOURCE, in_idx);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
TSVGResourceDepot_PostContentErrorByType(TSVGResourceDepot *self, slim_pix in_idx, slim_int in_type)
{
	slim_int err;
	TSVGContentError ce;

	TSVGContentError_Init(&ce);
	TSVGContentError_SetError(&ce, in_type);
	err = TSVGResourceDepot_PostContentError(self, in_idx, &ce);
	TSVGContentError_Tidy(&ce);
	return err;
}

/*
 * @param inout_ss: input substring to convert, output substring left not converted.
 *
 */
slim_int
TLinearArray_AppendConvertedOne(TLinearArray* self, slim_int in_to, slim_int in_from, slim_split_ss* inout_ss)
{
	slim_bool ret;
	slim_int len_cur, len_req, len_wtn;
	slim_char* buf;
	slim_split_ss cc_ss;

	SLIM_ASSERT(sizeof(slim_char) == TLinearArray_ItemSize(self));

	len_req = CharSet_Convert(slim_nil, inout_ss, in_to, in_from);
	len_cur = TLinearArray_Length(self);
	ret     = TLinearArray_SetLength(self, len_cur+len_req); /* keep buffer */
	if (!ret) {
		return SLIM_E_NOMEM;
	}

	buf  = TLinearArray_LockBuffer(self);
	SLIM_ASSERT(1 <= len_cur); /* even an empty string has a terminator */
	buf += (len_cur-1); /* -1 for overwrite terminator */
	cc_ss = *inout_ss;
	len_wtn = CharSet_Convert(buf, &cc_ss, in_to, in_from);
	SLIM_ASSERT(0       <= len_wtn);
	SLIM_ASSERT(len_wtn <= len_req);
	buf[len_wtn] = SLIM_C('\0');
	TLinearArray_UnlockBuffer(self);

	ret = TLinearArray_SetLength(self, len_cur + len_wtn); /* adjust buffer */
	if (!ret) {
		return SLIM_E_NOMEM;
	}

	SLIM_SS_FORWARD(inout_ss->s, inout_ss->len, cc_ss.len);

	return SLIM_E_OK;
}

#define SLIM_SVG_CONVERT_CHUNK_SIZE (1024) /* just a feeling ... */

slim_int
TLinearArray_AppendConverted(TLinearArray* self, slim_int in_to, slim_int in_from, slim_split_ss* inout_ss)
{
	slim_int err;
	slim_int fwd;
	slim_split_ss ss;

	do {
		SLIM_SPLIT_SS_SET(ss, inout_ss->s, SLIM_MIN(inout_ss->len, SLIM_SVG_CONVERT_CHUNK_SIZE));
		err = TLinearArray_AppendConvertedOne(self, in_to, in_from, &ss);
		if (SLIM_E_OK != err) {
			return err;
		}

		fwd = ss.s - inout_ss->s;
		SLIM_SS_FORWARD(inout_ss->s, inout_ss->len, fwd);
	} while (0 < fwd && 0 < inout_ss->len);

	return SLIM_E_OK;
}


/* ErrorHandler */
static slim_int
slim_svg_sax_handle_exception(TXMLErrorHandler *self, TSAXParseException *in_e)
{
	slim_bool ok;

	TSVGDocumentBuilder *builder = (TSVGDocumentBuilder *) TXMLErrorHandler_GetUserData(self);
	TString e_id = TSAXParseException_GetExceptionID(in_e);

#ifdef SLIM_CONFIG_DEBUG
	slim_char *str = TString_Locate(e_id);
	SLIM_DP(("ParseException: %s at %d, %d", str, TSAXParseException_GetLineNumber(in_e), TSAXParseException_GetColumnNumber(in_e)));
	TString_Unlocate(e_id);
#endif

	if (builder->fError) {
		ok = TSVGContentError_SetSAXError(builder->fError, e_id, TSAXParseException_GetLineNumber(in_e), TSAXParseException_GetColumnNumber(in_e));
		if (!ok)
			return SLIM_TKHNDL_E_NOMEM;
	}

	return SLIM_TKHNDL_E_OK;
}

static slim_int
TXMLErrorHandler_Default_Error(TXMLErrorHandler *self, TSAXParseException *in_e)
{
	TSVGDocumentBuilder *builder;

	if (in_e) {
		return slim_svg_sax_handle_exception(self, in_e);
	} else {
		builder = (TSVGDocumentBuilder *) TXMLErrorHandler_GetUserData(self);
		if (builder->fError) {
			TSVGContentError_SetError(builder->fError, SLIM_SVG_CONTENT_E_SAX);
		}		
		return SLIM_TKHNDL_E_OK;
	}
}

SLIM_PRIVATE SLIM_ROM slim_char* SLIM_ROM cSlim_LexicalHandler_PropName
= SLIM_T("http://xml.org/sax/properties/lexical-handler");

slim_bool
TSVGDocumentBuilder_InitReader(TSVGDocumentBuilder* self, TSVGResourceDepotClass* in_dcls, TSVGDocument* in_doc, TMessageQueue *fQueue)
{
	slim_bool ok;
	slim_char* name;

	TSVGOutlineBuildCookie_Init(&(self->fCookie), in_doc, &(self->fReader.fBase), &(in_doc->fClass->fMarkupInfo), fQueue);
	XMLOutlineBuilder_InitHandler(&(self->fCntHandler), &(in_dcls->fSVGContentHandlerClass), &(self->fLexHandler), &(in_dcls->fSVGLexicalHandlerClass), &(self->fCookie.fBase));
	
	ok = TTextXMLReader_Init(&(self->fReader), in_dcls->fXMLReaderClass, (slim_opaque)&(self->fCookie));
	if (!ok) {
		XMLOutlineBuilder_TidyHandler(&(self->fCntHandler), &(self->fLexHandler));
		TSVGOutlineBuildCookie_Tidy(&(self->fCookie));
		return slim_false;
	}

	TXMLReader_SetContentHandler(&(self->fReader.fBase), &(self->fCntHandler));
	name = (slim_char*)cSlim_LexicalHandler_PropName;
	TXMLReader_SetProperty(&(self->fReader.fBase), name, slim_strlen(name), (slim_opaque)&(self->fLexHandler));

	TXMLReaderInput_Initialize(&(self->fReaderInput), slim_nil, 0, SLIM_CHARSET_UNCERTAIN, slim_false);

	TXMLErrorHandler_Init(&self->fErrorHandler, &in_dcls->fSVGErrorHandlerClass, (slim_opaque) self);
	TXMLReader_SetErrorHandler(&self->fReader.fBase, &self->fErrorHandler);

	return slim_true;
}

static void
TSVGDocumentBuilder_TidyReader(TSVGDocumentBuilder* self)
{
	TXMLReaderInput_Finalize(&(self->fReaderInput));
	TXMLReader_Tidy(&(self->fReader.fBase));
	TXMLErrorHandler_Tidy(&self->fErrorHandler);
	XMLOutlineBuilder_TidyHandler(&(self->fCntHandler), &(self->fLexHandler));
	TSVGOutlineBuildCookie_Tidy(&(self->fCookie));
}

slim_bool
TSVGDocumentBuilder_Init(TSVGDocumentBuilder* self, TSVGResourceDepotClass* in_cls, TSVGDocument* in_doc, TMessageQueue *fQueue)
{
	slim_bool ok;

	self->fLangset     = TSVGPrefSet_Langset(in_cls->fPref);
	self->fTextCharset = TSVGPrefSet_Charset(in_cls->fPref);
	self->fSourceReadLength = 0;
	self->fError = slim_nil;

	ok = TLinearArray_InitAsString(&(self->fText));
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	ok = TSVGDocumentBuilder_InitReader(self, in_cls, in_doc, fQueue);
	if (!ok) {
		SLIM_SVG_TRACE();
		TLinearArray_Finalize(&(self->fText));
		return slim_false;
	}

	return slim_true;
}

void
TSVGDocumentBuilder_Tidy(TSVGDocumentBuilder* self)
{
	TSVGDocumentBuilder_TidyReader(self);
	TLinearArray_Finalize(&(self->fText));
}

void
TSVGDocumentBuilder_Abort(TSVGDocumentBuilder *self)
{
	TPageOutline *po = TSVGDocument_Outline(self->fCookie.fDocument);
	TPageOutline_SetReadable(po, TPageOutline_Root(po), SLIM_UP);
}


slim_int
TSVGDocumentBuilder_AppendConverted(TSVGDocumentBuilder* self, TContentSourceInfo* in_src_ck)
{
	slim_int err;
	slim_split_ss ss;
	slim_char* read_head;

	/* convert after charset determined */
	SLIM_ASSERT(self->fSourceReadLength <= in_src_ck->fLen);
	
	if (self->fSourceReadLength == in_src_ck->fLen) {
		return SLIM_E_OK; /* there are no string to convert */
	}

	ss.s   = in_src_ck->fHead;
	ss.len = in_src_ck->fLen;
	SLIM_SS_FORWARD(ss.s, ss.len, self->fSourceReadLength);
	read_head = ss.s;
	err   = TLinearArray_AppendConverted(&(self->fText), self->fTextCharset, in_src_ck->fCharset, &ss);
	if (SLIM_E_OK != err) { return err; }

	SLIM_ASSERT(read_head <= ss.s);
	self->fSourceReadLength += (ss.s - read_head);
	
	return SLIM_E_OK;
}


slim_int
TSVGDocumentBuilder_ParseProgress(TSVGDocumentBuilder* self, TStayCookie* in_stay, TContentSourceInfo* in_src_ck)
{
	slim_int err;
	slim_bool eof;
	slim_char* s;
	slim_int   len;

	s   = TLinearArray_LockBuffer(&(self->fText));
	len = TLinearArray_Length(&(self->fText));
	eof = (SLIM_CONTSRC_STATE_DONE == in_src_ck->fState || SLIM_CONTSRC_STATE_ERROR == in_src_ck->fState);

	TXMLReaderInput_SetEncoding(&(self->fReaderInput), self->fTextCharset);
	TXMLReaderInput_MarkupUpdate(&(self->fReaderInput), s, len, eof);
	err = TXMLReader_Parse(&(self->fReader.fBase), &(self->fReaderInput), TStayCookie_TimeLeft(in_stay));
	TLinearArray_UnlockBuffer(&(self->fText));

	switch (err) {
	case SLIM_XMLREADER_E_EOF:
		/* TODO: handle non-terminated case */
		return SLIM_E_OK;
	case SLIM_XMLREADER_E_OK:
		/* 
		 * TXMLReader_Parse() never returns SLIM_XMLREADER_E_OK,
		 *  surprisingly! 
		 */
		SLIM_SVG_TRACE();
		return SLIM_E_OK;
	case SLIM_XMLREADER_E_WOULDBLOCK:
		if (eof) {
			return SLIM_E_WOULDBLOCK;
		} else {
			return SLIM_E_IOSLEEP;
		}
	case SLIM_XMLREADER_E_PARSE:
		SLIM_SVG_TRACE();
		TSVGDocumentBuilder_Abort(self);
		err = TSVGDocument_PostContentErrorType(self->fCookie.fDocument, self->fCookie.fQueue, SLIM_SVG_CONTENT_E_SAX);
		if (SLIM_E_OK != err) {
			SLIM_ASSERT(SLIM_E_NOMEM == err);
			SLIM_SVG_TRACE();
			return err;
		}
		return SLIM_E_INVAL;
	default:
		SLIM_SVG_TRACE();
		TSVGDocumentBuilder_Abort(self);
		return SLIM_E_INVAL;
	}

}

slim_bool
TSVGDocumentHolder_Init(TSVGDocumentHolder* self, TSVGDocumentClass* in_dcls, slim_pix in_idx, TSVGSwitchInfo *in_switch)
{
	slim_bool ret;

	self->fIndex = in_idx;
	self->fState = SLIM_SVG_DOCHOLDER_STATE_CREATED;

	ret = TSVGDocument_Initialize(in_dcls, &(self->fDocument), in_idx, in_switch);
	if (!ret) {
		return slim_false;
	}

	return slim_true;
}

void
TSVGDocumentHolder_Tidy(TSVGDocumentHolder* self)
{
	if (SLIM_SVG_DOCHOLDER_STATE_PARSING == self->fState) {
		TSVGDocumentBuilder_Tidy(&(self->fBuilder));
	}

	TSVGDocument_Finalize(&(self->fDocument));
}


slim_int
TSVGDocumentHolder_Progress(TSVGDocumentHolder* self, TSVGResourceDepot* in_depot, TStayCookie* in_stay, TContentSource in_src)
{
	TContentSourceInfo info;
	slim_bool ok;
	slim_int  err;
	TSVGContentError error;
	TRequestURLContext req_ctx;

	TSVGContentError_Init(&error);

	TContentSource_StartRead(in_src, &info);

	do {
		err = SLIM_E_OK;
		switch (self->fState) {
		case SLIM_SVG_DOCHOLDER_STATE_CREATED:
			ok = TSVGResourceDepot_PostNotify(in_depot, SLIM_SVG_DEPOT_NOTIFY_DOCUMENT_CREATED, TSVGDocument_Index(&self->fDocument));
			if (!ok) {
				SLIM_SVG_TRACE();
				err = SLIM_E_NOMEM;
				goto created_err_exit;
			}
			
			if (SLIM_CHARSET_UNCERTAIN != info.fCharset) {
				TSVGDocument_SetCharset(&(self->fDocument), info.fCharset, TSVGPrefSet_Charset(in_depot->fClass->fPref));
			} else {
				TSVGDocument_SetCharset(&(self->fDocument), SLIM_CHARSET_UTF_8, TSVGPrefSet_Charset(in_depot->fClass->fPref));
			}

			ok = TSVGDocumentBuilder_Init(&(self->fBuilder), in_depot->fClass, &(self->fDocument), in_depot->fQueue);
			if (!ok) {
				err = SLIM_E_NOMEM;
				goto created_err_exit;
			}

			self->fState = SLIM_SVG_DOCHOLDER_STATE_PARSING;
			err         = SLIM_E_WOULDBLOCK; /* yield ? */
			break;

		created_err_exit:
			self->fState = SLIM_SVG_DOCHOLDER_STATE_DONE;
		    break;

		case SLIM_SVG_DOCHOLDER_STATE_PARSING:
			err = TSVGDocumentBuilder_AppendConverted(&(self->fBuilder), &info);
			if (SLIM_E_OK != err) {
				SLIM_ASSERT(SLIM_E_NOMEM == err);
				TSVGDocumentBuilder_Tidy(&(self->fBuilder));
				self->fState = SLIM_SVG_DOCHOLDER_STATE_DONE;
				goto finish; 
			}

			TSVGDocumentBuilder_SetContentError(&(self->fBuilder), &error);
			err = TSVGDocumentBuilder_ParseProgress(&(self->fBuilder), in_stay, &info);
			switch (err) {
			case SLIM_E_WOULDBLOCK:
			case SLIM_E_IOSLEEP:
				break;
			case SLIM_E_NOMEM:
				TSVGDocumentBuilder_Tidy(&(self->fBuilder));
				self->fState = SLIM_SVG_DOCHOLDER_STATE_DONE;
				goto finish; 
			case SLIM_E_OK:
				TSVGDocumentBuilder_Tidy(&(self->fBuilder));
				self->fState = SLIM_SVG_DOCHOLDER_STATE_DONE;
				/* notify to application */
				req_ctx = TSVGResourceDepot_Context(in_depot, self->fIndex);
				ok = TSVGMessageQueue_Post_NotifyDocParsed(in_depot->fQueue, RequestURLContext_Handle(req_ctx));
				if (!ok) {
					SLIM_SVG_TRACE();
					err = SLIM_E_NOMEM;
					TSVGDocumentBuilder_Tidy(&(self->fBuilder));
					goto finish; 
				}
				break;
			default:
				err = SLIM_E_OK;
				TSVGDocumentBuilder_Tidy(&(self->fBuilder));
				self->fState = SLIM_SVG_DOCHOLDER_STATE_DONE;
				break;
			}

			break;
		case SLIM_SVG_DOCHOLDER_STATE_DONE:
			err = SLIM_E_OK;
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			break;
		}

	} while (SLIM_E_WOULDBLOCK == err && TStayCookie_IsStayable(in_stay));
	
 finish:
	TContentSource_EndRead(in_src, &info);

	if (!TSVGContentError_IsOK(&error)) {
		err = TSVGResourceDepot_PostContentError(in_depot, self->fIndex, &error);
		TSVGDocument_SetError(&(self->fDocument), slim_true);
	}

	TSVGContentError_Tidy(&error);

	return err;
}


slim_bool
TSVGImageHolder_Init(TSVGImageHolder* self, TSVGImageClass* in_icls, TImageDecoderClassPool* in_pool, slim_pix in_idx, slim_int in_mime_type)
{
	slim_int err;

	err = TSVGImage_Initialize(&self->fSVGImage, in_icls, in_idx);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	self->fImageDecoderClass = ImageDecoder_PoolFindClass(in_pool, in_mime_type);
	if (!self->fImageDecoderClass) {
		SLIM_SVG_TRACE();
		TSVGImage_Finalize(&self->fSVGImage);
		return slim_false;
	}

	self->fIndex = in_idx;
	self->fState = SLIM_SVG_IMGHOLDER_STATE_CREATED;
	self->fCurFrame = -1;
	self->fDecodedLoop = 0;
	self->fImageDecoder = slim_nil;
	self->fNextFrameExpire = SLIM_INT_MAX;

	return slim_true;
}

void
TSVGImageHolder_Tidy(TSVGImageHolder* self)
{
	switch (self->fState) {
	case SLIM_SVG_IMGHOLDER_STATE_CREATED:
	case SLIM_SVG_IMGHOLDER_STATE_PREPARE_DECODING:
		break;

	case SLIM_SVG_IMGHOLDER_STATE_DECODING:
	case SLIM_SVG_IMGHOLDER_STATE_DELAY:
		SLIM_ASSERT(self->fImageDecoder);
		TImageDecoder_Delete(self->fImageDecoder);
		self->fImageDecoder = slim_nil; /* for safe */
		break;
	case SLIM_SVG_IMGHOLDER_STATE_DONE:
	case SLIM_SVG_IMGHOLDER_STATE_ERROR:
		break;
	}
	
	TSVGImage_Finalize(&self->fSVGImage);
}

static slim_bool
TSVGImageHolder_IsDecoded(TSVGImageHolder* self)
{
	slim_int loop = TWWWImage_Loops(self->fSVGImage.fWWWImage);
	switch  (loop) {
	case -2:					/* no animation */
	case -1:					/* uncertain */
		return self->fDecodedLoop > 0;
	case 0:						/* infinite animation */
		return slim_false;
	default:
		return self->fDecodedLoop == loop;
	}
}

static slim_bool
TSVGImageHolder_IsFrameDecoded(TSVGImageHolder* self, slim_int in_frame)
{
	slim_int frames;
	TWWWPixelMap *pixmap;
	slim_bool decoded;

	frames = TWWWImage_Frames(self->fSVGImage.fWWWImage);
	if (in_frame >= frames)
		return slim_false;
	
	pixmap = TWWWImage_LockPixelMap(self->fSVGImage.fWWWImage, in_frame);
	decoded = pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED;
	TWWWImage_UnlockPixelMap(self->fSVGImage.fWWWImage, in_frame);
	return decoded;
}

slim_int
TSVGImageHolder_Progress(TSVGImageHolder* self, TSVGResourceDepot* in_depot, TStayCookie* in_stay, TContentSource in_src)
{
	slim_int err;
	
	do {
		switch (self->fState) {
		case SLIM_SVG_IMGHOLDER_STATE_CREATED:
			self->fNextFrameExpire = in_depot->fCurrent;
			self->fState = SLIM_SVG_IMGHOLDER_STATE_PREPARE_DECODING;
			err = SLIM_E_WOULDBLOCK;
			break;
		case SLIM_SVG_IMGHOLDER_STATE_PREPARE_DECODING: {
			self->fImageDecoder = ImageDecoder_New(self->fImageDecoderClass);
			if (!self->fImageDecoder) {
				self->fNextFrameExpire = SLIM_INT_MAX;
				self->fState = SLIM_SVG_IMGHOLDER_STATE_ERROR;
				err = SLIM_E_NOMEM;
				break;
			}
			self->fState = SLIM_SVG_IMGHOLDER_STATE_DECODING;
			err = SLIM_E_WOULDBLOCK;
			break;
		}
		case SLIM_SVG_IMGHOLDER_STATE_DECODING: {
			TContentSourceInfo src;
			slim_bool ok;
			slim_int poll;
			slim_int whole_len;
			slim_bool eof = slim_false;
			slim_int decode_frame;
			
			decode_frame = self->fCurFrame + 1;
			if (0 < self->fDecodedLoop && TWWWImage_Frames(self->fSVGImage.fWWWImage) == decode_frame)
				decode_frame = 0;

			if (TSVGImageHolder_IsFrameDecoded(self, decode_frame)) {
				poll = SLIM_DECODER_SIGFRAMEBITS;
				if (TWWWImage_Frames(self->fSVGImage.fWWWImage) == decode_frame + 1)
					poll |= SLIM_POLL_DONE;
			} else {
				TContentSource_StartRead(in_src, &src);

				eof = (SLIM_CONTSRC_STATE_DONE == src.fState || SLIM_CONTSRC_STATE_ERROR == src.fState);
				whole_len = eof ? src.fLen : -1;

				poll = TImageDecoder_Progress(self->fImageDecoder, self->fSVGImage.fWWWImage, src.fHead, src.fLen, whole_len, -1, -1);
				TContentSource_EndRead(in_src, &src);
			}
			/* Tidy the frame [self->fCurFrame - 1]  */
			if (poll & SLIM_DECODER_SIGFRAMEBITS) {
				slim_int tidy_frame = self->fCurFrame - 1;
				if (tidy_frame >= 0 && tidy_frame != decode_frame)
					TImageDecoder_TidyFrame(self->fImageDecoder, self->fSVGImage.fWWWImage, tidy_frame);
			}

			if (SLIM_POLL_DONE == SLIM_POLL_FLAG(poll)) {
				slim_int loop = TWWWImage_Loops(self->fSVGImage.fWWWImage);
				if (0 == loop)
					self->fDecodedLoop = 1;
				else
					self->fDecodedLoop ++;

				if (!TSVGImageHolder_IsDecoded(self)) {
					TImageDecoder_Delete(self->fImageDecoder);
					self->fImageDecoder = ImageDecoder_New(self->fImageDecoderClass);
					if (!self->fImageDecoder) {
						SLIM_SVG_TRACE();
						self->fNextFrameExpire = SLIM_INT_MAX;
						self->fState = SLIM_SVG_IMGHOLDER_STATE_ERROR;
						err = SLIM_E_NOMEM;
						break;
					}
				} else {
					ok = TWWWImage_Optimize(self->fSVGImage.fWWWImage);
					if (!ok) {
						SLIM_SVG_TRACE();
						poll |= SLIM_POLL_ERROR;
					}
				}
			}

			if (SLIM_POLL_ERROR == SLIM_POLL_FLAG(poll)) {
				SLIM_SVG_TRACE();
				TImageDecoder_Delete(self->fImageDecoder);
				self->fImageDecoder = slim_nil; /* for safe */
				self->fNextFrameExpire = SLIM_INT_MAX;
				self->fState = SLIM_SVG_IMGHOLDER_STATE_ERROR;
				err = SLIM_E_INVAL;
			} else if (poll & SLIM_DECODER_SIGFRAMEBITS) {
				self->fState = SLIM_SVG_IMGHOLDER_STATE_DELAY;
				err = SLIM_E_WOULDBLOCK;
			} else if (SLIM_POLL_DONE == SLIM_POLL_FLAG(poll)) {
				if (!TSVGImageHolder_IsDecoded(self)) {
					self->fState = SLIM_SVG_IMGHOLDER_STATE_DECODING;
					err = SLIM_E_WOULDBLOCK;
				} else {
					TImageDecoder_Delete(self->fImageDecoder);
					self->fImageDecoder = slim_nil; /* for safe */
					self->fNextFrameExpire = SLIM_INT_MAX;
					self->fState = SLIM_SVG_IMGHOLDER_STATE_DONE;
					err = SLIM_E_OK;
				}
			} else {
				err = eof ? SLIM_E_WOULDBLOCK : SLIM_E_IOSLEEP;
			}
			break;
		}
		case SLIM_SVG_IMGHOLDER_STATE_DELAY: {
			TWWWPixelMap *pixmap;
			slim_int delay;
			slim_bool ok;
			slim_int sleep = self->fNextFrameExpire - in_depot->fCurrent;

			if (0 >= sleep) {
				iTWWWImage *iimage;

				iimage = TWWWImage_Lock(self->fSVGImage.fWWWImage);

				self->fCurFrame ++;
				if (self->fCurFrame == iimage->fFrames)
					self->fCurFrame = 0;
				iimage->fCurFrame = self->fCurFrame;
				TWWWImage_Unlock(self->fSVGImage.fWWWImage);

				pixmap = TWWWImage_LockPixelMap(self->fSVGImage.fWWWImage, self->fCurFrame);
				delay = pixmap->fDelayTime;
				TWWWImage_UnlockPixelMap(self->fSVGImage.fWWWImage, self->fCurFrame);
				if (-1 == delay)
					self->fNextFrameExpire = SLIM_INT_MAX;
				else
					self->fNextFrameExpire += delay;

				ok = TSVGResourceDepot_PostNotify(in_depot, SLIM_SVG_DEPOT_NOTIFY_IMAGE_DECODED, self->fIndex);
				if (!ok) {
					SLIM_SVG_TRACE();
					TImageDecoder_Delete(self->fImageDecoder);
					self->fImageDecoder = slim_nil; /* for safe */
					self->fNextFrameExpire = SLIM_INT_MAX;
					self->fState = SLIM_SVG_IMGHOLDER_STATE_ERROR;
					err = SLIM_E_NOMEM;
					break;
				}

				if (TSVGImageHolder_IsDecoded(self)) {
					TImageDecoder_Delete(self->fImageDecoder);
					self->fImageDecoder = slim_nil; /* for safe */
					self->fNextFrameExpire = SLIM_INT_MAX;
					self->fState = SLIM_SVG_IMGHOLDER_STATE_DONE;
					err = SLIM_E_OK;
				} else {
					self->fState = SLIM_SVG_IMGHOLDER_STATE_DECODING;
					err = SLIM_E_WOULDBLOCK;
				}
			} else {
				err = SLIM_E_OK;
			}
			break;
		}
		case SLIM_SVG_IMGHOLDER_STATE_DONE:
		case SLIM_SVG_IMGHOLDER_STATE_ERROR:
			err = SLIM_E_OK;
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			break;
		}
	} while (SLIM_E_WOULDBLOCK == err && TStayCookie_IsStayable(in_stay));
	
	if (SLIM_E_INVAL == err) {
		err = TSVGResourceDepot_PostContentErrorByType(in_depot, self->fIndex, SLIM_SVG_CONTENT_E_IMAGEDECODE);
	}
	return err;
}

/*
 * TSVGZHolder
 */

slim_bool
TSVGZHolder_Init(TSVGZHolder* self, slim_pix in_idx)
{
	slim_int err;

	self->fIndex = in_idx;
	self->fInputed = 0;
	self->fOutputed = 0;
	self->fState = SLIM_SVG_SVGZHOLDER_STATE_INFLATING;
	self->fInflater = slim_memory_alloc(sizeof(TGZipInflater));
	if (!self->fInflater) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	err = TGZipInflater_Initialize(self->fInflater);
	if (SLIM_E_OK != err) {
		slim_memory_free(self->fInflater);
		return slim_false;
	}

	return slim_true;
}

void
TSVGZHolder_Tidy(TSVGZHolder* self)
{
	if (self->fInflater) {
		TGZipInflater_Finalize(self->fInflater);
		slim_memory_free(self->fInflater);
		self->fInflater = slim_nil;
	}
}

static void
TSVGZHolder_TidyInflater(TSVGZHolder *self)
{
	if (self->fInflater) {
		TGZipInflater_Finalize(self->fInflater);
		slim_memory_free(self->fInflater);
		self->fInflater = slim_nil;
	}
}

slim_int
TSVGZHolder_Progress(TSVGZHolder *self, TSVGResourceDepot *in_depot, TStayCookie *in_stay, TContentSource in_src)
{
	slim_int err;
	iTHandleContentSource *ihcs;

	ihcs = THandleContentSource_Lock(self->fHCntSrc);

	do {
		switch (self->fState) {
		case SLIM_SVG_SVGZHOLDER_STATE_INFLATING: {
			slim_int hsize;
			slim_byte *obuff;
			TContentSourceInfo info;
			TGZipInflaterStream input, output;

			TContentSource_StartRead(in_src, &info);

			hsize = slim_vhandle_size(ihcs->fContent);
			if (hsize - self->fOutputed < 1024) {
				if (!slim_vhandle_realloc(ihcs->fContent, hsize + 1024)) {
					SLIM_SVG_TRACE();
					err = SLIM_E_NOMEM;
					self->fState = SLIM_SVG_SVGZHOLDER_STATE_DONE;
					ihcs->fState = SLIM_CONTSRC_STATE_ERROR;
					ihcs->fLen = 0;
					TSVGZHolder_TidyInflater(self);
					goto inf_err_exit;
				}
			}

			hsize = slim_vhandle_size(ihcs->fContent);
			obuff = slim_vhandle_lock(ihcs->fContent);
			output.fData = obuff + self->fOutputed;
			output.fLen  = hsize - self->fOutputed;
			output.fEOF = slim_false;

			input.fData = info.fHead + self->fInputed;
			input.fLen  = info.fLen - self->fInputed;
			input.fEOF  = (SLIM_CONTSRC_STATE_DONE == info.fState
						   || SLIM_CONTSRC_STATE_ERROR == info.fState);

			err = TGZipInflater_Process(self->fInflater, &input, &output);

			self->fInputed = input.fData - info.fHead;
			self->fOutputed = output.fData - obuff;
			ihcs->fLen = self->fOutputed;

			if (SLIM_CHARSET_UNCERTAIN == ihcs->fCharset) {
				ihcs->fCharset = slim_svg_guess_charset(obuff, ihcs->fLen);
				if (SLIM_CHARSET_UNCERTAIN != ihcs->fCharset)
					ihcs->fState = SLIM_CONTSRC_STATE_EXPANDING;
				if (SLIM_CHARSET_UNKNOWN == ihcs->fCharset)
					ihcs->fCharset = SLIM_CHARSET_UTF_8;
			}

			switch (err) {
			case SLIM_E_IOSLEEP:
				if (0 == output.fLen)
					err = SLIM_E_WOULDBLOCK;
				break;
			default:
				TSVGZHolder_TidyInflater(self);
				self->fState = SLIM_SVG_SVGZHOLDER_STATE_DONE;
				ihcs->fState = SLIM_CONTSRC_STATE_DONE;
				break;
			}
			slim_vhandle_unlock(ihcs->fContent);
		inf_err_exit:
			TContentSource_EndRead(in_src, &info);
			break;
		}
		case SLIM_SVG_SVGZHOLDER_STATE_DONE:
			err = SLIM_E_OK;
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			break;
		}
	} while (SLIM_E_WOULDBLOCK == err && TStayCookie_IsStayable(in_stay));

	THandleContentSource_Unlock(self->fHCntSrc);

	if (SLIM_E_INVAL == err) {
		err = TSVGResourceDepot_PostContentErrorByType(in_depot, self->fIndex, SLIM_SVG_CONTENT_E_GZIP);
	}

	return err;
}

/*
 * TSVGStyleSheetHolder
 */

slim_bool
TSVGStyleSheetHolder_Init(TSVGStyleSheetHolder *self, slim_pix in_idx)
{
	self->fIndex = in_idx;
	self->fState = SLIM_SVG_STYLESHEETHOLDER_STATE_CREATED;

	return slim_true;
}

void
TSVGStyleSheetHolder_Tidy(TSVGStyleSheetHolder *self)
{
	/* do nothing */
}

slim_int
TSVGStyleSheetHolder_Progress(TSVGStyleSheetHolder *self, TSVGResourceDepot *in_depot, TStayCookie *in_stay, TContentSource in_src)
{
	slim_int err;
	TContentSourceInfo info;
	TSVGDocument *doc;
	TContentSource source;
	TFixedString base_url, hold_url;
	TRequestURLContext req_ctx;
	TSVGScope caller;

	TContentSource_StartRead(in_src, &info);

	if (SLIM_CONTSRC_STATE_DONE != info.fState) {
		err = SLIM_E_IOSLEEP;
		goto finish;
	}

	do {
		switch (self->fState) {
		case SLIM_SVG_STYLESHEETHOLDER_STATE_CREATED:
			self->fState = SLIM_SVG_STYLESHEETHOLDER_STATE_PROCESSING;
			err = SLIM_E_WOULDBLOCK;
			break;
		case SLIM_SVG_STYLESHEETHOLDER_STATE_PROCESSING:
			err = SLIM_E_OK;
			req_ctx = TSVGResourceDepot_Context(in_depot, self->fIndex);
			SLIM_ASSERT(req_ctx);
			TRequestURLContext_Caller(req_ctx, &caller);
			doc = SVGDocument_ScopeDocument(&caller);
			SLIM_ASSERT(doc);
			source = TSVGResourceDepot_Source(in_depot, TSVGDocument_Index(doc));
			SLIM_ASSERT(source);

			hold_url = TContentSource_MakeURL(in_src);
			base_url = TContentSource_MakeURL(source);
			if (SLIM_CHARSET_UNCERTAIN != info.fCharset) {
				err = TSVGDocument_RegisterExternalStyleSheetSource(doc, hold_url, base_url, info.fCharset, info.fHead, info.fLen);
			} else {
				err = TSVGDocument_RegisterExternalStyleSheetSource(doc, hold_url, base_url, SLIM_CHARSET_UTF_8, info.fHead, info.fLen);
			}
			TFixedString_Delete(base_url);
			TFixedString_Delete(hold_url);

			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				self->fState = SLIM_SVG_STYLESHEETHOLDER_STATE_ERROR;
				goto finish;
			}
			self->fState = SLIM_SVG_STYLESHEETHOLDER_STATE_DONE;
			break;
		case SLIM_SVG_STYLESHEETHOLDER_STATE_DONE:
		case SLIM_SVG_STYLESHEETHOLDER_STATE_ERROR:
			err = SLIM_E_OK;
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_OK;
			break;
		}
	} while (SLIM_E_WOULDBLOCK == err && TStayCookie_IsStayable(in_stay));

finish:
	TContentSource_EndRead(in_src, &info);

	return err;
}

TSVGDocumentHolder*
TSVGResourceDepot_NewDocument(TSVGResourceDepot* in_depot, slim_pix in_idx)
{
	slim_bool ret;
	TSVGDocumentHolder* self;

	self = TMemQuota_Allocate(&(in_depot->fClass->fDocHolders));
	if (!self) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	ret = TSVGDocumentHolder_Init(self, &(in_depot->fClass->fDocumentClass), in_idx, &(in_depot->fSwitchInfo));
	if (!ret) {
		SLIM_SVG_TRACE();
		TMemQuota_Free(&(in_depot->fClass->fDocHolders), self);
		return slim_nil;
	}

	return self;
}

void
TSVGResourceDepot_DeleteDocument(TSVGResourceDepot* in_depot, TSVGDocumentHolder* self)
{
	TSVGDocumentHolder_Tidy(self);
	TMemQuota_Free(&(in_depot->fClass->fDocHolders), self);
}

TSVGImageHolder*
TSVGResourceDepot_NewImage(TSVGResourceDepot* in_depot, slim_pix in_idx, slim_int in_mime_type)
{
	slim_bool ok;
	TSVGImageHolder* self;

	self = TMemQuota_Allocate(&(in_depot->fClass->fImageHolders));
	if (!self) {
		SLIM_SVG_TRACE();
		return slim_nil;
	}

	ok = TSVGImageHolder_Init(self, &(in_depot->fClass->fImageClass), in_depot->fClass->fImageDecoderClassPool, in_idx, in_mime_type);
	if (!ok) {
		SLIM_SVG_TRACE();
		TMemQuota_Free(&(in_depot->fClass->fImageHolders),self);
		return slim_nil;
	}

	return self;
}

void
TSVGResourceDepot_DeleteImage(TSVGResourceDepot* in_depot, TSVGImageHolder* self)
{
	TSVGImageHolder_Tidy(self);
	TMemQuota_Free(&(in_depot->fClass->fImageHolders), self);
}

TSVGZHolder*
TSVGResourceDepot_NewSVGZ(TSVGResourceDepot* in_depot, slim_pix in_idx)
{
	slim_bool ok;
	TSVGZHolder *self;

	self = TMemQuota_Allocate(&(in_depot->fClass->fSVGZHolders));
	if (!self) {
		return slim_nil;
	}

	ok = TSVGZHolder_Init(self, in_idx);
	if (!ok) {
		TMemQuota_Free(&(in_depot->fClass->fSVGZHolders), self);
		return slim_nil;
	}

	return self;
}

void
TSVGResourceDepot_DeleteSVGZ(TSVGResourceDepot* in_depot, TSVGZHolder *self)
{
	TSVGZHolder_TidyInflater(self);
	TMemQuota_Free(&(in_depot->fClass->fSVGZHolders), self);
}

TSVGStyleSheetHolder*
TSVGResourceDepot_NewStyleSheet(TSVGResourceDepot* in_depot, slim_pix in_idx)
{
	slim_bool ok;
	TSVGStyleSheetHolder* self;

	self = TMemQuota_Allocate(&(in_depot->fClass->fStyleSheetHolders));
	if (!self) {
		SLIM_SVG_TRACE();
		return slim_nil;
	}

	ok = TSVGStyleSheetHolder_Init(self, in_idx);
	if (!ok) {
		SLIM_SVG_TRACE();
		TMemQuota_Free(&(in_depot->fClass->fStyleSheetHolders),self);
		return slim_nil;
	}

	return self;
}

void
TSVGResourceDepot_DeleteStyleSheet(TSVGResourceDepot* in_depot, TSVGStyleSheetHolder* self)
{
	TSVGStyleSheetHolder_Tidy(self);
	TMemQuota_Free(&(in_depot->fClass->fStyleSheetHolders), self);
}

/* TSVGInclItem */

slim_bool
TSVGInclItem_Initialize(TSVGInclItem* self, TSVGResourceDepot* in_depot, TContentSource in_source, TRequestURLContext in_ctx)
{
	self->fState   = SLIM_SVG_INCL_ITEM_STATE_CREATED;
	self->fType    = SLIM_SVG_INCL_ITEM_TYPE_UNCERTAIN;
	self->fRequestResponded = slim_false;
	self->fSource  = in_source;
	self->fContext = in_ctx;
	if (self->fContext) {
		TRequestURLContext_AddRef(self->fContext);
	}

	return slim_true;
}

static slim_int
TSVGInclItem_SetupDocumentHolder(TSVGInclItem* self, TSVGResourceDepot* in_depot, slim_pix in_idx)
{
	SLIM_ASSERT(SLIM_SVG_INCL_ITEM_TYPE_UNCERTAIN == self->fType);

	self->fType = SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT;
	self->fHolder.uDocument = TSVGResourceDepot_NewDocument(in_depot, in_idx);
	if (!self->fHolder.uDocument) {
		self->fType = SLIM_SVG_INCL_ITEM_TYPE_INVALID;
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
TSVGInclItem_SetupImageHolder(TSVGInclItem* self, TSVGResourceDepot* in_depot, slim_pix in_idx, slim_int in_mime_type)
{
	SLIM_ASSERT(SLIM_SVG_INCL_ITEM_TYPE_UNCERTAIN == self->fType);

	self->fType = SLIM_SVG_INCL_ITEM_TYPE_IMAGE;
	self->fHolder.uImage = TSVGResourceDepot_NewImage(in_depot, in_idx, in_mime_type);
	if (!self->fHolder.uImage) {
		self->fType = SLIM_SVG_INCL_ITEM_TYPE_INVALID;
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
TSVGInclItem_SetupGZIPHolder(TSVGInclItem* self, TSVGResourceDepot* in_depot, slim_pix in_idx)
{
	slim_int err;
	slim_pix pix;
	TContentSourceInfo info;
	THandleContentSource src;
	iTHandleContentSource *ihcs;

	SLIM_ASSERT(SLIM_SVG_INCL_ITEM_TYPE_UNCERTAIN == self->fType);
			
	self->fType = SLIM_SVG_INCL_ITEM_TYPE_GZIP;
	self->fHolder.uSVGZ = TSVGResourceDepot_NewSVGZ(in_depot, in_idx);
	if (!self->fHolder.uSVGZ)
		goto gzip_err_exit;
	src = HandleContentSource_New(&in_depot->fClass->fHCntSrcClass);
	if (!src)
		goto gzip_err_exit_1;

	TContentSource_StartRead(self->fSource, &info);
	ihcs = THandleContentSource_Locate(src);
	ihcs->fState = SLIM_CONTSRC_STATE_INSPECTING;
	ihcs->fMimeType = SLIM_MIME_IMAGE_SVG;
	ihcs->fURL = FixedString_NewFS(info.fURL);
	THandleContentSource_Unlocate(src);
	TContentSource_EndRead(self->fSource, &info);

	pix = TSVGResourceDepot_AppendSource(in_depot, self->fContext, (TContentSource) src);
	if (slim_pix_nil == pix)
		goto gzip_err_exit_2;
	
	self->fHolder.uSVGZ->fHCntSrc = src;
	err = SLIM_E_OK;
	return err;

 gzip_err_exit_2:
	TContentSource_Delete((TContentSource) src);
 gzip_err_exit_1:
	TSVGResourceDepot_DeleteSVGZ(in_depot, self->fHolder.uSVGZ);
 gzip_err_exit:
	self->fType = SLIM_SVG_INCL_ITEM_TYPE_INVALID;
	err = SLIM_E_NOMEM;
	
	return err;
}

static slim_int
TSVGInclItem_SetupStyleSheetHolder(TSVGInclItem* self, TSVGResourceDepot* in_depot, slim_pix in_idx, slim_int in_mime_type)
{
	SLIM_ASSERT(SLIM_SVG_INCL_ITEM_TYPE_UNCERTAIN == self->fType);
	
	self->fType = SLIM_SVG_INCL_ITEM_TYPE_STYLESHEET;
	
	self->fHolder.uStyleSheet = TSVGResourceDepot_NewStyleSheet(in_depot, in_idx);
	if (!self->fHolder.uStyleSheet) {
		self->fType = SLIM_SVG_INCL_ITEM_TYPE_INVALID;
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

/*
 *
 */
static slim_bool
slim_svg_has_gzip_header(slim_byte* in_buf, slim_int in_len)
{
	if (in_len < 2) {
		return slim_false;
	}

	return (in_buf[0] ==  31 &&	in_buf[1] == 139);
}

/*
 * @return SLIM_E_OK       : object type is determined. need to parse/decode
 *         SLIM_E_IOSLEEP  : now inspecting. need more evidence
 *
 */
static slim_int
TSVGInclItem_TryCertain(TSVGInclItem* self, TSVGResourceDepot* in_depot, slim_pix in_idx)
{
	slim_int err, parent_type;
	TContentSourceInfo info;

	SLIM_ASSERT(SLIM_SVG_INCL_ITEM_TYPE_UNCERTAIN == self->fType);

	parent_type = TSVGResourceDepot_ItemType(in_depot, TSVGResourceDepot_Parent(in_depot, in_idx));

	TContentSource_StartRead(self->fSource, &info);
	
	switch (info.fState) {
	case SLIM_CONTSRC_STATE_OPENED:
	case SLIM_CONTSRC_STATE_INSPECTING:
		err = SLIM_E_IOSLEEP;
		break;
	case SLIM_CONTSRC_STATE_EXPANDING:
	case SLIM_CONTSRC_STATE_DONE:

		switch (info.fMimeType) {
		case SLIM_MIME_IMAGE_SVG:
			if (SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT != parent_type &&
				SLIM_SVG_INCL_ITEM_TYPE_ROOT     != parent_type) {
				/* parent restriction: 
				 * document should have document or root as its parent 
				 */
				self->fType = SLIM_SVG_INCL_ITEM_TYPE_INVALID;
				err = TSVGResourceDepot_PostContentErrorByType(in_depot, in_idx, SLIM_SVG_CONTENT_E_UNEXPECTED_MIME_TYPE);				
				break;
			}

			/*
			 * svgz may have svg mime-type, so check the header 
			 * to determine the content is compressed or not.
			 */
			if (slim_svg_has_gzip_header(info.fHead, info.fLen)) {
				err = TSVGInclItem_SetupGZIPHolder(self, in_depot, in_idx);
			} else {
				err = TSVGInclItem_SetupDocumentHolder(self, in_depot, in_idx);
			}
			break;
		case SLIM_MIME_IMAGE_PNG:
		case SLIM_MIME_IMAGE_GIF:
		case SLIM_MIME_IMAGE_JPEG:
			if (SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT != parent_type) {
				/*
				 * parent restriction:
				 * image should have documentas its parent
				 */
				self->fType = SLIM_SVG_INCL_ITEM_TYPE_INVALID;
				err = TSVGResourceDepot_PostContentErrorByType(in_depot, in_idx, SLIM_SVG_CONTENT_E_UNEXPECTED_MIME_TYPE);				
				break;
			}

			err = TSVGInclItem_SetupImageHolder(self, in_depot, in_idx, info.fMimeType);
			break;
		case SLIM_MIME_APPLICATION_X_GZIP: 
			if (SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT != parent_type &&
				SLIM_SVG_INCL_ITEM_TYPE_ROOT     != parent_type) {
				/*
				 * parent restriction:
				 * image should have documentas its parent
				 */
				self->fType = SLIM_SVG_INCL_ITEM_TYPE_INVALID;
				err = TSVGResourceDepot_PostContentErrorByType(in_depot, in_idx, SLIM_SVG_CONTENT_E_UNEXPECTED_MIME_TYPE);				
				break;
			}

			err = TSVGInclItem_SetupGZIPHolder(self, in_depot, in_idx);
			break;
		case SLIM_MIME_TEXT_CSS :
			if (SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT != parent_type) {
				self->fType = SLIM_SVG_INCL_ITEM_TYPE_INVALID;
				err = TSVGResourceDepot_PostContentErrorByType(in_depot, in_idx, SLIM_SVG_CONTENT_E_UNEXPECTED_MIME_TYPE);
				break;
			}
			err = TSVGInclItem_SetupStyleSheetHolder(self, in_depot, in_idx, info.fMimeType);
			break;
		default:
			self->fType = SLIM_SVG_INCL_ITEM_TYPE_INVALID;
			err = TSVGResourceDepot_PostContentErrorByType(in_depot, in_idx, SLIM_SVG_CONTENT_E_UNEXPECTED_MIME_TYPE);
			break;
		}
		if ((info.fState == SLIM_CONTSRC_STATE_EXPANDING) && (err == SLIM_E_OK)) {
			err = SLIM_E_IOSLEEP;
		}
		break;
	case SLIM_CONTSRC_STATE_ERROR:
		self->fType = SLIM_SVG_INCL_ITEM_TYPE_INVALID;
		err = TSVGResourceDepot_PostContentErrorByType(in_depot, in_idx, SLIM_SVG_CONTENT_E_INVALID);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		break;
	}

	TContentSource_EndRead(self->fSource, &info);

	return err;
}

slim_int
TSVGInclItem_Progress(TSVGInclItem* self, slim_pix self_pix, TSVGResourceDepot* in_depot, TStayCookie* in_stay)
{
	slim_int local_err, err;

	do {
		err = SLIM_E_OK;
		switch (self->fState) {
		case SLIM_SVG_INCL_ITEM_STATE_CREATED:
			self->fState = SLIM_SVG_INCL_ITEM_STATE_PROCESSING;
			local_err = SLIM_E_WOULDBLOCK;
			break;

		case SLIM_SVG_INCL_ITEM_STATE_PROCESSING:
			if (self->fSource) {
				local_err = TContentSource_Progress(self->fSource);
			} else {
				SLIM_ASSERT(SLIM_SVG_INCL_ITEM_TYPE_ROOT == self->fType);
				local_err = SLIM_E_OK;
			}
			if (!SLIM_SVG_IS_E_SAFE(local_err)) {
				SLIM_SVG_TRACE();
				if (SLIM_E_GENERIC == local_err || SLIM_E_INVAL == local_err) {
					local_err = TSVGResourceDepot_PostContentErrorByType(in_depot, self_pix, SLIM_SVG_CONTENT_E_CONTENTSOURCE);
				}
				self->fState = SLIM_SVG_INCL_ITEM_STATE_ERROR;
			} else if (SLIM_E_OK == local_err) {
				self->fState = SLIM_SVG_INCL_ITEM_STATE_DONE;
			}
			break;

		case SLIM_SVG_INCL_ITEM_STATE_DONE:
			local_err = SLIM_E_OK;
			break;
			
		case SLIM_SVG_INCL_ITEM_STATE_ERROR:
			local_err = SLIM_E_OK;
			break;

		default:
			SLIM_ASSERT(slim_false);
			local_err = SLIM_E_GENERIC;
		}
		if (!SLIM_SVG_IS_E_SAFE(local_err))
			return local_err;
		err = slim_svg_compute_ret(err, local_err);

		switch (self->fType) {
		case SLIM_SVG_INCL_ITEM_TYPE_UNCERTAIN:
			local_err = TSVGInclItem_TryCertain(self, in_depot, self_pix);
			if (SLIM_E_OK == local_err) { 
				local_err = SLIM_SVG_E_YIELD; /* need parsing/decoding */
			}
			break;
		case SLIM_SVG_INCL_ITEM_TYPE_IMAGE:
			local_err = TSVGImageHolder_Progress(self->fHolder.uImage, in_depot, in_stay, self->fSource);
			break;
		case SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT:
			local_err = TSVGDocumentHolder_Progress(self->fHolder.uDocument, in_depot, in_stay, self->fSource);
			break;
		case SLIM_SVG_INCL_ITEM_TYPE_GZIP:
			local_err = TSVGZHolder_Progress(self->fHolder.uSVGZ, in_depot, in_stay, self->fSource);
			break;
		case SLIM_SVG_INCL_ITEM_TYPE_ROOT:
			local_err = SLIM_E_OK;
			break;
		case SLIM_SVG_INCL_ITEM_TYPE_STYLESHEET:
			local_err = TSVGStyleSheetHolder_Progress(self->fHolder.uStyleSheet, in_depot, in_stay, self->fSource);
			break;
		case SLIM_SVG_INCL_ITEM_TYPE_INVALID:
			local_err = SLIM_E_OK;
			if(!TSVGResourceDepot_NotifyRequestDone(in_depot, self_pix))
				local_err = SLIM_E_NOMEM;
			break;
		default:
			SLIM_ASSERT(slim_false);
			local_err = SLIM_E_GENERIC;
			break;
		}
		err = slim_svg_compute_ret(err, local_err);
	} while (SLIM_E_WOULDBLOCK == err && TStayCookie_IsStayable(in_stay));
	return err;
}

slim_int
TSVGInclItem_NextExpire(TSVGInclItem *self)
{
	slim_int nexp = SLIM_INT_MAX;
	switch (self->fType) {
	case SLIM_SVG_INCL_ITEM_TYPE_ROOT:
	case SLIM_SVG_INCL_ITEM_TYPE_UNCERTAIN:
	case SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT:
	case SLIM_SVG_INCL_ITEM_TYPE_INVALID:
	case SLIM_SVG_INCL_ITEM_TYPE_GZIP:
	case SLIM_SVG_INCL_ITEM_TYPE_STYLESHEET:
		break;
	case SLIM_SVG_INCL_ITEM_TYPE_IMAGE:
		nexp = self->fHolder.uImage->fNextFrameExpire;
		break;
	default:
		SLIM_SVG_TRACE();
		SLIM_ASSERT(slim_false);
		break;
	}
	return nexp;
}

void
TSVGInclItem_Finalize(TSVGInclItem* self, TSVGResourceDepot* in_depot)
{

	switch (self->fType) {
	case SLIM_SVG_INCL_ITEM_TYPE_ROOT:
	case SLIM_SVG_INCL_ITEM_TYPE_UNCERTAIN:
	case SLIM_SVG_INCL_ITEM_TYPE_INVALID:
		break;
	case SLIM_SVG_INCL_ITEM_TYPE_IMAGE:
		TSVGResourceDepot_DeleteImage(in_depot, self->fHolder.uImage);
		self->fHolder.uImage = slim_nil;
		break;
	case SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT:
		TSVGResourceDepot_DeleteDocument(in_depot, self->fHolder.uDocument);
		self->fHolder.uDocument = slim_nil;
		break;
	case SLIM_SVG_INCL_ITEM_TYPE_GZIP:
		TSVGResourceDepot_DeleteSVGZ(in_depot, self->fHolder.uSVGZ);
		self->fHolder.uSVGZ = slim_nil;
		break;
	case SLIM_SVG_INCL_ITEM_TYPE_STYLESHEET:
		TSVGResourceDepot_DeleteStyleSheet(in_depot, self->fHolder.uStyleSheet);
		self->fHolder.uStyleSheet = slim_nil;
		break;
	default:
		SLIM_ASSERT(slim_false);
		self->fContext = slim_nil;
		break;
	}

	if (self->fSource) {
		TContentSource_Delete(self->fSource);
		self->fSource = slim_nil; /* for safe */
	}

	if(self->fContext) {
		TRequestURLContext_Release(self->fContext);
		self->fContext = slim_nil; /* for safe */
	}

}

static slim_bool
SVGResourceDepot_Activate(TSVGResourceDepotClass* in_cls)
{
	slim_bool ok;

	/* holder quotas */
	ok = TMemQuota_Initialize(&(in_cls->fDocHolders), sizeof(TSVGDocumentHolder), TSVGPrefSet_DocumentLimit(in_cls->fPref));
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	ok = TMemQuota_Initialize(&(in_cls->fImageHolders), sizeof(TSVGImageHolder), TSVGPrefSet_ImageLimit(in_cls->fPref));
	if (!ok) {
		TMemQuota_Finalize(&(in_cls->fDocHolders));
		SLIM_SVG_TRACE();
		return slim_false;
	}

	ok = TMemQuota_Initialize(&(in_cls->fSVGZHolders), sizeof(TSVGZHolder), TSVGPrefSet_DocumentLimit(in_cls->fPref));
	if (!ok) {
		TMemQuota_Finalize(&(in_cls->fImageHolders));
		TMemQuota_Finalize(&(in_cls->fDocHolders));
		SLIM_SVG_TRACE();
		return slim_false;
	}

	ok = TMemQuota_Initialize(&(in_cls->fStyleSheetHolders), sizeof(TSVGStyleSheetHolder), TSVGPrefSet_DocumentLimit(in_cls->fPref));
	if (!ok) {
		TMemQuota_Finalize(&(in_cls->fSVGZHolders));
		TMemQuota_Finalize(&(in_cls->fImageHolders));
		TMemQuota_Finalize(&(in_cls->fDocHolders));
		SLIM_SVG_TRACE();
		return slim_false;
	}

	in_cls->fActivated = slim_true;

	return slim_true;
}

static void
SVGResourceDepot_Deactivate(TSVGResourceDepotClass* in_cls)
{
	TMemQuota_Finalize(&(in_cls->fSVGZHolders));
	TMemQuota_Finalize(&(in_cls->fImageHolders));
	TMemQuota_Finalize(&(in_cls->fDocHolders));
	TMemQuota_Finalize(&(in_cls->fStyleSheetHolders));
}

slim_bool
SVGResourceDepot_Initialize(TSVGResourceDepotClass* in_cls)
{
	slim_memset(in_cls, 0, sizeof(TSVGResourceDepotClass));
	in_cls->fActivated = slim_false;

	/* sax related */
	SVGOutlineBuilder_Initialize(&(in_cls->fSVGContentHandlerClass), &(in_cls->fSVGLexicalHandlerClass));
	XMLErrorHandler_Initialize(&in_cls->fSVGErrorHandlerClass);
	in_cls->fSVGErrorHandlerClass.fWarning = TXMLErrorHandler_Default_Error;
	in_cls->fSVGErrorHandlerClass.fError = TXMLErrorHandler_Default_Error;
	in_cls->fSVGErrorHandlerClass.fFatalError = TXMLErrorHandler_Default_Error;
	HandleContentSource_Initialize(&in_cls->fHCntSrcClass);

	return slim_true;
}

void
SVGResourceDepot_Finalize(TSVGResourceDepotClass* in_cls)
{

	if (in_cls->fActivated) {
		SVGResourceDepot_Deactivate(in_cls);
	}

	HandleContentSource_Finalize(&in_cls->fHCntSrcClass);
	XMLErrorHandler_Finalize(&in_cls->fSVGErrorHandlerClass);
	SVGOutlineBuilder_Finalize(&(in_cls->fSVGContentHandlerClass), &(in_cls->fSVGLexicalHandlerClass));
	SVGDocument_Finalize(&(in_cls->fDocumentClass));
}

static void
SVGResourceDepot_EmitPref(TSVGResourceDepotClass* in_cls)
{
#ifdef SLIM_CONFIG_DEBUG
	in_cls->fDocumentClass.fDebugVerbose = TSVGPrefSet_DebugVerbose(in_cls->fPref);
#endif
}

void
SVGResourceDepot_SetPref(TSVGResourceDepotClass* in_cls, TSVGPrefSet* in_pref)
{
	in_cls->fPref = in_pref;
	SVGResourceDepot_EmitPref(in_cls);
}

static slim_pix
TSVGResourceDepot_NewRootItem(TSVGResourceDepot* self)
{
	slim_pix  pix;
	TSVGInclItem* item;

	pix = TTree_ZeroNewItem(self->fAllocator, sizeof(TSVGInclItem));
	if (slim_pix_nil == pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TTree_LockItem(self->fAllocator, pix);
	item->fType    = SLIM_SVG_INCL_ITEM_TYPE_ROOT;
	item->fSource  = slim_nil;
	item->fContext = slim_nil;
	TTree_UnlockItem(self->fAllocator, pix);

	return pix;
}

static slim_pix
TSVGResourceDepot_NewItem(TSVGResourceDepot* self, TRequestURLContext in_ctx, TContentSource in_src)
{
	slim_bool ok;
	slim_pix  pix;
	TSVGInclItem* item;

	pix = TTree_ZeroNewItem(self->fAllocator, sizeof(TSVGInclItem));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TTree_LockItem(self->fAllocator, pix);
	ok = TSVGInclItem_Initialize(item, self, in_src, in_ctx);
	TTree_UnlockItem(self->fAllocator, pix);

	if (!ok) {
		TTree_Remove(self->fAllocator, pix);
		return slim_pix_nil;
	}

	return pix;
}


static void
DepotNotifyQueue_TidyItem(TMessageQueue* self, TMessageItem* in_item)
{
	/* do nothing */
}

SLIM_ROM TMessageQueueClass cSlim_SVG_DepotNotifyQueueClass
= { sizeof(TDepotNotifyItem), DepotNotifyQueue_TidyItem };

slim_bool
TSVGResourceDepot_PostNotify(TSVGResourceDepot* self, slim_int in_type, slim_pix in_item)
{
	TDepotNotifyItem item;

	if(!TSVGResourceDepot_NotifyRequestDone(self, in_item)) {
		return slim_false;
	}

	item.fBase.fType = in_type;
	item.fItem = in_item;
	return TMessageQueue_Post(&(self->fNotifyList), &(item.fBase));
}

slim_bool
TSVGResourceDepot_Initialize(TSVGResourceDepotClass* in_cls, TSVGResourceDepot* self, TTree* in_allocator, TMessageQueue* in_queue)
{
	slim_bool ret;
	slim_pix root;

	if (!in_cls->fActivated) {
		ret = SVGResourceDepot_Activate(in_cls);
		if (!ret) {
			return slim_false;
		}
	}

	slim_memset(self, 0, sizeof(TSVGResourceDepot));

	ret = TMessageQueue_Initialize((TMessageQueueClass*)&cSlim_SVG_DepotNotifyQueueClass, &(self->fNotifyList), in_allocator);
	if (!ret) {
		return slim_false;
	}

	self->fClass       = in_cls;
	self->fQueue       = in_queue;
	self->fAllocator   = in_allocator;
	self->fCurrentItem = slim_pix_nil;
	self->fSleeps      = 0;
	self->fAppends     = 0;
	self->fNextExpire  = SLIM_INT_MAX;

	TSVGSwitchInfo_Initialize(&(self->fSwitchInfo));

	root = TSVGResourceDepot_NewRootItem(self);
	if (slim_pix_nil == root)
		goto err_exit;

	self->fRoot = root;

	return slim_true;

 err_exit:
	TMessageQueue_Finalize(&self->fNotifyList);
	return slim_false;
}

void
TSVGResourceDepot_Finalize(TSVGResourceDepot* self)
{
	SLIM_ASSERT(slim_pix_nil != self->fRoot);
	TSVGResourceDepot_DisposeItem(self, self->fRoot);
	TMessageQueue_Finalize(&self->fNotifyList);
	TSVGSwitchInfo_Finalize(&(self->fSwitchInfo));
}

TMessageQueue*
TSVGResourceDepot_NotifyList(TSVGResourceDepot* self)
{
	return &self->fNotifyList;
}

void
TSVGResourceDepot_SetCurrentTick(TSVGResourceDepot* self, slim_int in_curr)
{
	self->fCurrent = in_curr;
}

slim_int
TSVGResourceDepot_Progress(TSVGResourceDepot* self)
{
	slim_int ret;
	TStayCookie stay;
	TTreeTraverse trav;

	SLIM_ASSERT(slim_pix_nil != self->fRoot);

	ret = SLIM_E_OK;
	TStayCookie_Set(&stay, TSVGPrefSet_MaxStayDepot(self->fClass->fPref));

	if (!self->fCurrentItem
		&& 0 == self->fSleeps
		&& 0 == self->fAppends
		&& self->fNextExpire > self->fCurrent)
		return SLIM_E_OK;

	if (!self->fCurrentItem) {
		self->fCurrentItem = self->fRoot;
		self->fCurrentDir  = SLIM_DOWN;
		self->fSleeps = 0;
		self->fAppends = 0;
		self->fNextExpire = SLIM_INT_MAX;
	}

	TTreeTraverse_Initialize(&trav, self->fCurrentItem, self->fCurrentDir);
	TTreeTraverse_Next(&trav, self->fAllocator, &self->fCurrentItem, &self->fCurrentDir);
	for (;;) {
		if (self->fCurrentDir == SLIM_DOWN){
			slim_int nexp = SLIM_INT_MAX;
			do {
				TSVGInclItem* item;
				item = TTree_LockItem(self->fAllocator, self->fCurrentItem);
				ret  = TSVGInclItem_Progress(item, self->fCurrentItem, self, &stay);
				nexp = TSVGInclItem_NextExpire(item);
				TTree_UnlockItem(self->fAllocator, self->fCurrentItem);
			} while (SLIM_SVG_E_YIELD == ret);

			if (SLIM_E_IOSLEEP == ret) {
				ret = SLIM_E_OK;
				self->fSleeps++;
			}

			if (SLIM_E_OK != ret) {
				break;
			}
			self->fNextExpire = SLIM_MIN(self->fNextExpire, nexp);
		}

		if (TTreeTraverse_Visited(&trav, self->fRoot, SLIM_UP)) {
			/* visited whole tree */
			self->fCurrentItem = slim_pix_nil;
			break;
		}

		TTreeTraverse_Next(&trav, self->fAllocator, &self->fCurrentItem, &self->fCurrentDir);

		if (!TStayCookie_IsStayable(&stay)) {
			ret = SLIM_E_WOULDBLOCK;
			break;
		}
	}

	if (SLIM_E_OK == ret) {
		/* OK means end of traverse */
		SLIM_ASSERT(slim_pix_nil == self->fCurrentItem);
		if (0 < self->fSleeps) {
			return SLIM_E_IOSLEEP; 
		} else if (0 < self->fAppends) {
			return SLIM_E_WOULDBLOCK; 
		} else {
			return SLIM_E_OK;
		}
	} else {
		return ret;
	}

}

slim_int
TSVGResourceDepot_SleepTime(TSVGResourceDepot* self)
{
	if (self->fNextExpire == SLIM_INT_MAX)
		return SLIM_INT_MAX;
	else
		return SLIM_MAX(0, self->fNextExpire - self->fCurrent);
}


slim_bool
slim_svg_uri_is_absolute(slim_char* in_s, slim_int in_len)
{
	slim_bool ret;
	TURLSchemeInfo* info;

	slim_split_ss ss[2];
	ss[0].s   = in_s;
	ss[0].len = in_len;

	ret = slim_splafter_delim(ss, SLIM_T(":"));
	if (!ret) { return slim_false; }

	info = URLSchemeInfo_FindSS(ss[1].s, ss[1].len);
	return (slim_nil != info);
}


SLIM_API TFixedString
slim_svg_resolve_url(slim_char* in_base_s, slim_int in_base_len, slim_char* in_rela_s, slim_int in_rela_len)
{
	/* TODO:
	 * - normalize
	 * - skip if rela is already absolute.
	 */
	TString    str;
	TFixedString ret;
	slim_split_ss base, rela;

	base.s   = in_base_s;
	base.len = in_base_len;
	rela.s   = in_rela_s;
	rela.len = in_rela_len;

	if (slim_svg_uri_is_absolute(rela.s, rela.len)) {
		return FixedString_NewSS(rela.s, rela.len);
	}

	/* remove trailing part */
	while(0 < base.len && SLIM_C('/') != base.s[base.len-1]) {
		base.len--;
	}

	/* concatinate */
	str = String_NewSS(base.s, base.len);
	TString_AppendSS(str, rela.s, rela.len);
	ret = FixedString_NewTS(str);
	TString_Delete(str);

	return ret;
}

TFixedString
slim_svg_resolve_url_fs(TFixedString in_base, TFixedString in_rela)
{
	slim_char *base_s, *rela_s;
	TFixedString res_fs;

	base_s = TFixedString_Lock(in_base);
	rela_s = TFixedString_Lock(in_rela);
	res_fs = slim_svg_resolve_url(base_s, TFixedString_Length(in_base), rela_s, TFixedString_Length(in_rela));
	TFixedString_Unlock(in_base);
	TFixedString_Unlock(in_rela);

	return res_fs;
}

void
SVGResourceDepot_TidyItem(TTree* in_tree, slim_pix in_pix, slim_opaque in_arg)
{
	TSVGInclItem* item;
	item = TTree_LockItem(in_tree, in_pix);
	TSVGInclItem_Finalize(item, (TSVGResourceDepot*)in_arg);
	TTree_UnlockItem(in_tree, in_pix);
}

void
TSVGResourceDepot_DisposeItem(TSVGResourceDepot* self, slim_pix in_pix)
{
	TTree_TidyRemove(self->fAllocator, in_pix, SVGResourceDepot_TidyItem, (slim_opaque)self);
}

slim_pix
TSVGResourceDepot_RootDocument(TSVGResourceDepot* self)
{
	slim_pix pix;
	slim_int type;
	TSVGInclItem *item;

	pix = TTree_FirstChild(self->fAllocator, self->fRoot);

	for (; slim_pix_nil != pix; pix = TTree_Next(self->fAllocator, pix)) {
		item = TTree_LockItem(self->fAllocator, pix);
		type = item->fType;
		TTree_UnlockItem(self->fAllocator, pix);
		if (SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT == type)
			break;
	}

	return pix;
}

void
TSVGResourceDepot_Trav(TSVGResourceDepot* self, TTreeTraverse* out_trav)
{
	TTreeTraverse_Initialize(out_trav, self->fRoot, SLIM_DOWN);
}

slim_bool
TSVGResourceDepot_Trav_Next(TSVGResourceDepot* self, TTreeTraverse* out_trav)
{
	slim_pix tmp_pix;
	slim_int tmp_dir;

	TTreeTraverse_Next(out_trav, self->fAllocator, &tmp_pix, &tmp_dir);
	return TTreeTraverse_Visited(out_trav, self->fRoot, SLIM_UP);
}

void 
TSVGResourceDepot_ChainItem(TSVGResourceDepot* self, slim_pix in_parent, slim_pix in_item)
{
	TTree_ChainChildLast(self->fAllocator, in_parent, in_item);
	self->fAppends ++;
}

slim_pix
TSVGResourceDepot_Parent(TSVGResourceDepot* self, slim_pix in_item)
{
	return TTree_Parent(self->fAllocator, in_item);
}

slim_bool
TSVGResourceDepot_IsDescendant(TSVGResourceDepot* self, slim_pix in_parent, slim_pix in_item)
{
	return TTree_IsDescendant(self->fAllocator, in_item, in_parent);
}


slim_int
TSVGResourceDepot_ItemType(TSVGResourceDepot* self, slim_pix in_pix)
{
	slim_int type;
	TSVGInclItem* item;

	item = TTree_LocateItem(self->fAllocator, in_pix);
	type = item->fType;
	TTree_UnlocateItem(self->fAllocator, in_pix);

	return type;
}


TFixedString
TSVGResourceDepot_MakeURL(TSVGResourceDepot* self, slim_pix in_pix)
{
	TFixedString url;
	TSVGInclItem* item;
	TContentSourceInfo info;

	url  = slim_nil;
	item = TTree_LocateItem(self->fAllocator, in_pix);
	TContentSource_StartRead(item->fSource, &info);
	url = FixedString_NewFS(info.fURL);
	TContentSource_EndRead(item->fSource, &info);
	TTree_UnlocateItem(self->fAllocator, in_pix);

	return url;
}

TSVGDocument*
TSVGResourceDepot_Document(TSVGResourceDepot* self, slim_pix in_pix)
{
	TSVGInclItem* item;
	TSVGDocumentHolder* holder;

	item = TTree_LocateItem(self->fAllocator, in_pix);
	SLIM_ASSERT(SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT == item->fType);
	holder = item->fHolder.uDocument;
	TTree_UnlocateItem(self->fAllocator, in_pix);

	return &(holder->fDocument);
}

TRequestURLContext
TSVGResourceDepot_Context(TSVGResourceDepot* self, slim_pix in_pix)
{
	TSVGInclItem* item;
	TRequestURLContext ret;

	item = TTree_LocateItem(self->fAllocator, in_pix);
	ret  = item->fContext;
	TTree_UnlocateItem(self->fAllocator, in_pix);

	return ret;
}


TSVGImage*
TSVGResourceDepot_Image(TSVGResourceDepot* self, slim_pix in_pix)
{
	TSVGImage* image;
	TSVGInclItem* item;

	item = TTree_LocateItem(self->fAllocator, in_pix);
	SLIM_ASSERT(SLIM_SVG_INCL_ITEM_TYPE_IMAGE == item->fType);
	image = &(item->fHolder.uImage->fSVGImage);
	TTree_UnlocateItem(self->fAllocator, in_pix);

	return image;
}


static slim_bool
TRequestURLContext_EqualRequest(TRequestURLContext in_r0, TRequestURLContext in_r1)
{
	slim_bool ok;

	TFixedString u0, u1;

#if 0
	slim_pix c0, c1;
	c0 = TRequestURLContext_CallerContext(in_r0);
	c1 = TRequestURLContext_CallerContext(in_r1);

	if (c0 != c1) {
		return slim_false;
	}
#else
	TSVGScope s0, s1;
	TRequestURLContext_Caller(in_r0, &s0);
	TRequestURLContext_Caller(in_r1, &s1);
	if (!TSVGScope_IsEqual(&s0, &s1)) {
		return slim_false;
	}
#endif

	u0 = TRequestURLContext_MakeHref(in_r0);
	u1 = TRequestURLContext_MakeHref(in_r1);

	ok = (u0 && u1) && TFixedString_EqualFS(u0, u1);

	if (u0) {
		TFixedString_Delete(u0);
	}

	if (u1) {
		TFixedString_Delete(u1);
	}

	return ok;
} 

slim_pix
TSVGResourceDepot_FindItemByRequest(TSVGResourceDepot* self, TRequestURLContext in_ctx)
{
	slim_pix context, child;

	if (!in_ctx) {
		return slim_pix_nil;
	}

	context  = TRequestURLContext_CallerContext(in_ctx);
	child    = TTree_FirstChild(self->fAllocator, context);
	while (slim_pix_nil != child) {
		TSVGInclItem* item;
		slim_bool ok;

		item = TTree_LockItem(self->fAllocator, child);
		if (item->fContext && in_ctx) {
			ok = TRequestURLContext_EqualRequest(item->fContext, in_ctx);
		} else {
			ok = slim_false;
		}
		TTree_UnlockItem(self->fAllocator, child);

		if (ok) {
			return child;
		}

		child = TTree_Next(self->fAllocator, child);
	}

	return slim_pix_nil;
}

slim_int
TSVGResourceDepot_NotifyRequested(TSVGResourceDepot* self, TRequestURLContext in_ctx, slim_pix in_pix)
{
	TSVGInclItem* item;
	slim_int  err;
	slim_bool ok;

	/* ugh! if try share is called before decode is done, this may post DECODED wrongly */

	item = TTree_LockItem(self->fAllocator, in_pix);
	switch (item->fType) {
	case SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT:
		ok = TSVGResourceDepot_PostNotify(self, SLIM_SVG_DEPOT_NOTIFY_DOCUMENT_CREATED, in_pix);
		if (ok) {
			err = SLIM_E_OK;
		} else {
			SLIM_SVG_TRACE();
			err = SLIM_E_NOMEM;
		}
		break;
	case SLIM_SVG_INCL_ITEM_TYPE_IMAGE:
		/* TODO: just replace context if not decoded*/
		ok = TSVGResourceDepot_PostNotify(self, SLIM_SVG_DEPOT_NOTIFY_IMAGE_DECODED, in_pix); 
		if (ok) {
			err = SLIM_E_OK;
		} else {
			SLIM_SVG_TRACE();
			err = SLIM_E_NOMEM;
		}
		break;
	default:
		err = SLIM_E_INVAL;
		break;
	}
	TTree_UnlockItem(self->fAllocator, in_pix);

	return err;
}

TContentSource
TSVGResourceDepot_Source(TSVGResourceDepot* self, slim_pix in_pix)
{
	TContentSource source;
	TSVGInclItem* item;

	item = TTree_LocateItem(self->fAllocator, in_pix);
	source = item->fSource;
	TTree_UnlocateItem(self->fAllocator, in_pix);

	return source;
}

/*
 * @return depth. (0 = root)
 */
static slim_int
TTree_ItemDepth(TTree* self, slim_pix in_pix)
{
	slim_int depth = 0;
	slim_pix pix;

	pix = TTree_Parent(self, in_pix);
	while (pix) {
		depth++;
		pix = TTree_Parent(self, pix);
	}

	return depth;
}

slim_int
TSVGResourceDepot_SetSystemLanguageSS(TSVGResourceDepot *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;

	err = TSVGSwitchInfo_SetSystemLanguageSS(&(self->fSwitchInfo), in_s, in_len);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

	return err;
}

#define SLIM_SVG_INCL_DEPTH_LIMIT 4 /* TODO: move to pref */

slim_bool
TSVGResourceDepot_IsParental(TSVGResourceDepot* self, slim_pix in_item_pix)
{
	slim_int depth;
	depth = TTree_ItemDepth(self->fAllocator, in_item_pix);
	return (depth < SLIM_SVG_INCL_DEPTH_LIMIT);
}

slim_pix
TSVGResourceDepot_AppendSource(TSVGResourceDepot* self, TRequestURLContext in_ctx, TContentSource in_src)
{
	slim_pix parent, pix;

	if (in_ctx) {
		parent = TRequestURLContext_CallerContext(in_ctx);
	} else {
		parent = self->fRoot;
	}

	SLIM_ASSERT(TSVGResourceDepot_IsParental(self, parent));

	pix = TSVGResourceDepot_NewItem(self, in_ctx, in_src);
	if (!pix) {
		return slim_pix_nil;
	}

	TSVGResourceDepot_ChainItem(self, parent, pix);

	/* immediate wakeup is required after source append */
	self->fNextExpire = self->fCurrent; 

	return pix;
}

slim_pix
TSVGResourceDepot_SetRootSource(TSVGResourceDepot* self, TContentSource in_src)
{
	return TSVGResourceDepot_AppendSource(self, slim_nil, in_src);
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
