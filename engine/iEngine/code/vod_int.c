/*****************************************************************************
*  Copyright (c) 2002-2003 : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iEngine
*  Task/Module Name    : Vod
*  File Name           : vod_int.c
*  Author              : Steve Coul
*  Originated          : Steve Coul
*
*  Description         : Private Messaging Internals for the API->VOD bridge.
*                      :
*  Note				   : The naming convention used for parameters on the
*						 iEng_xxx calls here do not meet the NDS coding
*						 standards, but has been agreed with DVA.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   amits  $$Date:   Jul 17 2007 20:09:04  $
*
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apitype.h"
#include "api_cmm.h"
#include "apievent.h"
#include "apisvm.h"

#include "n3t309.h"
#include "itv_ivg.h"

#include "ucos.h"

#include "coretask.h"

#include "iengtask.h"

#include "api_vod.h"
#include "vod_int.h"
#include "vod_ieng.h"
#include "vod_vod.h"

#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apitype.h"
#include "appmgr.h"
#include "api_util.h"

/* ***************************************************************************

  CONSTANTS

*************************************************************************** */

/**
 * Maximum size of an error string (excluding teminator)
 */
#define MAX_ERROR_STRING	(255)

/* Messages used for the call by proxy behaviour between APIVOD_xx and VOD_xx */

#define	EV_VOD_CALL_STARTSESSION		(EV_VOD_BASE + 0x0001)
#define	EV_VOD_CALL_ENDSESSION			(EV_VOD_BASE + 0x0002)
#define	EV_VOD_CALL_GETSTREAMSTATE		(EV_VOD_BASE + 0x0003)
#define	EV_VOD_CALL_STREAMPAUSE			(EV_VOD_BASE + 0x0004)
#define	EV_VOD_CALL_STREAMRESUME		(EV_VOD_BASE + 0x0005)
#define	EV_VOD_CALL_STREAMPLAY			(EV_VOD_BASE + 0x0006)
#define	EV_VOD_CALL_STREAMJUMP			(EV_VOD_BASE + 0x0007)

/**
 * value returned by hexDigit() routine if the given character is illegal.
 */
#define	INVALID_HEX_DIGIT		((UBYTE)-1)

#define REGISTER_NIT_LEN	(37)
#define UNREGISTER_NIT_LEN	(12)

/* ***************************************************************************

  TYPEDEFS

*************************************************************************** */

typedef struct pl_vod_call_startsession
{
	UBYTE* session_parameters;
} PL_VOD_CALL_STARTSESSION;

typedef struct pl_void_call_endsession
{
	UBYTE reason;
} PL_VOD_CALL_ENDSESSION;

typedef struct pl_vod_call_getstreamstate
{
	BOOLEAN valid;
	UBYTE mode;
	ULONG position;
	SHORT speed_numerator;
	USHORT speed_denominator;
} PL_VOD_CALL_GETSTREAMSTATE;

typedef struct pl_vod_call_streampause
{
	ULONG position;
} PL_VOD_CALL_STREAMPAUSE;

typedef struct pl_vod_call_streamresume
{
	ULONG position;
	SHORT speed_numerator;
	USHORT speed_denominator;
} PL_VOD_CALL_STREAMRESUME;

typedef struct pl_vod_call_streamplay
{
	ULONG position_start;
	ULONG position_end;
	SHORT speed_numerator;
	USHORT speed_denominator;
} PL_VOD_CALL_STREAMPLAY;

typedef struct pl_vod_call_streamjump
{
	ULONG position_pause;
	ULONG position_start;
	SHORT speed_numerator;
	USHORT speed_denominator;
} PL_VOD_CALL_STREAMJUMP;

/* ***************************************************************************

  File Data

*************************************************************************** */

/**
 * Buffer used for passing internal error strings to the app.
 */
static UBYTE f_internal_error_string[MAX_ERROR_STRING+1];

/**
 * Buffer used for passing session error strings to the app.
 */
static UBYTE f_session_error_string[MAX_ERROR_STRING+1];

/**
 * Buffer used for passing stream error strings to the app.
 */
static UBYTE f_stream_error_string[MAX_ERROR_STRING+1];

/**
 * DVB triplet storage valid after session created, and passed back to app.
 */
static USHORT f_dvb_network = 0;
static USHORT f_dvb_transport = 0;
static USHORT f_dvb_service = 0;

/**
 * Storage for values passed up via SetupForDummyNIT(), used by the routine
 * FinishAndRegisterNIT() to create a dummy-NIT section for the Core, and
 * to fill in the f_dvb_xxx fields defined above for a valid DVB tuning triplet.
 */
static ULONG f_stored_symbolrate = 0;
static UBYTE f_stored_innerFEC = 0;
static UBYTE f_stored_outerFEC = 0;
static USHORT f_stored_networkid = 0;
static USHORT f_stored_original_network_id = 0;
static USHORT f_stored_transport = 0;

/**
 * Pseudo version number for the built dummy nit.
 */
static UBYTE f_nit_version = 0;

/* ***************************************************************************

  Forward References (Yuck)

*************************************************************************** */

static STATUS PostEventToApp(ULONG event, void *payload, ULONG sizePayload);

/****************************************************************************
 *
 *  Function Name : hexDigit
 *  Description   : Convert an ascii character to equivilant hex digit value.
 *
 *  Arguments     : c			character to convert.
 *
 *  Returns       : numeric value of INVALID_HEX_DIGIT constant for an illegal
 *					character.
 *
 ******************************************************************************/

