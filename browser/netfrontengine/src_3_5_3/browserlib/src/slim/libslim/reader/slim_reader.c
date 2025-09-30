/*
	slim_reader.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/*
 * TReaderInput
 */

void
TReaderInput_Expand(TReaderInput *self, slim_char *in_str, slim_int in_len, slim_bool in_EOF)
{
	SLIM_ASSERT(self->fBuffer == slim_nil);
	if(self->fBuffer)
		return;
	SLIM_ASSERT(in_str && in_len >= TReaderInput_Length(self));
	TIOBuffer_ExpandBuffer(&self->fDefaultBuf, in_str, in_len);
	TIOBuffer_WriteSeek(&self->fDefaultBuf, 0, SLIM_SEEK_END);
	self->fHasEOF = in_EOF;
}

void
TReaderInput_InitializeWithBuffer(TReaderInput *self, TIOBuffer *in_buf, slim_int in_encoding, slim_bool in_EOF)
{
	self->fBuffer = in_buf;
	self->fPrecedingLength = 0;
	self->fEncoding = in_encoding;
	self->fHasEOF = in_EOF;
}

void
TReaderInput_Initialize(TReaderInput *self, slim_char *in_str, slim_int in_len, slim_int in_encoding, slim_bool in_EOF)
{
	self->fBuffer = slim_nil;
	TIOBuffer_Initialize(&self->fDefaultBuf);
	if(in_str){
		TIOBuffer_SetBuffer(&self->fDefaultBuf, in_str, in_len);
		TIOBuffer_WriteSeek(&self->fDefaultBuf, 0, SLIM_SEEK_END);
	}
	self->fPrecedingLength = 0;
	self->fEncoding = in_encoding;
	self->fHasEOF = in_EOF;
}

void
TReaderInput_Finalize(TReaderInput *self)
{
	if(self->fBuffer)
		return;
	TIOBuffer_Finalize(&self->fDefaultBuf);
}

/*
 * TxxToken
 */

void
TxxToken_Tidy(TxxToken *self)
{
	self->fType = SLIM_XXTOKEN_TYPE_UNKNOWN;
	self->fWhole.s = slim_nil;
	self->fWhole.len = 0;
	self->fCharSet = SLIM_CHARSET_UNKNOWN;
}


/*
 * TTokenizer
 */

TxxToken *
TTokenizer_CurrentToken(TTokenizer *self)
{
	if(self->fClass->fCurrentToken)
		return self->fClass->fCurrentToken(self);
	return slim_nil;
}

slim_int
TTokenizer_Read(TTokenizer *self, TReaderInput *in_input)
{
	if(self->fClass->fRead)
		return self->fClass->fRead(self, in_input);
	else
		return SLIM_TKNZ_E_GENERIC;
}

void
TTokenizer_ResetToken(TTokenizer *self, slim_int in_charset)
{
	if(self->fClass->fResetToken)
		self->fClass->fResetToken(self, in_charset);
}

slim_bool
TTokenizer_Init(TTokenizer *self, TTokenizerClass *in_class)
{
	slim_bool ok = slim_true;
	self->fClass = in_class;
	if(self->fClass->fInit){
		ok = self->fClass->fInit(self, in_class);
	}
	if(!ok)
		return slim_false;
	TTokenizer_ResetToken(self, SLIM_CHARSET_UNKNOWN);
	return slim_true;
}

void
TTokenizer_Tidy(TTokenizer *self)
{
	if(self->fClass->fTidy)
		self->fClass->fTidy(self);
}

void
Tokenizer_Initialize(TTokenizerClass *in_class, slim_int in_objsize, Tokenizer_CurrentTokenProc in_currenttoken, Tokenizer_ReadProc in_read, Tokenizer_ResetTokenProc in_reset, Tokenizer_InitProc in_init, Tokenizer_TidyProc in_tidy)
{
	in_class->fObjectSize = SLIM_MAX(in_objsize, sizeof(TTokenizer));
	in_class->fCurrentToken = in_currenttoken;
	in_class->fRead = in_read;
	in_class->fResetToken = in_reset;
	in_class->fInit = in_init;
	in_class->fTidy = in_tidy;
}

void
Tokenizer_Finalize(TTokenizerClass *in_class)
{
}

TTokenizer *
Tokenizer_New(TTokenizerClass *in_class)
{
	TTokenizer *self;
	self = slim_memory_zeroalloc(in_class->fObjectSize);
	if(!self)
		return slim_nil;
	if(!TTokenizer_Init(self, in_class)){
		slim_memory_free(self);
		return slim_nil;
	}
	return self;
}

void
TTokenizer_Delete(TTokenizer *self)
{
	TTokenizer_Tidy(self);
	slim_memory_free(self);
}

/* utility for tokenizer */

/* output:
 * inout_ss[0] :trailing string
 * inout_ss[1] :quoted string (exclude quotation)
 * inout_ss[2] :whole string (include quotation)
 */
slim_bool
Tokenizer_SplitQuotedText(slim_split_ss *inout_ss)
{
	slim_split_ss ss[2];
	slim_int quote;
	ss[0] = inout_ss[0];
	quote = ss[0].s[0];
	if(quote != SLIM_C('\'') && quote != SLIM_C('"'))
		return slim_false;
	inout_ss[2] = ss[0];
	SLIM_SS_INC(ss[0].s, ss[0].len);
	inout_ss[1] = ss[0];
	if(!slim_splbefore_char(ss, quote)){
		inout_ss[0] = ss[0];
		inout_ss[1].len = ss[0].s - inout_ss[1].s;
		inout_ss[2].len = ss[0].s - inout_ss[2].s;
		return slim_false;
	}
	inout_ss[1].len = ss[0].s - inout_ss[1].s;
	SLIM_SS_INC(ss[0].s, ss[0].len);
	inout_ss[2].len = ss[0].s - inout_ss[2].s;
	inout_ss[0] = ss[0];
	return slim_true;
}



/*
 * TTokenHandler 
 */

slim_int
TTokenHandler_HandleToken(TTokenHandler *self, TxxToken *in_token, slim_opaque in_user_data)
{
	if(self->fClass->fHandleToken)
		return self->fClass->fHandleToken(self, in_token, in_user_data);
	else
		return SLIM_TKHNDL_E_GENERIC;
}

void
TTokenHandler_Initialize(TTokenHandler *self, TTokenHandlerClass *in_class)
{
	self->fClass = in_class;
}


void
TTokenHandler_Tidy(TTokenHandler *self)
{
}

