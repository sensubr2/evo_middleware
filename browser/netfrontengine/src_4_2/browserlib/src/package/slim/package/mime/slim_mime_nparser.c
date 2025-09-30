/*
	slim_mime_nparser.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/mime/libmime.h>

/* object */
typedef struct iTNmlMIMEMaker_ iTNmlMIMEMaker;
typedef struct iTNmlMIMETokenizer_ iTNmlMIMETokenizer;
typedef struct iTNmlMIMEParser_ iTNmlMIMEParser;

typedef struct TMIMEBuffer_ { /* works as lazy ring buffer */
	slim_vhandle    fBuffer;
	slim_int        fBufSize;
	slim_int        fHead;
	slim_int        fLength;
	slim_bool       fEOD; /* whether i've already accepted end of data or not */
} TMIMEBuffer;
/* getter */
#define TMIMEBuffer_Buffer(self) ((self)->fBuffer)
#define TMIMEBuffer_BufSize(self) ((self)->fBufSize)
#define TMIMEBuffer_Length(self) ((self)->fLength)
#define TMIMEBuffer_Head(self) ((self)->fHead)
#define TMIMEBuffer_EOD(self) ((self)->fEOD)
#define TMIMEBuffer_Tail(self) (TMIMEBuffer_Head(self)+TMIMEBuffer_Length(self))
#define TMIMEBuffer_Space(self) (TMIMEBuffer_BufSize((self))-TMIMEBuffer_Tail((self)))
#define TMIMEBuffer_Rest(self) (TMIMEBuffer_EOD((self)) ? 0 : TMIMEBuffer_BufSize((self))-TMIMEBuffer_Length((self)))
#define TMIMEBuffer_Acceptable(self,in_len) (slim_bool)(TMIMEBuffer_Rest((self))>=(in_len))
/* setter */
#define TMIMEBuffer_Tidy(self) slim_memset((self),0,sizeof(TMIMEBuffer))
#define TMIMEBuffer_SetBuffer(self,buf) ((self)->fBuffer=(buf))
#define TMIMEBuffer_SetBufSize(self,size) ((self)->fBufSize=(size))
#define TMIMEBuffer_SetEOD(self,in_eod) ((self)->fEOD=(in_eod))
#define TMIMEBuffer_Consume(self,cons) {(self)->fHead+=(cons); (self)->fLength-=(cons);}
#define TMIMEBuffer_AppendBufSize(self,apnd) ((self)->fBufSize+=(apnd))
#define TMIMEBuffer_Append(self,apnd) ((self)->fLength+=(apnd))
#define TMIMEBuffer_ResetHead(self) ((self)->fHead=0)

#ifndef MIMEBUFFER_DEFAULTSIZE /* in byte */
#define MIMEBUFFER_DEFAULTSIZE (0)
#endif

struct iTNmlMIMEMaker_ {
	iTMIMEMaker   fBase;
};


struct iTNmlMIMETokenizer_ {
	iTMIMETokenizer    fBase;
	TString         fBoundary;
};
#define iTNmlMIMETokenizer_Boundary(self) ((self)->fBoundary)
#define iTNmlMIMETokenizer_pBoundary(self) (&(self)->fBoundary)
#define iTNmlMIMETokenizer_SetBoundary(self,in_bound) ((self)->fBoundary=(in_bound))
#define iTNmlMIMETokenizer_InitializeBoundary(self) (iTNmlMIMETokenizer_SetBoundary((self),slim_nil))
#define iTNmlMIMETokenizer_FinalizeBoundary(self) {if (iTNmlMIMETokenizer_Boundary((self))) {TString_Delete(iTNmlMIMETokenizer_Boundary((self))); iTNmlMIMETokenizer_SetBoundary((self),slim_nil);}}

slim_byte* iTNmlMIMETokenizer_LockBoundary(iTNmlMIMETokenizer *self, slim_int *out_len);
void iTNmlMIMETokenizer_UnlockBoundary(iTNmlMIMETokenizer *self);
#define IsBar(data) (slim_bool)(slim_memcmp((data), SLIM_T("--"), 2) == 0)


struct iTNmlMIMEParser_ {
	iTMIMEParser  fBase;
	NotMIMEDataCB   fCB;
	slim_opaque     fReceiver; /* Not-MIME data receiver */
	TMIMEBuffer     fBuffer;
};
#define iTNmlMIMEParser_Buffer(self) (&(self)->fBuffer)

/* prototypes */

/* Factory */
/* */
slim_pix  iTNmlMIMEMaker_NewChildPart(iTMIMEMaker *self, slim_pix in_parent);
slim_pix  iTNmlMIMEMaker_NewHeader(iTMIMEMaker *self, slim_pix in_part);
slim_pix  iTNmlMIMEMaker_NewParam(iTMIMEMaker *self, slim_pix in_header);
slim_pix  iTNmlMIMEMaker_NewBody(iTMIMEMaker *self, slim_pix in_part, slim_int in_charset, slim_int in_codec);
slim_bool iTNmlMIMEMaker_SetHeaderSrcSS(iTMIMEMaker *self, slim_pix in_header, slim_int in_src, slim_char *in_data, slim_int in_len);
slim_bool iTNmlMIMEMaker_SetHeaderSrcSpecID(iTMIMEMaker *self, slim_pix in_header, slim_int in_src, slim_short in_reg, slim_short in_idx);
slim_bool iTNmlMIMEMaker_AppendHeaderValue(iTMIMEMaker *self, slim_pix in_target, slim_char *in_val, slim_int in_len);
slim_int  iTNmlMIMEMaker_AppendContent(iTMIMEMaker *self, slim_pix in_body, slim_byte *in_data, slim_int in_len, slim_int in_codec);
/* prototypes */
#if 0
static slim_int iTNmlMIMEMaker_DecodeHeaderValue(iTNmlMIMEMaker *self, slim_byte *in_src, slim_int in_len, slim_int *out_charset);
#endif


/* Reader */
/* instance constructor and finalizer called in destructor */
#if 1
slim_bool iTNmlMIMETokenizer_Initialize(iTMIMETokenizer *self);
#else
TMIMETokenizer NmlMIMETokenizer_New(TMIMETokenizerClass *classe, TMIMEParser in_director);
#endif
void        iTNmlMIMETokenizer_Finalize(iTMIMETokenizer *self);
/* read */
slim_int    iTNmlMIMETokenizer_Read(iTMIMETokenizer *self, slim_int in_state, slim_byte *in_data, slim_int in_len, slim_bool in_eod);
/* prototypes */
slim_int     iTNmlMIMETokenizer_FindVersion(iTNmlMIMETokenizer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons);
slim_int     iTNmlMIMETokenizer_FindHeader(iTNmlMIMETokenizer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons);
slim_int     iTNmlMIMETokenizer_Header(iTNmlMIMETokenizer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons);
slim_int     iTNmlMIMETokenizer_SubHeader(iTNmlMIMETokenizer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons);
slim_int     iTNmlMIMETokenizer_Body(iTNmlMIMETokenizer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons);


enum {
	SLIM_NMLREADER_E_ENDDATA = 0x00010000,
		SLIM_NMLREADER_E_ENDHEADING,
		SLIM_NMLREADER_E_SUBHEADER
};


/* Director */
#if 1
slim_bool iTNmlMIMEParser_Initialize(iTMIMEParser *self, TMIMEDataClass *in_mimeclass);
#else
TMIMEParser    NmlMIMEParser_New(TMIMEParserClass *classe, TMIMEDataClass *in_mimeclass);
#endif
void             iTNmlMIMEParser_Finalize(iTMIMEParser *self);
/* callbacks from reader */
slim_bool iTNmlMIMEParser_NotMIMEData(iTMIMEParser *self, slim_char *in_str, slim_int in_len);
slim_bool iTNmlMIMEParser_NotifyVersion(iTMIMEParser *self, slim_char *in_str, slim_int in_len);
slim_bool iTNmlMIMEParser_FoundHeader(iTMIMEParser *self);
slim_bool iTNmlMIMEParser_NewHeaderSS(iTMIMEParser *self, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len);
slim_bool iTNmlMIMEParser_NewHeaderIS(iTMIMEParser *self, slim_short in_name_reg, slim_short in_name_idx, slim_char *in_val, slim_int in_val_len);
slim_bool iTNmlMIMEParser_NewHeaderII(iTMIMEParser *self, slim_short in_name_reg, slim_short in_name_idx, slim_short in_val_reg, slim_short in_val_idx);
slim_bool iTNmlMIMEParser_AppendHeaderValue(iTMIMEParser *self, slim_char *in_val, slim_int in_len);
slim_bool iTNmlMIMEParser_EndCurrentHeader(iTMIMEParser *self);
slim_bool iTNmlMIMEParser_EndHeader(iTMIMEParser *self, slim_opaque out_info);
slim_int  iTNmlMIMEParser_AppendBody(iTMIMEParser *self, slim_byte *in_data, slim_int in_len);
slim_bool iTNmlMIMEParser_EndCurrentPart(iTMIMEParser *self, slim_opaque inout_info);
/* judge */
slim_bool iTNmlMIMEParser_JudgeSkipON(iTMIMEParser *self); /* call in EndHeader */
slim_bool iTNmlMIMEParser_JudgeSkipOFF(iTMIMEParser *self); /* call in EndCurrentPart */
/* progress */
slim_int  iTNmlMIMEParser_Progress(iTMIMEParser *self);
/* extension */
#define iTNmlMIMEParser_CB(self) (((iTNmlMIMEParser*)(self))->fCB)
#define iTNmlMIMEParser_SetCB(self,in_cb) ((((iTNmlMIMEParser*)(self))->fCB)=(in_cb))
#define iTNmlMIMEParser_Receiver(self) (((iTNmlMIMEParser*)(self))->fReceiver)
#define iTNmlMIMEParser_SetReceiver(self,in_rec) ((((iTNmlMIMEParser*)(self))->fReceiver)=(in_rec))
/* helper */
#if 0
TString iTNmlMIMEParser_AskBoundary(iTNmlMIMEParser *self, slim_pix in_part);
#endif


/* Buffer */
slim_bool    TMIMEBuffer_Initialize(TMIMEBuffer *self);
slim_bool    TMIMEBuffer_PushData(TMIMEBuffer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod);
void         TMIMEBuffer_Pack(TMIMEBuffer *self);
slim_byte*   TMIMEBuffer_Lock(TMIMEBuffer *self, slim_int *out_len);
void         TMIMEBuffer_Unlock(TMIMEBuffer *self, slim_int in_consume);
void         TMIMEBuffer_Finalize(TMIMEBuffer *self);

/* ROM */
SLIM_PRIVATE SLIM_ROM TMIMEMakerClass cSlim_NormalFactoryClass = {
#if 1
	sizeof(iTNmlMIMEMaker),
		slim_nil,
#else
		slim_nil /*&NmlMIMEMaker_New*/,
#endif
		slim_nil /*&iTNmlMIMEMaker_Finalize*/,
		&iTNmlMIMEMaker_NewChildPart,
		&iTNmlMIMEMaker_NewHeader,
		&iTNmlMIMEMaker_NewParam,
		&iTNmlMIMEMaker_NewBody,
		&iTNmlMIMEMaker_SetHeaderSrcSS,
		&iTNmlMIMEMaker_SetHeaderSrcSpecID,
		&iTNmlMIMEMaker_AppendHeaderValue,
		&iTNmlMIMEMaker_AppendContent
};

SLIM_PRIVATE SLIM_ROM TMIMETokenizerClass cSlim_NormalReaderClass = {
#if 1
	sizeof(iTNmlMIMETokenizer),
		&iTNmlMIMETokenizer_Initialize,
#else
		&NmlMIMETokenizer_New,
#endif
		&iTNmlMIMETokenizer_Finalize,
		&iTNmlMIMETokenizer_Read
};

SLIM_ROM TMIMEParserClass cSlim_NormalDirectorClass = {
#if 1
	sizeof(iTNmlMIMEParser),
		&iTNmlMIMEParser_Initialize,
#else
		&NmlMIMEParser_New,
#endif
		&iTNmlMIMEParser_Finalize,
		&iTNmlMIMEParser_NotMIMEData,
		&iTNmlMIMEParser_NotifyVersion,
		&iTNmlMIMEParser_FoundHeader,
		&iTNmlMIMEParser_NewHeaderSS,
		&iTNmlMIMEParser_NewHeaderIS,
		&iTNmlMIMEParser_NewHeaderII,
		&iTNmlMIMEParser_AppendHeaderValue,
		&iTNmlMIMEParser_EndCurrentHeader,
		&iTNmlMIMEParser_EndHeader,
		&iTNmlMIMEParser_AppendBody,
		&iTNmlMIMEParser_EndCurrentPart,
		&iTNmlMIMEParser_JudgeSkipON,
		&iTNmlMIMEParser_JudgeSkipOFF,
		&iTNmlMIMEParser_Progress
};


