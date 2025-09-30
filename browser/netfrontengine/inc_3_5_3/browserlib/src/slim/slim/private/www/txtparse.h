/*
	txtparser.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_PLAINTEXT_PARSER_H_PRIVATE
#define SLIM_WWW_PLAINTEXT_PARSER_H_PRIVATE

SLIM_BEGIN_C_LINKAGE



/*
 * TPlasticTextParser
 */

/* parser flags */
#define SLIM_PTXT_PARSER_FLAG_DONE		SLIM_POLL_DONE
#define SLIM_PTXT_PARSER_FLAG_ERROR_NOMEM	0x00000004
#define SLIM_PTXT_PARSER_FLAG_ERROR_GENERIC	0x00000008

#define SLIM_PTXT_PARSER_FLAG_ERRORMASK \
(\
	SLIM_PTXT_PARSER_FLAG_ERROR_NOMEM\
	| SLIM_PTXT_PARSER_FLAG_ERROR_GENERIC\
)

#define TPlasticTextParser_Class(self) ((TPlasticTextParserClass *)((TContentParser *)(self))->fClass)
#define PlasticTextParser_AddHandleTokenProc(cls, id, proc) PTextTokenHandler_AddProc(&(cls)->fTokenHandlerClass, (id), (proc))
#define PlasticTextParser_AddTokenizerClass(cls, t, tknz, p) PTextTokenizer_AddTokenizerClass(&(cls)->fTokenizerClass, (t), (tknz), (p))


SLIM_END_C_LINKAGE
#endif






