/*
Copyright (c) Cisco Systems, Inc. 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

 Scope: Implementation of VWSC household data
 ======

 History
 ========

 +----------+-------------+---------------------------------------------------------+
 |  Author  |   Date      |  Comments                                               |
 +----------+-------------+---------------------------------------------------------+
 | N. HENIG | 17/12/2013  |                                                         |
 +----------+-------------+---------------------------------------------------------+
*/
/*########################## INCLUDE ######################*/
#include "vwsc_common.h"
#include "vwsc_connection.h"
#include "vwsc_householdData.h"

/*########################## TYPES ########################*/

/*########################## MACROS #######################*/
#define MAX_HOUSEHOLD_ID_LEN	(50U)
#define MAX_DEVICE_ID_LEN		(50U)
#define MAX_PROFILE_ID_LEN		(50U)

/*############## LOCAL VARIABLE DECLARATIONS ##############*/

/*#################### PUBLIC FUNCTIONS ##################*/

/* STUB implementation for EVO */

/** ---------------------------------------------- **/
SYSTEM_STATUS VWSC_HOUSEHOLD_DATA_Init(void)
{
    SYSTEM_STATUS 	status = VWS_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HOUSEHOLD_DATA_Init"));

    return status;
}


/** ---------------------------------------------- **/
SYSTEM_STATUS VWSC_HOUSEHOLD_DATA_Term(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HOUSEHOLD_DATA_Term"));

    return status;
}

/** ---------------------------------------------- **/
SYSTEM_STATUS VWSC_HOUSEHOLD_DATA_GetCustomHeaders(VWSC_Connection_t *conn)
{
    SYSTEM_STATUS   status = VWS_STATUS_NOT_IMPLEMENTED;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HOUSEHOLD_DATA_GetCustomData"));

    return status;
}

/** ---------------------------------------------- **/
