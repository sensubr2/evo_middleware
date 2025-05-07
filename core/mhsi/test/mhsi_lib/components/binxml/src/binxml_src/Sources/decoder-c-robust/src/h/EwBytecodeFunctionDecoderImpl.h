/*
 *					NOTICE
 *
 * This source code is protected by copyright laws,
 * international copyright, patents, trade secrets and other
 * intellectual property rights.
 *
 * Except otherwise specified in the relevant written license
 * agreement duly executed between you and EXPWAY S.A., EXPWAY
 * S.A. shall retain all right, title, interest, ownership and
 * intellectual property rights in and to this source code.
 *
 * Whatever the rights granted to you in the license agreement,
 * you shall not, in any case, modify or create derivative
 * works of this source code in whole or part.
 *
 * You shall be responsible to take any appropriate security
 * measures to avoid such unauthorized actions.
 *
 * The present notice shall not be removed from the present
 * file nor altered.
 *
 * (c) EXPWAY S.A. - 2005
 */


/** Brief description of EwParseParts.h
 * @file   EwParseParts.h
 *******************************************************************************/
#ifndef EWBYTECODEFUNCTIONDECODERIMPL_H
#define EWBYTECODEFUNCTIONDECODERIMPL_H
/*******************************************************************************\
 * Includes
\*******************************************************************************/
#include <setjmp.h>

#include "EwConfig.h"
#include "EwPBD.h"
#include "EwBitstreamImpl.h"
#include "EwBytecodeFunctionDecoder.h"
#include "EwBFDecoderFactories.h"
#include "EwBuiltinCodecFactory.h"

/*******************************************************************************\
 * Defines
\*******************************************************************************/
typedef enum _EwOpcode{
	OP_DEFAULT,
	OP_EVENT,
	OP_LAST,
	OP_STOP,
	OP_SKIP_FU
}EwOpcode;

#define OPCODE_E			1
#define OPCODE_A1			2
#define OPCODE_A2			3
#define OPCODE_O1_8			4
#define OPCODE_O1_16		5
#define OPCODE_O2_8			6
#define OPCODE_O2_16		7
#define OPCODE_O3_8			8
#define OPCODE_O3_16		9
#define OPCODE_O4			10
#define OPCODE_O5			11
#define OPCODE_O6_8			12
#define OPCODE_O6_16		13
#define OPCODE_O6_32		14
#define OPCODE_O7_8			15
#define OPCODE_O7_16		16
#define OPCODE_O7_32		17
#define OPCODE_C_8			18
#define OPCODE_C_16			19
#define OPCODE_GF			20
#define OPCODE_GT			21
#define OPCODE_R			22
#define OPCODE_EN_8			23
#define OPCODE_EN_16		24
#define OPCODE_U_8			25
#define OPCODE_U_16			26
#define OPCODE_L1			27
#define OPCODE_L2_8			28
#define OPCODE_L2_16		29
#define OPCODE_L3_8			30
#define OPCODE_L3_16		31
#define OPCODE_I1			32
#define OPCODE_I2_8			33
#define OPCODE_I2_16		34
#define OPCODE_I2_32		35
#define OPCODE_SW			36
#define OPCODE_AA			37
#define OPCODE_NOP			38
#define OPCODE_RN			39
#define OPCODE_I3			40
#define OPCODE_I4_8			41
#define OPCODE_I4_16		42
#define OPCODE_I4_32		43
#define OPCODE_A1_EXT		44
#define OPCODE_A2_EXT		45
#define OPCODE_RA			46
#define OPCODE_ST			47

/*******************************************************************************\
 * Classes
\*******************************************************************************/

typedef struct _EwTempData{
	EwU8*			pbyStack;
	EwU32			iStackDepth;
	EwU32			iStackSize;
	

	union {
		EwInt		m_iData;
		EwFloat		m_fData;
		EwDouble	m_dData;
	}				uData;

	EwU32			parameter1;
	EwU32			parameter2;
	EwU32			parameter3;
	EwU32			parameter4;

	EwS32			base_type_id;
	EwU32			element_type_id;
	
	EwU32			i;
	EwInt			temp;
	EwChar*			str;

	#if CONFIG_FEATURE_MIXED == 1
	EwU8			mixed;
	#endif

	#if CONFIG_FEATURE_SKIP == 1
	EwS32			iSkipDepth;				
	
	EwS32			iCurrentElementDepth;
	#endif

}EwBuffers;



#define MAX_SIGNED (0xFFFFFFFE)

typedef struct _EwBytecodeFunctionDecoder{
	EwBuiltinCodecFactoryHandler pBuiltinCodecFactory;
	EwDecoderHandler hDecoderHandler;

	EwDecoderPayloadListener *pPayloadListener;
	EwPBD				*pPBD;
	EwBitstream			*pBitstream;
	EwSimpleFactory		*pOpcodeFactory;
	EwSimpleFactory		*pStateFactory;

	EwU8*				pbyContext;
	EwU8				byMode;
	EwU32				iCounter;

	//
	EwU8				status;
	jmp_buf				mark;
	
	EwOpcode			op;

	void*				elCodecInstance;
	void*				data;
	EwInt				nativeID;
	EwBuffers			buffers;
} EwBytecodeFunctionDecoder;

void executeState(EwBytecodeFunctionDecoder* pBFDecoder);
void executeBuiltinOpcode(EwBytecodeFunctionDecoder* pBFDecoder, EwU32 opc);
void execute_function_id(EwBytecodeFunctionDecoder* pBFDecoder, EwU32 function_id);
void execute_type_id(EwBytecodeFunctionDecoder* pBFDecoder, EwU32 type_id);
void executeOpcode(EwBytecodeFunctionDecoder* pBFDecoder);
void execute_attr_type_id(EwBytecodeFunctionDecoder* pBFD, EwU32 type_id);
void executeStrCodec(EwBytecodeFunctionDecoder* pBFD);

char *executeUTF8(EwBytecodeFunctionDecoder* pBFDecoder);

void executeDefaultCodecFict(EwBytecodeFunctionDecoder* pBFD);
void executeDefaultCodec(EwBytecodeFunctionDecoder* pBFD);

#endif




