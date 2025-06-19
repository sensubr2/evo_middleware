/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD over IP
*  Task/Module Name    :  VM native methods
*  File Name           :  programGroup.c
*  Author              :  Vinod Kumar Mishra
*  Originated          :
*
*  Description         :  vod over IP programGroup, native support
*                      :
*
******************************************************************************/

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "type.h"
#include "apitype.h"
#include "natdata.h"
#include "com_nds.h"
#include "apigui.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "group.h"
#include "hditype.h"


#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_PROGGRP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/******************************************************************************
 *
 * Function    :   convertStatusToJniErrorCodeForSeries
 *
 * Description :   Converts status returned by various APIs to Java error code.
 *
 * Parameters  :   STATUS  :   IN :   native vod reference
 *
 * Returns     :   jint    :   Java error code
 *
 *******************************************************************************/
jint convertStatusToJniErrorCodeForSeries(STATUS status)
{
    PROGRAM_GROUP_ERROR_ENUM retval = PROGRAM_GROUP_ERROR_UNKNOWN;

    EPGE_ENTRY_DBG(("convertStatusToJniErrorCodeForSeries "));

    switch(status)
    {
        case OK:
            retval = (PROGRAM_GROUP_ERROR_ENUM)OK;
            break;
        case FEATURE_NOT_SUPPORTED:
            retval = PROGRAM_GROUP_ERROR_FEATURE_NOT_SUPPORTED;
            break;
        case APPMGR_VOD_IP_CONNECTIVITY_LOST:
            retval = PROGRAM_GROUP_ERROR_NO_IP_NETWORK_CONN;
            break;
        case APPMGR_VOD_ON_DEMAND_SERVER_NOT_SET:
            retval = PROGRAM_GROUP_ERROR_ON_DEMOND_SERVER_NOT_SET;
            break;
        case APPMGR_VOD_ON_DEMAND_SERVERS_NOT_AVAILABLE:
            retval = PROGRAM_GROUP_ERROR_ON_DEMOND_SERVER_NOT_AVAILABLE;
            break;
        case APPMGR_VOD_TFTP_REQUEST_ERROR:
        case APPMGR_VOD_TFTP_BAD_REQUEST:
            retval = PROGRAM_GROUP_TFTP_REQUEST_ERROR;
            break;
        case APPMGR_VOD_MEMORY_REQUEST_ERROR:
            retval = PROGRAM_GROUP_MEMORY_REQUEST_ERROR;
            break;
        case ILLEGAL_PARAMETER:
        case APPMGR_VOD_DEMAND_SI_ERROR:
        case APPMGR_VOD_INVALID_FILENAME:
        case APPMGR_VOD_RETURN_BUFFER_NOT_VALID:
        case ERROR:
        default:
            retval = PROGRAM_GROUP_ERROR_UNKNOWN;
            break;
    }

    EPGE_DBG(("convertStatusToJniErrorCodeForSeries -> status = %d, retval = %d ", status, retval));

    EPGE_EXIT_DBG(("convertStatusToJniErrorCodeForSeries "));

    return (jint)retval;
}


/******************************************************************************
 *
 * Function    :   RemoveLanguageCode
 *
 * Description :
 *
 * Parameters  :
 *
 * Returns     :
 *
 * ******************************************************************************/
UBYTE* RemoveLanguageCode(UBYTE *title_match_string)
{
    UBYTE* retval = NULL;

    EPGE_ENTRY_DBG(("RemoveLanguageCode "));

    switch(*title_match_string)
    {
    case DVB_ARABIC_PRE   :
    case DVB_HEBREW_PRE   :
    case NDS_REVERSED_HEBREW :
        retval = (title_match_string + 1); /*to remove lang code +1 is placed */
        break;
    default :
        retval = title_match_string;
        break;
    }

    EPGE_DBG(("RemoveLanguageCode -> *title_match_string = %d, retval = %d ", *title_match_string, retval));

    EPGE_EXIT_DBG(("RemoveLanguageCode "));

    return (retval);
}
