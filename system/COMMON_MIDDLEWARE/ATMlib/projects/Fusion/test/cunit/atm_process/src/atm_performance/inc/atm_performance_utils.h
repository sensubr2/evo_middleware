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

#ifndef ATM_PERFORMANCE_UTILS_H_
#define ATM_PERFORMANCE_UTILS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_RULES_PAYLOAD_ARRAY_SIZE 2048

typedef enum DB_SETUP_
{
	DB_SETUP_10_cmp_3_inst,
	DB_SETUP_50_cmp_3_inst,
	DB_SETUP_100_cmp_3_inst,
	DB_SETUP_200_cmp_3_inst,
	DB_SETUP_500_cmp_3_inst
}DB_SETUP;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**
 * @brief Fills DB with Campaigns according to given manifest setup.
 * @return None
 */
void FillCampaignDB(DB_SETUP db_setup);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Fills rules_payload with (matching_cmp_location-1) "bad rules" (wrong encoding profile)
 * and one good one
 * @return None
 */
void CreateRulesPayload(uint8_t * rules_payload, uint32_t * rules_size, uint8_t matching_cmp_location);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Write test results to file.
 * MUST CALL OpenResultsFile PRIOR TO FUNCTION AND CloseResultsFile WHEN DONE.
 * @return None
 */
void SaveTestResults(int num_cmps_in_db, int matching_cmp_location_in_payload, uint32_t time_in_ms);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Opens result file and writes prefix.
 * @return None
 */
void OpenResultsFile(void);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Writes suffix and closes file.
 * @return None
 */
void CloseResultsFile(void);
/*===========================================================================*/

#endif /* ATM_PERFORMANCE_UTILS_H_ */
