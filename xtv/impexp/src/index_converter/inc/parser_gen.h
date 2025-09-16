#ifndef _PARSER_GEN_H
#define _PARSER_GEN_H

#include "xtvtypes.h"
/*[AG] error: identifier "inline" is undefined DBS_SD_PVR_PDL CQ#460738 */
#ifdef XTVSER_COMPILER_INLINE_NOT_SUPPORTED 
#define inline 
#endif/*XTVSER_COMPILER_INLINE_NOT_SUPPORTED*/

typedef struct _PARSER_GEN_CONTEXT {
	char* buff;
	XULONG buffSize;
	XULONG offset;
	XULONG partialNumBytes;
} PARSER_GEN_CONTEXT;

/*Latest Arm compilers version >=6, inline specifier allowed on function declarations only.
  inline keywoord is included in definition of PARSER_GEN_ReadChar function, so it is giving linker errors
  For resolving these linker errors added extern keyword prefix to inline at function declaration.*/
#if (__GNUC__ >= 6)
extern inline PKGFUNC XSTATUS PARSER_GEN_ReadChar (XUCHAR* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte, XBOOL* wasRead);
#else
inline PKGFUNC XSTATUS PARSER_GEN_ReadChar (XUCHAR* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte, XBOOL* wasRead);
#endif


#define PARSER_GEN_ReadShort(target, context, currentByte) PARSER_GEN_ReadShortPartial(target, context, currentByte, 2)
#define PARSER_GEN_ReadLong(target, context, currentByte) PARSER_GEN_ReadLongPartial(target, context, currentByte, 4)

PKGFUNC XSTATUS PARSER_GEN_Read32bits (XULONG* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte);
PKGFUNC XSTATUS PARSER_GEN_ReadXI64 (XI64* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte);
PKGFUNC XSTATUS PARSER_GEN_ReadXI64Partial (XI64* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte, int howManyBytes);
PKGFUNC XSTATUS PARSER_GEN_ReadLongPartial (XULONG* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte, int howManyBytes);
PKGFUNC XSTATUS PARSER_GEN_ReadShortPartial (XUSHORT* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte, int howManyBytes);
PKGFUNC void PARSER_GEN_PushByteToLong (XULONG* target, XUCHAR byte);
PKGFUNC void PARSER_GEN_PushByteToShort (XUSHORT* target, XUCHAR byte);
PKGFUNC void PARSER_GEN_PushByteToXI64 (XI64* target, XUCHAR byte);
PKGFUNC void PARSER_GEN_ByteTokenizer(XUCHAR source, XUCHAR *tokens, int n, XUCHAR splitPattern);

#define PG_PushByteToLong(target, byte) \
(target) <<= 8; \
(target) |= (XUCHAR)(byte); \
	
#define PG_PushByteToShort(target, byte) \
(target) <<= 8; \
(target) |= (XUCHAR)(byte); \

#define PG_ReadChar(byte, buff, offset) \
	(byte) = buff[(offset)++];

#define PG_ReadShort(s, buff, offset) \
    PG_PushByteToShort((s), buff[(offset)]); \
	PG_PushByteToShort((s), buff[(offset)+1]); \
	(offset) += 2; \

#define PG_ReadLong(l, buff, offset) \
	PG_PushByteToLong((l), buff[(offset)]); \
	PG_PushByteToLong((l), buff[(offset)+1]); \
	PG_PushByteToLong((l), buff[(offset)+2]); \
	PG_PushByteToLong((l), buff[(offset)+3]); \
	(offset) += 4; \

#define PG_ReadLongPartial_2(l, buff, offset) \
	PG_PushByteToLong((l), buff[(offset)]); \
	PG_PushByteToLong((l), buff[(offset)+1]); \
	(offset) += 2; \

#define PG_ReadXI64(xi, buff, offset) \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]);

#define PG_ReadXI64Partial_5(xi, buff, offset) \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	PARSER_GEN_PushByteToXI64((xi), buff[(offset)++]); \
	

#endif
