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


#ifndef _EWPBDH
#define _EWPBDH

#define PBD_VERSION_OFFSET						 		0
#define PBD_ELEMENT_NAME_OFFSET_SIZE			 		1
#define PBD_ATTRIBUTE_NAME_OFFSET_SIZE			 		2
#define PBD_TYPE_NAME_OFFSET_SIZE				 		3
#define PBD_CONSTANT_DATA_OFFSET_SIZE			 		4
#define PBD_NUMBER_OF_NAMESPACE					 		5
#define PBD_TYPE_ID_SIZE						 		6
#define PBD_FUNCTION_ID_SIZE					 		7
#define	PBD_NAMESPACE_NAME_OFFSET_SIZE					8

#define PBD_NUMBER_OF_SCHEMAS							9
#define PBD_NUMBER_OF_GLOBAL_ELEMENTS					10

#define PBD_ELEMENT_NAME_TABLE_OFFSET					12
#define PBD_ATTRIBUTE_NAME_TABLE_OFFSET					16
#define PBD_TYPE_NAME_TABLE_OFFSET						20
#define PBD_NAMESPACE_NAME_TABLE_OFFSET					24
#define PBD_CONSTANT_DATA_TABLE_OFFSET					28
#define PBD_BYTECODE_FUNCTION_TABLE_OFFSET				32
#define PBD_TYPE_FUNCTION_TABLE_OFFSET					36
#define PBD_TYPE_NUMBER_OF_SUBTYPE_TABLE_OFFSET			40
#define PBD_TYPE_TYPE_NAME_OFFSET_TABLE_OFFSET			44
#define PBD_NAMESPACE_NAMESPACE_NAME_OFFSET_TABLE_OFFSET	48
#define PBD_SCHEMA_NAME_TABLE_OFFSET                    52
#define PBD_GLOBAL_ELEMENTS_TABLE_OFFSET                56
#define PBD_ANONYMOUS_TYPE_TABLE_OFFSET                60


/* Primitives codecs */
#define CODEC_UTF8					1
#define CODEC_INT32 				2
#define CODEC_DOUBLE				3
#define CODEC_FLOAT					4
#define CODEC_BOOLEAN				5
#define CODEC_QNAME					6
#define CODEC_INT_SIGN_VLC5			7
#define CODEC_UTF8_FICTIONAL		90
#define CODEC_QNAME_FICTIONAL		91
/* DVB Codecs */ 
#define CODEC_DVB_CONTROLLED_TERM	40
#define CODEC_DVB_DATETIME		    41
#define CODEC_DVB_DURATION		    42
#define CODEC_DVB_LOCATOR		    43

/* OPCODES */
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


#endif