/* helper */
slim_int DecodeBQ(slim_byte *in_src, slim_int in_len, slim_byte *out_dst, slim_int in_dstlen, slim_int *out_charset);
slim_int check_boundary(slim_char *in_s, slim_int in_len, slim_char *in_boundary, slim_int in_bound_len);

/* slim_splboth_char but this function recognize rfc2822 quoted-string */
static slim_bool
slim_rfc2822qs_splboth_char(slim_split_ss *ss, slim_int in_char)
{
	slim_char *p;
	slim_int len;
	slim_int quote;

	quote = 0;
	p = ss[0].s;
	len = ss[0].len;
	while (len > 0) {
		if (quote) {
			if (*p == SLIM_C('\\')) {
				if (len > 1) {
					p++;
					len--;
				}
			} else if (*p == quote)
				quote = 0;
		} else if (*p == in_char) {
			len--;
			ss[1].s = ss[0].s;
			ss[1].len = p - ss[0].s;
			p++;
			ss[0].s = p;
			ss[0].len = len;
			return slim_true;
		} else if (*p == SLIM_C('"'))
			quote = *p;
		p++;
		len--;
	}
	ss[1].s = ss[0].s;
	ss[1].len = ss[0].len;
	ss[0].s = p;
	ss[0].len = len;
	return slim_false;
}

#define VERBOSE 0


/* */

/* Buffer */
#define Buffer_Locate(self) slim_vhandle_locate((self)->fBuffer)
#define Buffer_Unlocate(self) slim_vhandle_unlocate((self)->fBuffer)
#define Buffer_Lock(self) slim_vhandle_lock((self)->fBuffer)
#define Buffer_Unlock(self) slim_vhandle_unlock((self)->fBuffer)
#define Buffer_Enlarge(v,current,app) slim_vhandle_realloc((v),(current)+(app))
#define Buffer_Delete(self) slim_vhandle_free((self))

void Buffer_Append(void *in_self, slim_int in_tail, slim_byte *in_data, slim_int in_len);
void Buffer_Reset(void *in_self, slim_int in_head, slim_int in_len);

slim_bool
TMIMEBuffer_Initialize(TMIMEBuffer *self)
{
	slim_vhandle v;
	
	SLIM_ASSERT(self);
	TMIMEBuffer_Tidy(self);
	v = slim_vhandle_zeroalloc(MIMEBUFFER_DEFAULTSIZE);
	if (!v)
		return slim_false;
	TMIMEBuffer_SetBuffer(self, v);
	TMIMEBuffer_SetBufSize(self, MIMEBUFFER_DEFAULTSIZE);
	TMIMEBuffer_SetEOD(self, slim_false);
	return slim_true;
}

slim_bool
TMIMEBuffer_PushData(TMIMEBuffer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod)
{ /* works as lazy ring-buffer */
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len >= 0);
	
	if (TMIMEBuffer_EOD(self)) {
		SLIM_DP(("TMIMEBuffer_PushData : i was already notified EOD..."));
		return slim_false;
	}
	if (in_len == 0) {
		TMIMEBuffer_SetEOD(self, slim_true); return slim_true;
	}
	
	if (TMIMEBuffer_Space(self) < in_len) {
		if (TMIMEBuffer_Length(self) > 0 && TMIMEBuffer_Head(self) > 0)
			Buffer_Reset(TMIMEBuffer_Buffer(self), TMIMEBuffer_Head(self), TMIMEBuffer_Length(self));
		TMIMEBuffer_ResetHead(self);
		if (TMIMEBuffer_Rest(self) < in_len) { /* need enlarge */
			if (!Buffer_Enlarge(TMIMEBuffer_Buffer(self), TMIMEBuffer_BufSize(self), in_len)) {
				SLIM_DP(("TMIMEBuffer_PushData : can't enlarge buffer..."));
				return slim_false;
			}
			TMIMEBuffer_AppendBufSize(self, in_len);
		}
	}
	Buffer_Append(TMIMEBuffer_Buffer(self), TMIMEBuffer_Tail(self), in_data, in_len);
	TMIMEBuffer_Append(self, in_len);
	TMIMEBuffer_SetEOD(self, in_eod);
	return slim_true;
}

slim_byte*
TMIMEBuffer_Lock(TMIMEBuffer *self, slim_int *out_len)
{
	slim_byte *base;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(TMIMEBuffer_Buffer(self));
	base = Buffer_Lock(self);
	SET_VAL(out_len, TMIMEBuffer_Length(self));
	return (base+TMIMEBuffer_Head(self));
}

void
TMIMEBuffer_Unlock(TMIMEBuffer *self, slim_int in_consume)
{
	SLIM_ASSERT(self);
	SLIM_ASSERT(TMIMEBuffer_Buffer(self));
	SLIM_ASSERT(in_consume >= 0 && in_consume <= TMIMEBuffer_Length(self));
	
	TMIMEBuffer_Consume(self, in_consume);
	if (TMIMEBuffer_Length(self) == 0) TMIMEBuffer_ResetHead(self);
	Buffer_Unlock(self);
}

void
TMIMEBuffer_Finalize(TMIMEBuffer *self)
{
	SLIM_ASSERT(self);
	
	if (TMIMEBuffer_Buffer(self))
		Buffer_Delete(TMIMEBuffer_Buffer(self));
	TMIMEBuffer_Tidy(self); /* for safe */
}

/* a concrete Buffer function implementation */
void
Buffer_Reset(void *in_self, slim_int in_head, slim_int in_len)
{
	slim_vhandle self = (slim_vhandle)in_self;
	slim_byte *base;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_head > 0);
	SLIM_ASSERT(in_len > 0);
	
	base = slim_vhandle_locate(self);
	slim_memmove(base, base+in_head, in_len);
	slim_vhandle_unlocate(self);
}

void
Buffer_Append(void *in_self, slim_int in_tail, slim_byte *in_data, slim_int in_len)
{
	slim_vhandle self = (slim_vhandle)in_self;
	slim_byte *base;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_tail >= 0);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len > 0);
	
	base = slim_vhandle_locate(self);
	slim_memcpy(base+in_tail, in_data, in_len);
	slim_vhandle_unlocate(self);
}


/* Factory */
slim_pix
iTNmlMIMEMaker_NewChildPart(iTMIMEMaker *self, slim_pix in_parent)
{
	TMIMETree *tree;
	slim_pix new_part;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_parent != slim_pix_nil);
	
	tree = iTMIMEMaker_MIMETree(self);
	SLIM_ASSERT(tree);
	new_part = TMIMETree_NewPart(tree); /* it is already initialized */
	if (new_part != slim_pix_nil)
		TMIMETree_ChainChildLast(tree, in_parent, new_part);
	
	return new_part;
}

slim_pix
iTNmlMIMEMaker_NewHeader(iTMIMEMaker *self, slim_pix in_part)
{
	TMIMETree *tree;
	slim_pix new_header;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	
	tree = iTMIMEMaker_MIMETree(self);
	SLIM_ASSERT(tree);
	new_header = TMIMETree_NewHeader(tree);
	if (new_header != slim_pix_nil) {
		/* init header */
		
		TMIMETree_AddHeaderToPart(tree, in_part, new_header);
	}
	return new_header;
}

slim_pix
iTNmlMIMEMaker_NewParam(iTMIMEMaker *self, slim_pix in_header)
{
	TMIMETree *tree;
	slim_pix new_param;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_header != slim_pix_nil);
	
	tree = iTMIMEMaker_MIMETree(self);
	SLIM_ASSERT(tree);
	new_param = TMIMETree_NewParam(tree);
	if (new_param != slim_pix_nil) {
		/* init param */
		
		TMIMETree_AddParamToHeader(tree, in_header, new_param);
	}
	return new_param;
}

slim_pix
iTNmlMIMEMaker_NewBody(iTMIMEMaker *self, slim_pix in_part, slim_int in_charset, slim_int in_codec)
{
	TMIMETree *tree;
	iTMIMEParser *director;
	slim_pix body_pix;
	slim_bool digest;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	
	tree = iTMIMEMaker_MIMETree(self);
	SLIM_ASSERT(tree);
	director = iTMIMEMaker_IDirector(self);
	SLIM_ASSERT(director);
	body_pix = TMIMETree_NewBody(tree);
	if (body_pix != slim_pix_nil) {
		TMIMEBody *body;
		slim_int codec;
		/* init body */
		body = TMIMETree_LocateBody(tree, body_pix);
		digest = iTMIMEParser_DigestBody(director);
		if (digest) {
			TMIMEBody_SetTypeAsDigest(body, iTMIMEParser_Result(director)); /* if digest-any mode */
		} else {
			TMIMEBody_SetTypeAsReference(body, iTMIMEParser_Result(director)); /* if digest-any mode */
		}
		TMIMEBody_SetCharset(body, in_charset);
		switch (in_codec) {
		case SLIM_MIMECODEC_7BIT: case SLIM_MIMECODEC_8BIT: case SLIM_MIMECODEC_BINARY:
			codec = in_codec; break;
		case SLIM_MIMECODEC_BASE64: case SLIM_MIMECODEC_QUOTED_PRINTABLE:
			codec = (digest) ? SLIM_MIMECODEC_8BIT : in_codec;
			break;
		default:
			SLIM_DP(("iTNmlMIMEMaker_NewBody : Unsupported codec %d", in_codec));
			codec = -1;
		}
		TMIMEBody_SetEntityEncoding(body, codec);
		TMIMEBody_SetOffset(body, -1); /* ugh!: too adhoc... */
		TMIMETree_UnlocateBody(tree, body_pix);
		if (codec < 0) {
			TMIMETree_Remove(tree, body_pix);
			body_pix = slim_pix_nil;
		}
		TMIMETree_SetBodyToPart(tree, in_part, body_pix);
	}
	return body_pix;
}

slim_bool
iTNmlMIMEMaker_SetHeaderSrcSS(iTMIMEMaker *self, slim_pix in_header,
                              slim_int in_src, slim_char *in_data, slim_int in_len)
{
	TMIMEData data;
	TMIMETree *tree;
	TMIMEHeader *header;
	iTMIMEParser *director;
	slim_byte *dst;
	slim_int off, len = 0, dec_len, chset = SLIM_CHARSET_UNKNOWN;
	slim_bool ans = slim_false;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_header != slim_pix_nil);
	SLIM_ASSERT(in_data);
	
	tree = iTMIMEMaker_MIMETree(self);
	SLIM_ASSERT(tree);
	director = iTMIMEMaker_IDirector(self);
	SLIM_ASSERT(director);
	data = iTMIMEParser_Result(director);
	SLIM_ASSERT(data);
	
	off = -1;
	
	header = TMIMETree_LockHeader(tree, in_header);
	SLIM_ASSERT(header);
	switch (in_src) {
	case SLIM_MIMEHEADER_SRC_NAME:
		if (iTMIMEParser_RefSrc(director)) {
			slim_byte *base;
			base = TMIMEData_MIMESrcBase(data, &len);
			SLIM_ASSERT(base);
			SLIM_ASSERT(in_data+in_len <= base+len);
			TMIMEHeader_SetNameRefOffLen(header, data, in_data-base, in_len);
			ans = slim_true;
		} else {
			/* if make-digest mode */
			off = TMIMEData_AppendDigest(data, in_data, in_len);
		}
		if (off >= 0) {
			TMIMEHeader_SetNameDigOffLen(header, data, off, in_len);
			ans = slim_true;
		}
		break;
	case SLIM_MIMEHEADER_SRC_VALUE: /* check encoding */
		dec_len = DecodeBQ(in_data, in_len, slim_nil, SLIM_INT_MAX, &chset);
		if (dec_len > 0) {
			dst = TMIMEData_EnlargeDigest(data, slim_false, dec_len, &off);
			if (dst) {
				DecodeBQ(in_data, in_len, dst, dec_len, slim_nil);
				TMIMEData_UnlocateDigest(data); len = dec_len;
				ans = slim_true;
			}
		} else { /* ugh!: too dirty flow... */
			if (iTMIMEParser_RefSrc(director)) {
				/* don't ref the header value because folding headers should be ignore folding-white-space. */
				off = TMIMEData_AppendDigest(data, in_data, in_len);
				len = in_len;
			} else {/* if make-digest mode */
				off = TMIMEData_AppendDigest(data, in_data, in_len);
				len = in_len;
			}
		}
		if (off >= 0) {
			TMIMEHeader_SetValueDigOffLen(header, data, off, len);
			TMIMEHeader_SetCharset(header, chset);
			ans = slim_true;
		}
		break;
	}
	TMIMETree_UnlockHeader(tree, in_header);
	return ans;
}