void
TokenHandler_Initialize(TTokenHandlerClass *in_class, TokenHandler_HandleTokenProc in_handletoken)
{
	in_class->fHandleToken = in_handletoken;
}

void
TokenHandler_Finalize(TTokenHandlerClass *in_class)
{
}

/*
 * TReader
 */

slim_int
TReader_Parse(TReader *self, TReaderInput *inout_input, slim_int in_max_stay)
{
	slim_int tokenizer_result, handler_result, read_len, start;
	TxxToken *token;
	slim_bool need_continue;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop;
	SLIM_INT_UNINITIALIZE(loop);
#endif
	SLIM_INT_UNINITIALIZE(start);
	SLIM_BOOL_UNINITIALIZE(need_continue);

	if (in_max_stay < 0) {
		need_continue = slim_true;
	} else if (in_max_stay == 0) {
		need_continue = slim_false;
	} else {
		start = slimGetTickCount();
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		loop = 0;
#endif
	}
	do {
		if( TReaderInput_Remain(inout_input) < 1 ){
			if( TReaderInput_HasEOF(inout_input) )
				return SLIM_READER_E_EOF;
			else
				return SLIM_READER_E_IOSLEEP;
		}

		TTokenizer_ResetToken(self->fTokenizer, TReaderInput_Encoding(inout_input));
		tokenizer_result = TTokenizer_Read(self->fTokenizer, inout_input);
		token = TTokenizer_CurrentToken(self->fTokenizer);
		if(!token)
			return SLIM_READER_E_GENERIC;
		read_len = TxxToken_ReadLen(token, inout_input);

		switch( tokenizer_result ){
		case SLIM_TKNZ_E_DETERMINED:
			handler_result = TTokenHandler_HandleToken(self->fHandler, token, self->fUserData);
			switch(handler_result){
			case SLIM_TKHNDL_E_OK:
			case SLIM_TKHNDL_E_NOTFOUND:
				break;
			case SLIM_TKHNDL_E_WOULDBLOCK:
				return SLIM_READER_E_WOULDBLOCK;
			case SLIM_TKHNDL_E_NOMEM:
				return SLIM_READER_E_NOMEM;
			case SLIM_TKHNDL_E_GENERIC:
			default:
				return SLIM_READER_E_GENERIC;
			}
			break;
		case SLIM_TKNZ_E_TOOSHORT:
			SLIM_ASSERT(!TReaderInput_HasEOF(inout_input));
			return SLIM_READER_E_IOSLEEP;
		case SLIM_TKNZ_E_YIELD:
			return SLIM_READER_E_WOULDBLOCK;
		case SLIM_TKNZ_E_NOMEM:
			return SLIM_READER_E_NOMEM;
		case SLIM_TKNZ_E_INVAL:
			SLIM_ASSERT(read_len > 0);
			/* skip current token */
			break;
		default:
			return SLIM_READER_E_GENERIC;
		}
		TReaderInput_Seek(inout_input, read_len, SLIM_SEEK_CUR);
		if (in_max_stay > 0) {
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
			if ((loop & SLIM_TICKYIELD_MASK) == 0) {
				need_continue = ((slimGetTickCount() - start) < in_max_stay);
			} else {
				need_continue = slim_true;
			}
			loop++;
#else
			need_continue = ((slimGetTickCount() - start) < in_max_stay);
#endif
		}
	} while (need_continue);
	if( TReaderInput_Remain(inout_input) < 1 ){
		if( TReaderInput_HasEOF(inout_input) )
			return SLIM_READER_E_EOF;
		else
			return SLIM_READER_E_IOSLEEP;
	}
	return SLIM_READER_E_WOULDBLOCK;
}


void
TReader_Initialize(TReader *self, TTokenizer *in_tokenizer, TTokenHandler *in_handler, slim_opaque in_userdata)
{
	self->fHandler = in_handler;
	self->fTokenizer = in_tokenizer;
	self->fUserData = in_userdata;

}	

void
TReader_Tidy(TReader *self)
{
}

/*
 * WriterBuffer
 */
#define TWriterBuffer_ReadPtr(self) TRingBuffer_ReadPtr(&(self)->fRingBuf)
#define TWriterBuffer_ReadRemain(self) TRingBuffer_ReadRemain(&(self)->fRingBuf)
#define TWriterBuffer_ReadSeek(self,off,whc) TRingBuffer_ReadSeek(&(self)->fRingBuf,(off),(whc))
#define TWriterBuffer_Consume(self) TRingBuffer_Consume(&(self)->fRingBuf)

slim_bool
TWriterBuffer_Initialize(TWriterBuffer *self, slim_int in_threshold)
{
	self->fBuffer = slim_vhandle_alloc(in_threshold);
	if(!self->fBuffer)
		return slim_false;
	if(!TElasticBuf_InitWithVhandle(&self->fElasticBuf, self->fBuffer, in_threshold/2)){
		slim_vhandle_free(self->fBuffer);
		return slim_false;
	}
	TRingBuffer_Initialize(&self->fRingBuf);
	self->fThresholdToFlush = in_threshold;
	self->fHasEOF = slim_false;
	self->fEncoding = slim_false;
	return slim_true;
}

void
TWriterBuffer_Finalize(TWriterBuffer *self)
{
	TRingBuffer_Finalize(&self->fRingBuf);
	TElasticBuf_Finalize(&self->fElasticBuf);
	slim_vhandle_free(self->fBuffer);
}

/*
 * WriterOutput
 */
slim_int
TWriterOutput_WriteFromBuffer(TWriterOutput *self, TWriterBuffer *in_buf)
{
	slim_int err, written_len;
	TWriterBuffer_Lock(in_buf);
	err = TWriterOutput_Write(self, TWriterBuffer_ReadPtr(in_buf), TWriterBuffer_ReadRemain(in_buf), &written_len);
	if(err != SLIM_E_OK){
		TWriterBuffer_Unlock(in_buf);
		return err;
	}

	TWriterBuffer_ReadSeek(in_buf, written_len, SLIM_SEEK_CUR);
	if(TWriterBuffer_ReadRemain(in_buf) == 0){
		TWriterBuffer_Consume(in_buf);
		err = SLIM_E_EOF;
	}
	TWriterBuffer_Unlock(in_buf);
	return err;
}

slim_bool
TWriterOutput_Initialize(TWriterOutput *self, slim_opaque in_userdata, WriterOutput_WriteProc in_write)
{
	if(!in_write)
		return slim_false;
	self->fUserData = in_userdata;
	self->fWrite = in_write;
	return slim_true;
}

