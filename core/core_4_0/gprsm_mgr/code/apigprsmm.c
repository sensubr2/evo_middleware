/*****************************************************************************
*  Copyright (c) 1996-2012  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name : Core
*  Task/Module Name : GPRSM
*  File Name : apigprsm.c
*  Author : Siyu CHEN
*  Originated : July, 2012
*  Description : GPRSM API implementation.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.00  $$Author:   Siyu  $$Date:   July 2012  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicagen.h"
#include "apixdbg.h"
#include "api_gprsmm.h"

/* Intermodule includes */
#include "coredbg.h"
#include "coretask.h"
#include "dfiltbuf.h"
#include "low_spd.h"

/* Intramodule includes */
#include "gprsm_mgr_interface.h"


/*******************************************************************************
 *
 *  Function Name : APIGPRSSetIPSettings
 *
 ******************************************************************************/
/*!
 *  \brief              This function sets below mentioned IP setting information.
 *                        Before calling this API GPRSM is expected to be embedded in STB and it is active.
 *
 *  \param[in]       IP_SETTING_PARAMS *params - IP setting parameters
 *
 *  \return            STATUS
 *                        OK - Execution succeeded
 *                        ERROR - Execution failed
 *                        ILLEGAL_PARAMETER - Invalid Parameter
 *
 ******************************************************************************/
STATUS APIGPRSSetIPSettings(IP_SETTING_PARAMS *params)
{
    UBYTE gprsm_at_command[GPRSM_AT_COMMAND_BUFFER_LENGTH] = {0};
    RS232_TX_REQUEST_TAG rs232_tx_tag = GPRSM_AT_COMMAND;
    GPRSM_AT_COMMAND_RS232_TX_QUALIFIER rs232_tx_qualifier = IP_SET;
    STATUS status = ERROR;
    
    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGPRSSetIPSettings()", "CORE_SEVERITY_ENTRY"));

    if((params->address.ip_address.address.IPv4_Address != 0)&& (params->port != 0))
    {
        /* Form AT command */
        GPRSMM_FormATCommandForSetIPAndPort((UBYTE*)gprsm_at_command, params->address.ip_address.address.IPv4_Address, params->port);

        /* Send AT command to GPRS module with Request tag and Event qualifier */
        if(GPRSMM_SendATCommand((UBYTE*)gprsm_at_command, strlen((char*)gprsm_at_command), &rs232_tx_tag, rs232_tx_qualifier) == OK)
        {
            /* Wait for the response data sent from GPRS Module, time out for 300ms */
            /* Check GPRSM response for IP setting up is OK or ERROR */
            if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_AT_COMMAND_RESPONSE_TIMEOUT) == OS_NO_TIMEOUT)
            {
                status = GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier);
            }
            else
            {
                GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGPRSSetIPSettings()", "GPRSMM_handleRs232RxDataTransferred semaphore Timeout"));
            }
        }
        else
        {
            GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGPRSSetIPSettings()", "GPRSMM_SendATCommand failed, status = %d", status));
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    
    GPRSMM_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGPRSSetIPSettings()", "APIGPRSSetIPSettings CORE_SEVERITY_EXIT status = %d", status));
    return(status);
    
}


/*******************************************************************************
 *
 *  Function Name : APIGPRSStartScan
 *
 ******************************************************************************/
/*!
 *  \brief              Pre-condition: GPRSM is active, GPRS_STATUS_ACTIVE is sent.
 *                        This function starts/restarts GPRS scan for station list.
 *
 *  \param[in]         void
 *
 *  \return            STATUS
 *                        OK - Execution succeeded
 *                        ERROR - Execution failed
 *
 ******************************************************************************/