slim_bool
iTNmlMIMEMaker_SetHeaderSrcSpecID(iTMIMEMaker *self, slim_pix in_header,
                                  slim_int in_src, slim_short in_reg, slim_short in_idx)
{
	TMIMETree *tree;
	TMIMEHeader *header;
	slim_bool ans = slim_true;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_header != slim_pix_nil);
	
	tree = iTMIMEMaker_MIMETree(self);
	SLIM_ASSERT(tree);
	header = TMIMETree_LockHeader(tree, in_header);
	SLIM_ASSERT(header);
	switch (in_src) {
	case SLIM_MIMEHEADER_SRC_NAME:
		TMIMEHeader_SetNameSpecID(header, in_reg, in_idx);
		break;
	case SLIM_MIMEHEADER_SRC_VALUE:
		TMIMEHeader_SetValueSpecID(header, in_reg, in_idx);
		break;
	default:
		SLIM_DP(("iTNmlMIMEMaker_SetHeaderSrcSpecID : no such src-type %d", in_src));
		ans = slim_false;
		break;
	}
	TMIMEHeader_SetCharset(header, SLIM_CHARSET_UNKNOWN);
	TMIMETree_UnlockHeader(tree, in_header);
	return ans;
}

/* always make digest */
slim_bool
iTNmlMIMEMaker_AppendHeaderValue(iTMIMEMaker *self, slim_pix in_target, slim_char *in_val, slim_int in_len)
{
	TMIMEData obj;
	iTMIMEParser *director;
	TMIMEHeader *header;
	TMIMETree *tree;
	slim_int dec_len, chset;
	slim_bool res = slim_false;
	slim_byte *dst;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_target != slim_pix_nil);
	SLIM_ASSERT(in_val);
	SLIM_ASSERT(in_len > 0);
	
	tree = iTMIMEMaker_MIMETree(self);
	SLIM_ASSERT(tree);
	director = iTMIMEMaker_IDirector(self);
	SLIM_ASSERT(director);
	header = TMIMETree_LockHeader(tree, in_target);
	SLIM_ASSERT(header);
	obj = iTMIMEParser_Result(director);
	SLIM_ASSERT(obj);
	
	/*
	* check the content of in_val. this string will need decode
	*/
	dec_len = DecodeBQ(in_val, in_len, slim_nil, SLIM_INT_MAX, &chset);
	if (dec_len < 0) {
		slim_int need_fws;
		/* Restore FWS? */
		TMIMEData_RefDigest(obj, slim_false, &need_fws);
		TMIMEData_UnrefDigest(obj, slim_false);
		need_fws = need_fws > 0 ? 1 : 0;

		dst = TMIMEData_EnlargeDigest(obj, slim_false, in_len + need_fws, slim_nil);
		if (dst) {
			if (need_fws)
				*dst++ = SLIM_C(' ');	/* restore FWS */
			slim_memcpy(dst, in_val, in_len);
			TMIMEData_UnlocateDigest(obj);
			TMIMEHeader_EnlargeValue(header, in_len + need_fws);
			res = in_len;
		}
	} else {
		/* compare charsets between current-header-values and new-commers */
		SLIM_ASSERT(TMIMEHeader_Charset(header) == chset);

		/* don't save FWS between encoded-word and preceding encoded-word. */
		dst = TMIMEData_EnlargeDigest(obj, slim_false, dec_len, slim_nil);
		if (dst) {
			DecodeBQ(in_val, in_len, dst, dec_len, slim_nil);
			TMIMEData_UnlocateDigest(obj);
			TMIMEHeader_EnlargeValue(header, dec_len);
			res = dec_len;
		}
	}

	TMIMETree_UnlockHeader(tree, in_target);

	return res;
}


slim_int
iTNmlMIMEMaker_AppendContent(iTMIMEMaker *self, slim_pix in_body,
                             slim_byte *in_data, slim_int in_len, slim_int in_codec)
{
	iTMIMEParser *director;
	TMIMEData obj;
	TMIMETree *tree;
	TMIMEBody *body;
	slim_byte *dst;
	slim_int res = -1;
	slim_int off, len = in_len;
	slim_bool decode = slim_false;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_body != slim_pix_nil);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len >= 0);
	
	tree = iTMIMEMaker_MIMETree(self);
	SLIM_ASSERT(tree);
	director = iTMIMEMaker_IDirector(self);
	SLIM_ASSERT(director);
	body = TMIMETree_LockBody(tree, in_body);
	SLIM_ASSERT(body);
	obj = iTMIMEParser_Result(director);
	SLIM_ASSERT(obj);
	
	/* check codec */
	switch (in_codec) {
	case SLIM_MIMECODEC_BASE64: case SLIM_MIMECODEC_QUOTED_PRINTABLE:
		decode = slim_true;
	}
	if (decode) {/* if need decoding, calc decoded length */
		switch (in_codec) {
		case SLIM_MIMECODEC_BASE64:
			len = slim_base64_decode(in_data, in_len, slim_nil, SLIM_INT_MAX, SLIM_MIME_CRLF, slim_nil);
			break;
		case SLIM_MIMECODEC_QUOTED_PRINTABLE:
			len = slim_QP_decode(in_data, in_len, slim_nil, SLIM_INT_MAX);
			break;
		}
		if (len <= 0) { /* something wrong ?? */
			res = len; goto final;
		}
	}
	
	off = -1;
	
	if (iTMIMEParser_DigestBody(director)) {
		dst = TMIMEData_EnlargeDigest(obj, slim_false, len, &off);
		if (!dst) goto final;
		if (TMIMEBody_Offset(body) < 0) { /* first attach */
			SLIM_ASSERT(off >= 0);
			TMIMEBody_SetOffset(body, off);
		}
		if (decode) {
			switch (in_codec) {
			case SLIM_MIMECODEC_BASE64:
				slim_base64_decode(in_data, in_len, dst, len, SLIM_MIME_CRLF, slim_nil);
				break;
			case SLIM_MIMECODEC_QUOTED_PRINTABLE:
				slim_QP_decode(in_data, in_len, dst, len);
				break;
			}
		} else {
			slim_memcpy(dst, in_data, in_len);
		}
		TMIMEData_UnlocateDigest(obj);
		TMIMEBody_EnlargeLength(body, len);
	} else {
		slim_byte *base;
		slim_int off, tail_pos;
		
		base = TMIMEData_MIMESrcBase(obj, &len);
		SLIM_ASSERT(base);
		SLIM_ASSERT(in_data+in_len <= base+len);
		off = TMIMEBody_Offset(body);
		if (off < 0) { /* first attach */
			off = in_data-base;
			SLIM_ASSERT(off >= 0);
			TMIMEBody_SetOffset(body, off);
		}
		tail_pos = (in_data-base)+in_len;
		len = tail_pos - off;
		TMIMEBody_SetLength(body, len);
	}
	res = len;
	
final:
	TMIMETree_UnlockBody(tree, in_body);
	return res;
}


#define TCharsetInfo_ID(self) (((TToken*)(self))->fID)

/*
* returns the size of decoded data
* ugh!: must move to proper src.
*/
slim_int
DecodeBQ(slim_byte *in_src, slim_int in_len, slim_byte *out_dst, slim_int in_dstlen, slim_int *out_charset)
{
	slim_split_ss ss[2];
	TCharSetInfo *charset;
	slim_int len;
	
	SLIM_ASSERT(in_src);
	
	if (slim_memcmp(in_src, SLIM_T("=?"), 2) || slim_memcmp(in_src+in_len-2, SLIM_T("?="), 2))
		return -1; /* illegal data for me... */
	
	SLIM_SPLIT_SS_SET(ss[0], in_src+2, in_len-4);
	if (!slim_splboth_char(&ss[0], SLIM_C('?'))) return -1;
	charset = CharSetInfo_Find(ss[1].s, ss[1].len);
	
	if (!charset) return -1;
	if (!slim_splboth_char(&ss[0], SLIM_C('?'))) return -1;
	if (ss[1].len != 1) return -1;
	/* decode ss[0] */
	len = -1;
	switch (*ss[1].s) {
	case SLIM_C('B'): /* BASE64 */
		len = slim_base64_decode(ss[0].s, ss[0].len, out_dst, in_dstlen, SLIM_MIME_CRLF, slim_nil);
		break;
	case SLIM_C('Q'): /* QUOTED_PRINTABLE */
		len = slim_QP_decode(ss[0].s, ss[0].len, out_dst, in_dstlen);
		break;
	default: /* ugh!: */
		break;
	}
	
	if (len > 0) SET_VAL(out_charset, charset ? TCharsetInfo_ID(charset) : SLIM_CHARSET_UNKNOWN);
	return len;
}


/*
* returns the size of encoded data
*
* ugh!: must move to proper src.
*/
extern slim_int slim_format_QP(slim_byte *in_src, slim_int in_src_len, slim_byte *out_dst, slim_int in_linelen, slim_char *in_eol, slim_int *out_cons);

slim_int
EncodeBQ(slim_byte *out_dst, slim_int in_dstlen, slim_byte *in_src, slim_int in_srclen,
         slim_int in_codec, slim_int in_charset, slim_char *in_eol, slim_int *out_cons)
{
	slim_char *name;
	slim_byte *dst;
	slim_int min_use, len, foo;
	slim_int eol_len, chset_len, data_len = 0;
	slim_int cons = 0, total_len = 0;
	
	SLIM_ASSERT(in_src);
	
	SET_VAL(out_cons, 0);
	
	min_use = -1;
	switch (in_codec) {
	case SLIM_MIMECODEC_BASE64: min_use = 4; break;
	case SLIM_MIMECODEC_QUOTED_PRINTABLE: min_use = 1; break;
	}
	if (min_use < 0) return -1;
	
	/* check eol */
	eol_len = (in_eol) ? slim_strlen(in_eol) : 0;
	
	/* charset */
	if (in_charset >= 0 && in_charset < SLIM_TOKEN_CHSET_TOKENS) {
		name = CharSetInfo_GetItemName(in_charset);
		chset_len = CharSetInfo_GetItemNameLen(in_charset);
	} else {
		name = SLIM_T("**UNKOWN**");
		chset_len = cSlim_Token_CHSET_unknown.fBase.fLength;
	}
	if (chset_len < 1) return -1; /* something wrong */
	
								  /*
								  * calc permited length to write enceded data.
								  * the form : "=?(charset)?(B/Q)?(data)?="
	*/
	len = in_dstlen - (7+chset_len+eol_len);
	if (len < min_use) return -1;
	
	/* */
	dst = (out_dst) ? out_dst : slim_nil;
	
	if (dst) {
		slim_memcpy(dst, (void*)SLIM_T("=?"), 2);
		dst += 2;
	}
	total_len += 2;
	
	if (dst) {
		slim_memcpy(dst, name, chset_len);
		dst += chset_len;
	}
	total_len += chset_len;
	
	if (dst) {
		*dst = SLIM_C('?');
		++dst;
	}
	total_len += 1;
	
	switch (in_codec) {
	case SLIM_MIMECODEC_BASE64:
		if (dst) {
			slim_memcpy(dst, (void*)SLIM_T("B?"), 2);
			dst += 2;
		}
		foo = (len >> 2) * 3; /* permited length of original string to be encoded */
		cons = SLIM_MIN(foo, in_srclen);
		data_len = slim_format_base64(dst, in_src, cons, slim_nil, len, slim_nil);
		break;
	case SLIM_MIMECODEC_QUOTED_PRINTABLE:
		if (dst) {
			slim_memcpy(dst, (void*)SLIM_T("Q?"), 2);
			dst += 2;
		}
		data_len = slim_format_QP(in_src, in_srclen, dst, len, slim_nil, &cons);
		break;
	}
	total_len += data_len+2;
	if (dst) {
		dst += data_len;
		slim_memcpy(dst, (void*)SLIM_T("?="), 2);
		dst += 2;
	}
	total_len += 2;
	
	if (in_eol) {
		if (dst) slim_memcpy(dst, in_eol, eol_len);
		total_len += eol_len ;
	}
	
	SET_VAL(out_cons, cons);
	return total_len;
}

/*
* check whether the current line is a boundary or not
* return:
*	SLIM_MIMEEPINFO_TYPE_ENDSINGLEPART	--boundary
*	SLIM_MIMEEPINFO_TYPE_ENDMULTIPART	--boundary--
*	0									not boundary
*/
slim_int
check_boundary(slim_char *in_s, slim_int in_len, slim_char *in_boundary, slim_int in_bound_len)
{
	slim_int rest, result;

	result = 0;

	if (!in_boundary)
		return result;

	rest = in_len - (2 + in_bound_len);
	if (rest < 0)
		return result;

	if (IsBar(in_s) && !slim_memcmp(&in_s[2], in_boundary, in_bound_len)) {
		result = SLIM_MIMEEPINFO_TYPE_ENDSINGLEPART;
		in_s += 2 + in_bound_len;
		if (rest >= 2) {
			if (IsBar(in_s)) {
				result = SLIM_MIMEEPINFO_TYPE_ENDMULTIPART;
				rest -= 2;
				in_s += 2;
			}
		}
		if (rest > 0) {
			slim_ss_skipwhite(&in_s, &rest);
			if (rest > 0)
				result = 0;
		}
	}
	return result;
}