static UBYTE hexDigit(UBYTE c)
{
	UBYTE rc;
	switch(c)
	{
	case '0':
		rc = 0;
		break;
	case '1':
		rc = 1;
		break;
	case '2':
		rc = 2;
		break;
	case '3':
		rc = 3;
		break;
	case '4':
		rc = 4;
		break;
	case '5':
		rc = 5;
		break;
	case '6':
		rc = 6;
		break;
	case '7':
		rc = 7;
		break;
	case '8':
		rc = 8;
		break;
	case '9':
		rc = 9;
		break;
	case 'a':
	case 'A':
		rc = 10;
		break;
	case 'b':
	case 'B':
		rc = 11;
		break;
	case 'c':
	case 'C':
		rc = 12;
		break;
	case 'd':
	case 'D':
		rc = 13;
		break;
	case 'e':
	case 'E':
		rc = 14;
		break;
	case 'f':
	case 'F':
		rc = 15;
		break;
	default:
		rc = INVALID_HEX_DIGIT;
		break;
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : hexstringdecode7
 *  Description   : Private routine to decode 7 hex digits from a string.
 *
 *  Arguments     : pStr		Pointer to string, pointer incremented on
 *								return by 7 digits unless EOL terminator
 *								reached.
 *					result		Pointer to return store.
 *
 *  Returns       : OK			Parsed
 *					ERROR		Illegal character detected, or not enough bytes
 *								remaining in string.
 *
 ******************************************************************************/

static STATUS hexstringdecode7(UBYTE **pStr, ULONG *result)
{
	STATUS rc = ERROR;
	ULONG v = 0;
	UBYTE hd;
	UBYTE *str = *pStr;
	ULONG i;

	if ((str!=NULL)&&(result!=NULL))
	{
		rc = OK;	/* assume it'll work */
		for (i=0; i<7; i++)
		{
			if (str[0]=='\0')
			{
				rc = ERROR;
				break;
			}
			v = v<<4;
			hd=hexDigit(str[0]);
			if (hd == INVALID_HEX_DIGIT)
			{
				rc = ERROR;
				break;
			}
			v = v | hd;
			str++;
		}
		*pStr = str;
		*result = v;
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : hexstringdecode4
 *  Description   : Private routine to decode 4 hex digits from a string.
 *
 *  Arguments     : pStr		Pointer to string, pointer incremented on
 *								return by 4 digits unless EOL terminator
 *								reached.
 *					result		Pointer to return store.
 *
 *  Returns       : OK			Parsed
 *					ERROR		Illegal character detected, or not enough bytes
 *								remaining in string.
 *
 ******************************************************************************/

static STATUS hexstringdecode4(UBYTE **pStr, USHORT *result)
{
	STATUS rc = ERROR;
	USHORT v = 0;
	UBYTE hd;
	UBYTE *str = *pStr;
	ULONG i;

	if ((str!=NULL)&&(result!=NULL))
	{
		rc = OK;	/* assume it'll work */
		for (i=0; i<4; i++)
		{
			if (str[0]=='\0')
			{
				rc = ERROR;
				break;
			}
			v = v<<4;
			hd=hexDigit(str[0]);
			if (hd == INVALID_HEX_DIGIT)
			{
				rc = ERROR;
				break;
			}
			v = v | hd;
			str++;
		}
		*pStr = str;
		*result = v;
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : hexstringdecode1
 *  Description   : Private routine to decode 1 hex digit from a string.
 *
 *  Arguments     : pStr		Pointer to string, pointer incremented on
 *								return by 1 digit unless EOL terminator
 *								reached.
 *					result		Pointer to return store.
 *
 *  Returns       : OK			Parsed
 *					ERROR		Illegal character detected, or not enough bytes
 *								remaining in string.
 *
 ******************************************************************************/

static STATUS hexstringdecode1(UBYTE **pStr, UBYTE *result)
{
	STATUS rc = ERROR;
	UBYTE v = 0;
	UBYTE *str = *pStr;

	if ((str!=NULL)&&(result!=NULL))
	{
		rc = OK;	/* assume it'll work */
		if (str[0]=='\0')
		{
			rc = ERROR;
		} else {
			v = hexDigit(str[0]);
			if (v==INVALID_HEX_DIGIT)
			{
				rc = ERROR;
			}
			str++;
		}
		*pStr = str;
		*result = v;
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : SetupForDummyNIT
 *  Description   : Private routine to store decoded tuning parameter string
 *					which together with an MPEG triplet returned later from
 *					the VOD server, can be used to build a dummy NIT for
 *					Core, and a DVB tuning triplet for the app.
 *
 *  Arguments	  :	symbolrate			28 bit symbol rate.
 *					innerFEC			4 bit inner FEC scheme.
 *					outerFEC			4 bit outer FEC scheme.
 *					networkid			16 bit network_id.
 *					original_network_id	16 bit original_network_id.
 *					transport			16 bit transport_stream_id.
 *
 *  Returns       : Nothing.
 *
 ******************************************************************************/

static void SetupForDummyNIT(ULONG symbolrate, UBYTE innerFEC, UBYTE outerFEC,
							 USHORT networkid, USHORT original_network_id,
							 USHORT transport)
{
	f_stored_symbolrate = symbolrate;
	f_stored_innerFEC = innerFEC;
	f_stored_outerFEC = outerFEC;
	f_stored_networkid = networkid;
	f_stored_original_network_id = original_network_id;
	f_stored_transport = transport;
}


/****************************************************************************
 *
 *  Function Name : addBits
 *  Description   : Private function to append bits to a stream, used for
 *					building a NIT section.
 *
 *					The specified number of bits from a given a value are
 *					appended MSB first to a buffer, with byte and bit index
 *					values supplied and updated.
 *
 *					It is assumed that the buffer was cleared before starting
 *					to add bits, therefore it is only necessary for this routine
 *					to write "1"'s.
 *
 *  Arguments     : buffer			Base address of buffer
 *					p_bit_index		Pointer to storage for current bit offset
 *					p_byte_index	Pointer to storage for current byte offset
 *					nbits			Number of significant bits to append
 *					value			Data value
 *
 *  Returns       : nothing.
 *
 ******************************************************************************/

static void addBits(UBYTE *buffer, UBYTE *p_bit_index, UBYTE *p_byte_index,
					UBYTE nbits, ULONG value )
{
	ULONG src_msk = ((ULONG)1 << (nbits-1));
	ULONG i;

	for (i=0; i<nbits; i++)
	{
		if (value&src_msk)
		{
			buffer[ p_byte_index[0] ] |= (1<<p_bit_index[0]);
		}
		src_msk>>=1;
		if (p_bit_index[0] == 0)
		{
			p_bit_index[0] = 7;
			p_byte_index[0]++;
		} else {
			p_bit_index[0]--;
		}
	}
}

/****************************************************************************
 *
 *  Function Name : FinishAndRegisterNIT
 *  Description   : Called in response to the VOD server providing us with
 *					cable MPEG tuning parameters. Used in conjunction with
 *					the information previously passed in via SetupForDummyNIT()
 *					to build a NIT table for Core, and create the DVB tuning
 *					triplet needed for the application.
 *
 *  Arguments     : qamMode, frequency, programNumber	MPEG tune triplet.
 *
 *  Returns       : OK	on success, otherwise ERROR.
 *
 ******************************************************************************/

static STATUS FinishAndRegisterNIT(UBYTE qamMode, ULONG frequency,
								   USHORT programNumber)
{
	STATUS rc = ERROR;

	/* Okay, we have :-
			f_stored_symbol_rate
			f_stored_innerFEC
			f_stored_outerFEC
			f_stored_networkid
			f_stored_original_network_id
			f_stored_transport

			qamMode
			frequency
			programNumber

		Which together should be all the information we need to build a NIT
		section for Core, and to fill in the

				f_dvb_network	f_dvb_transport		f_dvb_service

		file globals above, with a suitable DVB triplet for tuning to the
		supplied service.


		Each time we register a NIT section with Core we must increment the
		version field so that it is accepted, the global f_nit_version is
		used for that purpose.

		Core API for adding a NIT section is described in STA-9093
	*/

	/* bump NIT version */
	f_nit_version++;

	/* build and register NIT

		NIT Table

			table_id								 8 bits
			section_syntax_indicator				 1 bit			must be 1
			reserved								 1 bit
			reserved								 2 bits
			section_length							12 bits			byte length of data after this field
			network_id								16 bits
			reserved								 2 bits
			version_number							 5 bits
			current_next_indicator					 1 bit			1? valid
			section_number							 8 bits			0x00	first section
			last_section_number						 8 bits			0x00	last section (Ie this table is singular)
			reserved								 4 bits
			network_descriptors_length				12 bits			0x000	we have no descriptors
				0..n descriptors()
			reserved								 4 bits
			transport_stream_loop_len				12 bits			byte size after this field until CRC32
				for 0..n
					transport_stream_id				16 bits
					original_network_id				16 bits
					reserved						 4 bits
					transport_descriptors_length	12 bits			we have 1 descriptor, this is 0x0B
						for 0..n
							descriptor()							a single cable delivery descriptor
			CRC32									32 bits


		******
		CQ21249 SK - change cable_delivery_system_descriptor (0x44)
					to private_cable_delivery_system_descriptor (0xE7)
					and add descriptor_subtag
		******

		Cable Delivery Descriptor

			descriptor_tag		 8 bits		0xE7
			descriptor_length	 8 bits		byte length after this field ( 0x0B )
			frequency			32 bits
			reserved			12 bits
			FEC_outer			 4 bits
			modulation			 8 bits
			symbol_rate		    28 bits
			FEC_inner			 4 bits
			descriptor_subtag	16 bits		0xFFFF
							------
							   120 bits	(15 bytes)

        All reserved bits shall be set to 1

		Unrolling all this into a table which just describes 1 cable delivery lookup

		1	table_id								 8 bits			0x41 NIT_other
		2	section_syntax_indicator				 1 bit			0x1
		3	reserved								 1 bit			0x1
		4	reserved								 2 bits			0x3
		5	section_length							12 bits			0x20
		6	network_id								16 bits			f_stored_network_id
		7	reserved								 2 bits			0x3
		8	version_number							 5 bits			f_nit_version & 0x1F
		9	current_next_indicator					 1 bit			0x1
		10	section_number							 8 bits			0x00
		11	last_section_number						 8 bits			0x00
		12	reserved								 4 bits			0xF
		13	network_descriptors_length				12 bits			0x000
		14	reserved								 4 bits			0xF
		15	transport_stream_loop_len				12 bits			0x13
		16			transport_stream_id				16 bits			f_stored_transport
		17			original_network_id				16 bits			f_stored_original_network_id
		18			reserved						 4 bits			0xF
		19			transport_descriptors_length	12 bits			0x0D
		20				descriptor_tag				 8 bits			0xE7
		21				descriptor_length			 8 bits			0x0B
		22				frequency					32 bits			frequency
		23				reserved					12 bits			0xFFF
		24				FEC_outer					 4 bits			f_stored_outerFEC
		25				modulation					 8 bits			qamMode
		26				symbol_rate					28 bits			f_stored_symbol_rate
		27				FEC_inner					 4 bits			f_stored_innerFEC
		28				descriptor_subtag			16 bits			0xFFFF
		29	CRC32									32 bits			0x00000000 core won't use
												------------
												   296 bits (37 bytes)
	*/
	{		/* -- NIT builder -- */
		UBYTE nit[REGISTER_NIT_LEN];
		UBYTE bitindex = 7;
		UBYTE byteindex = 0;

		memset(nit,0,REGISTER_NIT_LEN);
		addBits(nit, &bitindex, &byteindex,  8, 0x00000041);					/*  1 */
		addBits(nit, &bitindex, &byteindex,  1, 0x00000001);					/*  2 */
		addBits(nit, &bitindex, &byteindex,  1, 0x00000001);					/*	3 */
		addBits(nit, &bitindex, &byteindex,  2, 0x00000003);					/*	4 */
		addBits(nit, &bitindex, &byteindex, 12, 0x00000020);					/*	5 */
		addBits(nit, &bitindex, &byteindex, 16, f_stored_networkid);			/*	6 */
		addBits(nit, &bitindex, &byteindex,  2, 0x00000003 );					/*	7 */
		addBits(nit, &bitindex, &byteindex,  5, (ULONG)f_nit_version & 0x1F);			/*	8 */
		addBits(nit, &bitindex, &byteindex,  1, 0x00000001);					/*	9 */
		addBits(nit, &bitindex, &byteindex,  8, 0x00000000);					/* 10 */
		addBits(nit, &bitindex, &byteindex,  8, 0x00000000);					/* 11 */
		addBits(nit, &bitindex, &byteindex,  4, 0x0000000F);					/* 12 */
		addBits(nit, &bitindex, &byteindex, 12, 0x00000000);					/* 13 */
		addBits(nit, &bitindex, &byteindex,  4, 0x0000000F);					/* 14 */
		addBits(nit, &bitindex, &byteindex, 12, 0x00000013);					/* 15 */
		addBits(nit, &bitindex, &byteindex, 16, f_stored_transport);			/* 16 */
		addBits(nit, &bitindex, &byteindex, 16, f_stored_original_network_id);	/* 17 */
		addBits(nit, &bitindex, &byteindex,  4, 0x0000000F);					/* 18 */
		addBits(nit, &bitindex, &byteindex, 12, 0x0000000D);					/* 19 */
		addBits(nit, &bitindex, &byteindex,  8, 0x000000E7);					/* 20 */
		addBits(nit, &bitindex, &byteindex,  8, 0x0000000B);					/* 21 */
		addBits(nit, &bitindex, &byteindex, 32, frequency);						/* 22 */
		addBits(nit, &bitindex, &byteindex, 12, 0x00000FFF);					/* 23 */
		addBits(nit, &bitindex, &byteindex,  4, f_stored_outerFEC);				/* 24 */
		addBits(nit, &bitindex, &byteindex,  8, qamMode);						/* 25 */
		addBits(nit, &bitindex, &byteindex, 28, f_stored_symbolrate);			/* 26 */
		addBits(nit, &bitindex, &byteindex,  4, f_stored_innerFEC);				/* 27 */
		addBits(nit, &bitindex, &byteindex, 16, 0x0000FFFF);					/* 28 */
		addBits(nit, &bitindex, &byteindex, 32, 0x00000000);					/* 29 */

#ifdef OUTPUT_DEBUG_INFO
        {
            int i;
            DEBUG_OutputDebugString("Calling APIRegisterSupplementarySection()");
            for (i=0; i<REGISTER_NIT_LEN; i++)
            {
                if (i%8==0)
                {
                    DEBUG_OutputDebugString("\n");
                }
                DEBUG_OutputDebugString("%02x, ",nit[i]);
            }
        }
#endif /* OUTPUT_DEBUG_INFO */

        rc = APIRegisterSupplementarySection(nit);
	}


	/* fill in DVB tuning data */

	if (rc == OK)
	{
		f_dvb_network = f_stored_original_network_id;
		f_dvb_transport = f_stored_transport;
		f_dvb_service = programNumber;
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : UnregisterNIT
 *  Description   : Unregister NIT-O section when we receive a SessionEnded
 *					message from the VOD Engine
 *
 *  Arguments     : None
 *
 *  Returns       : OK	on success, otherwise ERROR.
 *
 ******************************************************************************/

static STATUS UnregisterNIT( void )
{
	STATUS rc = ERROR;

	/*
	CQ19371 states:
	The API specifies that Core will remove a section from the database when
	its tid extensions match but has a NULL body,
	i.e. a section length of 9

	The NULL section must contain all information upto and including the last
	table_id_extension for that type of table, and the section length must reflect
	this length + the CRC length.
	(Core can live without the CRC length when removing sections if not adding 4 it
	makes life easier),

	So for the tables we use...

		NIT
		tableid					checked
		section length (9)		checked
		network id				checked (last field before optional CRC data)
		CRC						not required, but must be present in the section length


	NIT Table

		1	table_id								 8 bits			0x41 NIT_other
		2	section_syntax_indicator				 1 bit			0x1
		3	reserved								 1 bit			0x1
		4	reserved								 2 bits			0x3
		5	section_length							12 bits			0x9
		6	network_id								16 bits			f_stored_network_id
		7	reserved								 2 bits			0x3
		8	version_number							 5 bits			f_nit_version & 0x1F
		9	current_next_indicator					 1 bit			0x1
		10	section_number							 8 bits			0x00
		11	last_section_number						 8 bits			0x00
		12	CRC32									32 bits			0x00000000 core won't use
												------------
												    96 bits (12 bytes)
	*/
	{		/* -- NIT builder -- */
		UBYTE nit[UNREGISTER_NIT_LEN];
		UBYTE bitindex = 7;
		UBYTE byteindex = 0;

		memset(nit,0,UNREGISTER_NIT_LEN);
		addBits(nit, &bitindex, &byteindex,  8, 0x00000041);					/*  1 */
		addBits(nit, &bitindex, &byteindex,  1, 0x00000001);					/*  2 */
		addBits(nit, &bitindex, &byteindex,  1, 0x00000001);					/*	3 */
		addBits(nit, &bitindex, &byteindex,  2, 0x00000003);					/*	4 */
		addBits(nit, &bitindex, &byteindex, 12, 0x00000009);					/*	5 */
		addBits(nit, &bitindex, &byteindex, 16, f_stored_networkid);			/*	6 */
		addBits(nit, &bitindex, &byteindex,  2, 0x00000003 );					/*	7 */
		addBits(nit, &bitindex, &byteindex,  5, (ULONG)f_nit_version & 0x1F);			/*	8 */
		addBits(nit, &bitindex, &byteindex,  1, 0x00000001);					/*	9 */
		addBits(nit, &bitindex, &byteindex,  8, 0x00000000);					/* 10 */
		addBits(nit, &bitindex, &byteindex,  8, 0x00000000);					/* 11 */
		addBits(nit, &bitindex, &byteindex, 32, 0x00000000);					/* 12 */

#ifdef OUTPUT_DEBUG_INFO
        {
            int i;
            DEBUG_OutputDebugString("Calling APIRegisterSupplementarySection()");
            for (i=0; i<UNREGISTER_NIT_LEN; i++)
            {
                if (i%8==0)
                {
                    DEBUG_OutputDebugString("\n");
                }
                DEBUG_OutputDebugString("%02x, ",nit[i]);
            }
        }
#endif /* OUTPUT_DEBUG_INFO */

        rc = APIRegisterSupplementarySection(nit);
	}

	return rc;
}

/****************************************************************************
 *
 *  Function Name : SendVodInternalError
 *  Description   : Copies string to internal buffer and sends the appropriate
 *					error event back to the application task.
 *
 *  Arguments     : code				16bit error code to send.
 *					who_failed			Text to send with error (NULL is valid)
 *
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *
 ******************************************************************************/

static STATUS SendVodInternalError(VOD_STATUS code, UBYTE *who_failed)
{
	PL_VOD_ON_INTERNAL_ERROR payload;
	f_internal_error_string[0] = '\0';
	if (who_failed != NULL)
	{
		if (strlen((char*)who_failed) > MAX_ERROR_STRING)
		{
			strncpy((char*)f_internal_error_string, (char*)who_failed, MAX_ERROR_STRING);
			f_internal_error_string[MAX_ERROR_STRING] = '\0';
		} else {
			strcpy((char*)f_internal_error_string, (char*)who_failed);
		}
	}
	payload.code = code;
	payload.string = f_internal_error_string;
	return PostEventToApp(EV_VOD_ON_INTERNAL_ERROR, &payload, sizeof(payload));
}

/****************************************************************************
 *
 *  Function Name : SendVodSessionError
 *  Description   : Copies string to internal buffer and sends the appropriate
 *					error event back to the application task.
 *
 *  Arguments     : error_code			16bit error code to send.
 *					string				Text to send with error (NULL is valid)
 *
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *
 ******************************************************************************/

static STATUS SendVodSessionError(USHORT error_code, UBYTE *string)
{
	PL_VOD_ON_SESSION_ERROR	payload;
	f_session_error_string[0] = '\0';
	if (string != NULL)
	{
		if (strlen((char*)string) > MAX_ERROR_STRING)
		{
			strncpy((char*)f_session_error_string, (char*)string, MAX_ERROR_STRING);
			f_session_error_string[MAX_ERROR_STRING] = '\0';
		} else {
			strcpy((char*)f_session_error_string, (char*)string);
		}
	}
	payload.code = error_code;
	payload.string = f_session_error_string;
	return PostEventToApp(EV_VOD_ON_SESSION_ERROR, &payload, sizeof(payload));
}

/****************************************************************************
 *
 *  Function Name : SendVodStreamError
 *  Description   : Copies string to internal buffer and sends the appropriate
 *					error event back to the application task.
 *
 *  Arguments     : error_code			16bit error code to send.
 *					string				Text to send with error (NULL is valid)
 *
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *
 ******************************************************************************/

static STATUS SendVodStreamError(USHORT error_code, UBYTE *string)
{
	PL_VOD_ON_SESSION_ERROR	payload;
	f_stream_error_string[0] = '\0';
	if (string != NULL)
	{
		if (strlen((char*)string) > MAX_ERROR_STRING)
		{
			strncpy((char*)f_stream_error_string, (char*)string, MAX_ERROR_STRING);
			f_stream_error_string[MAX_ERROR_STRING] = '\0';
		} else {
			strcpy((char*)f_stream_error_string, (char*)string);
		}
	}
	payload.code = error_code;
	payload.string = f_stream_error_string;
	return PostEventToApp(EV_VOD_ON_STREAM_ERROR, &payload, sizeof(payload));
}

/****************************************************************************
 *
 *  Function Name : PostEventToApp
 *  Description   : Post a message back to the application task.
 *
 *  Arguments     : event			Event Message to Post.
 *					payload			Size of payload for messgae (NULL=no payload)
 *					size_payload	Size of above payload. (0=no payload)
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *
 ******************************************************************************/

static STATUS PostEventToApp(ULONG event, void *payload, ULONG size_payload)
{
	STATUS rc = ERROR;
	if (OSQEasyPost(payload, (UBYTE)size_payload, APP_EV_QUEUE, OSGetTaskID(), APP_TASK, event) == OK)
	{
		rc = OK;
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : iEng_VODSessionCreated
 *  Description   : Called by the DSM-CC VOD support component when a session
 *					is first established.
 *
 *					This routine is called to inform the application that the
 *					on-demand session has been established. The tuning
 *					information for the on-demand stream is passed to the
 *					application.
 *
 *  Arguments     : qamMode, frequency, programNumber	MPEG tune triplet.
 *
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application, or couldn't build
 *								dummy NIT section.
 *
 ******************************************************************************/

STATUS iEng_VODSessionCreated(UBYTE qamMode, ULONG frequency, USHORT programNumber)
{
	STATUS rc = ERROR;
	PL_VOD_ONSESSIONSTART payload;

	rc = FinishAndRegisterNIT(qamMode, frequency, programNumber);
	if (rc == OK)
	{
		payload.original_network_id	= f_dvb_network;
		payload.transport_stream_id	= f_dvb_transport;
		payload.service_id = f_dvb_service;
		rc = PostEventToApp(EV_VOD_ON_SESSION_START, &payload, sizeof(payload));
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : iEng_VODSessionClosed
 *  Description   : Called by the DSM-CC VOD support component when a session
 *					is closed either by request, or from the component itself.
 *
 *					This routine is called to inform the application that the
 *					current on-demand session has been closed and cannot be
 *					interacted with further.
 *
 *  Arguments     : None.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *
 ******************************************************************************/

STATUS iEng_VODSessionClosed(void)
{
	UnregisterNIT();
	return PostEventToApp(EV_VOD_ON_SESSION_END, NULL, 0);
}

/****************************************************************************
 *
 *  Function Name : iEng_VODSessionError
 *  Description   : Called by the DSM-CC VOD support component when a session
 *					error has occured.
 *
 *					This routine is called to inform the application that a
 *					session request failed.
 *
 *  Arguments     : errorCode	The status code to be returned.
 *					string		A NULL terminated string containing a description
 *								of the error in the current STB language. The
 *								maximum length of this string is 255 bytes. The
 *								string is copied in the execution of this function,
 *								so any caller resources can be released when the
 *								function returns.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *
 ******************************************************************************/

STATUS iEng_VODSessionError(USHORT errorCode, UBYTE *string)
{
	return SendVodSessionError(errorCode, string);
}

/****************************************************************************
 *
 *  Function Name : iEng_VODGetCASystemID
 *  Description   : Called by the VOD Engine component before a session is
 *					created to obtain the CA System ID for the STB.
 *					The call is synchronous.
 *
 *  Arguments     : casId	Pointer to a 5 byte buffer which will be filled.
 *							with a NULL terminated string representing the hexadecimal
 *							encoding of the CA System ID.
 *							The value will be placed at the beginning of the buffer.
 *  Returns       : OK		Application has fill the buffer with the requested data.
 *					ERROR	Problem acquiring CA System ID.
 *
 ******************************************************************************/
STATUS iEng_VODGetCASystemID(UBYTE* casId)
{
	int ivgStatus = IVG_STATUS_ACTION_FAILED;
	int ivgLength = 2;
	char ivgData[3];

	if (casId != NULL)
	{
        char appId[APP_ID_DESCRIPTOR_LEN];

        /* Use the default application ID as we have no application URL */
        APPMGRGetAppId((UBYTE *)appId, NULL);

		ivgStatus = IVG_GETUSERPROFILE (appId, NULL, IVG_PROPERTY_CAS_ID, &ivgLength, (unsigned char *)ivgData);

#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString("iVG_GetUserProfile(IVG_PROPERTY_CAS_ID, %02X%02X)=%d\n",
								ivgData[0], ivgData[1], ivgStatus);
#endif

		if (ivgStatus == IVG_STATUS_OK)
		{
			sprintf((char *)casId, "%02X%02X", ivgData[0], ivgData[1]);
		}
	}
	return ((ivgStatus == IVG_STATUS_OK) ? OK : ERROR);
}

/****************************************************************************
 *
 *  Function Name : iEng_VODStreamError
 *  Description   : Called by the DSM-CC VOD support component when a non-zero
 *					status code is received from the VOD server.
 *
 *					This routine is called to inform the application that a
 *					request failed, or that an error exists with the stream.
 *
 *  Arguments     : errorCode	The status code to be returned.
 *					string		A NULL terminated string containing a description
 *								of the error in the current STB language. The
 *								maximum length of this string is 255 bytes. The
 *								string is copied in the execution of this function,
 *								so any caller resources can be released when the
 *								function returns.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *
 ******************************************************************************/

STATUS iEng_VODStreamError(USHORT errorCode, UBYTE *string)
{
	return SendVodStreamError(errorCode, string);
}

/****************************************************************************
 *
 *  Function Name : iEng_VODStreamSpeedChange
 *  Description   : Called by the DSM-CC VOD support component when the current
 *					stream speed has changed.
 *
 *					This routine is called when a message is received that reports
 *					a different speed to a previous message. This might be due to
 *					a previous request, or a  change in the stream condition
 *					(e.g end of stream).
 *
 *  Arguments     : speedNumerator		The new speed numerator.
 *					speedDenominator	The new speed denominator.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *
 ******************************************************************************/

STATUS iEng_VODStreamSpeedChange(SHORT speedNumerator, USHORT speedDenominator)
{
	PL_VOD_ONSTREAMSPEEDCHANGE payload;
	payload.speed_numerator	= speedNumerator;
	payload.speed_denominator = speedDenominator;
	return PostEventToApp(EV_VOD_ON_STREAM_SPEED_CHANGE, &payload, sizeof(payload));
}

/****************************************************************************
 *
 *  Function Name : iEng_VODStreamPositionChange
 *  Description   : Called by the DSM-CC Vod support component when the current
 *					stream has changed position due to a 'jump'.
 *
 *					This routine is called when a message received reports a new
 *					position to a previous message, which is not due to streaming
 *					at the current speed. This might be due to a previous request.
 *
 *  Arguments     :	position	The new 32bit millisecond position of the stream.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *
 ******************************************************************************/

STATUS iEng_VODStreamPositionChange(ULONG position)
{
	PL_VOD_ONSTREAMPOSITIONCHANGE payload;
	payload.position = position;
	return PostEventToApp(EV_VOD_ON_STREAM_POSITION_CHANGE, &payload, sizeof(payload));
}

/****************************************************************************
 *
 *  Function Name : iEng_VODStreamModeChange
 *  Description   : Called by the DSM-CC VOD support component when the current
 *					stream mode is changed.
 *
 *					This routine is called when the stream has changed state in
 *					the DSM-CC Basic Stream State Machine. This is likely due to
 *					a previous request.
 *
 *  Arguments     :	mode			New state machine mode.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *
 ******************************************************************************/

STATUS iEng_VODStreamModeChange(UBYTE mode)
{
	PL_VOD_ONSTREAMMODECHANGE payload;
	payload.mode = mode;
	return PostEventToApp(EV_VOD_ON_STREAM_MODE_CHANGE, &payload, sizeof(payload));
}

/****************************************************************************
 *
 *  Function Name : StartSession
 *  Description   : Handle the calling of VOD_StartSession() in response to a
 *					message from the APP Task.
 *
 *  Arguments     : msg					Kernel Message Definition.
 *  Modifies      : Nothing.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

static void StartSession(OSMsg *msg)
{
	PL_VOD_CALL_STARTSESSION* pl = (PL_VOD_CALL_STARTSESSION*)msg->msg_pl;
	VOD_STATUS vrc = VOD_StartSession(pl->session_parameters);

	if (pl->session_parameters != NULL)
	{
		IENG_FREE(pl->session_parameters);
	}

	if (vrc != VOD_STATUS_OK)
	{
		SendVodInternalError(vrc, (UBYTE*)"VOD_StartSession");
	}
}

/****************************************************************************
 *
 *  Function Name : EndSession
 *  Description   : Handle the calling of VOD_EndSession() in response to a
 *					message from the APP Task.
 *
 *  Arguments     : msg					Kernel Message Definition.
 *  Modifies      : Nothing.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

static void EndSession(OSMsg *msg)
{
	PL_VOD_CALL_ENDSESSION	*pl = (PL_VOD_CALL_ENDSESSION*)msg->msg_pl;
	VOD_STATUS vrc = VOD_EndSession(pl->reason);
	if (vrc != VOD_STATUS_OK)
	{
		SendVodInternalError(vrc,(UBYTE*)"VOD_EndSession");
	}
}

/****************************************************************************
 *
 *  Function Name : GetStreamState
 *  Description   : Handle the calling of VOD_GetStreamState() in response to a
 *					message from the APP Task.
 *
 *  Arguments     : msg					Kernel Message Definition.
 *  Modifies      : Nothing.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

static void GetStreamState(OSMsg *msg)
{
	PL_VOD_CALL_GETSTREAMSTATE rp;
	VOD_STATUS vrc = VOD_GetStreamState(&(rp.mode), &(rp.position), &(rp.speed_numerator), &(rp.speed_denominator));

	if (vrc == VOD_STATUS_OK)
	{
		rp.valid = TRUE;
	} else {
		rp.valid = FALSE;
	}
	OSSyncResponse(&rp, sizeof(rp), msg->mailbox, OSGetTaskID(), APP_TASK, EV_VOD_CALL_GETSTREAMSTATE, msg->mb_count);
}

/****************************************************************************
 *
 *  Function Name : StreamPause
 *  Description   : Handle the calling of VOD_StreamPause() in response to a
 *					message from the APP Task.
 *
 *  Arguments     : msg					Kernel Message Definition.
 *  Modifies      : Nothing.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

static void StreamPause(OSMsg *msg)
{
	PL_VOD_CALL_STREAMPAUSE * pl = (PL_VOD_CALL_STREAMPAUSE*)msg->msg_pl;
	VOD_STATUS vrc = VOD_StreamPause(pl->position);
	if (vrc != VOD_STATUS_OK)
	{
		SendVodInternalError(vrc,(UBYTE*)"VOD_StreamPause");
	}
}

/****************************************************************************
 *
 *  Function Name : StreamResume
 *  Description   : Handle the calling of VOD_StreamResume() in response to a
 *					message from the APP Task.
 *
 *  Arguments     : msg					Kernel Message Definition.
 *  Modifies      : Nothing.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

static void StreamResume(OSMsg *msg)
{
	PL_VOD_CALL_STREAMRESUME* pl = (PL_VOD_CALL_STREAMRESUME*)msg->msg_pl;
	VOD_STATUS vrc = VOD_StreamResume(pl->position, pl->speed_numerator, pl->speed_denominator);
	if (vrc != VOD_STATUS_OK)
	{
		SendVodInternalError(vrc,(UBYTE*)"VOD_StreamResume");
	}
}

/****************************************************************************
 *
 *  Function Name : StreamPlay
 *  Description   : Handle the calling of VOD_StreamPlay() in response to a
 *					message from the APP Task.
 *
 *  Arguments     : msg					Kernel Message Definition.
 *  Modifies      : Nothing.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

static void StreamPlay(OSMsg *msg)
{
	PL_VOD_CALL_STREAMPLAY* pl = (PL_VOD_CALL_STREAMPLAY*)msg->msg_pl;
	VOD_STATUS vrc = VOD_StreamPlay(pl->position_start, pl->position_end, pl->speed_numerator, pl->speed_denominator);
	if (vrc != VOD_STATUS_OK)
	{
		SendVodInternalError(vrc,(UBYTE*)"VOD_StreamPlay");
	}
}

/****************************************************************************
 *
 *  Function Name : StreamJump
 *  Description   : Handle the calling of VOD_StreamJump() in response to a
 *					message from the APP Task.
 *
 *  Arguments     : msg					Kernel Message Definition.
 *  Modifies      : Nothing.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

static void StreamJump(OSMsg *msg)
{
	PL_VOD_CALL_STREAMJUMP* pl = (PL_VOD_CALL_STREAMJUMP*)msg->msg_pl;
	VOD_STATUS vrc = VOD_StreamJump(pl->position_pause, pl->position_start, pl->speed_numerator, pl->speed_denominator);
	if (vrc != VOD_STATUS_OK)
	{
		SendVodInternalError(vrc,(UBYTE*)"VOD_StreamJump");
	}
}

/****************************************************************************
 *
 *  Function Name : VODBridge_HandleEvent
 *  Description   : This function is called by the iEngine task when received
 *					an EV_VOD_xxx message. The message is decoded and farmed
 *					out to the VOD component.
 *
 *  Arguments     : msg					Kernel Message Definition.
 *  Modifies      : Nothing.
 *
 *  Returns       : OK		Handled Event.
 *					ERROR	Didn't handle event.
 *
 ******************************************************************************/

STATUS VODBridge_HandleEvent(OSMsg *msg)
{
	STATUS rc =	OK;

	switch(msg->msg_ev)
	{
	case EV_VOD_CALL_STARTSESSION:
		StartSession(msg);
		break;
	case EV_VOD_CALL_ENDSESSION:
		EndSession(msg);
		break;
	case EV_VOD_CALL_GETSTREAMSTATE:
		GetStreamState(msg);
		break;
	case EV_VOD_CALL_STREAMPAUSE:
		StreamPause(msg);
		break;
	case EV_VOD_CALL_STREAMRESUME:
		StreamResume(msg);
		break;
	case EV_VOD_CALL_STREAMPLAY:
		StreamPlay(msg);
		break;
	case EV_VOD_CALL_STREAMJUMP:
		StreamJump(msg);
		break;
	default:
		rc = ERROR; break;
	}

	return rc;
}

/****************************************************************************
 *
 *  Function Name : PostEventToIEngine
 *  Description   : Post a message to the iengine.
 *
 *  Arguments     : ev					Event to send to the iEngine.
 *					payload				Payload for the event.
 *					size_payload		Size of the event.
 *  Modifies      : Nothing.
 *  Returns       : STATUS              OK if successful
 *                                      ERROR otherwise.
 *
 ******************************************************************************/

static STATUS PostEventToIEngine( ULONG event, void *payload, ULONG size_payload )
{
	STATUS rc = ERROR;
	if (OSQEasyPost( payload, (UBYTE)size_payload, IENGINE_EV_QUEUE, OSGetTaskID(), IENGINE_TASK, event) == OK)
	{
		rc = OK;
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : SyncEventToIEngine
 *  Description   : Post a sync message to the iengine.
 *
 *  Arguments     : ev					Event to send to the iEngine.
 *					payload				Payload for the event.
 *					size_payload		Size of the event.
 *					return_payload		Where to put the expected sync return payload.
 *					size_return_payload	Size of the expected sync return payload.
 *                                      language id currently in use.
 *  Modifies      : Nothing.
 *  Returns       : STATUS              OK if successful
 *                                      ERROR otherwise.
 *
 ******************************************************************************/

static STATUS SyncEventToIEngine(ULONG ev, void *payload, ULONG size_payload,
								 void *return_payload, ULONG size_return_payload)
{
	STATUS rc = ERROR;
	ULONG ret_ev = 0;

	if (OSQEasyPostSync(payload, (UBYTE)size_payload, IENGINE_EV_QUEUE, OSGetTaskID(), IENGINE_TASK, ev, &ret_ev, return_payload, (UBYTE)size_return_payload) == OK)
	{
		rc = OK;
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : APIVOD_Configure
 *  Description   : Called by the application to set the default parameters
 *                  for network communication.
 *
 *                  This call should be done once, by the STB application,
 *                  and prior to any other VOD work.
 *
 *  Arguments     : node_group_id		NULL terminated string containing the
 *                                      node group ID used by the STB.
 *                  client_id			NULL terminated string containing the
 *                                      unique STB client id - currently SmartCard
 *                                      ID.
 *                  current_language	Three byte array containing the ISO
 *                                      language id currently in use.
 *  Modifies      : Nothing.
 *  Returns       : STATUS              OK if successful
 *                                      ILLEGAL_PARAMETER on bad param.
 *                                      ILLEGAL_FEATURE if VOD is not supported.
 *                                      ERROR otherwise.
 *
 ******************************************************************************/

STATUS APIVOD_Configure(UBYTE *nodeGroupId, UBYTE *clientId, ISO639 *currentLanguage)
{
	VOD_STATUS vrc = VOD_Configure(nodeGroupId, clientId, currentLanguage);
	STATUS rc = ERROR;

	if (vrc!= VOD_STATUS_OK)
	{
		SendVodInternalError(vrc,(UBYTE*)"VOD_Configure");
	}

	switch(vrc)
	{
	case VOD_STATUS_OK:
		rc = OK;
		break;
	case VOD_STATUS_INVALID_PARAMETER:
		rc = ILLEGAL_PARAMETER;
		break;
	case VOD_STATUS_ERROR:
		rc = ERROR;
		break;
	case VOD_STATUS_NOT_SUPPORTED:
		rc = ILLEGAL_FEATURE;
		break;
	case VOD_STATUS_NOT_CONFIGURED:
		rc = ERROR;
		break;
	case VOD_STATUS_NOT_ACTIVE:
		rc = ERROR;
		break;
	default:
		rc = ERROR;
		break;
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : APIVOD_StartSession
 *  Description   : Called by the application to request setup of a VOD session.
 *
 *                  The asynchronous result of this call will be one of the
 *                  known EV_VOD_xxx events.
 *
 *  Arguments     : session_parameters	A NULL terminated string of configuration
 *								        parameters (meaning to be defined). Where
 *								        each parameter is seperated by a '#'
 *                                      character.
 *  Modifies      : Nothing.
 *  Returns       : STATUS              OK if request posted to VOD (iEngine)
 *                                      ERROR otherwise.
 *
 ******************************************************************************/

STATUS APIVOD_StartSession(UBYTE *session_parameters)
{
	PL_VOD_CALL_STARTSESSION payload;
	STATUS rc = ERROR;

	if (session_parameters == NULL)
	{
		payload.session_parameters = NULL;
		rc = OK;
	} else {
		/* If I managed to send this event to iEngine for calling VOD_StartSession,
		   then iEngine will release this buffer - if I can't post to iEngine I'll
		   release it before returning from here */
		payload.session_parameters = IENG_MALLOC(strlen((char*)session_parameters)+1);
		if (payload.session_parameters != NULL)
		{
			strcpy((char*)(payload.session_parameters), (char*)session_parameters);
			rc = OK;
		}
	}

	if (rc == OK)
	{
		rc = PostEventToIEngine(EV_VOD_CALL_STARTSESSION, &payload, sizeof(payload));
		if (rc == ERROR)
		{
			if (payload.session_parameters != NULL)
			{
				IENG_FREE(payload.session_parameters);
			}
		}
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : APIVOD_SetTuningParameters
 *  Description   : Called before APIVOD_StartSession() to pass operator
 *					defined tuning parameters to the vod engine. The information
 *					encoded here is used in conjunction with an MPEG triplet
 *					from the VOD server to create a dummy-NIT, when a session
 *					is being established.
 *
 *		Format of tuning string is "SSSSSSSIFNNNNOOOOTTTT" where:
 *
 *			Symbol		Description
 *			SSSSSSS 	7 hex character encoding of the 28 bit symbol rate.
 *			I			1 hex character encoding of the 4 bit inner FEC scheme.
 *			F			1 hex character encoding of the 4 bit outer FEC scheme.
 *			NNNN		4 hex character encoding of the 16 bit network_id.
 *			OOOO		4 hex character encoding of the 16 bit original_network_id.
 *			TTTT		4 hex character encoding of the 16 bit transport_stream_id.
 *
 *  Arguments     : tuning_parameters	A NULL terminated string of configuration
 *								        parameters.
 *  Modifies      : Nothing.
 *  Returns       : STATUS              OK/ERROR.
 *
 ******************************************************************************/

STATUS APIVOD_SetTuningParameters(UBYTE *tuning_parameters)
{
	STATUS rc = ERROR;
	ULONG symbolrate;
	UBYTE innerFEC;
	UBYTE outerFEC;
	USHORT networkid;
	USHORT original_network_id;
	USHORT transport;

	if (tuning_parameters!=NULL)
	{
		if (strlen((const char *)tuning_parameters) == 21)
		{
			if (hexstringdecode7(&tuning_parameters,&symbolrate)==OK)
			{
				if (hexstringdecode1(&tuning_parameters,&innerFEC)==OK)
				{
					if (hexstringdecode1(&tuning_parameters,&outerFEC)==OK)
					{
						if (hexstringdecode4(&tuning_parameters,&networkid)==OK)
						{
							if (hexstringdecode4(&tuning_parameters,&original_network_id)==OK)
							{
								if (hexstringdecode4(&tuning_parameters,&transport)==OK)
								{
									SetupForDummyNIT(symbolrate, innerFEC, outerFEC,
										             networkid, original_network_id,
													 transport);
									rc = OK;
								}
							}
						}
					}
				}
			}
		}
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : APIVOD_EndSession
 *  Description   : Called by the application to request shutdown of a VOD
 *                  session.
 *
 *                  The asynchronous result of this call will be one of the
 *                  known EV_VOD_xxx events.
 *
 *  Arguments     : reason				VOD_END_xxx constant.
 *  Modifies      : Nothing.
 *  Returns       : STATUS              OK if request posted to VOD (iEngine)
 *                                      ERROR otherwise.
 *
 ******************************************************************************/

STATUS APIVOD_EndSession(UBYTE reason)
{
	PL_VOD_CALL_ENDSESSION	pl;
	pl.reason = reason;
	return PostEventToIEngine(EV_VOD_CALL_ENDSESSION, &pl, sizeof(pl));
}

/****************************************************************************
 *
 *  Function Name : APIVOD_GetStreamState
 *  Description   : Called by the application to request state of a session
 *                  stream.
 *
 *                  This is a synchronous call.
 *
 *  Arguments     : valid				Pointer to return result. Will receive
 *                                      TRUE if there is an active stream and
 *                                      the following values are set, if there
 *                                      is no stream running, or some other
 *                                      internal error, this result will be FALSE,
 *                                      and the following values should be
 *                                      considered invalid.
 *                  mode				Pointer to return result. Will receive
 *                                      the current stream mode as defined by the
 *                                      VOD_xxx constants.
 *                  position			Pointer to return result. Will receive
 *                                      the current stream position.
 *                  speed_numerator		Pointer to return result. Will receive
 *                                      the current stream speed numerator.
 *                  speed_denominator	Pointer to return result. Will receive
 *                                      the current stream speed denominator.
 *  Modifies      : contents of valid
 *                  contents of mode
 *                  contents of position
 *                  contents of speed_numerator
 *                  contents of speed_denominator
 *
 *  Returns       : STATUS              OK on success.
 *                                      ERROR otherwise.
 *
 ******************************************************************************/

STATUS APIVOD_GetStreamState(BOOLEAN *valid, UBYTE *mode, ULONG *position,
							 SHORT *speed_numerator, USHORT *speed_denominator)
{
	PL_VOD_CALL_GETSTREAMSTATE payload;
	STATUS rc = SyncEventToIEngine(EV_VOD_CALL_GETSTREAMSTATE, NULL, 0, &payload, sizeof(payload));

	if (rc == OK)
	{
		if (valid != NULL)
		{
			*valid = payload.valid;
		}
		if (mode != NULL)
		{
			*mode = payload.mode;
		}
		if (position != NULL)
		{
			*position =	payload.position;
		}
		if (speed_numerator != NULL)
		{
			*speed_numerator = payload.speed_numerator;
		}
		if (speed_denominator != NULL)
		{
			*speed_denominator = payload.speed_denominator;
		}
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : APIVOD_StreamPause
 *  Description   : Called by the application to request an active stream be
 *                  paused at a given point.
 *
 *                  The asynchronous result of this call will be one of the
 *                  known EV_VOD_xxx events.
 *
 *  Arguments     : position	A 32 bit value in milliseconds, where the stream
 *								will be halted.
 *  Modifies      : Nothing.
 *
 *  Returns       : STATUS              OK if request posted to VOD (iEngine)
 *                                      ERROR otherwise.
 *
 ******************************************************************************/

STATUS APIVOD_StreamPause(ULONG position)
{
	PL_VOD_CALL_STREAMPAUSE payload;
	payload.position = position;
	return PostEventToIEngine(EV_VOD_CALL_STREAMPAUSE, &payload, sizeof(payload));
}

/****************************************************************************
 *
 *  Function Name : APIVOD_StreamResume
 *  Description   : Called by the application to request an active stream be
 *                  resumed.
 *
 *                  The asynchronous result of this call will be one of the
 *                  known EV_VOD_xxx events.
 *
 *  Arguments     : position	        A 32 bit value in milliseconds, where
 *                                      the stream will start.
 *                  speed_numerator		A 16 bit signed value that represents
 *                                      the direction of playback (+ve), and
 *                                      the speed numerator.
 *                  speed_denominator	A 16 bit unsigned value that represents
 *                                      the denominator of the speed. The value
 *                                      0 (zero) is illegal here.
 *  Modifies      : Nothing.
 *
 *  Returns       : STATUS              OK if request posted to VOD (iEngine)
 *                                      ERROR otherwise.
 *
 ******************************************************************************/

STATUS APIVOD_StreamResume(ULONG position, SHORT speed_numerator, USHORT speed_denominator)
{
	PL_VOD_CALL_STREAMRESUME payload;
	payload.position = position;
	payload.speed_numerator = speed_numerator;
	payload.speed_denominator = speed_denominator;
	return PostEventToIEngine(EV_VOD_CALL_STREAMRESUME, &payload, sizeof(payload));
}

/****************************************************************************
 *
 *  Function Name : APIVOD_StreamPlay
 *  Description   : Called by the application to request an active stream be
 *                  played.
 *
 *                  The asynchronous result of this call will be one of the
 *                  known EV_VOD_xxx events.
 *
 *  Arguments     : position_start		A 32 bit value in millseconds from
 *	                                    where playback will start.
 *                  position_pause		A 32 bit value in milliseconds where
 *                                      the stream shall pause.
 *                  speed_numerator		A 16 bit signed value that represents
 *                                      the direction of playback (+ve), and
 *                                      the speed numerator.
 *                  speed_denominator	A 16 bit unsigned value that represents
 *                                      the	denominator of the speed. The value
 *                                      0 (zero) is illegal here.
 *  Modifies      : Nothing.
 *
 *  Returns       : STATUS              OK if request posted to VOD (iEngine)
 *                                      ERROR otherwise.
 *
 ******************************************************************************/

STATUS APIVOD_StreamPlay(ULONG position_start, ULONG position_end,
						 SHORT speed_numerator, USHORT speed_denominator)
{
	PL_VOD_CALL_STREAMPLAY payload;
	payload.position_start = position_start;
	payload.position_end = position_end;
	payload.speed_numerator = speed_numerator;
	payload.speed_denominator = speed_denominator;
	return PostEventToIEngine(EV_VOD_CALL_STREAMPLAY, &payload, sizeof(payload));
}

/****************************************************************************
 *
 *  Function Name : APIVOD_StreamJump
 *  Description   : Called by the application to request an active stream be
 *                  jumped.
 *
 *                  The asynchronous result of this call will be one of the
 *                  known EV_VOD_xxx events.
 *
 *  Arguments     : position_pause		A 32 bit value in milliseconds where
 *                                      the stream shall pause.
 *                  position_start		A 32 bit value in millseconds from
 *	                                    where playback will start.
 *                  speed_numerator		A 16 bit signed value that represents
 *                                      the direction of playback (+ve), and
 *                                      the speed numerator.
 *                  speed_denominator	A 16 bit unsigned value that represents
 *                                      the	denominator of the speed. The value
 *                                      0 (zero) is illegal here.
 *  Modifies      : Nothing.
 *
 *  Returns       : STATUS              OK if request posted to VOD (iEngine)
 *                                      ERROR otherwise.
 *
 ******************************************************************************/

STATUS APIVOD_StreamJump(ULONG position_pause, ULONG position_start,
						 SHORT speed_numerator, USHORT speed_denominator)
{
	PL_VOD_CALL_STREAMJUMP payload;
	payload.position_pause = position_pause;
	payload.position_start = position_start;
	payload.speed_numerator = speed_numerator;
	payload.speed_denominator = speed_denominator;
	return PostEventToIEngine(EV_VOD_CALL_STREAMJUMP, &payload, sizeof(payload));
}

/* ***************************************************************************

  End Of Source

*************************************************************************** */
