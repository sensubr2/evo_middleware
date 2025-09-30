/*
	slim_push_handler.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/push/libpush.h>
#include <slim/private/package/push/libpush.h>

/* customize */

static slim_int
WAPDoctypeToID(slim_char *in_char, slim_int in_len)
{
	SLIM_ASSERT_MSG(slim_false, "WAPDoctypeToID(): Ugh! Dummy implementation!");
	if(slim_ss_streq_ss(in_char, in_len, SLIM_SS("sl"))){
		return SLIM_E_WAP_CONTENT_TYPE_SL;
	}else if(slim_ss_streq_ss(in_char, in_len, SLIM_SS("si"))){
		return SLIM_E_WAP_CONTENT_TYPE_SI;
	}
	SLIM_ASSERT(slim_false);
#ifdef SLIM_CONFIG_DEBUG
	return STD_ID_E_SKELTON;
#else
	return SLIM_E_WAP_CONTENT_TYPES +1 ;/* Ugh! */
#endif
}

static slim_int
WAPFirstTagToID(slim_char *in_char, slim_int in_len)
{
	SLIM_ASSERT_MSG(slim_false, "WAPFirstTagToID(): Ugh! Dummy implementation!");
	if(slim_ss_streq_ss(in_char, in_len, SLIM_SS("sl"))){
		return SLIM_E_WAP_CONTENT_TYPE_SL;
	}else if(slim_ss_streq_ss(in_char, in_len, SLIM_SS("si"))){
		return SLIM_E_WAP_CONTENT_TYPE_SI;
	}
	SLIM_ASSERT(slim_false);
#ifdef SLIM_CONFIG_DEBUG
	return STD_ID_E_SKELTON;
#else
	return SLIM_E_WAP_CONTENT_TYPES +1 ;/* Ugh! */
#endif
}

/* TWAPContentHandlerDB */

#define TWAPHandlerDB_TreeInitialize(self) TTree_Initialize(&(self)->fTree)
#define TWAPHandlerDB_TreeFinalize(self) (TTree_Finalize(&(self)->fTree))
#define TWAPHandlerDB_MakeEmpty(self) (TTree_MakeEmpty(&(self)->fTree))
#define TWAPHandlerDB_Root(self) (TTree_Root(&(self)->fTree))
#define TWAPHandlerDB_SetRoot(self,pix) (TTree_SetRoot(&(self)->fTree,(pix)))
#define TWAPHandlerDB_ParentItem(self,pix) (TTree_Parent(&(self)->fTree,(pix)))
#define TWAPHandlerDB_FirstChild(self,pix) (TTree_FirstChild(&(self)->fTree,(pix)))
#define TWAPHandlerDB_LastChild(self,pix) (TTree_LastChild(&(self)->fTree,(pix)))
#define TWAPHandlerDB_NextItem(self,pix) (TTree_Next(&(self)->fTree,(pix)))
#define TWAPHandlerDB_PrevItem(self,pix) (TTree_Prev(&(self)->fTree,(pix)))
#define TWAPHandlerDB_NewItem(self,size) (TTree_ZeroNewItem(&(self)->fTree,(size)))
#define TWAPHandlerDB_ZeroNewItem(self,size) (TTree_ZeroNewItem(&(self)->fTree,(size)))
#define TWAPHandlerDB_RemoveItem(self,size) (TTree_Remove(&(self)->fTree,(size)))
#define TWAPHandlerDB_LockItem(self,pix) (TTree_LockItem(&(self)->fTree,(pix)))
#define TWAPHandlerDB_UnlockItem(self,pix) (TTree_UnlockItem(&(self)->fTree,(pix)))
#define TWAPHandlerDB_LocateItem(self,pix) (TTree_LocateItem(&(self)->fTree,(pix)))
#define TWAPHandlerDB_UnlocateItem(self,pix) (TTree_UnlocateItem(&(self)->fTree,(pix)))
#define TWAPHandlerDB_UnchainItem(self,pix) (TTree_Unchain(&(self)->fTree,(pix)))
#define TWAPHandlerDB_ChainChildLast(self,parent,pix) (TTree_ChainChildLast(&(self)->fTree,(parent),(pix)))
#define TWAPHandlerDB_ChainChildAfter(self,parent,after,pix) (TTree_ChainChildAfter(&(self)->fTree,(parent),(after),(pix)))
#define TWAPHandlerDB_ChainChildBefore(self,parent,before,pix) (TTree_ChainChildBefore(&(self)->fTree,(parent),(before),(pix)))
#define TWAPHandlerDB_Unchain(self,pix) (TTree_Unchain(&((self)->fTree),(pix)))
#define TWAPHandlerDB_Foreach1(s, p, c, a, o) (TTree_Foreach1(&(s)->fTree,(p),(c),(a),(o)))
#define TWAPHandlerDB_AllocHandlers(self) TWAPHandlerDB_NewItem((self), sizeof(TWAPHandlers))

static slim_int TWAPReader_PreGuess(TWAPReader self, slim_char *in_content, slim_int in_len);