/*
* returns the size of decoded data
*/
#if 0
slim_int
iTNmlMIMEMaker_DecodeHeaderValue(iTNmlMIMEMaker *self, slim_byte *in_src, slim_int in_len, slim_int *out_charset)
{
	slim_split_ss ss[2];
	TCharSetInfo *charset;
	slim_byte *dst;
	slim_int dst_lim, len;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_src);
	
	return -1; /* ugh!: */
	
	if (slim_memcmp(in_src, SLIM_T("=?"), 2) || slim_memcmp(in_src+in_len-2, SLIM_T("?="), 2))
		return -1; /* illegal data for me... */
	
	SLIM_SPLIT_SS_SET(ss[0], in_src+2, in_len-4);
	if (!slim_splboth_char(&ss[0], SLIM_C('?'))) return -1;
	charset = CharSetInfo_Find(ss[1].s, ss[1].len);
	
	if (!charset) return -1;
	if (!slim_splboth_char(&ss[0], SLIM_C('?'))) return -1;
	if (ss[1].len != 1) return -1;
	/* decode ss[0] */
	len = -1; dst = iTNmlMIMEMaker_Buffer(self); dst_lim = MIMEMaker_BUFSIZE;
	switch (*ss[1].s) {
	case SLIM_C('B'): /* BASE64 */
		len = slim_base64_decode(ss[0].s, ss[0].len, dst, dst_lim, SLIM_MIME_CRLF, slim_nil);
		break;
	case SLIM_C('Q'): /* QUOTED_PRINTABLE */
		len = slim_QP_decode(ss[0].s, ss[0].len, dst, dst_lim);
		break;
	default: /* ugh!: */
		break;
	}
	
	if (len > 0) SET_VAL(out_charset, charset ? TCharsetInfo_ID(charset) : SLIM_CHARSET_UNKNOWN);
	return len;
}
#endif


/* Reader */
#define TNmlMIMETokenizer_Locate(self) (iTNmlMIMETokenizer*)(TMIMETokenizer_Locate((self)))
#define TNmlMIMETokenizer_Unlocate(self) TMIMETokenizer_Unlocate((self))

#if 1
slim_bool
iTNmlMIMETokenizer_Initialize(iTMIMETokenizer *self)
{
	SLIM_ASSERT(self);
	
	iTNmlMIMETokenizer_InitializeBoundary((iTNmlMIMETokenizer*)self);
	return slim_true;
}
#else
TMIMETokenizer
NmlMIMETokenizer_New(TMIMETokenizerClass *classe, TMIMEParser in_director)
{
	slim_handle obj;
	
	SLIM_ASSERT(classe);
	SLIM_ASSERT(in_director);
	
	obj = slim_handle_zeroalloc(sizeof(iTNmlMIMETokenizer));
	if (obj) {
		iTNmlMIMETokenizer *iobj;
		iobj = TNmlMIMETokenizer_Locate(obj);
		/* set the extended field from base-class */
		iTNmlMIMETokenizer_InitializeBoundary(iobj);
		TNmlMIMETokenizer_Unlocate(obj);
	}
	return (TMIMETokenizer)obj;
}
#endif

void
iTNmlMIMETokenizer_Finalize(iTMIMETokenizer *in_self)
{
	iTNmlMIMETokenizer *self = (iTNmlMIMETokenizer*)in_self;
	
	SLIM_ASSERT(self);
	
	iTNmlMIMETokenizer_FinalizeBoundary(self);
}

/*
* returns keep continue or not
*/
slim_bool
iTNmlMIMETokenizer_ChangeState(iTNmlMIMETokenizer *self, slim_int in_ret, slim_int in_cons, slim_int *inout_state,
                               slim_int *out_cons, slim_byte **out_data, slim_int *out_len)
{
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_state);
	
	switch (in_ret) {
	case SLIM_E_OK:
	case SLIM_NMLREADER_E_SUBHEADER:
	case SLIM_NMLREADER_E_ENDHEADING:
		INCREMENT_VAL(out_cons,in_cons); INCREMENT_VAL(out_data,in_cons); DECREMENT_VAL(out_len,in_cons);
		switch (*inout_state) {
		case SLIM_MIMEParser_STATE_FINDVERSION: { SET_VAL(inout_state, SLIM_MIMEParser_STATE_FINDHEADER); break;}
		case SLIM_MIMEParser_STATE_FINDHEADER: { SET_VAL(inout_state, SLIM_MIMEParser_STATE_HEADER); break;}
		case SLIM_MIMEParser_STATE_HEADER:
			if (in_ret != SLIM_E_OK)
				SET_VAL(inout_state, (in_ret == SLIM_NMLREADER_E_SUBHEADER) ? SLIM_MIMEParser_STATE_HEADER_SUB : SLIM_MIMEParser_STATE_BODY);
			break;
		case SLIM_MIMEParser_STATE_HEADER_SUB:
			if (in_ret == SLIM_E_OK) SET_VAL(inout_state, SLIM_MIMEParser_STATE_HEADER);
			break;
		case SLIM_MIMEParser_STATE_BODY: { SET_VAL(inout_state, SLIM_MIMEParser_STATE_FINDHEADER); break;}
		default: /* illegal state */
			SLIM_DP(("iTNmlMIMETokenizer_ChangeState : illegal state %d", inout_state));
			return slim_false;
		}
		return slim_true;
		case SLIM_E_WOULDBLOCK: { INCREMENT_VAL(out_cons,in_cons); return slim_false; }
		case SLIM_E_INVAL:
		case SLIM_E_NOMEM:
			*out_cons = in_ret;
			iTMIMEParser_SetState(iTMIMETokenizer_IDirector(self), SLIM_MIMEParser_STATE_ERROR);
			iTMIMEParser_SetError(iTMIMETokenizer_IDirector(self), in_ret); return slim_false;
		case SLIM_NMLREADER_E_ENDDATA:
			INCREMENT_VAL(out_cons,in_cons); INCREMENT_VAL(out_data,in_cons); DECREMENT_VAL(out_len,in_cons);
			return slim_true;
		default: /* unsupported */
			SLIM_DP(("iTNmlMIMETokenizer_ChangeState : unsupported input %d", in_ret));
			return slim_false;
	}
	SLIM_ASSERT(slim_false);
}


typedef slim_int (*ReadProc)(iTNmlMIMETokenizer *self, slim_byte *in_data, slim_int in_len,slim_bool in_bool,slim_int *out_cons);

SLIM_PRIVATE SLIM_ROM ReadProc cSlim_NmlReadProc[] = {
	slim_nil, slim_nil,
		&iTNmlMIMETokenizer_FindVersion,
		&iTNmlMIMETokenizer_FindHeader,
		&iTNmlMIMETokenizer_Header,
		&iTNmlMIMETokenizer_SubHeader,
		&iTNmlMIMETokenizer_Body
};

/*
* returns consumed length.
* if negative returned, some matter occured.
*/
slim_int
iTNmlMIMETokenizer_Read(iTMIMETokenizer *self, slim_int in_state, slim_byte *in_data, slim_int in_len, slim_bool in_eod)
{
	slim_int state, cons;
	slim_int res, part;
	slim_bool cont;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len >= 0);
	
	state = in_state; cont = slim_true; cons = 0;
	while (cont) {
		switch (state) {
		case SLIM_MIMEParser_STATE_FINDVERSION: case SLIM_MIMEParser_STATE_FINDHEADER:
		case SLIM_MIMEParser_STATE_HEADER: case SLIM_MIMEParser_STATE_HEADER_SUB:
		case SLIM_MIMEParser_STATE_BODY:
			res = (*cSlim_NmlReadProc[state])((iTNmlMIMETokenizer*)self, in_data, in_len, in_eod, &part);
			cont = iTNmlMIMETokenizer_ChangeState((iTNmlMIMETokenizer*)self, res, part, &state, &cons, &in_data, &in_len);
			cont = slim_false; /* ugh!: */
			break;
		case SLIM_MIMEParser_STATE_UNREADY:
			SLIM_DP(("iTNmlMIMETokenizer_Read : current state was %d(SLIM_MIMEParser_STATE_UNREADY)", state));
			cont = slim_false;
			break;
		case SLIM_MIMEParser_STATE_READY:
			SLIM_DP(("iTNmlMIMETokenizer_Read : current state was %d(SLIM_MIMEParser_STATE_READY)", state));
			cont = slim_false;
			break;
		case SLIM_MIMEParser_STATE_FINISHED:
			SLIM_DP(("iTNmlMIMETokenizer_Read : current state was %d(SLIM_MIMEParser_STATE_FINISHED)", state));
			cont = slim_false;
			break;
		case SLIM_MIMEParser_STATE_ERROR:
			SLIM_DP(("iTNmlMIMETokenizer_Read : current state was %d(SLIM_MIMEParser_STATE_ERROR)", state));
			cont = slim_false;
			break;
		default:
			SLIM_DP(("iTNmlMIMETokenizer_Read : unsupported state... %d", state));
			cont = slim_false;
			break;
		}
	}
	
	return cons;
}


/*
* SLIM_E_OK : found Version and accepted by Director.
* SLIM_E_WOULDBLOCK : haven't found version yet...
* SLIM_E_INVAL : not mime-data there, and one of them was refused by Director.
*/
slim_int
iTNmlMIMETokenizer_FindVersion(iTNmlMIMETokenizer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons)
{
	slim_split_ss ss[4];
	TMIMEHeaderInfo *info;
	slim_int cur_len, cons = 0;
	slim_bool ans;
	slim_int res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len >= 0);
	
	SLIM_SPLIT_SS_SET(ss[0], in_data, in_len);
	res = SLIM_E_WOULDBLOCK;
	while (slim_splboth_eol(&ss[0])) {
		if (!in_eod && ss[0].len == 0) {
			/* At least one character of the next line is required to parse. */
			ss[1].len += ss[0].s - (ss[1].s + ss[1].len);
			break;
		}
		ss[3] = ss[1]; /* backup original ss */
		cur_len = ss[1].len;
		slim_ss_skipwhite(&ss[1].s, &ss[1].len);
		if (ss[1].len == cur_len) {
			if (slim_splboth_char(&ss[1], SLIM_C(':'))) {
				info = MIMEHeaderInfo_FindSS(ss[2].s, ss[2].len);
				if (info && info->fBase.fID == SLIM_TKID_MIMHDR_MIME_Version) {
					slim_ss_zapwhite(&ss[1].s, &ss[1].len);
					ans = iTMIMEParser_NotifyVersion(iTMIMETokenizer_IDirector(self), ss[1].s, ss[1].len);
					if (ans) {
						res = SLIM_E_OK; cons = ss[0].s - in_data; goto final;
					}
				}
			}
		}
		/* throw non-mime data to Director */
		if (!iTMIMEParser_NotMIMEData(iTMIMETokenizer_IDirector(self), ss[3].s, ss[3].len)) {
			SLIM_DP(("iTNmlMIMETokenizer_FindVersion(): invalid data."));
			res = SLIM_E_INVAL; goto final;
		}
	}
	if (in_eod) {
		SLIM_DP(("iTNmlMIMETokenizer_FindVersion(): encount eod. invalid data."));
		res = SLIM_E_INVAL;
	}
	cons = ss[1].s - in_data;
final:
	SET_VAL(out_cons, cons);
	return res;
}

/*
* skip empty line(it means the line constructed by only <CRLF>).
*
* SLIM_E_OK : found some MIME header and accepted by Director.
* SLIM_E_WOULDBLOCK : haven't found any MIME header yet...
* SLIM_E_INVAL : not mime-data there, and one of them was refused by Director.
* SLIM_NOMEM : rejected FoundHeader
*/
slim_int
iTNmlMIMETokenizer_FindHeader(iTNmlMIMETokenizer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons)
{
	slim_split_ss ss[2];
	slim_int cons, bound_len;
	slim_int res;
	slim_byte *boundary;
	slim_bool ans;
	slim_int boundary_class;

	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len >= 0);
	
	SLIM_SPLIT_SS_SET(ss[0], in_data, in_len);
	res = SLIM_E_WOULDBLOCK; cons = 0;
	
	boundary = iTNmlMIMETokenizer_LockBoundary(self, &bound_len);
	while (slim_splboth_eol(&ss[0])) {
		if (!in_eod && ss[0].len == 0) {
			/* At least one character of the next line is required to parse. */
			ss[1].len += ss[0].s - (ss[1].s + ss[1].len);
			break;
		}
		boundary_class = check_boundary(ss[1].s, ss[1].len, boundary, bound_len);
		if (boundary_class != 0 ) {
			TMIMEEPInfo ep_info;

			TMIMEEPInfo_Tidy(&ep_info);
			TMIMEEPInfo_SetpBoundary(&ep_info, iTNmlMIMETokenizer_pBoundary(self));
			TMIMEEPInfo_SetType(&ep_info, boundary_class);

			iTNmlMIMETokenizer_UnlockBoundary(self);
			ans = iTMIMEParser_EndCurrentPart(iTMIMETokenizer_IDirector(self), (slim_opaque)&ep_info);
			boundary = slim_nil;
			if (ans) {
				res = SLIM_E_WOULDBLOCK; cons = ss[0].s - in_data;
			} else {
				SLIM_DP(("iTNmlMIMETokenizer_FindHeader(): nomem."));
				res = SLIM_E_NOMEM;
			}
			goto final;
		}
		if (ss[1].len != 0) { res = SLIM_E_OK; break; }
	}
	if (res == SLIM_E_OK) {
		ans = iTMIMEParser_FoundHeader(iTMIMETokenizer_IDirector(self));
		if (!ans) {
			SLIM_DP(("iTNmlMIMETokenizer_FindHeader(): nomem."));
			res = SLIM_E_NOMEM;
		}
	}
	cons = ss[1].s - in_data;
