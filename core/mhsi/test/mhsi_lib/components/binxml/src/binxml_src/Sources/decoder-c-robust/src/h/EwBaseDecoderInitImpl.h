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



/** Contains the description of the DecoderInit part common for most decoder init.
 It allows codecfactory/forwardcompatibility configuration
 * @file   EwBaseDecoderInitImpl.h
 *******************************************************************************/
#ifndef EWBASEDECODERINITIMPL_H
#define EWBASEDECODERINITIMPL_H
/*******************************************************************************
 * Includes
 *******************************************************************************/

 /*******************************************************************************
 * Defines
 *******************************************************************************/
#define MPEG7			0x0000
#define DVB				0x0080
#define BinXML_NoZlib	0x3800
#define BinXML_Zlib		0x3801
#define BinXML_NoZlib4	0x3802
#define BinXML_Zlib4	0x3803

typedef struct _EwTypeCodec{
	EwChar*		szURI;
	EwInt		iNbType;
	EwChar**	szTypeIdentificationCode;
}EwTypeCodec;

typedef struct _EwSchemaDescription{
	EwChar*		szURI;
	EwChar*		szLocationHint;
	EwInt		iNbTypeCodec;
	EwTypeCodec* codecs;
}EwSchemaDescription;

typedef struct _EwDecoderInit{
	EwInt		iSystemsProfileLevelIndication;
	EwInt		iUnitSizeCode;

	EwInt		iNbSchemas;
	EwSchemaDescription* schemas;

	EwInt		iInitialDescription_Length;
}EwDecoderInit;

#endif