static slim_bool
TWAPHandlerDB_Initialize(TWAPHandlerDB *self)
{
	slim_bool res;
	slim_pix pix;
	res = TWAPHandlerDB_TreeInitialize(self);
	if(!res){
		return slim_false;
	}
	pix = TWAPHandlerDB_NewItem(self, 1);
	if(!pix){
		TWAPHandlerDB_TreeFinalize(self);
		return slim_false;
	}
	TWAPHandlerDB_SetRoot(self, pix);
	return slim_true;
}

static void
TWAPHandlerDB_Finalize(TWAPHandlerDB *self)
{
	TWAPHandlerDB_TreeFinalize(self);
}


static slim_pix
TWAPHandlerDB_LookUp(TWAPHandlerDB *self, slim_int in_type)
{
	slim_pix pix, res_pix;
	TWAPHandlerHolder *holder;
	pix = TWAPHandlerDB_FirstChild(self, TWAPHandlerDB_Root(self));
	while(pix){
		holder = TWAPHandlerDB_LocateItem(self, pix);
		if(holder->fID == in_type){
			res_pix = holder->fHandlers;
			TWAPHandlerDB_UnlocateItem(self, pix);
			return res_pix;
		}
		TWAPHandlerDB_UnlocateItem(self, pix);
		pix = TWAPHandlerDB_NextItem(self, pix);
	}
	return slim_pix_nil;
}

static slim_pix
TWAPHandlerDB_NewHolder(TWAPHandlerDB *self)
{
	return TWAPHandlerDB_NewItem(self, sizeof(TWAPHandlerHolder));
}


static slim_pix
TWAPHandlerDB_RegisterHandlerPix(TWAPHandlerDB *self, slim_pix in_handler_pix, slim_int in_type, slim_pix *out_prev_pix)
{
	slim_pix pix;
	TWAPHandlerHolder *holder;

	*out_prev_pix = TWAPHandlerDB_LookUp(self, in_type);
	pix = TWAPHandlerDB_NewHolder(self);
	if(!pix)
		return slim_pix_nil;

	holder = TWAPHandlerDB_LocateItem(self, pix);
	holder->fID = in_type;
	holder->fHandlers = in_handler_pix;
	TWAPHandlerDB_UnlocateItem(self, pix);
	TWAPHandlerDB_ChainChildLast(self, TWAPHandlerDB_Root(self), pix);
	return pix;
}

static slim_pix
TWAPHandlerDB_RegisterHandlers(TWAPHandlerDB *self, TXMLContentHandler *in_content_handler,
		TXMLErrorHandler *in_error_handler, TXMLLexicalHandler *in_lexical_handler, TWBXMLTokenResolver *in_resolver, slim_int in_type, slim_pix *out_prev_pix)
{
	slim_pix pix, pix2;
	TWAPHandlers *handlers;
	pix = TWAPHandlerDB_AllocHandlers(self);
	if(!pix)
		return slim_pix_nil;
	handlers = TWAPHandlerDB_LockItem(self, pix);
	handlers->fContentHandler = in_content_handler;
	handlers->fErrorHandler = in_error_handler;
	handlers->fLexicalHandler = in_lexical_handler;
	handlers->fResolver = in_resolver;
	TWAPHandlerDB_UnlockItem(self, pix);
	pix2 = TWAPHandlerDB_RegisterHandlerPix(self, pix, in_type, out_prev_pix);
	if(pix2 == slim_pix_nil){
		TWAPHandlerDB_RemoveItem(self, pix);
		return slim_pix_nil;
	}
	return pix2;
}





/* Support WAP2.0 only */

/* class method */
slim_bool
WAPReader_Initialize(TWAPReaderClass *in_class)
{
	XMLTokenizer_Initialize(&in_class->fTokenizerClass);
	TextXMLReader_Initialize(&in_class->fTextReaderClass, &in_class->fTokenizerClass);

	WBXMLTokenizer_Initialize(&in_class->fWBXMLTokenizerClass);
	BinaryXMLReader_Initialize(&in_class->fBinaryReaderClass, &in_class->fWBXMLTokenizerClass);
	return TWAPHandlerDB_Initialize(&in_class->fDB);
}

void
WAPReader_Finalize(TWAPReaderClass *in_class)
{
	TWAPHandlerDB_Finalize(&in_class->fDB);
	TextXMLReader_Finalize(&in_class->fTextReaderClass);
	XMLTokenizer_Finalize(&in_class->fTokenizerClass);

	BinaryXMLReader_Finalize(&in_class->fBinaryReaderClass);
	WBXMLTokenizer_Finalize(&in_class->fWBXMLTokenizerClass);
}

slim_pix
WAPReader_NewItem(TWAPReaderClass *in_class, slim_int in_size)
{
	return TWAPHandlerDB_NewItem(&in_class->fDB, in_size);
}

/* instance method */
#define WAPReader_New0() ((TWAPReader)slim_handle_zeroalloc(sizeof(iTWAPReader)))
#define TWAPReader_Delete0(self) (slim_handle_free((slim_handle)(self)))
#define TWAPReader_Lock(self) ((iTWAPReader*)slim_handle_lock((slim_handle)(self)))
#define TWAPReader_Locate(self) ((iTWAPReader*)slim_handle_locate((slim_handle)(self)))
#define TWAPReader_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TWAPReader_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))
#define TWAPReader_PeekInt(self, size) (slim_handle_peek_int(self, size))
#define TWAPReader_Class(self) (slim_handle_peek_ptr((self), SLIM_OFFSETOF(iTWAPReader, fClass)))

