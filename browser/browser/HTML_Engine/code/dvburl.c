/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  DVB URL handler
*  File Name           :  dvburl.c
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.13  $$Author:   kings  $$Date:   Mar 17 2003 10:51:06  $
*
******************************************************************************/

#include <string.h> /* for strcmp */
#include <ctype.h> /* for toupper */

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"

#ifdef OUTPUT_DEBUG_INFO
#include "browser.h"
#endif
#include "dvburl.h"

#define IS_HEX(c)   (isdigit(c) || ((tolower(c)>='a') && (tolower(c)<='f')))

#define HEX_TO_DEC(c)   (isdigit(c) ? (c-'0') : ((tolower(c)-'a')+10))

static USHORT ParseHex(UBYTE **ppURL);

/* dvb://network_id.[ts_id].service_id.component_tag1 */

#define INVALID_COMPONENT_TAG 0xFFFF

void HandleDVBURL(UBYTE *szURL)
{
    USHORT  network_id=0;
    USHORT  ts_id=0;
    USHORT  service_id=0;
    USHORT  component_tag1=INVALID_COMPONENT_TAG;
    USHORT  component_tag2=INVALID_COMPONENT_TAG;
    UBYTE   *pURL = szURL;
    TAG     tempConn;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("HandleDVBURL(%s)\n", szURL);
#endif

    pURL += 4; /* Should be pointing to // */
    if ((*pURL == '/') && (*(pURL+1) == '/'))
    {
        pURL += 2; /* Should be pointing to network_id */
        network_id = ParseHex(&pURL);

        if (*pURL == '.')
        {
            pURL++; /* Should be pointing to ts_id or . */
            ts_id = ParseHex(&pURL);

            if (*pURL == '.')
            {
                pURL++; /* Should be pointing to service_id */
                service_id = ParseHex(&pURL);

                if (*pURL == '.')
                {
                    pURL++; /* Should be pointing to component_tag1 */
                    component_tag1 = ParseHex(&pURL);
                    if (*pURL == '&')
                    {
                        pURL++; /* Should be pointing to component_tag2 */
                        component_tag2 = ParseHex(&pURL);
                    }
                    /* else if (*pURL == '.') */
                    /* ==> pointing to event constraint which isn't supported */
                }
            }
        }
    }

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("HandleDVBURL - n_id=0x%x, ts_id=0x%x, serv_id=0x%x, comp_id1=0x%x, comp_id2=0x%x\n",
                            network_id, ts_id, service_id, component_tag1, component_tag2);
#endif

    /* TODO : for XTV(API4) this needs re-writing afor component selection after
       service selection is successful */
    APPMGRGetCurrentXConnection (&tempConn);
    /* NB: Define a slightly non-standard case where n_id and s_id == 0 means "the current service" */
    if (((network_id!=0) && (service_id!=0))
        || (component_tag1 != INVALID_COMPONENT_TAG) || (component_tag2 != INVALID_COMPONENT_TAG))
    {
        SERVICE_REF current_serv_ref;
        SERVICE_STATUS service_status;

        if (APPMGRServiceCurrentServiceStatus(&current_serv_ref, &service_status, tempConn)==OK)
        {
            SERVICE_REF new_serv_ref;

            if (ts_id==0)
            {
                /* ts_id is optional in the dvb: URL */
                ts_id = current_serv_ref.transport_stream_id;
            }
            if ((network_id==0) && (service_id==0))
            {
                /* 0..0 means current service (as defined by me, not DVB) */
                network_id = current_serv_ref.original_network_id;
                service_id = current_serv_ref.service_id;
            }

            /* If the requested service is the current service and a component is required,
               then just change the component */
            if((network_id == current_serv_ref.original_network_id)
                && (ts_id == current_serv_ref.transport_stream_id)
                && (service_id == current_serv_ref.service_id)
                && (component_tag1 != INVALID_COMPONENT_TAG))
            {
                VIDEO_STOP_MODES mode;

                /* For smoother component selection set freeze frame rather than black */
                APPMGRServiceGetCurrentFreezeFrameMode(&mode, tempConn);
                APPMGRServiceSetCurrentFreezeFrameMode(FZ_FRAME, tempConn);

                if (component_tag1 != INVALID_COMPONENT_TAG)
                {
                    APPMGRServiceSelectComponent(&current_serv_ref, (UBYTE)component_tag1, tempConn); /* select the AV component */
                }
                if (component_tag2 != INVALID_COMPONENT_TAG)
                {
                    APPMGRServiceSelectComponent(&current_serv_ref, (UBYTE)component_tag2, tempConn); /* select the AV component */
                }
                APPMGRServiceSetCurrentFreezeFrameMode(mode, tempConn);
            }
            else
            {
                new_serv_ref.original_network_id = network_id;
                new_serv_ref.transport_stream_id = ts_id;
                new_serv_ref.service_id = service_id;

#ifdef OUTPUT_DEBUG_INFO
                DEBUG_OutputDebugString("HandleDVBURL - current_serv_ref = {0x%x, 0x%x, 0x%x}\n",
                    current_serv_ref.original_network_id, current_serv_ref.transport_stream_id, current_serv_ref.service_id);
                DEBUG_OutputDebugString("HandleDVBURL - new_serv_ref = {0x%x, 0x%x, 0x%x}\n",
                    new_serv_ref.original_network_id, new_serv_ref.transport_stream_id, new_serv_ref.service_id);
#endif

                /* We now have a new service reference which may or may not be the same as the current one */
                /* (but reselecting it won't hurt and may reset the current non-standard video/audio components) */
                /* Also, we may have two new video/audio component selectors (or indeed data/teletext etc. - we don't know!) */
                if ((component_tag1!=INVALID_COMPONENT_TAG) || (component_tag2!=INVALID_COMPONENT_TAG))
                {
                    APPMGRServiceEnableComponent(CT_VIDEO, FALSE, tempConn); /* disable video */
                    APPMGRServiceEnableComponent(CT_AUDIO, FALSE, tempConn); /* disable audio */
                }

                APPMGRServiceSelectService(&new_serv_ref, tempConn);

                if (component_tag1!=INVALID_COMPONENT_TAG)
                {
                    APPMGRServiceSelectComponent(&new_serv_ref, (UBYTE)component_tag1, tempConn); /* select the AV component */
                }
                if (component_tag2!=INVALID_COMPONENT_TAG)
                {
                    APPMGRServiceSelectComponent(&new_serv_ref, (UBYTE)component_tag2, tempConn); /* select the AV component */
                }

                if ((component_tag1!=INVALID_COMPONENT_TAG) || (component_tag2!=INVALID_COMPONENT_TAG))
                {
                    APPMGRServiceEnableComponent(CT_VIDEO, TRUE, tempConn); /* enable video */
                    APPMGRServiceEnableComponent(CT_AUDIO, TRUE, tempConn); /* enable audio */
                }
            }
        }
    }
}

static USHORT ParseHex(UBYTE **ppURL)
{
    USHORT ret=0;
    UBYTE numbytes=0;

    while (IS_HEX(**ppURL) && (numbytes<4))
    {
        ret*=16;
        ret+=(USHORT)HEX_TO_DEC(**ppURL);
        (*ppURL)++;
        numbytes++;
    }

    return(ret);
}

