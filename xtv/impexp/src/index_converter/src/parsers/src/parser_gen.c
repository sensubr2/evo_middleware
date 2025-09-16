/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xdebug_ng.h"
#include "index_converter_common.h"
#include "parser_gen.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, IMPEXP)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XUCHAR ParserGenSwapbyte(XUCHAR source);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PKGFUNC void PARSER_GEN_ByteTokenizer(XUCHAR source, XUCHAR *tokens, int n, XUCHAR splitPattern) {

	XDEBUG_DEFINE_FUNC(PARSER_GEN_ByteTokenizer)

	XUCHAR prevPattern = 0;
	XUCHAR currentPattern = 0;
	XUCHAR currentBit = 0;
	int currentToken = 0;
	int i = 0;

	for (i=0; i<n; i++) {
		tokens[i] = 0;
	}

	XDEBUG_ASSERT((splitPattern & 0x80) == 0);

	for (i=0; i<8; i++) {
		currentPattern = (splitPattern & 0x80);
		if (currentPattern != prevPattern) {
			currentToken++;
		}

		currentBit = (source & 0x80);
		tokens[currentToken] <<= 1;
		tokens[currentToken] |= ((currentBit) ? 1 : 0);

		source <<= 1;
		prevPattern = currentPattern;
		splitPattern <<= 1;
	}

	XDEBUG_ASSERT((currentToken + 1) == n);
}

inline PKGFUNC XSTATUS PARSER_GEN_ReadChar (XUCHAR* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte, XBOOL* wasRead) {

   	XDEBUG_DEFINE_FUNC(PARSER_GEN_ReadChar)

	XSTATUS stat = X_OK; 
	
	if (wasRead != XNULL) {
		*wasRead = XTRUE;
	}

	if (*currentByte < context->partialNumBytes) {
		if (wasRead != XNULL) {
			*wasRead = XFALSE;
		}
		(*currentByte)++;
	} 
	else if (context->offset >= context->buffSize) {
		context->partialNumBytes = *currentByte;
		stat = E_INDEX_CONVERTER_ERROR_PARSER_OUT_OF_BUFF;
		if (wasRead != XNULL) {
			*wasRead = XFALSE;
		}
		XERR_OK_GOTO(stat);
	}
	else {
		*target = context->buff[context->offset];
		(context->offset)++;
		(*currentByte)++;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PKGFUNC XSTATUS PARSER_GEN_ReadLongPartial (XULONG* target, PARSER_GEN_CONTEXT *context,
											  XULONG* currentByte, int howManyBytes) {

	XDEBUG_DEFINE_FUNC(PARSER_GEN_ReadLongPartial)

	XSTATUS stat = X_OK; 
	XUCHAR temp = 0;
	XBOOL wasRead = XFALSE;
	int i;

	XDEBUG_ASSERT((howManyBytes > 0) && (howManyBytes <= 4));

	for (i=0; i<howManyBytes; i++) {
		stat = PARSER_GEN_ReadChar(&temp,context,currentByte,&wasRead);
		XERR_OK_GOTO(stat);
		if (wasRead == XTRUE) {
			PARSER_GEN_PushByteToLong (target, temp);
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


PKGFUNC XSTATUS PARSER_GEN_ReadShortPartial (XUSHORT* target, PARSER_GEN_CONTEXT *context,
											  XULONG* currentByte, int howManyBytes) {
	
	XDEBUG_DEFINE_FUNC(PARSER_GEN_ReadShortPartial)

	XSTATUS stat = X_OK; 
	XUCHAR temp = 0;
	XBOOL wasRead = XFALSE;
	int i;

	XDEBUG_ASSERT((howManyBytes > 0) && (howManyBytes <= 2));

	for (i=0; i<howManyBytes; i++) {
		stat = PARSER_GEN_ReadChar(&temp,context,currentByte,&wasRead);
		XERR_OK_GOTO(stat);
		if (wasRead == XTRUE) {
			PARSER_GEN_PushByteToShort(target, temp);
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XUCHAR ParserGenSwapbyte(XUCHAR c)

{
	XUCHAR result=0;
	result = ((c&1)?128:0)|((c&2)?64:0)|((c&4)?32:0)|((c&8)?16:0)|((c&16)?8:0)
	|((c&32)?4:0)|((c&64)?2:0)|((c&128)?1:0);
	return result;
}

PKGFUNC XSTATUS PARSER_GEN_Read32bits (XULONG* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte) {

	XDEBUG_DEFINE_FUNC(PARSER_GEN_Read32bits)

	XSTATUS stat = X_OK; 
	XUCHAR temp, swapped;	
	XBOOL wasRead = XFALSE;
	int i;

	for (i=0; i<4; i++) {
		stat = PARSER_GEN_ReadChar(&temp,context,currentByte,&wasRead);
		XERR_OK_GOTO(stat);
		if (wasRead == XTRUE) {
			*target >>= 8;
			swapped = ParserGenSwapbyte(temp);
			*target |= (swapped << 24) ;
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PKGFUNC void PARSER_GEN_PushByteToLong (XULONG* target, XUCHAR byte) {
	(*target) <<= 8;
	(*target) |= byte;
}

PKGFUNC void PARSER_GEN_PushByteToShort (XUSHORT* target, XUCHAR byte) {
	(*target) <<= 8;
	(*target) |= byte;
}

PKGFUNC XSTATUS PARSER_GEN_ReadXI64 (XI64* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte) {
    return PARSER_GEN_ReadXI64Partial(target,context,currentByte,8);
}

PKGFUNC XSTATUS PARSER_GEN_ReadXI64Partial (XI64* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte, int howManyBytes) {
	
	XDEBUG_DEFINE_FUNC(PARSER_GEN_ReadXI64Partial)

	XSTATUS stat = X_OK; 
	XUCHAR temp = 0;
	XBOOL wasRead = XFALSE;
	int i;

	XDEBUG_ASSERT((howManyBytes > 0) && (howManyBytes <= 8));

	for (i=0; i<howManyBytes; i++) {
		stat = PARSER_GEN_ReadChar(&temp,context,currentByte,&wasRead);
		XERR_OK_GOTO(stat);
		if (wasRead == XTRUE) {
			PARSER_GEN_PushByteToXI64(target, temp);
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PKGFUNC void PARSER_GEN_PushByteToXI64 (XI64* target, XUCHAR byte) {
	
	XULONG tempLong;
	XI64 tempXi64;	
	
	tempLong = byte;
	XI64SetLong(&tempXi64,0,tempLong);

	XI64ShiftL(target, target, 8);
	XI64Add(target, target, &tempXi64);
}
