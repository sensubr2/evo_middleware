/******************************************************************************
*           Copyright (c) 2006       : NDS                                    *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  ITV Event Handling.                                 *
*  File Name           :  itvevent.c                                          *
*  Author              :  Franklin Suvi Jesudhas                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This file contails all the event handling functions *
*                         related to interactive module.                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   FranklinJ  $$Date:   July 07 2011 10:57:12   *
*                                                                             *
******************************************************************************/


/* Common Includes */
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "n3t309.h"

/* Core Includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apigfx.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicaci.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine Includes */
#include "cfg.h"
#include "appbase.h"
#include "apimodem.h"
#include "transportstream.h"
#include "istorage.h"
#include "states.h"
#include "itvevent.h"
#include "system.h"
#include "remotebook.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_ITVEVENT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static void RestoreBackgroundColor(void);

#ifndef DISABLE_INTERACTIVE_HANDLING

STATUS ITVEVENT_IVGHandler(ULONG event, void *payload)
{
    IVG_EVENT_PAYLOAD_DATA *pl = (IVG_EVENT_PAYLOAD_DATA *)payload;
    int ivg_status = IVG_STATUS_INVALID_PARAMETERS;
    unsigned char data = 0;
    int length = sizeof(data);
    BOOLEAN bIgnore = FALSE;

    if ((payload != NULL) && (event == EV_CA_IVG_STATUS))
    {
        /* If we are currently showing interactive */
        if (ENGAPIStatesGetApplicationType() == A_ITV)
        {
            /* Query whether there is a card problem */
            ivg_status = iVG_GetCaProperties(pl->request_handle, IVG_IS_CARD_PROBLEM, &length, &data);

            if (ivg_status == IVG_STATUS_OK)
            {
                /* If there is no card problem */
                if (data == IVG_CARD_OK)
                {
                    /* Query whether there is a parental rating problem */
                    ivg_status = iVG_GetCaProperties(pl->request_handle, IVG_IS_RATING_LIMIT_EXCEEDED, &length, &data);

                    if (ivg_status == IVG_STATUS_OK)
                    {
                        /* If there is no rating problem */
                        if (data == IVG_NO_LIMIT_PROBLEM)
                        {
                            /* Query the access status */
                            ivg_status = iVG_GetCaProperties(pl->request_handle, IVG_CA_STATUS, &length, &data);

                            if (ivg_status == IVG_STATUS_OK)
                            {
                                /* If access is allowed */
                                if (data == IVG_CA_ACCESS_ALLOWED)
                                {
                                    /* Flag that we need to ignore this CA status event */
                                    bIgnore = TRUE;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    /* If we are not ignoring this event and the N3T309 queries succeeded */
    if (!bIgnore && (ivg_status == IVG_STATUS_OK))
    {
        ApplicationExitInteractive();
    }

    return OK;
}
#endif
STATUS ITVEVENT_OnApplicationExit(void)
{
    EPGE_ENTRY_DBG(("ITVEVENT_OnApplicationExit"));
	
    RestoreBackgroundColor();
    /*restoring the mute status*/
    SYSTEM_RestoreMuteStateOnITVExit();
    EPGE_EXIT_DBG(("ITVEVENT_OnApplicationExit"));
    return OK;
}

static void RestoreBackgroundColor(void)
{
    OSDYUVCOLOUR        bg_colour={24, 128, 128, 0xD8}; /* black */

    /* Get the client configured backgroud colour. */
    CLIENT_GetDefaultBackgroundColour(&bg_colour);
    /* Set the background plane colour. */	 
    APISetBackground(&bg_colour);
}

