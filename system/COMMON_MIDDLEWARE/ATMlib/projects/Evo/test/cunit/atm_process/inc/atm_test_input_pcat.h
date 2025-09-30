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

#ifndef ATM_TEST_INPUT_PCAT_H
#define ATM_TEST_INPUT_PCAT_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*Entry in PCAT - relevant properties only*/
typedef struct PCAT_ENTRY_
{
	uint32_t	ad_instance_id; 					   /*!< @brief PCAT_CAT_PROP_PUSH_LOCATOR*/
	uint32_t	duration; 						  	   /*!< @brief PCAT_CAT_PROP_ACTUAL_DURATION*/
	xint64_t	in_pts; 				           	   /*!< @brief PCAT_CAT_PROP_IN_PTS */
	xint64_t 	out_pts; 						       /*!< @brief PCAT_CAT_PROP_OUT_PTS */
	uint32_t 	content_status;						   /*!< @brief PCAT_CAT_PROP_CONTENT_STATUS*/
	uint32_t 	record_status;						   /*!< @brief PCAT_CAT_PROP_RECORD_STATUS*/
	uint32_t 	keep_status;						   /*!< @brief PCAT_CAT_PROP_KEEP_STATUS*/
} PCAT_ENTRY;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**
 * @brief 
 * @param[in] pcat_entry	pcat_entry
 * @param[in] 
 * @return None
*/
void ATM_TEST_INPUT_PCAT_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief 
 * @param[in] pcat_entry	pcat_entry
 * @param[in] 
 * @return None
*/
void ATM_TEST_INPUT_PCAT_Term(void);
/*===========================================================================*/



/*===========================================================================*/
/**
 * @brief 
 * @param[in] pcat_entry	pcat_entry
 * @param[in] 
 * @return None
*/
void ATM_TEST_INPUT_PCAT_InsertEntry(PCAT_ENTRY *pcat_entry);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief 
 * @param[in] pcat_entry	pcat_entry
 * @param[in] 
 * @return None
*/
void ATM_TEST_INPUT_PCAT_InsertEntryIfNotInPCAT(PCAT_ENTRY *pcat_entry);
/*===========================================================================*/


/*===========================================================================*/
/**
 * @brief 
 * @param[in] pcat_entry	pcat_entry
 * @param[in] 
 * @return None
*/
void ATM_TEST_INPUT_PCAT_DeleteAllEntries(void);
/*===========================================================================*/

#endif /* ATM_TEST_INPUT_PCAT_H */