void
TWriterOutput_Finalize(TWriterOutput *self)
{
}

/*
 * TokenGenerator
 */

slim_bool
TTokenGenerator_Initialize(TTokenGenerator *self, slim_opaque in_userdata, TokenGenerator_GenerateProc in_generate, TokenGenerator_LockUnlockTokenProc in_lockunlock)
{
	SLIM_ASSERT(in_generate && in_lockunlock);
	if(!in_lockunlock || !in_generate)
		return slim_false;
	self->fUserData = in_userdata;
	self->fGenerate = in_generate;
	self->fLockUnlockToken = in_lockunlock;
	return slim_true;
}

void
TTokenGenerator_Finalize(TTokenGenerator *self)
{
}

/*
 * TokenFormatter
 */

slim_bool
TTokenFormatter_Init(TTokenFormatter *self, TTokenFormatterClass *in_class)
{
	SLIM_ASSERT(in_class);
	if(!in_class)
		return slim_false;

	self->fClass = in_class;
	return slim_true;
}

void
TTokenFormatter_DefaultTidy(TTokenFormatter *self)
{
}

void
TTokenFormatter_Tidy(TTokenFormatter *self)
{
	if(self->fClass->fTidy)
		(*self->fClass->fTidy)(self);
}

slim_bool
TokenFormatter_Initialize(TTokenFormatterClass *in_class, TokenFormatter_FormatProc in_format, TokenFormatter_TidyProc in_tidy)
{
	SLIM_ASSERT(in_format);
	if(!in_format)
		return slim_false;
	in_class->fFormat = in_format;
	in_class->fTidy = in_tidy;
	return slim_true;
}

void
TokenFormatter_Finalize(TTokenFormatterClass *in_class)
{
}

/*
 * Writer
 */
enum {
	SLIM_WRITER_ST_GENERATE = 0,
	SLIM_WRITER_ST_FORMAT,
	SLIM_WRITER_ST_FLUSH,
	SLIM_WRITER_ST_DONE,
	SLIM_WRITER_ST_end = 255
};

#define SLIM_WRITER_STATE_MASK	0x000000FF
#define SLIM_WRITER_FLAG_EOF	0x00000100

#define TWriter_State(self) ((self)->fFlag & SLIM_WRITER_STATE_MASK)
#define TWriter_SetState(self, in_state) ((self)->fFlag &= ~SLIM_WRITER_STATE_MASK, (self)->fFlag |= (in_state) & SLIM_WRITER_STATE_MASK)

slim_int
TWriter_Write(TWriter *self, TWriterOutput *in_output, slim_int in_max_stay)
{
	slim_int start, err;
	slim_opaque token;

	start = slimGetTickCount();
	do{
		switch(TWriter_State(self)){
		case SLIM_WRITER_ST_GENERATE:
			SLIM_ASSERT(!(self->fFlag & SLIM_WRITER_FLAG_EOF));
			err = TTokenGenerator_Generate(self->fGenerator);
			if(err == SLIM_E_EOF){
				self->fFlag |= SLIM_WRITER_FLAG_EOF;
				err = SLIM_E_OK;
			}
			if(err != SLIM_E_OK){
				goto exit;
			}
			TWriter_SetState(self, SLIM_WRITER_ST_FORMAT);
			/* fall through */
		case SLIM_WRITER_ST_FORMAT:
			if(TWriterBuffer_Offset(&self->fBuffer) > TWriterBuffer_ThresholdToFlush(&self->fBuffer)){
				TWriter_SetState(self, SLIM_WRITER_ST_FLUSH);
				break;
			}

			token = TTokenGenerator_LockToken(self->fGenerator);
			err = TTokenFormatter_Format(self->fFormatter, token, &self->fBuffer);
			TTokenGenerator_UnlockToken(self->fGenerator);
			if(err == SLIM_E_WOULDBLOCK){
				TWriter_SetState(self, SLIM_WRITER_ST_FLUSH);
				break;
			}
			if(err == SLIM_E_EOF){
				self->fFlag |= SLIM_WRITER_FLAG_EOF;
				err = SLIM_E_OK;
			}
			if(err != SLIM_E_OK)
				goto exit;
			if(!(self->fFlag & SLIM_WRITER_FLAG_EOF)){
				TWriter_SetState(self, SLIM_WRITER_ST_GENERATE);
				break;
			}
			TWriterBuffer_SetEOF(&self->fBuffer);
			TWriter_SetState(self, SLIM_WRITER_ST_FLUSH);
			/* fall through */
		case SLIM_WRITER_ST_FLUSH:
			err = TWriterOutput_WriteFromBuffer(in_output, &self->fBuffer);
			if(err == SLIM_E_OK){
				/* continue this state */
				break;
			}
			if(err == SLIM_E_EOF){
				if(TWriterBuffer_HasEOF(&self->fBuffer)){
					TWriter_SetState(self, SLIM_WRITER_ST_DONE);
				}else{
					TWriter_SetState(self, SLIM_WRITER_ST_FORMAT);
				}
				break;
			}
			goto exit;
		case SLIM_WRITER_ST_DONE:
			return SLIM_E_EOF;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			goto exit;
		}
	}while(in_max_stay < 0 || (slimGetTickCount() - start) < in_max_stay);

	return SLIM_E_WOULDBLOCK;

exit:
	if(err != SLIM_E_EOF &&
	   err != SLIM_E_WOULDBLOCK &&
	   err != SLIM_E_NOMEM){
		err = SLIM_E_GENERIC;
	}
	if(err == SLIM_E_EOF){
		SLIM_ASSERT(TWriter_State(self) == SLIM_WRITER_ST_DONE);
	}
	return err;
}

#define SLIM_WRITER_THRESHOLD_TO_FLUSH 4096

slim_bool
TWriter_Initialize(TWriter *self, TTokenGenerator *in_generator, TTokenFormatter *in_formatter)
{
	SLIM_ASSERT(in_generator && in_formatter);
	if(!in_generator || !in_formatter)
		return slim_false;
	if(!TWriterBuffer_Initialize(&self->fBuffer, SLIM_WRITER_THRESHOLD_TO_FLUSH)){
		return slim_false;
	}
	self->fFlag = SLIM_FLAG_NONE;
	TWriter_SetState(self, SLIM_WRITER_ST_GENERATE);
	self->fGenerator = in_generator;
	self->fFormatter = in_formatter;
	return slim_true;
}