#define iTWAPReader_LockItem(iself, pix) TWAPHandlerDB_LockItem(&(iself)->fClass->fDB, (pix))
#define iTWAPReader_UnlockItem(iself, pix) TWAPHandlerDB_UnlockItem(&(iself)->fClass->fDB, (pix))
#define iTWAPReader_LocateItem(iself, pix) TWAPHandlerDB_LocateItem(&(iself)->fClass->fDB, (pix))
#define iTWAPReader_UnlocateItem(iself, pix) TWAPHandlerDB_UnlocateItem(&(iself)->fClass->fDB, (pix))
#define iTWAPReader_LookUpHandler(iself, id) TWAPHandlerDB_LookUp(&(iself)->fClass->fDB, (id));



static slim_int
TWAPReader_State(TWAPReader self)
{
	return TWAPReader_PeekInt(self, SLIM_OFFSETOF(iTWAPReader, fState));
}

slim_bool
TWAPReader_IsDone(TWAPReader self)
{
	return TWAPReader_State(self) == SLIM_E_WAP_CONTENT_STATE_NOCONTENT;
}

#if 0
static TXMLContentHandler*
iTWAPReader_LockHandler(iTWAPReader *iself, slim_pix in_holder_pix)
{
	TWAPHandlerHolder *holder;
	slim_pix pix;
	holder = iTWAPReader_LocateItem(iself, in_holder_pix);
	pix = holder->fHandlers;
	iTWAPReader_UnlocateItem(iself, in_holder_pix);
	return iTWAPReader_LockItem(iself, pix);
}

static void
iTWAPReader_UnlockHandler(iTWAPReader *iself, slim_pix in_holder_pix)
{
	TWAPHandlerHolder *holder;
	slim_pix pix;
	holder = iTWAPReader_LocateItem(iself, in_holder_pix);
	pix = holder->fHandlers;
	iTWAPReader_UnlocateItem(iself, in_holder_pix);
	iTWAPReader_UnlockItem(iself, pix);
}
#endif

struct TokenHandler_Arg {
	iTWAPReader *fWAPReader;
	slim_int fID;
};

slim_int TGuessTextTokenHandler_HandleToken(TTokenHandler *self, TxxToken *in_token, slim_opaque in_user_data);

void
iTWAPReader_Initialize0(iTWAPReader *iself, TWAPReaderClass *in_class, slim_opaque in_userdata, WAPReaderNotifyStateProc in_proc)
{
	iself->fClass = in_class;
	iself->fContent = slim_nil;
	iself->fHandlerID = SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED;
	iself->fState = SLIM_E_WAP_CONTENT_STATE_NOCONTENT;
	iself->fParam = slim_nil;
	iself->fUserData = in_userdata;
	iself->fNotifyStateProc = in_proc;
	iself->fBinary = slim_false;
}

static slim_bool
iTWAPReader_ReaderInit(TWAPReader self, iTWAPReader *iself, TWBXMLTokenResolver *in_resolver)
{
	if(in_resolver){
		iself->fBinary = slim_true;
		return TBinaryXMLReader_Init(&iself->fXMLReader.uBinary, &iself->fClass->fBinaryReaderClass, in_resolver, (slim_opaque)self);
	}else {
		iself->fBinary = slim_false;
		return TTextXMLReader_Init(&iself->fXMLReader.uText, &iself->fClass->fTextReaderClass, (slim_opaque)self);
	}
}

static slim_bool
iTWAPReader_Init(TWAPReader self, iTWAPReader *iself, TWBXMLTokenResolver *in_resolver)
{
	TXMLReaderInput_Initialize(&iself->fInput, slim_nil, 0, iself->fCharset, slim_false);
	return iTWAPReader_ReaderInit(self, iself, in_resolver);
}

static void
TXMLReader_Push_NotifyEncoding(TXMLReaderCallbacks *in_self, slim_int in_charset)
{
	TWAPReader self = (TWAPReader)in_self->fUserData;
	iTWAPReader *iself = TWAPReader_Lock(self);
	TReaderInput_SetEncoding(&iself->fInput.fBase, in_charset);
	iself->fCharset = in_charset;
	TWAPReader_Unlock(self);
}

static slim_int
iTWAPReader_PrepareParse(TWAPReader self, iTWAPReader *iself)
{
	TWAPHandlers *handlers;
	slim_bool res;
	SLIM_ASSERT(iself->fHandlerID != SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED);

	iself->fHandlersPix = iTWAPReader_LookUpHandler(iself, iself->fHandlerID);
	if(iself->fHandlersPix == slim_pix_nil){
		SLIM_ASSERT_MSG(slim_false, "id lookup fail");
		return SLIM_E_GENERIC;
	}

	handlers = iTWAPReader_LockItem(iself, iself->fHandlersPix);

	res = iTWAPReader_Init(self, iself, handlers->fResolver);

	TXMLReader_SetContentHandler(&iself->fXMLReader.uReader, handlers->fContentHandler);
	TXMLReader_SetErrorHandler(&iself->fXMLReader.uReader, handlers->fErrorHandler);
	TXMLReader_SetProperty(&iself->fXMLReader.uReader, SLIM_T("http://xml.org/sax/properties/lexical-handler"), 45, (slim_opaque)handlers->fLexicalHandler);

	iself->fCallBacks->fUserData = (slim_opaque)self;
	iself->fCallBacks->fNotifyEncoding = TXMLReader_Push_NotifyEncoding;
	TXMLReader_SetProperty(&iself->fXMLReader.uReader, SLIM_T("http://access.co.jp/sax/properties/callbacks"), 44, (slim_opaque)iself->fCallBacks);

	
	iTWAPReader_UnlockItem(iself, iself->fHandlersPix);
	if(!res)
		return SLIM_E_GENERIC;

	return SLIM_E_OK;
	
}

