/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "atm_test_debug.h"
#include "atm_test_common.h"
#include "atm_test_input_pam.h"
#include "atmlib_mpl_profile_message.h"
#include "rnc_stub.h"

#include "prefs_api.h"
#include "prefs_api_session.h"
#include "prefs_api_map.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define PAM_SYNTAX_VERSION			0x02 
#define GET_PAM_VERSION(var)		(var & 0x07) /* 3 msb */

#define PAM_POS_SYNTAX_VERSION		0
#define PAM_POS_PAM_VERSION			1	/*3 msb only*/
#define PAM_POS_NUM_ATTRIBUTES		2
#define PAM_POS_FIRST_ATTRIBUTE		3

/*defines from atmlib_mpl_profile_storage*/
#define PREFS_PAM_MAP_NAME	"atmlib_mpl_ps" 
#define VERSION_KEY_NAME	"atm_version"	/*version of the schema*/
#define PAM_KEY_NAME		"pam"		    /* PAM - Profile attributes message */
#define PAM_LEN_KEY_NAME	"pam_len"		/* PAM - length */

/*****************************************************************************\
  \Constants
\*****************************************************************************/
ATM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static uint8_t LastPamVersion = 0x0U; /*store latest test sent - needed for corrupted tests */
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void		WritePAM(ATM_TEST_INPUT_PAM_RECORD	*pam_def, uint8_t *pam,	uint32_t *length);
static void		EncodeEliasDelta(uint8_t *pam, uint32_t numToEncode, int *pos, int *bit_pos);
static uint32_t	NumOfZeroes(uint32_t num);
static void		WriteBit(uint8_t *pam, int	*pos, int *bit_pos, uint8_t bit);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_INPUT_PAM_SendPam(ATM_TEST_INPUT_PAM_RECORD *pam_def, uint8_t version)
{
	uint8_t			pam[DEFAULT_MAX_PAM_SIZE];
	uint32_t		length;

	memset(pam, 0, DEFAULT_MAX_PAM_SIZE);
	pam[PAM_POS_SYNTAX_VERSION]	= PAM_SYNTAX_VERSION;
	
	/*version is 3 msb - cannot be greater than 0x07*/
	CU_ASSERT(version <= 0x07);
	pam[PAM_POS_PAM_VERSION]= version<<5;
		
	LastPamVersion = version;
	
	WritePAM(pam_def, pam, &length);
	RNC_STUB_SendPam(pam, length);
	ATM_TEST_Time_Delay(1, 0);
}