void
TWriter_Finalize(TWriter *self)
{
	TWriterBuffer_Finalize(&self->fBuffer);
}

/*
 * ParallelTokenizer
 */

/* extention of offlen */

slim_int
slim_offlen_compare(slim_offlen *self, slim_offlen *in_competitor)
{
	slim_int self_end, compe_end;
	self_end = self->off + self->len - 1;
	compe_end = in_competitor->off + in_competitor->len - 1;

	if(self->off < in_competitor->off){
		if(self_end < in_competitor->off)
			return SLIM_OFFLEN_LEFT;
		if(self_end < compe_end)
			return SLIM_OFFLEN_LEFT_OVERLAP;
		return SLIM_OFFLEN_INCLUDES;
	}
	else if(self->off == in_competitor->off){
		if(self_end < compe_end)
			return SLIM_OFFLEN_INCLUDED;
		if(self_end == compe_end)
			return SLIM_OFFLEN_EQUAL;
		return SLIM_OFFLEN_INCLUDES;
	}
	else{
		if(compe_end < self->off)
			return SLIM_OFFLEN_RIGHT;
		if(compe_end < self_end)
			return SLIM_OFFLEN_RIGHT_OVERLAP;
		return SLIM_OFFLEN_INCLUDED;
	}
}


/*
 * TTreeAsList
 */

typedef struct {
	TTree *fTree;
	slim_pix fRoot;
} TTreeAsList;

#define TTreeAsList_Initialize(self,tree,root) ((self)->fTree = (tree), (self)->fRoot = (root))
#define TTreeAsList_Finalize(self)
#define TTreeAsList_FirstItem(self) TTree_FirstChild((self)->fTree, (self)->fRoot)
#define TTreeAsList_LastItem(self) TTree_LastChild((self)->fTree, (self)->fRoot)
#define TTreeAsList_NextItem(self,pix) TTree_Next((self)->fTree,(pix))
#define TTreeAsList_GetItem(self, pix, item) TTree_GetItem((self)->fTree, (pix), (item), sizeof(*(item)))
#define TTreeAsList_LocateItem(self, pix) TTree_LocateItem((self)->fTree, (pix))
#define TTreeAsList_UnlocateItem(self, pix) TTree_UnlocateItem((self)->fTree, (pix))
#define TTreeAsList_LockItem(self, pix) TTree_LockItem((self)->fTree, (pix))
#define TTreeAsList_UnlockItem(self, pix) TTree_UnlockItem((self)->fTree, (pix))


#define TTreeAsList_IncrLength(self) TTreeAsList_IncrDecrLength((self),1)
#define TTreeAsList_DecrLength(self) TTreeAsList_IncrDecrLength((self),-1)

static void
TTreeAsList_IncrDecrLength(TTreeAsList *self, slim_int in_num)
{
	slim_int *length;

	length = TTree_LocateItem(self->fTree, self->fRoot);
	(*length) += in_num;
	TTree_UnlocateItem(self->fTree, self->fRoot);
}

static slim_int
TTreeAsList_Length(TTreeAsList *self)
{
	slim_int len;
	TTree_GetItem(self->fTree, self->fRoot, &len, sizeof(slim_int));
	return len;
}

#define TTreeAsList_InsertBefore(self,pix,item) TTreeAsList_InsertAfterBefore((self),(pix),(item),sizeof(*(item)),slim_false)
#define TTreeAsList_InsertAfter(self,pix,item) TTreeAsList_InsertAfterBefore((self),(pix),(item),sizeof(*(item)),slim_true)
#define TTreeAsList_Append(self,item) TTreeAsList_InsertBefore((self),slim_pix_nil,(item))

static slim_pix
TTreeAsList_InsertAfterBefore(TTreeAsList *self, slim_pix in_pix, void *in_item, slim_int in_size, slim_bool in_after)
{
	slim_pix new_pix;
	new_pix = TTree_NewItem(self->fTree, in_size);
	if(!new_pix)
		return slim_pix_nil;
	TTree_SetItem(self->fTree, new_pix, in_item, in_size);
	if(in_after){
		TTree_ChainChildAfter(self->fTree, self->fRoot, in_pix, new_pix);
	}else{
		TTree_ChainChildBefore(self->fTree, self->fRoot, in_pix, new_pix);
	}
	TTreeAsList_IncrLength(self);
	return new_pix;
}

static void
TTreeAsList_Remove(TTreeAsList *self, slim_pix in_pix)
{
	TTree_Remove(self->fTree, in_pix);
	TTreeAsList_DecrLength(self);
}

#define TTreeAsList_MoveAfter(self,point,src,item,type) TTreeAsList_MoveAfterBefore((self),(point),(src),(item),sizeof(type), slim_true)
#define TTreeAsList_MoveBefore(self,point,src,item,type) TTreeAsList_MoveAfterBefore((self),(point),(src),(item),sizeof(type), slim_false)

static slim_pix
TTreeAsList_MoveAfterBefore(TTreeAsList *self, slim_pix in_point_pix, TTreeAsList *in_src, slim_pix in_item_pix, slim_int in_size, slim_bool in_after)
{
	void *item;
	slim_pix new_pix;
	if(self->fTree == in_src->fTree){
		if(in_after)
			TTree_ChainChildAfter(self->fTree, self->fRoot, in_point_pix, in_item_pix);
		else
			TTree_ChainChildBefore(self->fTree, self->fRoot, in_point_pix, in_item_pix);
		TTreeAsList_IncrLength(self);
		TTreeAsList_DecrLength(in_src);
		return in_item_pix;
	}

	item = TTree_LockItem(in_src->fTree, in_item_pix);
	new_pix = TTreeAsList_InsertAfterBefore(self, in_point_pix, item, in_size, in_after);
	TTree_UnlockItem(in_src->fTree, in_item_pix);
	if(!new_pix)
		return slim_pix_nil;

	TTreeAsList_Remove(in_src, in_item_pix);
	return new_pix;
}

/*
 * TTokenList
 */