static slim_int
iTWAPReader_Parse(iTWAPReader *iself, slim_int in_max_stay)
{
	slim_char *s;
	slim_int res;
	slim_int state;

	s = iTWAPReader_LockContent(iself);
	TReaderInput_Expand(&iself->fInput.fBase, s, iself->fLen, iself->fEod);

	state = TXMLReader_Parse(&iself->fXMLReader.uReader, &iself->fInput, in_max_stay);
	switch (state) {
		case SLIM_READER_E_OK:
		case SLIM_READER_E_EOF:
			res = SLIM_E_OK;
			break;
		case SLIM_READER_E_NOMEM:
			/* iself->fState = SLIM_E_WAP_CONTENT_STATE_ERROR; */
			res = SLIM_E_NOMEM;
			break;
		case SLIM_READER_E_WOULDBLOCK:
			res = SLIM_E_WOULDBLOCK;
			break;
		case SLIM_READER_E_GENERIC:
		default:
			/* iself->fState = SLIM_E_WAP_CONTENT_STATE_ERROR; */
			res = SLIM_E_GENERIC;
			break;
	}

	iTWAPReader_UnlockContent(iself);
	return res;
}

static slim_int
iTWAPReader_EndGuessing(iTWAPReader *iself, TWAPReader self)
{
	return SLIM_E_OK;
}

static slim_int
iTWAPReader_GuessText(iTWAPReader *iself, TWAPReader self)
{
	THTMLTokenizer tokenizer;
	THTMLTokenizerClass tokenizer_class;

	TTokenHandlerClass handler_class;
	TTokenHandler handler;
	struct TokenHandler_Arg arg;
	slim_int result;
	slim_byte *data;
	TReader reader;
	TReaderInput input;


	data = iTWAPReader_LockContent(iself);

	result = TWAPReader_PreGuess(self, data, iself->fLen);
	if(result != SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED){
		iTWAPReader_UnlockContent(iself);
		return result;
	}

	TokenHandler_Initialize(&handler_class, TGuessTextTokenHandler_HandleToken);
	TTokenHandler_Initialize(&handler, &handler_class);


	HTMLTokenizer_Initialize(&tokenizer_class);
	TTokenizer_Init(&tokenizer.fBase.fBase, &tokenizer_class.fBase.fBase);
	THTMLTokenizer_AutomaticModeControl(&tokenizer, slim_true);

	
	TReader_Initialize(&reader, &tokenizer.fBase.fBase, &handler, (slim_opaque)&arg);
	TReaderInput_Initialize(&input, data, iself->fLen, iself->fCharset, slim_true);


	arg.fWAPReader = iself;
	arg.fID = SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED;

	result = TReader_Parse(&reader, &input, -1);
	TReader_Tidy(&reader);

	iTWAPReader_UnlockContent(iself);

	if(result != SLIM_READER_E_EOF && result != SLIM_READER_E_WOULDBLOCK)
		return SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED;

	return arg.fID;
}


TWAPReader
WAPReader_New(TWAPReaderClass *in_class, slim_opaque in_userdata, WAPReaderNotifyStateProc in_proc)
{
	TWAPReader self;
	iTWAPReader *iself;
	self = WAPReader_New0();
	if(!self)
		return slim_nil;

	iself = TWAPReader_Lock(self);

	iself->fCallBacks = slim_memory_zeroalloc(sizeof(TXMLReaderCallbacks));

	iTWAPReader_Initialize0(iself, in_class, in_userdata, in_proc);

	TWAPReader_Unlock(self);
	return self;
}

static void
iTWAPReader_Tidy(iTWAPReader *iself)
{
	if(iself->fContent){
		slim_vhandle_free(iself->fContent);
		iself->fContent = slim_nil;
	}
	if(iself->fParam){
		TFixedString_Delete(iself->fParam);
		iself->fParam = slim_nil;
	}
	TXMLReader_Tidy(&iself->fXMLReader.uReader);
	iself->fState = SLIM_E_WAP_CONTENT_STATE_NOCONTENT;
	TXMLReaderInput_Finalize(&iself->fInput);
}

void
TWAPReader_Delete(TWAPReader self)
{
	iTWAPReader *iself;
	iself = TWAPReader_Lock(self);

	
	if(iself->fState == SLIM_E_WAP_CONTENT_STATE_PARSE){
		iTWAPReader_Tidy(iself);
	}
	if(iself->fCallBacks)
		slim_memory_free(iself->fCallBacks);

	TWAPReader_Unlock(self);
	TWAPReader_Delete0(self);
}