/*===========================================================================*/
void ATM_TEST_INPUT_PAM_SendCorruptedPam(ATM_TEST_INPUT_PAM_RECORD *pam_def, E_PAM_CORRUPT_TYPE pam_type)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_PAM_SendCorruptedPam)
	uint8_t		pam[DEFAULT_MAX_PAM_SIZE];
	uint32_t	length;
	uint8_t 	num_attributes = 0;
	static uint8_t version;
	static bool first_call = false;
	
	if (first_call == false)
	{
		version = LastPamVersion+1;
		first_call = true;
	}
	memset(pam, 0, DEFAULT_MAX_PAM_SIZE);
	pam[PAM_POS_SYNTAX_VERSION]	= PAM_SYNTAX_VERSION;
	
	switch (pam_type)
	{
	case E_PAM_CORRUPT_TYPE_LENGTH_LESS:
		WritePAM(pam_def, pam, &length);
		/*wrong length*/
		length=length-2;
		break;
	
	case E_PAM_CORRUPT_TYPE_LENGTH_MORE:
		WritePAM(pam_def, pam, &length);
		/*wrong length*/
		length=length+2;
		break;
		
	case E_PAM_CORRUPT_TYPE_LENGTH_LESS_THAN_MIN:
		WritePAM(pam_def, pam, &length);
		length = 2;
		break;
		
	case E_PAM_CORRUPT_TYPE_SYNTAX_ILLEGAL:
		pam[PAM_POS_SYNTAX_VERSION]	= PAM_SYNTAX_VERSION+1;
		WritePAM(pam_def, pam, &length);
		break;
		
	case E_PAM_CORRUPT_TYPE_ATTRIBUTES_NUM_LESS:
		WritePAM(pam_def, pam, &length);
		
		/*subtract 1 for last row which is {ATM_TEST_INPUT_PAM_ILLIGAL_ID, 0}*/
		num_attributes = pam[PAM_POS_NUM_ATTRIBUTES];
		pam[PAM_POS_NUM_ATTRIBUTES] = num_attributes-1;	
		break;
		
	case E_PAM_CORRUPT_TYPE_ATTRIBUTES_NUM_MORE:
		WritePAM(pam_def, pam, &length);
		
		/*subtract 1 for last row which is {ATM_TEST_INPUT_PAM_ILLIGAL_ID, 0}*/
		num_attributes = pam[PAM_POS_NUM_ATTRIBUTES];
		pam[PAM_POS_NUM_ATTRIBUTES] = num_attributes+1;
		break;
		
	default:
		CU_ASSERT(0);
	}
	
	/*increment version*/
	version = (version+1U)%0x7U;
		
	RNC_STUB_SendPam(pam, length);
	ATM_TEST_Time_Delay(1, 0);		
}
/*===========================================================================*/
void ATM_TEST_INPUT_PAM_SetPAMInPREFS(ATM_TEST_INPUT_PAM_RECORD *pam_def, uint8_t version)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_PAM_SetPAMInPREFS)
	uint8_t			pam[DEFAULT_MAX_PAM_SIZE];
	uint8_t			ver_array[1];
	uint32_t		length;

	PREFS_API_SessionHandle	SessionHandle = 0U;
    PREFS_API_MapHandle		MapHandle;

	if (pam_def == NULL) 
	{
	    if (PREFS_API_Session_GetMap(1, PREFS_PAM_MAP_NAME, &MapHandle) != PREFS_API_STATUS_NO_MAP)
		{
			PREFS_API_Map_Remove(MapHandle, VERSION_KEY_NAME);
			
			PREFS_API_Map_Remove(MapHandle, PAM_KEY_NAME);
			
			PREFS_API_Map_Remove(MapHandle, PAM_LEN_KEY_NAME);
			
			ATM_TEST_LOG_REPORT_0("Remove all keys from PREFS");
		}
	}
	else
	{
		memset(pam, 0, DEFAULT_MAX_PAM_SIZE);
		pam[PAM_POS_SYNTAX_VERSION]	= PAM_SYNTAX_VERSION;
	
		/*version is 3 msb - cannot be greater than 0x07*/
		CU_ASSERT(version < 0x07);
		pam[PAM_POS_PAM_VERSION]= version<<5;
		ver_array[0] = (uint8_t)1;
		
		WritePAM(pam_def, pam, &length);
				
		ATM_TEST_LOG_REPORT_1("Set PAM in PREFS, version:[%d]", version);
		
		if (PREFS_API_Session_GetMap(1, PREFS_PAM_MAP_NAME, &MapHandle) == PREFS_API_STATUS_NO_MAP)
		{
			/* Init Prefs interface to store Blacklist Table at NVRAM */
			PREFS_API_CreateSession(&SessionHandle);
			PREFS_API_Session_CreateMap(SessionHandle, PREFS_PAM_MAP_NAME, &MapHandle);
		}

		/*In order to avoid data moves in persistent memory, store buffer[MaxPamSize], even though the buffer size can be changed*/
		PREFS_API_Map_SetByteArray(MapHandle, PAM_KEY_NAME, pam, DEFAULT_MAX_PAM_SIZE);
				
		PREFS_API_Map_SetByteArray(MapHandle, VERSION_KEY_NAME, ver_array, 1);	
				
		PREFS_API_Map_SetUint32(MapHandle, PAM_LEN_KEY_NAME, length);
				
		PREFS_API_Session_CommitPermanent(1);
	}
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/*
 * @brief Encodes attributes in the given buffer and writes result in given PAM buffer.
 * @param[in] numOfAttributes 		Number of attributes in the buffer.
 * @param[in] attributes			         The attributes buffer.
 * @param[out] pam				The PAM buffer to write to.
 * @param[in, out] pos				The position to write to in the PAM buffer. Position updated.
 */