#define TTokenList_Initialize(self,tree,root) TTreeAsList_Initialize((self),(tree),(root))
#define TTokenList_Length(self) TTreeAsList_Length((self))
#define TTokenList_FirstItem(self) TTreeAsList_FirstItem((self))
#define TTokenList_LastItem(self) TTreeAsList_LastItem((self))
#define TTokenList_NextItem(self,pix) TTreeAsList_NextItem((self),(pix))
#define TTokenList_GetItem(self, pix, item) TTreeAsList_GetItem((self),(pix),(item))
#define TTokenList_InsertBefore(self,pix,item) TTreeAsList_InsertBefore((self),(pix),(item))
#define TTokenList_RemoveItem(self, pix) TTreeAsList_Remove((self), (pix))
#define TTokenList_AppendItem(self, item) TTreeAsList_Append((self), (item))
#define TTokenList_LocateItem(self, pix) TTreeAsList_LocateItem((self), (pix))
#define TTokenList_UnlocateItem(self, pix) TTreeAsList_UnlocateItem((self), (pix))
#define TTokenList_MoveAfter(self,point,src,item) TTreeAsList_MoveAfter((self),(point),(src),(item),TTokenListItem)
#define TTokenList_MoveBefore(self,point,src,item) TTreeAsList_MoveBefore((self),(point),(src),(item),TTokenListItem)

typedef TTreeAsList TTokenList;

/*
 * TokenizerList 
 */

#define TTokenizerList_Initialize(self,tree,root) TTreeAsList_Initialize((self),(tree),(root))
#define TTokenizerList_Length(self) TTreeAsList_Length((self))
#define TTokenizerList_LocateItem(self, pix) TTreeAsList_LocateItem((self), (pix))
#define TTokenizerList_UnlocateItem(self, pix) TTreeAsList_UnlocateItem((self), (pix))
#define TTokenizerList_LockItem(self, pix) TTreeAsList_LockItem((self), (pix))
#define TTokenizerList_UnlockItem(self, pix) TTreeAsList_UnlockItem((self), (pix))
#define TTokenizerList_FirstItem(self) TTreeAsList_FirstItem((self))
#define TTokenizerList_NextItem(self, pix) TTreeAsList_NextItem((self), (pix))
#define TTokenizerList_RemoveItem(self, pix) TTreeAsList_Remove((self), (pix))
#define TTokenizerList_AppendItem(self, item) TTreeAsList_Append((self), (item))

typedef TTreeAsList TTokenizerList;

#ifdef SLIM_CONFIG_DEBUG
static slim_int
TTokenList_DumpTokens(TTokenList *self)
{
	slim_int index;
	slim_pix cur, next;
	TTokenListItem cur_item;

	index = 0;
	cur = TTokenList_FirstItem(self);
	while(cur){
		next = TTokenList_NextItem(self, cur);
		TTokenList_GetItem(self, cur, &cur_item);
		SLIM_DP(("index: %d, token id: %d, token priority: %d, token offset: %d, token length: %d", index, cur_item.fTokenID, cur_item.fPriority, cur_item.fToken.off, cur_item.fToken.len));
		cur = next;
		index++;
	}

	return TTokenList_Length(self);
}
#endif

static slim_pix
TTokenizerList_FindTokenizer(TTokenizerList *self, slim_int in_token_id)
{
	slim_pix pix, found = slim_pix_nil;
	TTokenizerListItem *item;

	pix = TTokenizerList_FirstItem(self);
	while(pix){
		item = TTokenizerList_LocateItem(self, pix);
		
		if(item->fType == in_token_id)
			found = pix;
		TTokenizerList_UnlocateItem(self, pix);
		if(found)
			break;
		pix = TTokenizerList_NextItem(self, pix);
	}
	return found;
}	

static void
TTokenizerList_Tidy(TTokenizerList *self)
{
	slim_pix pix;
	TTokenizerListItem *item;
	pix = TTokenizerList_FirstItem(self);
	while(pix){
		item = TTokenizerList_LockItem(self, pix);
		TTokenizer_Delete(item->fTokenizer);
		TTokenizerList_UnlockItem(self, pix);
		pix = TTokenizerList_NextItem(self, pix);
	}
}

/*
 * TParallelTokenizer
 */

void
TParallelTokenizer_RemoveTokenizer(TParallelTokenizer *self, slim_int in_token_id)
{
	slim_pix pix;
	TTokenizerListItem *item;
	TTokenizerList list;
	TTokenizerList_Initialize(&list, &self->fTree, self->fTokenizerListRoot);

	pix = TTokenizerList_FindTokenizer(&list, in_token_id);
	if(!pix)
		return;
	item = TTokenizerList_LockItem(&list, pix);
	TTokenizer_Delete(item->fTokenizer);
	TTokenizerList_UnlockItem(&list, pix);

	TTokenizerList_RemoveItem(&list, pix);
}


slim_bool
TParallelTokenizer_AddTokenizer(TParallelTokenizer *self, slim_int in_token_id, TTokenizerClass *in_tknz_cls, slim_int in_priority)
{
	TTokenizerListItem item;
	TTokenizerList list;
	TTokenizerList_Initialize(&list, &self->fTree, self->fTokenizerListRoot);

	item.fType = in_token_id;
	item.fPriority = in_priority;
	item.fOffset = 0;
	item.fTokenizer = Tokenizer_New(in_tknz_cls);
	if(!item.fTokenizer)
		return slim_false;
	TParallelTokenizer_RemoveTokenizer(self, in_token_id);
	if(!TTokenizerList_AppendItem(&list, &item)){
		TTokenizer_Delete(item.fTokenizer);
		return slim_false;
	}
	return slim_true;
}

slim_int
TParallelTokenizer_GetTokenPriority(TParallelTokenizer *self, slim_int in_token_id)
{
	slim_pix pix;
	TTokenizerListItem *item;
	slim_int priority;
	TTokenizerList list;
	TTokenizerList_Initialize(&list, &self->fTree, self->fTokenizerListRoot);

	pix = TTokenizerList_FindTokenizer(&list, in_token_id);
	if(!pix)
		return 0;
	item = TTokenizerList_LocateItem(&list, pix);
	priority = item->fPriority;
	TTokenizerList_UnlocateItem(&list, pix);
	return priority;
}	

void
TParallelTokenizer_SetTokenPriority(TParallelTokenizer *self, slim_int in_token_id, slim_int in_priority)
{
	slim_pix pix;
	TTokenizerListItem *item;
	TTokenizerList list;
	TTokenizerList_Initialize(&list, &self->fTree, self->fTokenizerListRoot);
	pix = TTokenizerList_FindTokenizer(&list, in_token_id);
	if(!pix)
		return;
	item = TTokenizerList_LocateItem(&list, pix);
	item->fPriority = in_priority;
	TTokenizerList_UnlocateItem(&list, pix);
}	


static void
TParallelTokenizer_SweepOutRemain(TParallelTokenizer *self, TReaderInput *in_input, TxxToken *out_token)
{
	out_token->fType = TParallelTokenizer_DefaultTokenID(self);
	out_token->fWhole.s = TReaderInput_Ptr(in_input);
	out_token->fWhole.len = TReaderInput_Remain(in_input);
}