static slim_int
iTWAPReader_NotifyState(iTWAPReader *iself, TWAPReader self)
{
	slim_int ret = SLIM_E_OK;;
	if(iself->fNotifyStateProc){
		ret = (iself->fNotifyStateProc)(self, iself->fState, iself->fUserData);
	}		
	return ret;
}

static slim_int
iTWAPReader_ChangeState(iTWAPReader *iself, TWAPReader self, slim_int in_new_state)
{
	slim_int ret = SLIM_E_OK;;
	if(iself->fState != in_new_state){
		iself->fState = in_new_state;
		ret = iTWAPReader_NotifyState(iself, self);
		if(ret == SLIM_E_WOULDBLOCK){
			iself->fState = SLIM_E_WAP_CONTENT_STATE_NOTIFY_WAIT;
			iself->fNextState = in_new_state;
		}
	}
	return ret;
}

slim_bool
TWAPReader_SetContent(TWAPReader self, slim_byte *in_content, slim_int in_len, slim_int in_charset, slim_int in_id, TFixedString in_param)
{
	iTWAPReader *iself;
	slim_byte *buf;
	iself = TWAPReader_Lock(self);

	if(iself->fParam)
		TFixedString_Delete(iself->fParam);
	if(in_param){
		iself->fParam = FixedString_NewFS(in_param);
		if(iself->fParam == slim_nil){
			return slim_false;
		}
	}else{
		iself->fParam = slim_nil;
	}

	if(iself->fContent)
		slim_vhandle_free(iself->fContent);
	iself->fContent = slim_vhandle_alloc(in_len);

	if(!iself->fContent){
		TWAPReader_Unlock(self);
		if(iself->fParam != slim_nil)
			TFixedString_Delete(iself->fParam);
		return slim_false;
	}

	buf = iTWAPReader_LockContent(iself);
	slim_memcpy(buf, in_content, in_len);
	iTWAPReader_UnlockContent(iself);

	iself->fCharset = in_charset;
	iself->fLen = in_len;
	iself->fEod = slim_true;
	iself->fHandlerID = in_id;
	iself->fHandlersPix = slim_pix_nil;

	iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_SETCONTENT);

	TWAPReader_Unlock(self);
	return slim_true;
}

void
TWAPReader_Abort(TWAPReader self)
{
	iTWAPReader *iself;
	iself = TWAPReader_Lock(self);
	
	switch(iself->fState){
	case SLIM_E_WAP_CONTENT_STATE_END_GUESS:
		slim_vhandle_free(iself->fContent);
		iself->fContent = slim_nil;
		if(iself->fParam){
			TFixedString_Delete(iself->fParam);
		}
		iself->fParam = slim_nil;
		break;

	case SLIM_E_WAP_CONTENT_STATE_PARSE:
		iTWAPReader_Tidy(iself);
		break;
	default:
		break;
	}
	/* iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_DONE); */
	iself->fState = SLIM_E_WAP_CONTENT_STATE_NOCONTENT;
	
	TWAPReader_Unlock(self);
}

static slim_int
iTWAPReader_Progress(iTWAPReader *iself, TWAPReader self, slim_int *out_sleep, slim_int in_max_stay)
{
	slim_int start;
	slim_int id;
	slim_int res;
	
	start = slimGetTickCount();
	do{
		switch(iself->fState){
		case SLIM_E_WAP_CONTENT_STATE_NOCONTENT:
			*out_sleep = SLIM_INT_MAX;
			return SLIM_POLL_SLEEP; /* would block? */
			break;

		case SLIM_E_WAP_CONTENT_STATE_NOTIFY_WAIT:
			res = iTWAPReader_NotifyState(iself, self);
			switch(res){
			case SLIM_E_OK:
				iself->fState = iself->fNextState;
				*out_sleep = 0;
				return SLIM_POLL_CONTINUE; 

			case SLIM_E_WOULDBLOCK:
				*out_sleep = 0; /* ugh! */
				return SLIM_POLL_CONTINUE; 
				
			case SLIM_E_IOSLEEP:
				*out_sleep = SLIM_INT_MAX;
				return SLIM_POLL_SLEEP;

			default:
				iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_ERROR);
				*out_sleep = SLIM_INT_MAX;
				return SLIM_POLL_ERROR;
			}
			break;

		case SLIM_E_WAP_CONTENT_STATE_SETCONTENT:
			if(iself->fHandlerID == SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED){
				iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_GUESS);
			}else {
				iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_END_GUESS);
			}
			break;
		case SLIM_E_WAP_CONTENT_STATE_GUESS:
			id = iTWAPReader_GuessText(iself, self);
			if(id == SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED){
				SLIM_ASSERT_MSG(slim_false, "Guess failure");
				iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_ERROR);
				*out_sleep = SLIM_INT_MAX;
				return SLIM_POLL_ERROR;
			}
			iself->fHandlerID = id;
			iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_END_GUESS);
			break;
		case SLIM_E_WAP_CONTENT_STATE_END_GUESS:
			res = iTWAPReader_EndGuessing(iself, self);
			if(res == SLIM_E_OK){
				switch(iself->fHandlerID){
				case SLIM_E_WAP_CONTENT_TYPE_SI:
				case SLIM_E_WAP_CONTENT_TYPE_SL:
				case SLIM_E_WAP_CONTENT_TYPE_SIC:
				case SLIM_E_WAP_CONTENT_TYPE_SLC:
					iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_PREPARE_PARSE);
					*out_sleep = 0;
					return SLIM_POLL_CONTINUE;
#ifdef SLIM_CONFIG_USE_PUSH_CUSTOM
				case SLIM_E_WAP_CONTENT_TYPE_CUSTOM:
					iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_DONE);
					if (iself->fContent) slim_vhandle_free(iself->fContent);
					iself->fContent = slim_nil;
					if(iself->fParam) TFixedString_Delete(iself->fParam);
					iself->fParam = slim_nil;
					*out_sleep = 0;
					return SLIM_POLL_CONTINUE;