final:
	if (res == SLIM_E_WOULDBLOCK && in_eod) {
		cons = in_len; res = SLIM_NMLREADER_E_ENDDATA;
	}
	SET_VAL(out_cons, cons);
	if (boundary) iTNmlMIMETokenizer_UnlockBoundary(self);
	
	return res;
}



/*
* read one line
* SLIM_E_OK : found some header
*
* ugh!: NOT SUPPORT RFC.2321
*/
slim_int
iTNmlMIMETokenizer_Header(iTNmlMIMETokenizer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons)
{
	slim_split_ss ss[3], name = {slim_nil, 0};
	iTMIMEParser *director;
	TMIMEHeaderInfo *info;
	TToken *token;
	slim_int cons, cur_len;
	slim_short name_id, val_reg, val_id;
	slim_bool ans, trail, multiline;
	slim_bool skip = slim_false;
	slim_int res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len >= 0);

	ss[2].s = slim_nil;
	director = iTMIMETokenizer_IDirector(self);
	SLIM_ASSERT(director);
	
	SLIM_SPLIT_SS_SET(ss[0], in_data, in_len);
	res = SLIM_E_WOULDBLOCK; cons = 0;
	
	if (!slim_splboth_eol(&ss[0])) { goto final; }
	if (!in_eod && ss[0].len == 0) {
		/* At least one character of the next line is required to parse. */
		ss[1].len += ss[0].s - (ss[1].s + ss[1].len);
		goto final;
	}
	
	name_id = -1; val_reg = -1; val_id = -1; multiline = slim_false;
	
	/* check length of this line : whether this line is empty or not */
	cur_len = ss[1].len;
	if (cur_len == 0) { /* end of MIME-Header */
		TMIMEEHInfo eh_info;
		TMIMEEHInfo_Tidy(&eh_info);
		TMIMEEHInfo_SetpBoundary(&eh_info, iTNmlMIMETokenizer_pBoundary(self));
		if (iTMIMEParser_EndHeader(director, (slim_opaque)&eh_info)) {
			cons = ss[0].s - in_data; res = SLIM_NMLREADER_E_ENDHEADING;
		} else {
			SLIM_DP(("iTNmlMIMETokenizer_Header(): nomem."));
			res = SLIM_E_NOMEM;
		}
		goto final;
	}
	
	/* check heading of this line */
	slim_ss_skipwhite(&ss[1].s, &ss[1].len);
	if (cur_len != ss[1].len) { /* it's a part of multiline header */
		multiline = slim_true;
		goto get_header_value;
	}
	/* get header name */
#if 1 /* 2003/06/02 permit it */
	skip = !slim_splboth_char(&ss[1], SLIM_C(':'));
#else
	if (!slim_splboth_char(&ss[1], SLIM_C(':'))) { /* it's not header */
		SLIM_DP(("iTNmlMIMETokenizer_Header(): not mime header, invalid data."));
		res = SLIM_E_INVAL; goto final;
	}
#endif
	if (!skip) {
		info = MIMEHeaderInfo_FindSS(ss[2].s, ss[2].len);
		if (info) { /* report as ID */
			name_id = info->fBase.fID;
		} else { /* report as SS */
			name = ss[2];
		}
	}
	
get_header_value:
	/* get header value */
	slim_ss_skipwhite(&ss[1].s, &ss[1].len);
	trail = slim_rfc2822qs_splboth_char(&ss[1], SLIM_C(';'));
	if (skip)
		goto registered;
	
	/* check whether the value can be the SpecID or not */
	switch (name_id) {
	case SLIM_TKID_MIMHDR_Content_Type:
		val_reg = SLIM_MIMEFRAG_REG_MIMETYPE; token = (TToken*)MIMEInfo_FindSS(ss[2].s, ss[2].len);
		if (token) val_id = token->fID;
		break;
	case SLIM_TKID_MIMHDR_Content_Transfer_Encoding:
		val_reg = SLIM_MIMEFRAG_REG_CODEC; token = (TToken*)MIMEEncoding_FindSS(ss[2].s, ss[2].len);
		if (token) val_id = token->fID;
		break;
	case SLIM_TKID_MIMHDR_Content_Disposition: /* ugh!: */
		break;
	}
	if (multiline) {
		ans = iTMIMEParser_AppendHeaderValue(director, ss[2].s, ss[2].len);
	} else {
		if (name_id >= 0) {
			if (val_reg >= 0 && val_id >= 0) {
				ans = iTMIMEParser_NewHeaderII(director, SLIM_MIMEFRAG_REG_MIMEHEADER, name_id, val_reg, val_id);
			} else {
				ans = iTMIMEParser_NewHeaderIS(director, SLIM_MIMEFRAG_REG_MIMEHEADER, name_id, ss[2].s, ss[2].len);
			}
		} else {
			ans = iTMIMEParser_NewHeaderSS(director, name.s, name.len, ss[2].s, ss[2].len);
		}
	}
	
	if (!ans) {
		SLIM_DP(("iTNmlMIMETokenizer_Header(): nomem."));
		res = SLIM_E_NOMEM; goto final;
	}
registered:
	if (trail) {
		res = SLIM_NMLREADER_E_SUBHEADER;
		iTMIMEParser_SetState(director, SLIM_MIMEParser_STATE_HEADER_SUB);
		cons = ss[1].s - in_data;
	} else if (!slim_isalnum((slim_int)ss[0].s[0]) &&
		!(ss[0].len >= 2 && !slim_memcmp((void*)ss[0].s, SLIM_T("\015\012"), 2))) { /* multiline header value */
		cons = ss[0].s - in_data; res = SLIM_E_OK;
	} else {
		ans = iTMIMEParser_EndCurrentHeader(director);
		if (!ans) {
			SLIM_DP(("iTNmlMIMETokenizer_Header(): invalid data."));
			res = SLIM_E_INVAL;
		}
		else { res = SLIM_E_OK; cons = ss[0].s - in_data; }
	}
	
final:
	SET_VAL(out_cons, cons);
	SLIM_ASSERT(!(cons==0 && in_eod));
	return (cons == 0 && in_eod) ? SLIM_E_INVAL : res;
}


/*
* read one parameter
* SLIM_E_OK : found some parameters, and end this header's params.
* SLIM_NMLREADER_E_SUBHEADER : trailing sub-params there.
*
* ugh!: NOT SUPPORT RFC.2321
*/
slim_int
iTNmlMIMETokenizer_SubHeader(iTNmlMIMETokenizer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons)
{
#if 1 /* 2003/05/18 */
	slim_split_ss ss[4], name = {slim_nil, 0};
	iTMIMEParser *director;
	TMIMEHeaderInfo *info;
	TToken *token;
	slim_int cons;
	slim_short name_id, val_reg, val_id;
	slim_bool cont, ans = slim_false;
	slim_int res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len >= 0);
	
	director = iTMIMETokenizer_IDirector(self);
	SLIM_ASSERT(director);
	
	SLIM_SPLIT_SS_SET(ss[0], in_data, in_len);
	res = SLIM_E_WOULDBLOCK;
	cons = 0;
	
	if (!slim_splboth_eol(&ss[0])) goto final;
	if (!in_eod && ss[0].len == 0) {
		/* At least one character of the next line is required to parse. */
		ss[1].len += ss[0].s - (ss[1].s + ss[1].len);
		goto final;
	}
	if (ss[1].len == 0 && slim_isalnum((slim_int)ss[0].s[0])) { /* end of sub-header */
		SET_VAL(out_cons, ss[0].s - in_data);
		ans = iTMIMEParser_EndCurrentHeader(director);
		SLIM_ASSERT(ans);
		return SLIM_E_OK;
	}
	cons = ss[0].s - in_data;
	cont = slim_true;
	while (cont) {
		cont = slim_rfc2822qs_splboth_char(&ss[1], SLIM_C(';'));
		if (!slim_splboth_char(&ss[2], SLIM_C('='))) {
			continue;
		}
		slim_ss_zapwhite(&ss[3].s, &ss[3].len); /* param name */
		slim_ss_zapwhite(&ss[2].s, &ss[2].len);
		slim_ss_zapdquote(&ss[2].s, &ss[2].len);
		name_id = -1; val_reg = -1; val_id = -1;
		info = MIMEHeaderInfo_FindSS(ss[3].s, ss[3].len);
		if (info) {		/* report as ID */
			name_id = info->fBase.fID;
		} else {
			name = ss[3];
		}
		switch (name_id) {
		case SLIM_TKID_MIMHDR_charset:
			val_reg = SLIM_MIMEFRAG_REG_CHARSET; token = (TToken*)CharSetInfo_Find(ss[2].s, ss[2].len);
			if (token) val_id = token->fID;
			break;
		case SLIM_TKID_MIMHDR_type:
			val_reg = SLIM_MIMEFRAG_REG_MIMETYPE; token = (TToken*)MIMEInfo_FindSS(ss[2].s, ss[2].len);
			if (token) val_id = token->fID;
			break;
		}
		if (name_id > 0) {
			if (val_reg > 0 && val_id >= 0) {
				ans = iTMIMEParser_NewHeaderII(director, SLIM_MIMEFRAG_REG_MIMEHEADER, name_id, val_reg, val_id);
			} else {
				ans = iTMIMEParser_NewHeaderIS(director, SLIM_MIMEFRAG_REG_MIMEHEADER, name_id, ss[2].s, ss[2].len);
			}
		} else {
			ans = iTMIMEParser_NewHeaderSS(director, name.s, name.len, ss[2].s, ss[2].len);
		}
		if (!ans) {
			SLIM_DP(("iTNmlMIMETokenizer_SubHeader(): failed new header. nomem."));
			res = SLIM_E_NOMEM; goto final;
		}
	}
	if (res == SLIM_E_WOULDBLOCK) {
		if (!slim_isalnum((slim_int)ss[0].s[0]) &&
			!(ss[0].len >= 2 && !slim_memcmp((void*)ss[0].s, SLIM_T("\015\012"), 2))) {
			res = SLIM_NMLREADER_E_SUBHEADER;
		} else {
			ans = iTMIMEParser_EndCurrentHeader(director);
			res = (ans) ? SLIM_E_OK : SLIM_E_INVAL;
			SLIM_ASSERT(res == SLIM_E_OK);
		}
	}
final:
	SET_VAL(out_cons, cons);
	SLIM_ASSERT(!(cons == 0 && in_eod));
	return (cons == 0 && in_eod) ? SLIM_E_INVAL : res;
	
