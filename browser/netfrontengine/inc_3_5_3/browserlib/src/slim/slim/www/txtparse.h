/*
	txtparser.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_PLAINTEXT_PARSER_H
#define SLIM_WWW_PLAINTEXT_PARSER_H

SLIM_BEGIN_C_LINKAGE

/* declare */
typedef struct TPlasticTextParser_ TPlasticTextParser;

/*
 * TokenHandler
 */
typedef slim_int (*PlasticTextParser_HandleTokenProc)(TPlasticTextParser *self, TxxToken *in_token);

typedef struct TPTextHandleTokenProcHolder_ TPTextHandleTokenProcHolder;
struct TPTextHandleTokenProcHolder_ {
	slim_int fTokenID;
	PlasticTextParser_HandleTokenProc fProc;
};

typedef struct TPTextTokenHandlerClass_ TPTextTokenHandlerClass;
struct TPTextTokenHandlerClass_ {
	TTokenHandlerClass fBase;
	TSpecArray fHandleTokenProcs;
};

typedef struct TPTextTokenHandler_ TPTextTokenHandler;
struct TPTextTokenHandler_ {
	TTokenHandler fBase;
};

/*
 * TPlasticTextParser
 */

typedef struct TPlasticTextParserClass_ TPlasticTextParserClass;
struct TPlasticTextParserClass_ {
	TContentParserClass fBase;
	slim_int fMaxNumOfAnchor;
	TPTextTokenizerClass fTokenizerClass;
	TPTextTokenHandlerClass fTokenHandlerClass;
};

struct TPlasticTextParser_ {
	TContentParser fBase;
	slim_int fFlag;
	slim_int fMaxNumOfAnchor;
	slim_int fNumOfAnchor;
	TPTextTokenizer fTokenizer;
	TPTextTokenHandler fTokenHandler;
	TReader fReader;
	TReaderInput fInput;
	slim_pix fCurrentElementPix;
};



SLIM_END_C_LINKAGE
#endif