#endif
				default:
					SLIM_DP(("TPushSandard: unsupported content"));
				case SLIM_E_WAP_CONTENT_TYPE_MMS_MESSAGE:
					iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_DONE);
					if (iself->fContent) slim_vhandle_free(iself->fContent);
					iself->fContent = slim_nil;
					if(iself->fParam) TFixedString_Delete(iself->fParam);
					iself->fParam = slim_nil;
					*out_sleep = 0;
					return SLIM_POLL_CONTINUE;
				}
			} else if(res == SLIM_E_WOULDBLOCK){
				*out_sleep = 0;
				return SLIM_POLL_CONTINUE;
			} else if(res == SLIM_E_GENERIC || res == SLIM_E_NOMEM){
				iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_ERROR);
				*out_sleep = SLIM_INT_MAX;
				return SLIM_POLL_ERROR;
			} else {
				SLIM_ASSERT_MSG(slim_false, "never reached here");
			}
			break;
		case SLIM_E_WAP_CONTENT_STATE_PREPARE_PARSE:
			res =  iTWAPReader_PrepareParse(self, iself);
			if(SLIM_E_OK != res){
				iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_ERROR);
				*out_sleep = SLIM_INT_MAX;
				return SLIM_POLL_ERROR;
			}
			iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_PARSE);
			break;
		case SLIM_E_WAP_CONTENT_STATE_PARSE:
			res = iTWAPReader_Parse(iself, in_max_stay); /* ugh! not accurate! */
			if(res == SLIM_E_OK){
				iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_END_PARSE);
				break;
			} else if(res == SLIM_E_WOULDBLOCK){
				*out_sleep = 0;
				return SLIM_POLL_CONTINUE;
			} else if(res == SLIM_E_GENERIC || res == SLIM_E_NOMEM){
				TWAPReader_Abort(self);
				iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_ERROR);
				*out_sleep = 0;
				return SLIM_POLL_CONTINUE;
			} else {
				SLIM_ASSERT_MSG(slim_false, "never reached here");
			}
			break;
		case SLIM_E_WAP_CONTENT_STATE_END_PARSE:
			iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_DONE);
			iTWAPReader_Tidy(iself);
			/* through */

		case SLIM_E_WAP_CONTENT_STATE_DONE:
			iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_NOCONTENT);
			*out_sleep = SLIM_INT_MAX;
			/* iTWAPReader_Tidy(iself); */
			return SLIM_POLL_DONE;

		case SLIM_E_WAP_CONTENT_STATE_ERROR:
			iTWAPReader_ChangeState(iself, self, SLIM_E_WAP_CONTENT_STATE_NOCONTENT);
			*out_sleep = SLIM_INT_MAX;
			return SLIM_POLL_ERROR;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	} while (in_max_stay <0 ? slim_true : (slimGetTickCount() - start) < in_max_stay);
	*out_sleep = 0;
	return SLIM_POLL_CONTINUE;
}

slim_int
TWAPReader_Progress(TWAPReader self, slim_int *out_sleep, slim_int in_max_stay)
{
	iTWAPReader *iself;
	slim_int res;

	iself = TWAPReader_Lock(self);
	res = iTWAPReader_Progress(iself, self, out_sleep, in_max_stay);
	TWAPReader_Unlock(self);
	return res;
}

slim_pix
TWAPReader_RegisterHandlers(TWAPReader self, TXMLContentHandler *in_content_handler, TXMLErrorHandler *in_error_handler, TXMLLexicalHandler *in_lexical_handler, TWBXMLTokenResolver *in_resolver, slim_int in_type, slim_pix *out_prev_pix)
{
	TWAPReaderClass *klass;

	klass = TWAPReader_Class(self);
	return  TWAPHandlerDB_RegisterHandlers(&klass->fDB, in_content_handler, in_error_handler, in_lexical_handler, in_resolver, in_type, out_prev_pix);
}

void
TWAPReader_RemoveHandlers(TWAPReader self, slim_pix in_pix)
{
	TWAPReaderClass *klass;

	klass = TWAPReader_Class(self);
	TWAPHandlerDB_RemoveItem(&klass->fDB, in_pix);
}