static slim_int
TParallelTokenizer_GetDeterminedToken(TParallelTokenizer *self, slim_char *in_str)
{
	slim_pix pix;
	TxxToken *token = TTokenizer_CurrentToken(&self->fBase);
	TTokenListItem tokenitem;
	TTokenList list;
	TTokenList_Initialize(&list, &self->fTree, self->fDeterminedTokenListRoot);

	pix = TTokenList_FirstItem(&list);
	if(!pix)
		return SLIM_TKNZ_E_TOOSHORT;
	TTokenList_GetItem(&list, pix, &tokenitem);
	TTokenList_RemoveItem(&list, pix);
	if(token){
		token->fType = tokenitem.fTokenID;
		token->fWhole.s = in_str + tokenitem.fToken.off;
		token->fWhole.len = tokenitem.fToken.len;
	}
	return SLIM_TKNZ_E_DETERMINED;
}

/* store items by offset order */
static slim_bool
TParallelTokenizer_AddPendingToken(TParallelTokenizer *self, TxxToken *in_token, TReaderInput *in_input)
{
	TTokenList list;
	slim_pix cur;
	TTokenListItem cur_item, new_item;

	TTokenList_Initialize(&list, &self->fTree, self->fPendingTokenListRoot);

	new_item.fTokenID = in_token->fType;
	new_item.fPriority = TParallelTokenizer_GetTokenPriority(self, in_token->fType);
	new_item.fToken.off = TReaderInput_OffsetOf(in_input, in_token->fWhole.s);
	new_item.fToken.len = in_token->fWhole.len;

	cur = TTokenList_FirstItem(&list);
	while(cur){
		TTokenList_GetItem(&list, cur, &cur_item);
		if (new_item.fToken.off < cur_item.fToken.off)
			return TTokenList_InsertBefore(&list, cur, &new_item) != slim_pix_nil;
		cur = TTokenList_NextItem(&list, cur);
	}

	return TTokenList_AppendItem(&list, &new_item) != slim_pix_nil;
}

static slim_int
TParallelTokenizer_NumOfDeterminedTokens(TParallelTokenizer *self)
{
	TTokenList dtmn_list, pending_list;
	TTokenListItem pending_item, dtmn_item;
	slim_pix pending_first, determined_last;
	slim_int num;

	TTokenList_Initialize(&dtmn_list, &self->fTree, self->fDeterminedTokenListRoot);
	TTokenList_Initialize(&pending_list, &self->fTree, self->fPendingTokenListRoot);

	determined_last = TTokenList_LastItem(&dtmn_list);
	if(determined_last)
		TTokenList_GetItem(&dtmn_list, determined_last, &dtmn_item);
	else
		/* empty list */
		return 0;

	num = TTokenList_Length(&dtmn_list);
	SLIM_ASSERT(num > 0);

	pending_first = TTokenList_FirstItem(&pending_list);
	if(pending_first)
		TTokenList_GetItem(&dtmn_list, pending_first, &pending_item);
	else
		return num;

	switch(slim_offlen_compare(&dtmn_item.fToken, &pending_item.fToken)){
	case SLIM_OFFLEN_LEFT:
		break;
	case SLIM_OFFLEN_LEFT_OVERLAP:
	case SLIM_OFFLEN_INCLUDES:
	case SLIM_OFFLEN_EQUAL:
	case SLIM_OFFLEN_INCLUDED:
		num--;
		break;
	case SLIM_OFFLEN_RIGHT_OVERLAP:
	case SLIM_OFFLEN_RIGHT:
	default:
		/* this case should not be occurred, because pending items are sorted by their offset. */
		SLIM_ASSERT(slim_false);
		break;
	}

	return num;
}

static slim_int
TParallelTokenizer_CollectToken(TParallelTokenizer *self, TReaderInput *in_input, slim_int in_start_time)
{
	slim_int token_type, read_len, result, num_determined;
	slim_bool has_eof;
	slim_pix pix;
	TTokenizerListItem *item;
	TTokenizer *tokenizer;
	TxxToken *token;
	TReaderInput work_input;
	TTokenizerList tknz_list;

	TTokenizerList_Initialize(&tknz_list, &self->fTree, self->fTokenizerListRoot);
	if(self->fNextPix){
		pix = self->fNextPix;
	}else{
		pix = TTokenizerList_FirstItem(&tknz_list);
	}

	has_eof = (self->fLimitLen == TReaderInput_Length(in_input) && TReaderInput_HasEOF(in_input));
	TReaderInput_Initialize(&work_input, TReaderInput_String(in_input), self->fLimitLen, TReaderInput_Encoding(in_input), has_eof);
	TReaderInput_SetPrecedingLength(&work_input, TReaderInput_PrecedingLength(in_input));

	while(pix){
		item = TTokenizerList_LocateItem(&tknz_list, pix);
		TReaderInput_Seek(&work_input, item->fOffset, SLIM_SEEK_SET);
		tokenizer = item->fTokenizer;
		token_type = item->fType;
		TTokenizerList_UnlocateItem(&tknz_list, pix);

		if(TReaderInput_Remain(&work_input) < 1){
			self->fNumOfTooShort++;
		}else{
			num_determined = 0;
			for(;;) {
				TTokenizer_ResetToken(tokenizer, TReaderInput_Encoding(&work_input));
				result = TTokenizer_Read(tokenizer, &work_input);
				token = TTokenizer_CurrentToken(tokenizer);
				token->fType = token_type;
				read_len = TxxToken_ReadLen(token, &work_input);
				SLIM_ASSERT(read_len >= 0);

				switch(result){
				case SLIM_TKNZ_E_DETERMINED:
					TReaderInput_Seek(&work_input, read_len, SLIM_SEEK_CUR);
					if(!TParallelTokenizer_AddPendingToken(self, token, in_input))
						return SLIM_TKNZ_E_NOMEM;
					num_determined++;
					break;
				case SLIM_TKNZ_E_TOOSHORT:
					SLIM_ASSERT(!TReaderInput_HasEOF(&work_input));
					self->fNumOfTooShort++;
					break;
				case SLIM_TKNZ_E_INVAL:
					SLIM_ASSERT(read_len > 0);
					if(read_len < 1){
						 /* Ugh!: to avoid infinite loop */
						read_len = slim_i18n_charlen(TReaderInput_Ptr(&work_input), TReaderInput_Remain(&work_input), TReaderInput_Encoding(&work_input));
						if(read_len == 0 &&
						   TReaderInput_HasEOF(&work_input)){
							read_len = TReaderInput_Remain(&work_input);
						}else if(read_len < 0){
							read_len = -read_len;
						}
					}
					if(read_len == 0){
						/* must be too short */
						result = SLIM_TKNZ_E_TOOSHORT;
						self->fNumOfTooShort++;
					}else{
						/* skip current token */
						TReaderInput_Seek(&work_input, read_len, SLIM_SEEK_CUR);
					}
					break;
				default:
					return SLIM_TKNZ_E_GENERIC;
				}

				item = TTokenizerList_LocateItem(&tknz_list, pix);
				item->fOffset = TReaderInput_Offset(&work_input);
				TTokenizerList_UnlocateItem(&tknz_list, pix);

				if(result == SLIM_TKNZ_E_TOOSHORT)
					break;
				if(TReaderInput_Remain(&work_input) < 1){
					self->fNumOfTooShort++;
					break;
				}
				if(num_determined >= TParallelTokenizer_MaxDeterminedTokens(self))
					break;
				if((slimGetTickCount() - in_start_time) > self->fMaxStayEach)
					return SLIM_TKNZ_E_YIELD;
			}
		}
		self->fMinOffset = SLIM_MIN(self->fMinOffset, TReaderInput_Offset(&work_input));
		pix = TTokenizerList_NextItem(&tknz_list, pix);
		self->fNextPix = pix;

		if((slimGetTickCount() - in_start_time) > self->fMaxStayWhole){
			if(pix)
				return SLIM_TKNZ_E_YIELD;
		}
	}

	if(self->fNumOfTooShort == TTokenizerList_Length(&tknz_list)){
		self->fLimitLen = SLIM_MIN(self->fLimitLen + TParallelTokenizer_LimitLenIncrement(self), TReaderInput_Length(in_input));
	}
	self->fNumOfTooShort = 0; /* reset */
	return SLIM_TKNZ_E_DETERMINED;
}