#else
	slim_split_ss ss[3], as[2], name = {slim_nil, 0};
	iTMIMEParser *director;
	TMIMEHeaderInfo *info;
	TToken *token;
	slim_int cons, cur_len;
	slim_short name_id, val_reg, val_id;
	slim_bool ans, trail, eol;
	slim_int res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len >= 0);
	
	director = iTMIMETokenizer_IDirector(self);
	SLIM_ASSERT(director);
	
	SLIM_SPLIT_SS_SET(ss[0], in_data, in_len);
	res = SLIM_E_WOULDBLOCK;
	cons = 0; eol = slim_false; trail = slim_false;
	
	while (slim_splboth_eol(&ss[0])) {
		SLIM_SPLIT_SS_SET(as[0], ss[1].s, ss[1].len);
		if (iTNmlMIMETokenizer_IsTrailing(self)) {
			eol = slim_false;
			slim_ss_zapwhite(&ss[1].s, &ss[1].len);
			trail = slim_splboth_char(&ss[1], SLIM_C(';'));
			cur_len = ss[2].len;
			slim_ss_zapdquote(&ss[2].s, &ss[2].len);
			ans = iTMIMEParser_AppendHeaderValue(director, ss[2].s, ss[2].len);
			if (!ans)
			{ res = SLIM_E_NOMEM; goto final;}
			if (iTNmlMIMETokenizer_SetTrailing(self, ((cur_len == ss[2].len+1) ? slim_true : slim_false))) continue;
			if (!trail) {
				ans = iTMIMEParser_EndCurrentHeader(director);
				if (!ans) { res = SLIM_E_INVAL; } else { cons = ss[0].s - in_data; res = SLIM_E_OK; }
				goto final;
			}
		}
		cur_len = ss[1].len;
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		/* check length of this line : whether this line is empty or not OR whether this is New header line */
		if (cur_len == 0 || ss[1].len == cur_len) { /* end of line. try next */
			if (eol) {		/* end of line has come. end sub-param. */
				res = SLIM_E_OK; cons = ss[1].s - in_data;
				if (trail) {
					slim_splboth_eol(&ss[0]);
					cur_len = ss[0].len;
					slim_ss_zapwhite(&ss[0].s, &ss[0].len);
					if (ss[0].len != cur_len) trail = slim_false;
					iTNmlMIMETokenizer_SetTrailing(self, trail);
				}
				if (!trail) {
					ans = iTMIMEParser_EndCurrentHeader(director);
					if (!ans) res = SLIM_E_INVAL;
				}
				goto final;
			} else {
				eol = slim_true;
				if (cur_len == 0) continue;
			}
		}
		/* get params in this line */
		while (slim_splboth_char(&ss[1], SLIM_C('='))) {
			name_id = -1; val_reg = -1; val_id = -1;
			/* get param name */
			slim_ss_skipwhite(&ss[2].s, &ss[2].len);
			info = MIMEHeaderInfo_FindSS(ss[2].s, ss[2].len);
			if (info) {		/* report as ID */
				name_id = TToken_ID(info);
			} else {
				name = ss[2];
			}
#if 1
			trail = slim_splboth_char(&ss[1], SLIM_C(';'));
#else
			/* check trail */
			val_head = ss[1].s; checked = slim_false;
check_trail:
			SLIM_SPLIT_SS_SET(as[0], ss[1].s, ss[1].len);
			ans = slim_splboth_char(&as[0], SLIM_C('&'));
			trail = slim_splboth_char(&ss[1], SLIM_C(';'));
			if (ans && trail && as[1].len < ss[2].len && ss[1].len > 0) {
			/*
			* it will be special character : "&(hoge);"
			* (2003/03/30
			*  i haven't supported translation these chars as proper form.)
			*
				*/
				checked = slim_true; goto check_trail;
			}
			/* get param value */
			tmp = ss[2].s+ss[2].len-val_head;
			SLIM_SPLIT_SS_SET(ss[2], val_head, tmp);
#endif
			slim_ss_zapwhite(&ss[2].s, &ss[2].len);
			cur_len = ss[2].len;
			slim_ss_zapdquote(&ss[2].s, &ss[2].len);
			iTNmlMIMETokenizer_SetTrailing(self, (!trail && ((cur_len-ss[2].len)==1)));
			switch (name_id) {
			case SLIM_TKID_MIMEHDR_charset:
				val_reg = SLIM_MIMEFRAG_REG_CHARSET; token = (TToken*)CharSetInfo_Find(ss[2].s, ss[2].len);
				if (token) val_id = TToken_ID(token);
				break;
			case SLIM_TKID_MIMEHDR_type:
				val_reg = SLIM_MIMEFRAG_REG_MIMETYPE; token = (TToken*)MIMEHeaderInfo_FindSS(ss[2].s, ss[2].len);
				if (token) val_id = TToken_ID(token);
				break;
			}
			if (name_id > 0) {
				if (val_reg > 0 && val_id > 0) {
					ans = iTMIMEParser_NewHeaderII(director, SLIM_MIMEFRAG_REG_MIMEHEADER, name_id, val_reg, val_id);
				} else {
					ans = iTMIMEParser_NewHeaderIS(director, SLIM_MIMEFRAG_REG_MIMEHEADER, name_id, ss[2].s, ss[2].len);
				}
			} else {
				ans = iTMIMEParser_NewHeaderSS(director, name.s, name.len, ss[2].s, ss[2].len);
			}
			if (!ans)
			{ res = SLIM_E_NOMEM; goto final; }
			if (iTNmlMIMETokenizer_IsTrailing(self)) break;
			if (!trail) {
				ans = iTMIMEParser_EndCurrentHeader(director);
				if (!ans) { res = SLIM_E_INVAL; } else { cons = ss[0].s - in_data; res = SLIM_E_OK; }
				goto final;
			}
		}
		eol = slim_true;
  }
  cons = ss[1].s - in_data;
  
final:
  SET_VAL(out_cons, cons);
  if (res == SLIM_E_OK && trail) res = SLIM_NMLREADER_E_SUBHEADER;
  return res;
#endif /* end 2003/05/18 */
}


slim_byte*
iTNmlMIMETokenizer_LockBoundary(iTNmlMIMETokenizer *self, slim_int *out_len)
{
	TString str;
	slim_byte *res = slim_nil;
	
	SLIM_ASSERT(self);
	
	str = iTNmlMIMETokenizer_Boundary(self);
	if (str) {
		res = TString_Lock(str); SET_VAL(out_len, TString_Length(str));
	}
	return res;
}

void
iTNmlMIMETokenizer_UnlockBoundary(iTNmlMIMETokenizer *self)
{
	TString str;
	
	SLIM_ASSERT(self);
	
	str = iTNmlMIMETokenizer_Boundary(self);
	if (str) TString_Unlock(str);
}


/*
* SLIM_E_OK : the body of currect part was finished.
*/
slim_int
iTNmlMIMETokenizer_Body(iTNmlMIMETokenizer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons)
{
	slim_split_ss ss[2];
	iTMIMEParser *director;
	slim_byte *head, *tail, *prev_tail;
	slim_byte *boundary = slim_nil;
	slim_int cons, bound_len;
	slim_int res, ans;
	slim_int boundary_class;

	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len >= 0);
	
	director = iTMIMETokenizer_IDirector(self);
	SLIM_ASSERT(director);
	
	boundary = iTNmlMIMETokenizer_LockBoundary(self, &bound_len);
	
	SLIM_SPLIT_SS_SET(ss[0], in_data, in_len);
	head = slim_nil; tail = slim_nil;
	res = SLIM_E_WOULDBLOCK; cons = 0;
	while (slim_splboth_eol(&ss[0])) {
		if (!in_eod && ss[0].len == 0) {
			/* At least one character of the next line is required to parse. */
			ss[1].len += ss[0].s - (ss[1].s + ss[1].len);
			break;
		}
		/* compare against the current boundary */
		boundary_class = check_boundary(ss[1].s, ss[1].len, boundary, bound_len);
		if (boundary_class != 0 ) {
			TMIMEEPInfo ep_info;
			
			TMIMEEPInfo_Tidy(&ep_info);
			TMIMEEPInfo_SetpBoundary(&ep_info, iTNmlMIMETokenizer_pBoundary(self));
			TMIMEEPInfo_SetType(&ep_info, boundary_class);
			
			if (head) {
				tail = ss[1].s;
				prev_tail = tail-2;
				if (slim_iseol(*prev_tail) && *prev_tail == 0x0D && *(prev_tail + 1) == 0x0A)
					tail -= 2;
				else
					tail -= 1;
				ans = iTMIMEParser_AppendBody(director, head, (tail-head));
				if (ans < 0) {
					SLIM_DP(("iTNmlMIMETokenizer_Body(): failed appending body."));
					res = SLIM_E_NOMEM; goto final;
				}
			}
			iTNmlMIMETokenizer_UnlockBoundary(self);
			boundary = slim_nil;
			if (iTMIMEParser_EndCurrentPart(director, (slim_opaque)&ep_info)) {
				res = SLIM_E_OK; cons = ss[0].s - in_data;
			} else {
				SLIM_DP(("iTNmlMIMETokenizer_Body(): failed ending current part."));
				res = SLIM_E_NOMEM;
			}
			goto final;
		}
		if (!head) head = ss[1].s;
	}
	if (head) {
		tail = ss[1].s;
		ans = iTMIMEParser_AppendBody(director, head, (tail-head));
		if (ans < 0) {
			SLIM_DP(("iTNmlMIMETokenizer_Body(): failed appending body."));
			res = SLIM_E_NOMEM; goto final;
		}
	} else if (in_eod) {
		/* one chance */
		boundary_class = check_boundary(ss[1].s, ss[1].len, boundary, bound_len);
		if (boundary_class != 0 ) {
			TMIMEEPInfo ep_info;

			TMIMEEPInfo_Tidy(&ep_info);
			TMIMEEPInfo_SetpBoundary(&ep_info, iTNmlMIMETokenizer_pBoundary(self));
			TMIMEEPInfo_SetType(&ep_info, boundary_class);

			if (head) {
				tail = ss[1].s - 1;
				ans = iTMIMEParser_AppendBody(director, head, (tail-head));
				if (ans < 0) {
					SLIM_DP(("iTNmlMIMETokenizer_Body(): failed appending body."));
					res = SLIM_E_NOMEM; goto final;
				}
			}
			iTNmlMIMETokenizer_UnlockBoundary(self);
			boundary = slim_nil;
			if (iTMIMEParser_EndCurrentPart(director, (slim_opaque)&ep_info)) {
				res = SLIM_E_OK; cons = ss[0].s - in_data;
			} else {
				SLIM_DP(("iTNmlMIMETokenizer_Body(): failed ending current part."));
				res = SLIM_E_NOMEM;
			}
			goto final;
		}
		SLIM_ASSERT(slim_false);
		res = SLIM_E_INVAL; goto final;
	}
	cons = ss[1].s - in_data;
	
final:
	if (boundary) iTNmlMIMETokenizer_UnlockBoundary(self);
	SET_VAL(out_cons, cons);
	return res;
}


/* Director */
#define TNmlMIMEParser_Locate(self) (iTNmlMIMEParser*)(TMIMEParser_Locate((self)))
#define TNmlMIMEParser_Unlocate(self) TMIMEParser_Unlocate((self))
#define TNmlMIMEParser_Lock(self) (iTNmlMIMEParser*)(TMIMEParser_Lock((self)))
#define TNmlMIMEParser_Unlock(self) TMIMEParser_Unlock((self))

#if 1
slim_bool
iTNmlMIMEParser_Initialize(iTMIMEParser *self, TMIMEDataClass *in_mimeclass)
{
	TMIMEData result;
	TMIMEMaker factory;
	TMIMETokenizer reader;
	TMIMEBuffer *buf = iTNmlMIMEParser_Buffer((iTNmlMIMEParser*)self);
	slim_bool buf_readied;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_mimeclass);
	
	result = MIMEData_New(in_mimeclass); /* ugh!: MUST set proper mode */
	factory = MIMEMaker_New((TMIMEMakerClass*)&cSlim_NormalFactoryClass, MIMEData_MIMETree(in_mimeclass)); /*, (TMIMEParser)obj);*/
	reader = MIMETokenizer_New((TMIMETokenizerClass*)&cSlim_NormalReaderClass); /*, (TMIMEParser)obj);*/
	buf_readied = TMIMEBuffer_Initialize(buf);
	
	if (!(result && factory && reader && buf_readied)) goto failed;
	
	iTMIMEParser_SetResult(self, result);
	iTMIMEParser_SetFactory(self, factory);
	iTMIMEParser_SetReader(self, reader);
	iTMIMEParser_SetCurrentPart(self, TMIMEData_Data(result));
	iTMIMEParser_SetCurrentHeader(self, slim_pix_nil);
	iTMIMEParser_SetError(self, SLIM_E_OK); /* no error */
	iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_READY);
	iTMIMEParser_SetDepth(self, 0);
	iTMIMEParser_SkipOFF(self);
	iTNmlMIMEParser_SetCB(self, slim_nil);
	iTNmlMIMEParser_SetReceiver(self, slim_nil);
	return slim_true;
	
failed:
	if (result) TMIMEData_Delete(result);
	if (factory) TMIMEMaker_Delete(factory);
	if (reader) TMIMETokenizer_Delete(reader);
	if (buf_readied) TMIMEBuffer_Finalize(buf);
	return slim_false;
}
#else
TMIMEParser
NmlMIMEParser_New(TMIMEParserClass *classe, TMIMEDataClass *in_mimeclass)
{
	slim_handle obj;
	TMIMEData result;
	TMIMEMaker factory;
	TMIMETokenizer reader;
	
	SLIM_ASSERT(classe);
	SLIM_ASSERT(in_mimeclass);
	
	obj = slim_handle_zeroalloc(sizeof(iTNmlMIMEParser));
	if (!obj) return slim_nil;
	
	result = MIMEData_New(in_mimeclass); /* ugh!: MUST set proper mode */
	factory = MIMEMaker_New((TMIMEMakerClass*)&cSlim_NormalFactoryClass, MIMEData_MIMETree(in_mimeclass), (TMIMEParser)obj);
	reader = MIMETokenizer_New((TMIMETokenizerClass*)&cSlim_NormalReaderClass, (TMIMEParser)obj);
	
	if (result && factory && reader) {
		iTNmlMIMEParser *iobj;
		slim_bool ans;
		
		iobj = TNmlMIMEParser_Lock(obj);
		ans = TMIMEBuffer_Initialize(iTNmlMIMEParser_Buffer(iobj));
		if (ans) {
			iTMIMEParser_SetResult(iobj, result);
			iTMIMEParser_SetFactory(iobj, factory);
			iTMIMEParser_SetReader(iobj, reader);
			iTMIMEParser_SetCurrentPart(iobj, TMIMEData_Data(result));
			iTMIMEParser_SetCurrentHeader(iobj, slim_pix_nil);
			iTMIMEParser_SetError(iobj, SLIM_E_OK); /* no error */
			iTMIMEParser_SetState(iobj, SLIM_MIMEParser_STATE_READY);
			iTMIMEParser_SetDepth(iobj, 0);
			iTMIMEParser_SkipOFF(iobj);
			iTNmlMIMEParser_SetCB(iobj, slim_nil);
			iTNmlMIMEParser_SetReceiver(iobj, slim_nil);
		}
		TNmlMIMEParser_Unlock(obj);
		if (ans) return (TMIMEParser)obj;
	}
	
	if (result) TMIMEData_Delete(result);
	if (factory) TMIMEMaker_Delete(factory);
	if (reader) TMIMETokenizer_Delete(reader);
	return slim_nil;
}
#endif