/* this function is almost the same as TGuessTextTokenHandler_HandleToken in slim_content_determiner_std.c */
slim_int
TGuessTextTokenHandler_HandleToken(TTokenHandler *self, TxxToken *in_token, slim_opaque in_user_data)
{
	struct TokenHandler_Arg *arg = (struct TokenHandler_Arg *)in_user_data;
	TxxMLToken *token = (TxxMLToken *)in_token;
	slim_split_ss encoding;


	switch(token->fBase.fType){
	case SLIM_xxMLTOKEN_TYPE_DTD:
		arg->fID = WAPDoctypeToID(token->u.DTD.fName.s, token->u.DTD.fName.len);
		if(arg->fID == SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED)
			break;
		return SLIM_TKHNDL_E_WOULDBLOCK;
		break;
	case SLIM_xxMLTOKEN_TYPE_StartTag:
	case SLIM_xxMLTOKEN_TYPE_EmptyTag:
		arg->fID = WAPFirstTagToID(token->u.Tag.fName.s, token->u.Tag.fName.len);
		if(arg->fID == SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED)
			break;
		return SLIM_TKHNDL_E_WOULDBLOCK;
		break;
	case SLIM_xxMLTOKEN_TYPE_PI:
		if(!slim_ss_streq_ss(token->u.PI.fTarget.s, token->u.PI.fTarget.len, SLIM_SS("xml")))
			break;
		encoding.len = 0;
		/* Set the 4th argument to slim_true for strict mode. */
		if(!XMLTokenizer_ParseXMLDecl(
			token->u.PI.fData.s, token->u.PI.fData.len, SLIM_CHARSET_UTF_8 /* Ugh! */,
			slim_true, slim_nil, &encoding, slim_nil)){
			/* invalid xml decl */
			break;
		}
#if 0
/* ugh! */
		is_xml = slim_true;
		if(arg->fDeterminer->fDetectedCharSet != SLIM_CHARSET_UNKNOWN)
			break;
		chset_info = CharSetInfo_Find(encoding.s, encoding.len);
		if(!chset_info || chset_info->fBase.fID == SLIM_CHARSET_UNKNOWN)
			break;
		arg->fDeterminer->fDetectedCharSet = chset_info->fBase.fID;
#endif
		break;
	default:
		break;
	}
	return SLIM_TKHNDL_E_OK;
}


/* for future */
static slim_int
TWAPReader_PreGuess(TWAPReader self, slim_char *in_content, slim_int in_len)
{
	return SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED;
}

/* TPuchContent */
#define TPushContent_LockContent(self) slim_vhandle_lock((self)->fContent)
#define TPushContent_UnlockContent(self) slim_vhandle_unlock((self)->fContent)

static void
TPushContent_Finalize(TPushContent *self)
{
	slim_vhandle_free(self->fContent);
	if(self->fParam){
		TFixedString_Delete(self->fParam);
	}
}


/* TPushHandler*/

slim_bool
TPushHandler_Initialize(TPushHandler*self, slim_opaque in_userdata, WAPReaderNotifyStateProc in_proc)
{
	slim_int i;
	for(i = 0; i < PUSH_QUEUE_SIZE; i++){
		self->fContentQueue[i].fContent = slim_nil;
		self->fContentQueue[i].fParam = slim_nil;
	}
	self->fQueuePos = 0;
	self->fWakeUpCallback = slim_nil;
	self->fWakeUpCallbackAux = slim_nil;
	if(!WAPReader_Initialize(&self->fWAPReaderClass)){
		return slim_false;
	}
	self->fReader = WAPReader_New(&self->fWAPReaderClass, in_userdata, in_proc);
	if(!self->fReader){
		WAPReader_Finalize(&self->fWAPReaderClass);
		return slim_false;
	}
	return slim_true;
}

static void
TPushHandler_FinalizeAllContent(TPushHandler*self)
{
	slim_int i;
	for(i=0; i < self->fQueuePos; i++){
		TPushContent_Finalize(&self->fContentQueue[i]);
	}
	self->fQueuePos = 0;
}

void
TPushHandler_Finalize(TPushHandler*self)
{
	TWAPReader_Delete(self->fReader);
	WAPReader_Finalize(&self->fWAPReaderClass);
	TPushHandler_FinalizeAllContent(self);
}


void
TPushHandler_SetWakeUpCallback(TPushHandler*self, WakeUpProc in_proc, slim_opaque in_aux)
{
	self->fWakeUpCallback = in_proc;
	self->fWakeUpCallbackAux = in_aux;
}

void
TPushHandler_WakeUpApplication(TPushHandler*self)
{
	if(self->fWakeUpCallback)
		(*self->fWakeUpCallback)(self->fWakeUpCallbackAux);
}

static slim_bool
TPushHandler_DequeContent(TPushHandler*self, TPushContent *out_cont)
{
	SLIM_ASSERT(self->fQueuePos >= 0);
	if(self->fQueuePos == 0){
		return slim_false;
	}
	*out_cont = self->fContentQueue[--self->fQueuePos];
	return slim_true;
}

static slim_int
TPushHandler_SetNext(TPushHandler*self)
{
	TPushContent cont;
	SLIM_ASSERT(TWAPReader_IsDone(self->fReader));
	TPushHandler_DequeContent(self, &cont);
	if(!TWAPReader_SetContent(self->fReader, TPushContent_LockContent(&cont), cont.fLen, cont.fCharset, cont.fID, cont.fParam)){
		TPushContent_UnlockContent(&cont);
		TPushContent_Finalize(&cont);
		return SLIM_E_NOMEM;
	}
	TPushContent_UnlockContent(&cont);
	TPushContent_Finalize(&cont);
	return SLIM_E_OK;
}

