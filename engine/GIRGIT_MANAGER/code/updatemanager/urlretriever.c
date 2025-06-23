/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :  LoaderFactory                                       *
*  File Name           :  urlretriever.c                                     *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:           $$Author:                   $$Date:                 $ *
*                                                                             *
*******************************************************************************/
#include <stdio.h>
#include <string.h>
#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"

#include "girgitmanager.h"
#include "girgitcontrol.h"
#include "girgitconfig.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "updatemanager.h"
#include "urlretriever.h"

#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_URLRETRIEVER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

GiM_STATUS URLRETRIEVER_GetURLFromGirgitLocator(GIRGIT_LOCATOR* girgit_locator)
{
    GiM_STATUS              status          = GiM_ERROR;
    GIRGIT_SERVICE_REF      serv_ref        = {0};
    GIRGIT_URI              girgitURI       = {0};
    UBYTE table_type = 0;
    E_DATA_SOURCE  data_source = DATA_SOURCE_LAST;
    BOOLEAN is_tuner_required = FALSE;
#ifdef FEATURE_MHC_SUPPORT
    GiM_MHC_APP_INFO app_info;
    UBYTE       *file_name  = NULL;
    UBYTE       *app_name  = NULL;
    UBYTE       *temp_name  = NULL;
#endif

    GiM_ENTRY_DBG(("URLRETRIEVER_GetURLFromGirgitLocator()"));
    GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: girgit_locator = 0x%x", girgit_locator));
    if(NULL != girgit_locator)
    {
        GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: locator mode = %s", GiMLOG_LocateMode(girgit_locator->mode)));
        switch (girgit_locator->mode)
        {
            case GIRGIT_LOCATE_MODE_URI_REF:
            {
                girgitURI = girgit_locator->loc.uri;
                is_tuner_required = GiMUtil_isTunerRequiredForLocator(girgit_locator);
                status = GIM_FILESYSTEM_GetDataSource(girgitURI.URI,&data_source);
                GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: URILength =%d URI =%s \t is_tuner_required = %s",girgitURI.uriLen,girgitURI.URI,GiMLOG_BooleanStatus(is_tuner_required)));

                if(is_tuner_required == TRUE)
                {
                    GiMUtil_GetServiceLocatorFormURI(girgitURI.URI,&serv_ref);
                    status = GiM_Tune(&serv_ref);
                    GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: GiM_Tune = %s",GiMLOG_Status(status)));
                }
#ifdef FEATURE_MHC_SUPPORT
                if((status == GiM_OK) && (data_source == DATA_SOURCE_MHC))
                {
                    /*mhc://appName/startFileName/dvb://NWID.TSID.SID*/
                    GiM_StrChr((const UBYTE*)girgitURI.URI,'/',&app_name);
                    GiM_StrChr((const UBYTE*)(app_name+2),'/',&file_name);
                    GiM_StrnCpy(app_info.app_name,(app_name+2),(file_name-app_name-1));
                    GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: app_name = %s",app_info.app_name));

                    GiM_StrCpy(app_info.start_file_name,(const UBYTE*)"mhc://");
                    if(GiM_StrChr((const UBYTE*)(file_name+1),'/',&temp_name) == GiM_OK)
                    {
                        strncat((char *)app_info.start_file_name,(const char *)(file_name+1),(temp_name-file_name-1));
                    }
                    else
                    {
                        GiM_StrCat(app_info.start_file_name,(file_name+1));
                    }
                    GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: start_file_name = %s\n",app_info.start_file_name));

                    app_info.max_open_files = 2;
                    status |= GIM_FILESYSTEM_CreateMHCClient(&app_info,is_tuner_required);
                }
                else
#endif
                if(is_tuner_required == FALSE)
                {
                    status = UPDATEMANAGER_HandleGirgitEvent(GiM_EV_GIRGIT_URL, &girgitURI);
                }

                if(GiM_OK == status)
                {
                    status = GiM_ASYNCHRONOUS;
                }
                GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: GiM_Callback_Handler : EV_OFS_START_URL_TRIGGER status =%d",status));
            }
            break;

            case GIRGIT_LOCATE_MODE_BAT:
            case GIRGIT_LOCATE_MODE_NIT:
            {
                GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: linkage_id = 0x%x", girgit_locator->loc.linkage_id));

                table_type = (UBYTE)(girgit_locator->mode + 1); /*Table type enum start from 1*/

                status = GiM_GetLinkageService(table_type,girgit_locator->loc.linkage_id,&serv_ref);
                GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: GiM_GetLinkageService : status = %s \t service_id = 0x%x  \t transport_stream_id = 0x%x \t original_network_id = 0x%x",
                    GiMLOG_Status(status), serv_ref.service_id, serv_ref.transport_stream_id, serv_ref.original_network_id));

                status |= GiM_Tune(&serv_ref);
                GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: GiM_LiveTune : status = %s", GiMLOG_Status(status)));

                /* Make the return status as async. */
                if(GiM_OK == status)
                {
                    status = GiM_ASYNCHRONOUS;
                }
                else
                {
                    GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: Error in tuning"));
                }
            }
            break;

            case GIRGIT_LOCATE_MODE_SERVICE_REF:
            {
                GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: service_id = 0x%x \t transport_stream_id = 0x%x \t original_network_id = 0x%x",
                                                                    girgit_locator->loc.serv_ref.service_id,
                                                                    girgit_locator->loc.serv_ref.transport_stream_id,
                                                                    girgit_locator->loc.serv_ref.original_network_id));

                status = GiM_Tune(&(girgit_locator->loc.serv_ref));
                GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: GiM_LiveTune : status = %s", GiMLOG_Status(status)));

                /* Make the return status as async. */
                if(GiM_OK == status)
                {
                    status = GiM_ASYNCHRONOUS;
                }
                else
                {
                    GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: Error in tuning"));
                }
            }
            break;

            default:
                break;
        }
    }

    GiM_DBG(("URLRETRIEVER_GetURLFromGirgitLocator :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("URLRETRIEVER_GetURLFromGirgitLocator()"));

    return status;
}