void
iTNmlMIMEParser_Finalize(iTMIMEParser *in_self)
{
	iTNmlMIMEParser *self = (iTNmlMIMEParser*)in_self;
	SLIM_ASSERT(self);
	
	/* finalize extention field */
	
	if (iTMIMEParser_Result(self)) TMIMEData_Delete(iTMIMEParser_Result(self));
	if (iTMIMEParser_Factory(self)) TMIMEMaker_Delete(iTMIMEParser_Factory(self));
	if (iTMIMEParser_Reader(self)) TMIMETokenizer_Delete(iTMIMEParser_Reader(self));
	TMIMEBuffer_Finalize(iTNmlMIMEParser_Buffer(self));
	
	slim_memset(self, 0, sizeof(iTMIMEParser)); /* for safe */
}

/* callbacks from reader */
slim_bool
iTNmlMIMEParser_NotMIMEData(iTMIMEParser *self, slim_char *in_str, slim_int in_len)
{
	slim_bool res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_str);
	SLIM_ASSERT(in_len >= 0);
	
	SLIM_ASSERT(iTMIMEParser_State(self) == SLIM_MIMEParser_STATE_FINDVERSION);
	
	if ((iTNmlMIMEParser_CB(self) && iTNmlMIMEParser_Receiver(self))) {
		res = (*iTNmlMIMEParser_CB(self))(iTNmlMIMEParser_Receiver(self), in_str, in_len);
	} else {
		res = slim_true;
	}
	return res;
}

slim_bool
iTNmlMIMEParser_NotifyVersion(iTMIMEParser *self, slim_char *in_str, slim_int in_len)
{
	slim_bool res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_str);
	SLIM_ASSERT(in_len > 0);
	
	SLIM_ASSERT(iTMIMEParser_State(self) == SLIM_MIMEParser_STATE_FINDVERSION);
	res = (slim_memcmp(in_str, SLIM_T("1.0"), in_len) == 0);
	if (res) iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_FINDHEADER);
	return res;
}

slim_bool
iTNmlMIMEParser_FoundHeader(iTMIMEParser *self)
{
	slim_pix new_part;
	
	SLIM_ASSERT(self);
	
	SLIM_ASSERT(iTMIMEParser_State(self) == SLIM_MIMEParser_STATE_FINDHEADER);
	
	new_part = iTMIMEMaker_NewChildPart(iTMIMEParser_IFactory(self), iTMIMEParser_CurrentPart(self));
	if (new_part == slim_pix_nil) {
		SLIM_ASSERT(slim_false);
		iTMIMEParser_SetError(self, SLIM_E_NOMEM); return slim_false;
	}
	iTMIMEParser_SetCurrentPart(self, new_part);
	iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_HEADER);
	return slim_true;
}

slim_pix
iTNmlMIMEParser_NewHeader(iTMIMEParser *self, slim_int in_state)
{
	slim_pix header = slim_pix_nil;
	iTMIMEMaker *factory;
	
	SLIM_ASSERT(self);
	
	factory = iTMIMEParser_IFactory(self);
	SLIM_ASSERT(factory);
	
	switch (in_state) {
	case SLIM_MIMEParser_STATE_HEADER:
		{ header = iTMIMEMaker_NewHeader(factory, iTMIMEParser_CurrentPart(self)); break; }
	case SLIM_MIMEParser_STATE_HEADER_SUB:
		{ header = iTMIMEMaker_NewParam(factory, iTMIMEParser_CurrentHeader(self)); break; }
	default:
		{ SLIM_DP(("iTNmlMIMEParser_NewHeader : illegal state %d", in_state)); break; }
	}
	
	return header;
}

slim_bool
iTNmlMIMEParser_NewHeaderSS(iTMIMEParser *self, slim_char *in_name, slim_int in_name_len,
                            slim_char *in_val, slim_int in_val_len)
{
	slim_pix header;
	iTMIMEMaker *factory;
	slim_int state;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_name);
	SLIM_ASSERT(in_name_len > 0);
	SLIM_ASSERT(in_val);
	
	factory = iTMIMEParser_IFactory(self);
	SLIM_ASSERT(factory);
	
	state = iTMIMEParser_State(self);
	header = iTNmlMIMEParser_NewHeader(self, state);
	if (header == slim_pix_nil ||
		!iTNmlMIMEMaker_SetHeaderSrcSS(factory, header, SLIM_MIMEHEADER_SRC_NAME, in_name, in_name_len) ||
		!iTNmlMIMEMaker_SetHeaderSrcSS(factory, header, SLIM_MIMEHEADER_SRC_VALUE, in_val, in_val_len)) {
		SLIM_ASSERT(slim_false);
		iTMIMEParser_SetError(self, SLIM_E_NOMEM); return slim_false;
	}
	
	if (state == SLIM_MIMEParser_STATE_HEADER) {
		iTMIMEParser_SetCurrentHeader(self, header);
	}
	return slim_true;
}

slim_bool
iTNmlMIMEParser_NewHeaderIS(iTMIMEParser *self, slim_short in_name_reg, slim_short in_name_idx,
                            slim_char *in_val, slim_int in_val_len)
{
	slim_pix header;
	iTMIMEMaker *factory;
	slim_int state;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_val);
	
	factory = iTMIMEParser_IFactory(self);
	SLIM_ASSERT(factory);
	
	state = iTMIMEParser_State(self);
	header = iTNmlMIMEParser_NewHeader(self, state);
	if (header == slim_pix_nil ||
		!iTNmlMIMEMaker_SetHeaderSrcSpecID(factory, header, SLIM_MIMEHEADER_SRC_NAME, in_name_reg, in_name_idx) ||
		!iTNmlMIMEMaker_SetHeaderSrcSS(factory, header, SLIM_MIMEHEADER_SRC_VALUE, in_val, in_val_len)) {
		SLIM_ASSERT(slim_false);
		iTMIMEParser_SetError(self, SLIM_E_NOMEM); return slim_false;
	}
	
	if (state == SLIM_MIMEParser_STATE_HEADER) {
		iTMIMEParser_SetCurrentHeader(self, header);
	}
	return slim_true;
}

slim_bool
iTNmlMIMEParser_NewHeaderII(iTMIMEParser *self, slim_short in_name_reg, slim_short in_name_idx,
                            slim_short in_val_reg, slim_short in_val_idx)
{
	slim_pix header;
	iTMIMEMaker *factory;
	slim_int state;
	
	SLIM_ASSERT(self);
	
	factory = iTMIMEParser_IFactory(self);
	SLIM_ASSERT(factory);
	
	state = iTMIMEParser_State(self);
	header = iTNmlMIMEParser_NewHeader(self, state);
	if (header == slim_pix_nil ||
		!iTNmlMIMEMaker_SetHeaderSrcSpecID(factory, header, SLIM_MIMEHEADER_SRC_NAME, in_name_reg, in_name_idx) ||
		!iTNmlMIMEMaker_SetHeaderSrcSpecID(factory, header, SLIM_MIMEHEADER_SRC_VALUE, in_val_reg, in_val_idx)) {
		SLIM_ASSERT(slim_false);
		iTMIMEParser_SetError(self, SLIM_E_NOMEM); return slim_false;
	}
	
	if (state == SLIM_MIMEParser_STATE_HEADER) {
		iTMIMEParser_SetCurrentHeader(self, header);
	}
	return slim_true;
}

slim_bool
iTNmlMIMEParser_AppendHeaderValue(iTMIMEParser *self, slim_char *in_val, slim_int in_len)
{
	slim_pix target;
	iTMIMEMaker *factory;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_val);
	SLIM_ASSERT(in_len > 0);
	
	factory = iTMIMEParser_IFactory(self);
	SLIM_ASSERT(factory);
	
	target = iTMIMEParser_CurrentHeader(self);
	SLIM_ASSERT(target);
	if (iTMIMEParser_State(self) == SLIM_MIMEParser_STATE_HEADER_SUB) {
		target = TMIMETree_LastParamByHeader(MIMEData_MIMETree(iTMIMEParser_MIMEClass(self)), target);
		SLIM_ASSERT(target);
	}
	return iTMIMEMaker_AppendHeaderValue(factory, target, in_val, in_len);
}

slim_bool
iTNmlMIMEParser_EndCurrentHeader(iTMIMEParser *self)
{
	SLIM_ASSERT(self);
	
	SLIM_ASSERT(iTMIMEParser_State(self) == SLIM_MIMEParser_STATE_HEADER ||
		iTMIMEParser_State(self) == SLIM_MIMEParser_STATE_HEADER_SUB);
	
	iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_HEADER);
	return slim_true;
}

void
iTNmlMIMEParser_CheckMultipart(iTNmlMIMEParser *self)
{
	TTree *tree;
	slim_pix ctype_pix;
	slim_byte *label;
	slim_int len;
	
	/* check the content-type of current-part */
	
	tree = MIMEData_MIMETree(iTMIMEParser_MIMEClass(self));
	SLIM_ASSERT(tree);
	ctype_pix = TMIMETree_HeaderByPartID(tree, iTMIMEParser_CurrentPart(self),
		SLIM_MIMEFRAG_REG_MIMEHEADER, SLIM_TKID_MIMHDR_Content_Type);
	if (ctype_pix == slim_pix_nil) return;
	label = TMIMETree_LocateHeaderValue(tree, ctype_pix, &len, slim_nil);
	if (label) {
		if (len >= 10 && !slim_strncmp_nocase(label, SLIM_T("multipart/"), 10))
			iTMIMEParser_SetContentType(self, SLIM_TKID_MIME_multipart_form_data);
	}
	TMIMETree_UnlocateHeaderValue(tree, ctype_pix);
}

slim_bool
iTNmlMIMEParser_EndHeader(iTMIMEParser *self, slim_opaque inout_info)
{
	TMIMETree *tree;
	TMIMEEHInfo *info = (TMIMEEHInfo*)inout_info;
	slim_pix part_pix;
	slim_short cont_type = 0, charset = 0, codec = 0;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_info);
	
	SLIM_ASSERT(iTMIMEParser_State(self) == SLIM_MIMEParser_STATE_HEADER);
	
#if VERBOSE
	SLIM_DP(("start end-header"));
#endif
	tree = MIMEData_MIMETree(iTMIMEParser_MIMEClass(self));
	SLIM_ASSERT(tree);
	part_pix = iTMIMEParser_CurrentPart(self);
	SLIM_ASSERT(part_pix != slim_pix_nil);
	
	/* check content-type */
	cont_type = TMIMETree_ContentTypeByPart(tree, part_pix);
	if (cont_type >= 0) iTMIMEParser_SetContentType(self, cont_type);
	
	/* check cherset */
	charset = TMIMETree_CharsetByPart(tree, part_pix);
	iTMIMEParser_SetCharset(self, charset);
	
	/* check transfer-encoding */
	codec = TMIMETree_TransferEncodingByPart(tree, part_pix);
	if (codec >= 0) iTMIMEParser_SetEncoding(self, codec);
	
	/* reflesh skip switch */
	if (self->fClass->fJudgeSkipON)
		(*self->fClass->fJudgeSkipON)(self);
	
		/*
		* ask boundary if need
	*/
	
	/* ugh!: too adhoc method... */
	if (iTMIMEParser_IsMultipart(self)) {
		TString copy;
		iTMIMEMaker *factory;
		slim_byte *boundary;
		slim_int len;
		
		factory = iTMIMEParser_IFactory(self);
#if 0
		boundary = TMIMETree_LockBoundaryByPart(tree, iTMIMEParser_CurrentPart(self), &len);
#else
		boundary = iTMIMEMaker_LockBoundary(factory, iTMIMEParser_CurrentPart(self), &len);
#endif
		if (!boundary) { /* NOMEM */
			SLIM_ASSERT(slim_false);
			iTMIMEParser_SetError(self, SLIM_E_NOMEM); return slim_false;
		}
		copy = String_NewSS(boundary, len);
#if 0
		TMIMETree_UnlockBoundaryByPart(tree, iTMIMEParser_CurrentPart(self));
#else
		iTMIMEMaker_UnlockBoundary(factory, iTMIMEParser_CurrentPart(self));
#endif
		if (!copy) { /* NOMEM */
			SLIM_ASSERT(slim_false);
			iTMIMEParser_SetError(self, SLIM_E_NOMEM); return slim_false;
		}
		TMIMEEHInfo_SetBoundary(info, copy);
	}
	
	iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_BODY);
	iTMIMEParser_SetCurrentBody(self, slim_pix_nil);
	
#if VERBOSE
	SLIM_DP(("end-header done."));
