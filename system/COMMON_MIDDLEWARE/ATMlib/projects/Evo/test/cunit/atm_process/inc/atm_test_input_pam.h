/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef ATM_TEST_INPUT_PAM_H
#define ATM_TEST_INPUT_PAM_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ATM_TEST_INPUT_PAM_ILLIGAL_ID		0x00

typedef struct ATM_TEST_INPUT_PAM_RECORD_
{
	uint16_t	attribute_id;
	uint32_t	value;
}ATM_TEST_INPUT_PAM_RECORD;


typedef enum E_PAM_CORRUPT_TYPE_
{
	E_PAM_CORRUPT_TYPE_LENGTH_LESS = 0,
	E_PAM_CORRUPT_TYPE_LENGTH_MORE,
	E_PAM_CORRUPT_TYPE_LENGTH_LESS_THAN_MIN,
	E_PAM_CORRUPT_TYPE_SYNTAX_ILLEGAL,
	E_PAM_CORRUPT_TYPE_ATTRIBUTES_NUM_LESS,
	E_PAM_CORRUPT_TYPE_ATTRIBUTES_NUM_MORE
} E_PAM_CORRUPT_TYPE;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**
 * @brief send a PAM message to RNC stub
 * @param[in] pam_def 	array of PAM records
 * @param[in] version 	the pam version
 * @return None
*/
void ATM_TEST_INPUT_PAM_SendPam(ATM_TEST_INPUT_PAM_RECORD *pam_def, uint8_t version);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief send a corrupted PAM message to RNC stub
 * @param[in] pam_type 	type of corrupted PAM to send
 * @return None
*/
void ATM_TEST_INPUT_PAM_SendCorruptedPam(ATM_TEST_INPUT_PAM_RECORD *pam_def, E_PAM_CORRUPT_TYPE pam_type);
/*===========================================================================*/
/**
 * @brief Stores a PAM in PREFS
 * @param[in] pam_def 	array of PAM records, if NULL - no PAM in PREFS
 * @param[in] version 	the pam version
 * @return None
*/
void ATM_TEST_INPUT_PAM_SetPAMInPREFS(ATM_TEST_INPUT_PAM_RECORD *pam_def, uint8_t version);
/*===========================================================================*/


#endif /* ATM_TEST_INPUT_PAM_H */