static slim_int
TParallelTokenizer_StoreToken(TParallelTokenizer *self, TReaderInput *in_input)
{
	slim_pix cur, next, dtmn_pix, tmp_pix;
	TTokenListItem pending_item, medi_item, dtmn_item;
	TParallelTokenizerClass *myclass = (TParallelTokenizerClass *)self->fBase.fClass;
	TTokenList dtmn_list, pending_list;

	TTokenList_Initialize(&dtmn_list, &self->fTree, self->fDeterminedTokenListRoot);
	TTokenList_Initialize(&pending_list, &self->fTree, self->fPendingTokenListRoot);

	medi_item.fTokenID = myclass->fDefaultTokenID;
	medi_item.fPriority = 0;
	medi_item.fToken.len = 0;

	cur = TTokenList_FirstItem(&pending_list);
	while(cur){
		next = TTokenList_NextItem(&pending_list, cur);
		TTokenList_GetItem(&pending_list, cur, &pending_item);

		if((pending_item.fToken.off + pending_item.fToken.len) > self->fMinOffset){
			break;
		}else{
			dtmn_pix = TTokenList_LastItem(&dtmn_list);
			if(dtmn_pix == slim_pix_nil) {
				/* first item */
				cur = TTokenList_MoveAfter(&dtmn_list, slim_pix_nil, &pending_list, cur);
				SLIM_ASSERT(cur != slim_pix_nil);

				/*
				 * There is a possibility that there is a text before the pending token.
				 */
				dtmn_pix = cur;
				medi_item.fToken.off = TReaderInput_Offset(in_input);

				/*
				 * medi_item.fToken.len > 0 if there is a text before the pending token.
				 */
				medi_item.fToken.len = pending_item.fToken.off - medi_item.fToken.off;
				goto next;
			}

			TTokenList_GetItem(&dtmn_list, dtmn_pix, &dtmn_item);

			switch(slim_offlen_compare(&dtmn_item.fToken, &pending_item.fToken)){
			case SLIM_OFFLEN_LEFT:
				TTokenList_MoveAfter(&dtmn_list, dtmn_pix, &pending_list, cur);
				medi_item.fToken.off = dtmn_item.fToken.off + dtmn_item.fToken.len;
				medi_item.fToken.len = pending_item.fToken.off - medi_item.fToken.off;
				dtmn_pix = TTokenList_NextItem(&dtmn_list, dtmn_pix);	/* update determine item's pix */
				break;
			case SLIM_OFFLEN_LEFT_OVERLAP:
			case SLIM_OFFLEN_INCLUDES:
			case SLIM_OFFLEN_EQUAL:
				if(dtmn_item.fPriority < pending_item.fPriority) {
					/* replace item by higher preferential one */
					medi_item.fToken.off = dtmn_item.fToken.off;
					medi_item.fToken.len = pending_item.fToken.off - medi_item.fToken.off;
					tmp_pix = TTokenList_MoveAfter(&dtmn_list, dtmn_pix, &pending_list, cur);
					TTokenList_RemoveItem(&dtmn_list, dtmn_pix);
					dtmn_pix = tmp_pix;	/* update determine item's pix */
				} else {
					TTokenList_RemoveItem(&pending_list, cur);
					medi_item.fToken.off = dtmn_item.fToken.off + dtmn_item.fToken.len;
					medi_item.fToken.len = 0;
				}
				break;
			case SLIM_OFFLEN_INCLUDED:
				SLIM_ASSERT(pending_item.fToken.off == dtmn_item.fToken.off);
				if(dtmn_item.fPriority < pending_item.fPriority) {
					/* replace item by higher preferential one */
					medi_item.fToken.off = pending_item.fToken.off + pending_item.fToken.len;
					medi_item.fToken.len = 0;
					tmp_pix = TTokenList_MoveAfter(&dtmn_list, dtmn_pix, &pending_list, cur);
					TTokenList_RemoveItem(&dtmn_list, dtmn_pix);
					dtmn_pix = tmp_pix;	/* update determine item's pix */
				} else {
					TTokenList_RemoveItem(&pending_list, cur);
					medi_item.fToken.off = dtmn_item.fToken.off + dtmn_item.fToken.len;
					medi_item.fToken.len = 0;
				}
				break;
			case SLIM_OFFLEN_RIGHT_OVERLAP:
			case SLIM_OFFLEN_RIGHT:
			default:
				/* this case should not be occurred, because pending items are sorted by their offset. */
				SLIM_ASSERT(slim_false);
				break;
			}
		}
next:
		if(medi_item.fToken.len > 0){
			if(!TTokenList_InsertBefore(&dtmn_list, dtmn_pix, &medi_item))
				return SLIM_TKNZ_E_NOMEM;
		}
		cur = next;
	}
	
	if(TReaderInput_HasEOF(in_input) && self->fMinOffset == TReaderInput_Length(in_input)){
		tmp_pix = TTokenList_LastItem(&dtmn_list);
		if(tmp_pix){ 
			TTokenList_GetItem(&dtmn_list, tmp_pix, &dtmn_item);
			medi_item.fToken.off = dtmn_item.fToken.off + dtmn_item.fToken.len;
		}else{
			medi_item.fToken.off = TReaderInput_Offset(in_input);
		}
		medi_item.fToken.len = self->fMinOffset - medi_item.fToken.off;
		if(medi_item.fToken.len > 0){
			if(!TTokenList_AppendItem(&dtmn_list, &medi_item))
				return SLIM_TKNZ_E_NOMEM;
		}
	}

	SLIM_DP(("TParallelTokenizer: Offset %d", self->fMinOffset));
	SLIM_DP(("Dump Pending Tokens..."));
	SLIM_DP(("Number of Pending Tokens : %d", TTokenList_DumpTokens(&pending_list)));
	SLIM_DP(("Dump Determined Tokens..."));
	SLIM_DP(("Number of Determined Tokens : %d", TTokenList_DumpTokens(&dtmn_list)));

	return SLIM_TKNZ_E_DETERMINED;
}