STATUS APIGPRSStartScan (void)
{

    STATUS status = OK;
    GPRSMM_Scan_Station_list();

    GPRSMM_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGPRSStartScan()", "CORE_SEVERITY_EXIT, return status = %d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGPRSGetStationList
 *
 ******************************************************************************/
/*!
 *  \brief              Pre-condition:This should get called once after APIGPRSStartScan() is called and its successful event is received
 *                        This function gets GPRS station list
 *
 *  \param[in]         UBYTE  gprs_station_cnt  - Then number of stations in the list expected at the maximum
 *  \param[out]         UBYTE *result_cnt  - The actual number of stations stored into the properties
 *  \param[out]         GPRS_STATION_PROPERTIES *properties  - GPRS station properties will be stored into this output buffer
 *
 *  \return            STATUS
 *                        OK - Execution succeeded
 *                        ERROR - Execution failed
 *                        ILLEGAL_PARAMETER - Invalid Parameter
 *
******************************************************************************/
STATUS APIGPRSGetStationList(UBYTE gprs_station_cnt, UBYTE *result_cnt, GPRS_STATION_PROPERTIES *properties)
{
    STATUS status = ERROR;
    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGPRSGetStationList()", "CORE_SEVERITY_ENTRY"));

    status = GPRSMM_GetCurrentStationList(gprs_station_cnt, result_cnt, properties);

    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGPRSGetStationList()", "CORE_SEVERITY_EXIT, return status = %d", status));
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGPRSGetProperties
 *
 ******************************************************************************/
/*!
 *  \brief              This function gets GPRS properties
 *
 *  \param[in]         GPRS_PROPERTIES_TYPE  type  - Type of the property requested
 *  \param[out]         GPRS_PROPERTIES*  properties  - Property of the requested type's
 *
 *  \return            STATUS
 *                        OK - Execution succeeded
 *                        ERROR - Execution failed
 *                        ILLEGAL_PARAMETER - Invalid Parameter
 *
 ******************************************************************************/
STATUS APIGPRSGetProperties(GPRS_PROPERTIES_TYPE type, GPRS_PROPERTIES *properties)
{
    STATUS status = ERROR;
    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGPRSGetProperties()", "CORE_SEVERITY_ENTRY"));
    
    switch(type)
    {
        case GPRS_PROPERTIES_TYPE_IMEI:
            status = GPRSMM_PollGPRSMID((UBYTE*)properties, sizeof(GPRS_PROPERTIES));
            break;

        case GPRS_PROPERTIES_TYPE_VERSION:
            status = GPRSMM_PollGPRSMSWVersion((ULONG*)properties);
            break;
    }
    
    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGPRSGetProperties()", "CORE_SEVERITY_EXIT, return status = %d", status));
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGPRSCommitStationList
 *
 ******************************************************************************/
/*!
 *  \brief              Pre-condition: This should get called once after APIGPRSStartScan() is called and its successful event is received
 *                        This function commits the GPRS station list received
 *
 *  \param[in]      void
 *
 *  \return            STATUS
 *                        OK - Execution succeeded
 *                        ERROR - Execution failed
 *                        ILLEGAL_PARAMETER - Invalid Parameter
 *
 ******************************************************************************/
STATUS APIGPRSCommitStationList(void)
{
    STATUS status = ERROR;
    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGPRSCommitStationList()", "CORE_SEVERITY_ENTRY"));

    status = GPRSMM_CommitStationList();

    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGPRSCommitStationList()", "CORE_SEVERITY_EXIT, return status = %d", status));
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGPRSGetBaseStationCount
 *
 ******************************************************************************/
/*!
 *  \brief              Pre-condition: This should get called once after APIGPRSStartScan() is called and its successful event is received
 *
 *  \param[out]         UBYTE *gprs_base_station_cnt  - The count number of base station received during the Scan.
 *
 *  \return            OK - Execution succeeded
 *                        ERROR - Execution failed, gprs_base_station_cnt == NULL
 *
 ******************************************************************************/
STATUS APIGPRSGetBaseStationCount(UBYTE *gprs_base_station_cnt)
{
    STATUS status = ERROR;
    if(gprs_base_station_cnt != NULL)
    {
        GPRSMM_GetCurrentStationCount(gprs_base_station_cnt);
        status = OK;
    }

    return(status);
}