static void WritePAM(ATM_TEST_INPUT_PAM_RECORD *attributes, uint8_t *pam, uint32_t *length)
/*---------------------------------------------------------------------------*/
{
	int			pos = PAM_POS_FIRST_ATTRIBUTE;
	int			bit_pos = 7;
	uint8_t		j = 0;
	uint16_t	last_attribute = attributes[0].attribute_id;

	if (attributes[j].attribute_id != ATM_TEST_INPUT_PAM_ILLIGAL_ID)
	{
		/* first attribute number is absolute */
		EncodeEliasDelta(pam, attributes[j].attribute_id, &pos, &bit_pos);
		/* Elias delta starts from 1, so attribute value is added +1 before encoding
		  * and should be subtracted at decoding*/
		EncodeEliasDelta(pam, attributes[j].value+1, &pos, &bit_pos);
		j++;
	}
	
	while((attributes[j].attribute_id != ATM_TEST_INPUT_PAM_ILLIGAL_ID) &&
			(j<DEFAULT_MAX_PAM_SIZE))
	{
		/* attribute is encoded as the difference from last attribute*/
		EncodeEliasDelta(pam, attributes[j].attribute_id - last_attribute, &pos, &bit_pos);
		last_attribute = attributes[j].attribute_id;
		/* Elias delta starts from 1, so attribute value is added +1 before encoding
		 * and should be subtracted at decoding*/
		EncodeEliasDelta(pam, attributes[j].value+1, &pos, &bit_pos);
		j++;
	}
	/* Number of attributes */
	pam[PAM_POS_NUM_ATTRIBUTES] = j;
	*length = pos+1;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Encodes given number to Elias Delta Coding and writes it to given PAM buffer
 * @param[out]						The PAM buffer to write to.
 * @param[in]						The number to encode.
 * @param[in, out] pos				The position to write to in the PAM buffer. Position updated.
 * @param[in, out] bit_pos			The bit position to write to in the PAM buffer. Position updated.
 */
static void	EncodeEliasDelta(uint8_t *pam, uint32_t numToEncode, int *pos, int *bit_pos)

/*---------------------------------------------------------------------------*/
{
	uint32_t k; 
	uint32_t x;
	uint32_t y;
	uint32_t xSize;
	uint32_t ySize;
	uint32_t mask;

	/* Count the bits and write down that number of bits in binary (X) */
	x =  32U - NumOfZeroes(numToEncode);
	xSize = 32U - NumOfZeroes(x);
	ySize = x-1;
	/* Use the binary representation written in step 1 again (numToEncode),
	 * remove the leading bit and write down the remaining bits (Y) */
	mask = 1;
	for(k=1; k<x-1; k++)
	{
		mask = (mask << 1) + 1;
	}
	y = numToEncode & mask;
	/* Count the bits written in step 2 (X),
	 * subtract 1 from that number and prepend that many zeros */
	for(k=0; k<xSize-1; k++)
	{
		WriteBit(pam, pos, bit_pos, 0);
	}
	/* Append the second binary representation (Y) to the first binary representation (X) */
	for(k=0; k<xSize; k++)
	{
		WriteBit(pam, pos, bit_pos, (x >> (xSize-1-k)) & 0x01);
	}
	for(k=0; k<ySize; k++)
	{
		WriteBit(pam, pos, bit_pos, (y >> (ySize-1-k)) & 0x01);
	}
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Returns the number of leading zeroes in the given number. ASSUMES num!=0
 * @param[in] num			The given number
 * @return The number of zeroes
 */
static uint32_t NumOfZeroes(uint32_t num)
/*---------------------------------------------------------------------------*/
{
	uint32_t zeroes = 0;
	uint32_t bit = 31;
	uint32_t power;

	power = (num >> bit) & 0x01;
	bit--;
	while(power==0)
	{
		zeroes++;
		power = (num >> bit) & 0x01;
		bit--;
	}
	return zeroes;
}

/*---------------------------------------------------------------------------*/
/** @brief Write given bit to given PAM buffer, and increment the position in the buffer.
 * ASSUMES BUFFER IS INITIALIZED TO ZEROES PRIOR TO CALL.
    @param[in] pam				The PAM buffer
    @param[in, out] pos			The position in the data array
    @param[in, out] bit_pos		The bit position inside a certain cell
    @param[in] bit 				The bit to write
 */
static void WriteBit(uint8_t *pam, int	*pos, int *bit_pos, uint8_t bit)
/*---------------------------------------------------------------------------*/
{
	pam[(*pos)] = pam[(*pos)] >> (*bit_pos);
	pam[(*pos)] += bit;
	pam[(*pos)] = pam[(*pos)] << (*bit_pos);
	if (*bit_pos <= 0)
	{
		*bit_pos = 7;
		(*pos)++;
	}
	else
	{
		(*bit_pos)--;
	}
}