enum {
	SLIM_PARATKNZ_STATE_STORED,
	SLIM_PARATKNZ_STATE_COLLECT,
	SLIM_PARATKNZ_STATE_STORE,
	SLIM_PARATKNZ_STATEs
};

slim_int
TParallelTokenizer_Read(TTokenizer *base, TReaderInput *in_input)
{
	TParallelTokenizer *self = (TParallelTokenizer *)base;
	slim_int  result, start_time;
	TTokenizerList tknz_list;

	start_time = slimGetTickCount();

	TTokenizerList_Initialize(&tknz_list, &self->fTree, self->fTokenizerListRoot);

	if(TTokenizerList_Length(&tknz_list) < 1){
		TxxToken *token;
		token = TTokenizer_CurrentToken(base);
		TParallelTokenizer_SweepOutRemain(self, in_input, token);
		return SLIM_TKNZ_E_DETERMINED;
	}

	if(self->fLimitLen < 0){
		self->fLimitLen = SLIM_MIN(TParallelTokenizer_LimitLenIncrement(self), TReaderInput_Length(in_input));
	}

	do {
		switch(self->fState){
		case SLIM_PARATKNZ_STATE_COLLECT:
			SLIM_DP(("TParallelTokenizer State: SLIM_PARATKNZ_STATE_COLLECT..."));
			result = TParallelTokenizer_CollectToken(self, in_input, start_time);
			if(result != SLIM_TKNZ_E_DETERMINED){
				return result;
			}
			SLIM_ASSERT(self->fNextPix == slim_pix_nil);
			self->fState = SLIM_PARATKNZ_STATE_STORE;
			break;
		case SLIM_PARATKNZ_STATE_STORE:
			SLIM_DP(("TParallelTokenizer State: SLIM_PARATKNZ_STATE_STORE..."));
			result = TParallelTokenizer_StoreToken(self, in_input);
			if(result != SLIM_TKNZ_E_DETERMINED){
				return result;
			}
			self->fMinOffset = SLIM_INT_MAX; /* reset */
			self->fState = SLIM_PARATKNZ_STATE_STORED;
			break;
		case SLIM_PARATKNZ_STATE_STORED:
			SLIM_DP(("TParallelTokenizer State: SLIM_PARATKNZ_STATE_STORED..."));
			if(TParallelTokenizer_NumOfDeterminedTokens(self) > 0)
				return TParallelTokenizer_GetDeterminedToken(self, TReaderInput_String(in_input));
			self->fState = SLIM_PARATKNZ_STATE_COLLECT;
			break;
		}
	}while((slimGetTickCount() - start_time) < self->fMaxStayWhole);
	return SLIM_TKNZ_E_YIELD;
}

slim_bool
TParallelTokenizer_Init(TTokenizer *base, TTokenizerClass *in_baseclass)
{
	TParallelTokenizer *self = (TParallelTokenizer *)base;

	self->fMaxStayEach = SLIM_INT_MAX;
	self->fMaxStayWhole = SLIM_INT_MAX;
	self->fState = SLIM_PARATKNZ_STATE_COLLECT;
	self->fNextPix = slim_pix_nil;
	self->fNumOfTooShort = 0;
	self->fMinOffset = SLIM_INT_MAX;
	self->fLimitLen = -1;

	if(!TTree_Initialize(&self->fTree))
		return slim_false;
	self->fTokenizerListRoot = TTree_ZeroNewItem(&self->fTree, sizeof(slim_int));
	self->fPendingTokenListRoot = TTree_ZeroNewItem(&self->fTree, sizeof(slim_int));
	self->fDeterminedTokenListRoot = TTree_ZeroNewItem(&self->fTree, sizeof(slim_int));
	if(!self->fTokenizerListRoot || !self->fPendingTokenListRoot || !self->fDeterminedTokenListRoot){
		TTree_Finalize(&self->fTree);
		return slim_false;
	}
	return slim_true;
}

void
TParallelTokenizer_Tidy(TTokenizer *base)
{
	TParallelTokenizer *self = (TParallelTokenizer *)base;
	TTokenizerList tknz_list;
	TTokenizerList_Initialize(&tknz_list, &self->fTree, self->fTokenizerListRoot);
	TTokenizerList_Tidy(&tknz_list);

	TTree_Finalize(&self->fTree);
}

/* class method */

void
ParallelTokenizer_Initialize(TParallelTokenizerClass *in_class, slim_int in_token_id)
{
	Tokenizer_Initialize(&in_class->fBase, sizeof(TParallelTokenizer), slim_nil, TParallelTokenizer_Read, slim_nil, TParallelTokenizer_Init, TParallelTokenizer_Tidy);

	in_class->fDefaultTokenID = in_token_id;
	in_class->fMaxDeterminedTokens = 5;
	in_class->fLimitLenIncrement = 500;
}

void
ParallelTokenizer_Finalize(TParallelTokenizerClass *in_class)
{
	Tokenizer_Finalize(&in_class->fBase);
}
