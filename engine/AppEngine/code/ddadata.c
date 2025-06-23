/********************************************************************************
 *           Copyright (c) 2019 Synamedia. All rights reserved.                 *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in Synamedia.                       *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        : AppEngine                                             *
 *  Task/Module Name    : Detect Distrupt Agent data                            *
 *  File Name           : ddadata.c                                             *
 *  Author              : Basavantakuma                                         *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : Module to support the DDA data collection             *
 *                                                                              *
 ********************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"
#include "deviceman.h"

/* API includes */
#include "type.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "locator.h"
#include "apisienq.h"
#include "service_common.h"

#include "ap_mw_client_event.h"
/* AppEngine includes */
#include "streamstate.h"
#include "ddadata.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_DDADATA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/******************Internal defines used**************************************/

/******************Global and function scope varaibales **********************/

/******************Static Function Declarations**************************************/
static STATUS HandleLocInfoEvent(_out_ MW_CLIENT_LOCATOR_INFO *locator_info);
/******************Function External to APPEngine*****************************/
void ENGAPILogDdaData(_in_ DDA_DATA *dda_data)
{
    MW_CLIENT_CHANNEL_CHANGE_INFO channel_info = {0};
    LOCATOR locator = {0};
    EPG_SERVICE_INFO epg_serv_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPILogDdaData"));

    if (NULL != dda_data)
    {
        /* populate the channel_info data */
        channel_info.act_of_channel_change = dda_data->act_of_change;

        /*COMMENT: pass event loc */
        if (XSTATUS_OK == ENGAPIStreamStateGetCurrentDecoderLocator(&locator))
        {
            channel_info.locator = locator;
            /* Note: As of now implemented for only optimized service list */
            if (OK == ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&locator, &epg_serv_info))
            {
                channel_info.channel_id = epg_serv_info.actual_channel_num;
            }
        }

        /* Post channel change status to mw client*/
        EPGE_DBG(("ENGAPILogDdaData: calling APILogChannelChangeData channel_id = %d, act_of_channel_change = %d, loc_type = %d",
            channel_info.channel_id, channel_info.act_of_channel_change, channel_info.locator.loc_type));
        APILogChannelChangeData(&channel_info);
    }

    EPGE_EXIT_DBG(("ENGAPILogDdaData:"));
}

/******************Function Internal to APPEngine*****************************/

void DDADATA_Init(void)
{
    EPGE_DBG(("DDADATA_Init"));
    /* Register information function required by MW_CLIENT component */
    APIRegisterInfoFunctions(MW_CLIENT_INFO_LOC, (MW_CLIENT_INFO_FUNC) HandleLocInfoEvent);
}

/******************Static Functions *****************************/

static STATUS HandleLocInfoEvent(_out_ MW_CLIENT_LOCATOR_INFO *locator_info)
{
    STATUS status = ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    if (OK == (status = ENGAPIStreamStateGetCurrentDecoderLocator(&locator_info->locator)))
    {
        EPGE_DBG(("HandleLocInfoEvent current locator Type:%d", locator_info->locator_type));
        locator_info->locator_type = locator_info->locator.loc_type;
        if (locator_info->locator_type == LOCATOR_TYPE_XTV_EVENT)
        {
            ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);
            EPGE_DBG(("HandleLocInfoEvent Stream Type:%d", stream_type));
            if ((stream_type == STREAM_TYPE_PLAYBACK) ||
                (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
            {
                STREAMSTATE_GetCurrentDecoderServiceLocator(&locator_info->locator);
            }
        }
    }
    return status;
}

