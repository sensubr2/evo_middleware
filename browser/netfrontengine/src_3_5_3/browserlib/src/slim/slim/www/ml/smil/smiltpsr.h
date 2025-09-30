/*
	smiltpsr.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SMIL_TEXT_PARSER_H
#define SLIM_WWW_SMIL_TEXT_PARSER_H

SLIM_BEGIN_C_LINKAGE

/* flag */
#define SLIM_SMIL_TXT_PARSER_FLAG_DONE          SLIM_POLL_DONE
#define SLIM_SMIL_TXT_PARSER_FLAG_ERROR_NOMEM   0x00000004
#define SLIM_SMIL_TXT_PARSER_FLAG_ERROR_GENERIC 0x00000008
#define SLIM_SMIL_TXT_PARSER_FLAG_ERRORMASK     (SLIM_SMIL_TXT_PARSER_FLAG_ERROR_NOMEM | SLIM_PTXT_PARSER_FLAG_ERROR_GENERIC)


/* declare */
typedef struct TSMILTextParser_ TSMILTextParser;

/*
 * TokenHandler
 */
typedef slim_int (*SMILTextParser_HandleTokenProc)(TSMILTextParser *self, TxxToken *in_token);

typedef struct TPSMILTextHandleTokenProcHolder_ TPSMILTextHandleTokenProcHolder;
struct TPSMILTextHandleTokenProcHolder_ {
	slim_int fTokenID;
	SMILTextParser_HandleTokenProc fProc;
};

typedef struct TPSMILTextTokenHandlerClass_ TPSMILTextTokenHandlerClass;
struct TPSMILTextTokenHandlerClass_ {
	TTokenHandlerClass fBase;
	TSpecArray fHandleTokenProcs;
};

typedef struct TPSMILTextTokenHandler_ TPSMILTextTokenHandler;
struct TPSMILTextTokenHandler_ {
	TTokenHandler fBase;
};

/*
 * TSMILTextParser
 */
typedef struct TSMILTextParserClass_ TSMILTextParserClass;
struct TSMILTextParserClass_ {
	TContentParserClass fBase;
	slim_int fMaxNumOfAnchor;
	TPTextTokenizerClass fTokenizerClass;
	TPTextTokenHandlerClass fTokenHandlerClass;

	TPTextURLTokenizerClass fURLTokenizerClass;
	TPTextTelTokenizerClass fTelTokenizerClass;
	TPTextMailTokenizerClass fMailTokenizerClass;
};

struct TSMILTextParser_ {
	TContentParser fBase;
	slim_int fFlag;
	slim_int fMaxNumOfAnchor;
	slim_int fNumOfAnchor;
	slim_int fMaxStayTime;
	slim_bool fEnableLineFeed;
	TPTextTokenizer fTokenizer;
	TPSMILTextTokenHandler fTokenHandler;
	TReader fReader;
	TReaderInput fInput;
	slim_pix fCurrentElementPix;
	slim_pix fTextFragmentRoot;
};


/* text node */
typedef union TSMILText_ TSMILText;
typedef struct TSMILText_Object_ TSMILText_Object;
typedef struct TSMILText_String_ TSMILText_String;
typedef struct TSMILText_Anchor_ TSMILText_Anchor;
typedef struct TSMILText_Break_  TSMILText_Break;

enum {
	SLIM_SMIL_TEXT_TYPE_STRING = 0,
	SLIM_SMIL_TEXT_TYPE_ANCHOR,
	SLIM_SMIL_TEXT_TYPE_BREAK
};

#define SLIM_SMILTEXT_MEMBER_COMMON \
	slim_int fType;

struct TSMILText_Object_ {
	SLIM_SMILTEXT_MEMBER_COMMON
};

struct TSMILText_String_ {
	SLIM_SMILTEXT_MEMBER_COMMON
	slim_offlen fOfflen;
};

struct TSMILText_Anchor_ {
	SLIM_SMILTEXT_MEMBER_COMMON
	slim_offlen fOfflen;
};

struct TSMILText_Break_ {
	SLIM_SMILTEXT_MEMBER_COMMON
};

union TSMILText_ {
	TSMILText_Object uObject;
	TSMILText_String uString;
	TSMILText_Anchor uAnchor;
	TSMILText_Break  uBreak;
};


SLIM_END_C_LINKAGE
#endif
