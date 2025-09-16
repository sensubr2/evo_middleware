/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
/*****************************************************************************\
  \Purpose: 
	Create a mechanism for tracking dynamically the status of each xconnection.
  
\*****************************************************************************/


/*  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef XPVT_TEST_XCONN_DB_H
#define XPVT_TEST_XCONN_DB_H
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xpvr_test_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initializes the xconn_db with default parameters. 
		   Every entry is active=XFALSE, num_msgs=0, scenario=E_SCENARIO_CODE_NULL;
	@param[in] none
	@return none
*/
PUBFUNC void PVR_TESTS_InitXconnDb(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Initializes the xconnection-1 entry in the xconn_db with active current_scenario
    @param[in]	xconnection
	@return		XSTATUS_OK		if xconnection < MAX_NUM_XCONN
	@return		XSTATUS_ERROR	else	
*/
PUBFUNC XSTATUS PVR_TESTS_InitXconnDbEntry(XCONNECTION xconnection);
/*===========================================================================*/

/*===========================================================================*/
/** @brief retrieves from xconn_dc the SCENARIO_FLAGS struct relating to the scenario of xconn-1
	@param[in]	xconn				The xconn - which is also the index in the xconn db
	@return		SCENARIO_FLAGS		struct
*/
PUBFUNC SCENARIO_CODE PVR_TESTS_GetScenarioCodeFromXconnDb(XCONNECTION xconn);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Updates an xclient notification in the relevant xconnection entry in the xconn_db
	@param[in]	params					xclient notification parameters (.reason is the relevant one)
	@param[in]	pNotify_filter_data		xclient filter data - relevant for detecting the destination to which the notification is relevant
	@return		XSTATUS_OK				If the params xconnection is legal in the xconn_db
	@return		XSTATUS_ERROR			else
*/
PUBFUNC XSTATUS PVR_TESTS_UpdateXconnDb(_in_ XCONNECTION xconn_db_index,_in_ XULONG xclient_notification,
										_in_ XUSHORT filter_type, _in_ XLOCATOR *special_destination);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Verifies for every entry in the xconn_db that the xclient msgs received are those expected according to the scenario
	@return		none
*/
PUBFUNC void PVR_TESTS_XconnDbResultVerifier(void);
/*===========================================================================*/

#endif