static slim_bool
TPushHandler_HasNext(TPushHandler*self)
{
	return (self->fQueuePos > 0);
}

slim_bool
TPushHandler_AllDone(TPushHandler *self)
{
	return ((TWAPReader_IsDone((self)->fReader) && !TPushHandler_HasNext(self)));
}



SLIM_API slim_int
TPushHandler_PostContent(TPushHandler*self, slim_byte *in_content, slim_int in_len, slim_int in_charset, slim_int in_id, TFixedString in_param)
{
	TPushContent *cur;
	slim_byte *buf;
    slim_int langset;
    slim_int new_charset;
    slim_int new_len;
	slim_split_ss ss;
    
	if(self->fQueuePos == PUSH_QUEUE_SIZE){
		return SLIM_E_WOULDBLOCK;
	}
	cur = &self->fContentQueue[self->fQueuePos];
	if(in_param != slim_nil){
		cur->fParam = FixedString_NewFS(in_param);
		if(cur->fParam == slim_nil)
			return SLIM_E_NOMEM;
	}else{
		cur->fParam = slim_nil;
	}

    if ((in_id == SLIM_E_WAP_CONTENT_TYPE_SI
        || in_id == SLIM_E_WAP_CONTENT_TYPE_SL)
        && (in_charset == SLIM_CHARSET_UTF_16BE
            || in_charset == SLIM_CHARSET_UTF_16LE
            || in_charset == SLIM_CHARSET_UCS_2BE
            || in_charset == SLIM_CHARSET_UCS_2LE
            || in_charset == SLIM_CHARSET_ISO_2022_JP)) {
        langset = CharSetInfo_GetLangSet(in_charset);
        new_charset = LangSetInfo_GetArchCharSet(langset);
        ss.s = in_content;
        ss.len = in_len;
        new_len = CharSet_Convert(slim_nil, &ss, new_charset, in_charset);
        cur->fContent = slim_vhandle_alloc(new_len);
        if(!cur->fContent){
            if(cur->fParam != slim_nil)
                TFixedString_Delete(cur->fParam);
            return SLIM_E_NOMEM;
        }
        buf = slim_vhandle_lock(cur->fContent);
        new_len = CharSet_Convert(buf, &ss, new_charset, in_charset);
        slim_vhandle_unlock(cur->fContent);
        if(!slim_vhandle_realloc(cur->fContent, new_len)) {
            if(cur->fParam != slim_nil)
                TFixedString_Delete(cur->fParam);
            return SLIM_E_NOMEM;
        }
        cur->fLen = new_len;
    } else {
        cur->fContent = slim_vhandle_alloc(in_len);
        if(!cur->fContent){
            if(cur->fParam != slim_nil)
                TFixedString_Delete(cur->fParam);
            return SLIM_E_NOMEM;
        }
        buf = slim_vhandle_lock(cur->fContent);
        slim_memcpy(buf, in_content, in_len);
        slim_vhandle_unlock(cur->fContent);
        cur->fLen = in_len;
		new_charset = in_charset;
    }
	cur->fEod = slim_true;
	cur->fCharset = new_charset;
	cur->fID = in_id;
	self->fQueuePos++;
	return SLIM_E_OK;
}

slim_int
TPushHandler_Progress(TPushHandler*self, slim_int *out_sleep, slim_int in_max_stay)
{
	slim_int min_sleep = SLIM_INT_MAX;
	slim_int sleep;
	slim_int res;


	if(TPushHandler_AllDone(self)){
		*out_sleep = SLIM_INT_MAX;
		return SLIM_POLL_DONE;
	}

	if(TWAPReader_IsDone(self->fReader) &&
			TPushHandler_HasNext(self)){
		res = TPushHandler_SetNext(self);
		if(SLIM_E_OK != res){
			*out_sleep = SLIM_INT_MAX;
			return SLIM_POLL_ERROR;
		}
	}

	res = TWAPReader_Progress(self->fReader, &sleep, in_max_stay);

	if(res == SLIM_POLL_ERROR)
		return SLIM_POLL_ERROR;

	min_sleep = SLIM_MIN(sleep, min_sleep);

	if(TPushHandler_HasNext(self)){
		*out_sleep = 0;
		return SLIM_POLL_CONTINUE;
	}

	*out_sleep = min_sleep;
	if(min_sleep != SLIM_INT_MAX){
		return SLIM_POLL_CONTINUE;
	}
	return SLIM_POLL_DONE;
}


slim_pix
TPushHandler_RegisterHandlers(TPushHandler*self, TXMLContentHandler *in_content_handler, TXMLErrorHandler *in_error_handler, TXMLLexicalHandler *in_lexical_handler, TWBXMLTokenResolver *in_resolver, slim_int in_type, slim_pix *out_prev_pix)
{
	return TWAPReader_RegisterHandlers(self->fReader, in_content_handler, in_error_handler, in_lexical_handler, in_resolver, in_type, out_prev_pix);
}


void
TPushHandler_RemoveHandlers(TWAPReader self, slim_pix in_pix)
{
	TWAPReader_RemoveHandlers(self, in_pix);
}
