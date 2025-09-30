/*
Copyright (c) NDS Limited 2005-2008

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef _ATM_INTERNAL_H_
#define _ATM_INTERNAL_H_
	

/** 
* @addtogroup  ATM
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/

/* ANBU TRACE: "fatal error: sysinit_common.h: No such file or director"
#include "sysinit_common.h"
*/

/*****************************************************************************\
Definitions
\*****************************************************************************/

/** @brief Run level requests */
typedef enum ATM_RUN_LEVEL_REQUEST_STATE_
{
    E_ATM_RUN_LEVEL_REQUEST_STATE_NONE = 0,
    E_ATM_RUN_LEVEL_REQUEST_STATE_INIT,
    E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE,
    E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE,
    E_ATM_RUN_LEVEL_REQUEST_STATE_PVR,
    E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY,
    E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN,
    E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER,
    E_ATM_RUN_LEVEL_REQUEST_STATE_TEST_TRIGGER,
    E_ATM_RUN_LEVEL_REQUEST_STATE_LAST /*dummy*/

}ATM_RUN_LEVEL_REQUEST_STATE;

#define ATM_INVALID_COMP_HANDLE 0xFFU

/** @brief ATM sub component callback - to be called upon run-level request completion*/
typedef void (*ATM_COMPLETION_CALLBACK)(ATM_RUN_LEVEL_REQUEST_STATE run_level_state, uint8_t comp_handle, SYSTEM_STATUS status);


/******************************************************************************/
/** @brief config file name and sections */
#define SYSTEMCOMMON_CONFIG_FILE		 "systemcommon.cfg"
#define ATMLIB_CONFIG_FILE_NAME			 "atmlib.cfg"
#define ATMLIB_CONFIG_FILE_SECTION_NAME  "ATMLIB_CONFIGURATION"
#define DPE_CONFIG_FILE_SECTION_NAME	 "DPE_CONFIGURATION"
#define DPG_CONFIG_FILE_SECTION_NAME	 "DPG_CONFIGURATION"
#define CAMPMAN_CONFIG_FILE_SECTION_NAME "CAMPMAN_CONFIGURATION"
#define CARMAN_CONFIG_SECTION_NAME		 "CARMAN_CONFIGURATION"

/** @promo files */
#define ATMLIB_PROMO_FILE_NAME                      "sa_promo"
#define ATMLIB_PROMO_FILE_NAME_TEMP                 "sa_promo.tmp"
#define ATMLIB_PROMO_FILE_NAME_LENGTH               15U

#define ATMLIB_PROMO_DEFAULT_PARTITION_NAME         "DATA"
#define ATMLIB_PROMO_PARTITION_NAME_MAX_LENGTH      10U

#define ATMLIB_PROMO_MAX_LOCATION_NAME_LENGTH		64U
#define	ATMLIB_PROMO_FULL_FILE_NAME_LENGTH	        77U





/*****************************************************************************\
Functions prototypes
\*****************************************************************************/



#endif /* _ATM_INTERNAL_H_ */