#endif
	return slim_true;
}

slim_int
iTNmlMIMEParser_AppendBody(iTMIMEParser *self, slim_byte *in_data, slim_int in_len)
{
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len >= 0);
	
	SLIM_ASSERT(iTMIMEParser_State(self) == SLIM_MIMEParser_STATE_BODY);
	
	if (iTMIMEParser_Skip(self)) return in_len;
	
	/* create new body if need */
	if (iTMIMEParser_CurrentBody(self) == slim_pix_nil) {
		slim_pix new_body;
		
		new_body = iTMIMEMaker_NewBody(iTMIMEParser_IFactory(self),
			iTMIMEParser_CurrentPart(self), iTMIMEParser_Charset(self),
			iTMIMEParser_Encoding(self));
		if (new_body == slim_pix_nil) {
			SLIM_ASSERT(slim_false);
			iTMIMEParser_SetError(self, SLIM_E_NOMEM);
			return -1;
		}
		iTMIMEParser_SetCurrentBody(self, new_body);
	}
	
	return iTMIMEMaker_AppendContent(iTMIMEParser_IFactory(self), iTMIMEParser_CurrentBody(self),
		in_data, in_len, iTMIMEParser_Encoding(self));
}

slim_bool
iTNmlMIMEParser_EndCurrentPart(iTMIMEParser *self, slim_opaque inout_info)
{
	TString copy = slim_nil;
	iTMIMEMaker *factory;
	TMIMEEPInfo *info;
	slim_pix parent_pix;
	slim_bool mp;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_info);
	
	SLIM_ASSERT(iTMIMEParser_State(self) == SLIM_MIMEParser_STATE_FINDHEADER || iTMIMEParser_State(self) == SLIM_MIMEParser_STATE_BODY);
	
	info = (TMIMEEPInfo*)inout_info;
	factory = iTMIMEParser_IFactory(self);
	SLIM_ASSERT(factory);
	
#if VERBOSE
	SLIM_DP(("start end-current-part"));
#endif
	/* reflesh skip switch */
	if (self->fClass->fJudgeSkipOFF)
		(*self->fClass->fJudgeSkipOFF)(self);
	
	/* check the content-type of the current part */
	mp = iTMIMEParser_IsMultipart(self);
	if (mp && TMIMEEPInfo_Type(info) == SLIM_MIMEEPINFO_TYPE_ENDSINGLEPART) {
		/* start multiparts */
		if (TMIMETree_FirstChild(iTMIMEMaker_MIMETree(factory), iTMIMEParser_CurrentPart(self)) == slim_nil)
			iTMIMEParser_IncDepth(self);
		iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_FINDHEADER);
	} else {
		/* check whether the current multipart was finished or not */
		switch (TMIMEEPInfo_Type(info)) {
		case SLIM_MIMEEPINFO_TYPE_ENDMULTIPART:
			{
				slim_byte *boundary;
				slim_int len;
				
				parent_pix = iTMIMEMaker_Parent(factory, iTMIMEParser_CurrentPart(self));
				SLIM_ASSERT(parent_pix);
				iTMIMEParser_SetCurrentPart(self, parent_pix);
				if (iTMIMEParser_DecDepth(self) >= 1) {
					parent_pix = iTMIMEMaker_Parent(factory, iTMIMEParser_CurrentPart(self));
					SLIM_ASSERT(parent_pix);
					boundary = iTMIMEMaker_LockBoundary(factory, parent_pix, &len);
					if (!boundary) { /* Top MIME-Layer or NOMEM */
						SLIM_ASSERT(slim_false);
						iTMIMEParser_SetError(self, SLIM_E_NOMEM); return slim_false;
					}
					copy = String_NewSS(boundary, len);
					iTMIMEMaker_UnlockBoundary(factory, iTMIMEParser_CurrentPart(self));
					if (!copy) { /* NOMEM */
						SLIM_ASSERT(slim_false);
						iTMIMEParser_SetError(self, SLIM_E_NOMEM); return slim_false;
					}
				}
				TMIMEEPInfo_SetBoundary(info, copy);
			}
			iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_BODY);
			iTMIMEParser_SetCurrentBody(self, slim_pix_nil);
			break;
		default:
			iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_FINDHEADER);
			break;
		}
		if (!mp) {
			/* reflesh current part */
			parent_pix = iTMIMEMaker_Parent(factory, iTMIMEParser_CurrentPart(self));
			SLIM_ASSERT(parent_pix);
			iTMIMEParser_SetCurrentPart(self, parent_pix);
			if (TMIMEData_Data(iTMIMEParser_Result(self)) == iTMIMEParser_CurrentPart(self)) {
				iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_FINISHED);
			}
		}
	}
#if VERBOSE
	SLIM_DP(("end end-current-part"));
#endif
	return slim_true;
}

/* judge */
slim_bool
iTNmlMIMEParser_JudgeSkipON(iTMIMEParser *self)
{ /* call in EndHeader */
	SLIM_ASSERT(self);
	
	return slim_false;
}

slim_bool
iTNmlMIMEParser_JudgeSkipOFF(iTMIMEParser *self)
{ /* call in EndCurrentPart */
	SLIM_ASSERT(self);
	
	return slim_false;
}

/* progress */
slim_int
iTNmlMIMEParser_ProgressX(iTNmlMIMEParser *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons)
{
	iTMIMETokenizer *reader;
	slim_int state, cons, tmp;
	slim_int res;
	slim_bool ans;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	
	if (in_len == 0) {
		SET_VAL(out_cons, 0);
		if (in_eod) {
			if (iTMIMEParser_State(self) != SLIM_MIMEParser_STATE_FINISHED)
				iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_FINISHED);
		}
		return (in_eod) ? SLIM_E_OK : SLIM_E_WOULDBLOCK;
	}
	
	res = SLIM_E_GENERIC;
	state = iTMIMEParser_State(self);
	reader = iTMIMEParser_IReader(self);
	cons = 0;
	
	switch (state) {
	case SLIM_MIMEParser_STATE_READY:
		iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_FINDHEADER);
		state = SLIM_MIMEParser_STATE_FINDHEADER;
		/* go through */
	case SLIM_MIMEParser_STATE_FINDVERSION: case SLIM_MIMEParser_STATE_FINDHEADER:
	case SLIM_MIMEParser_STATE_HEADER: case SLIM_MIMEParser_STATE_HEADER_SUB:
	case SLIM_MIMEParser_STATE_BODY:
		tmp = iTMIMETokenizer_Read(reader, state, in_data, in_len, in_eod);
		if (iTMIMEParser_Error(self) == SLIM_E_OK) {
			if (tmp < 0) {
				switch (tmp) {
				case SLIM_E_WOULDBLOCK:
					if (in_eod && iTMIMEParser_Depth(self) == 0) { cons += in_len; res = SLIM_E_OK; }
					break;
				default:
					SLIM_ASSERT(slim_false);
					res = tmp; iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_ERROR);
					iTMIMEParser_SetError(self, tmp);
				}
			} else  {
				cons += tmp;
				if (tmp == in_len) {
					if (iTMIMEParser_RefSrc(self)) {
						ans = TMIMEData_HasEOF(iTMIMEParser_Result(self));
					} else {
						ans = TMIMEBuffer_EOD(iTNmlMIMEParser_Buffer(self));
					}
					if (ans) {
						res = SLIM_E_OK; iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_FINISHED);
					} else {
						res = SLIM_E_WOULDBLOCK;
					}
				} else {
					res = SLIM_E_WOULDBLOCK;
				}
			}
		} else {
			res = iTMIMEParser_Error(self);
			iTMIMEParser_SetState(self, SLIM_MIMEParser_STATE_ERROR);
		}
		goto final;
				case SLIM_MIMEParser_STATE_UNREADY:
					SLIM_DP(("iTNmlMIMEParser_Progress : current state was %d(SLIM_MIMEParser_STATE_UNREADY)", state));
					goto final;
				case SLIM_MIMEParser_STATE_FINISHED:
					SLIM_DP(("iTNmlMIMEParser_Progress : current state was %d(SLIM_MIMEParser_STATE_FINISHED)", state));
					res = SLIM_E_OK;
					goto final;
				case SLIM_MIMEParser_STATE_ERROR:
					SLIM_DP(("iTNmlMIMEParser_Progress : current state was %d(SLIM_MIMEParser_STATE_ERROR)", state));
					res = iTMIMEParser_Error(self);
					goto final;
				default:
					SLIM_DP(("iTNmlMIMEParser_Progress : unsupported state..."));
					goto final;
	}
	
final:
	SET_VAL(out_cons, cons);
	return res;
}

slim_int
iTNmlMIMEParser_Progress(iTMIMEParser *in_self)
{
	iTNmlMIMEParser *self = (iTNmlMIMEParser*)in_self;
	slim_byte *data;
	slim_int len, cons;
	slim_int res;
	
	SLIM_ASSERT(self);
	
	if (iTMIMEParser_RefSrc(self)) {
		TMIMEData obj;
		slim_int pos;
		slim_bool eof;
		
		obj = iTMIMEParser_Result(self);
		SLIM_ASSERT(obj);
		pos = iTMIMEParser_CurrentPosition(self);
		data = TMIMEData_LockMIMESrc(obj, &len, &eof);
		SLIM_ASSERT(pos <= len);
		res = iTNmlMIMEParser_ProgressX(self, data+pos, len-pos, eof, &cons);
		iTMIMEParser_ForwardPosition(self, cons);
		SLIM_ASSERT(pos+cons <= len);
		TMIMEData_UnlockMIMESrc(obj);
	} else {
		data = TMIMEBuffer_Lock(iTNmlMIMEParser_Buffer(self), &len);
		SLIM_ASSERT(len > 0);
		res = iTNmlMIMEParser_ProgressX(self, data, len, TMIMEBuffer_EOD(iTNmlMIMEParser_Buffer(self)), &cons);
		TMIMEBuffer_Unlock(iTNmlMIMEParser_Buffer(self), cons);
	}
	return res;
}

/* API */
TMIMEParser
NormalMIMEParser_New(TMIMEDataClass *in_classe, slim_int in_mode)
{
	return MIMEParser_New((TMIMEParserClass*)&cSlim_NormalDirectorClass, in_classe, in_mode);
}

void
TNormalMIMEParser_SetReceiver(TMIMEParser self, NotMIMEDataCB in_cb, slim_opaque in_receiver)
{
	iTNmlMIMEParser *iself;
	
	SLIM_ASSERT(self);
	
	iself = TNmlMIMEParser_Locate(self);
	iTNmlMIMEParser_SetCB(iself, in_cb);
	iTNmlMIMEParser_SetReceiver(iself, in_receiver);
	TNmlMIMEParser_Unlocate(self);
}

slim_bool
TNormalMIMEParser_PushData(TMIMEParser self, slim_byte *in_data, slim_int in_len, slim_bool in_eod)
{
	iTNmlMIMEParser *iself;
	slim_bool res;
	
	SLIM_ASSERT(self);
	iself = TNmlMIMEParser_Lock(self);
	SLIM_ASSERT(iself);
	res = TMIMEBuffer_PushData(iTNmlMIMEParser_Buffer(iself), in_data, in_len, in_eod);
	TNmlMIMEParser_Unlock(self);
	return res;
}

slim_bool
TNormalMIMEParser_Expand(TMIMEParser self, slim_byte *in_data, slim_int in_len, slim_bool in_eof)
{
	iTMIMEParser *iself;
	slim_bool res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_len >= 0);
	
	iself = TMIMEParser_Locate(self);
	res = iTMIMEParser_RefSrc(iself);
	if (res) {
		TMIMEData_Expand(iTMIMEParser_Result(iself), in_data, in_len, in_eof);
	}
	TMIMEParser_Unlocate(self);
	return res;
}

/*
* stores acceptable data size in out_acceptable
*/
slim_int
TNormalMIMEParser_Progress(TMIMEParser self, slim_int *out_acceptable)
{
	iTNmlMIMEParser *iself;
	slim_int res;
	
	res = TMIMEParser_Progress(self);
	if (out_acceptable) {
		iself = TNmlMIMEParser_Locate(self);
		*out_acceptable = TMIMEBuffer_Rest(iTNmlMIMEParser_Buffer(iself));
		TNmlMIMEParser_Unlocate(self);
	}
	return res;
}


slim_int
TNormalMIMEParser_Deserialize(TMIMEParser self, slim_byte *in_data, slim_int in_len, slim_bool in_eod, slim_int *out_cons)
{
	iTNmlMIMEParser *iself;
	slim_int res;
	
	SLIM_ASSERT(self);
	
	iself = TNmlMIMEParser_Lock(self);
	SLIM_ASSERT(iself);
	
	iTMIMEParser_LockFactory(iself);
	iTMIMEParser_LockReader(iself);
	res = iTNmlMIMEParser_ProgressX(iself, in_data, in_len, in_eod, out_cons);
	iTMIMEParser_UnlockReader(iself);
	iTMIMEParser_UnlockFactory(iself);
	TNmlMIMEParser_Unlock(self);
	return res;
}


