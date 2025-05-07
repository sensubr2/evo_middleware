/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: API
*  File Name           :  apidbm.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  API function to enable-disable the acquisition of
*                         some SI tables. The access to the data inside those
*                         tables is done through the DVBSI module.
*                         Although this is a multistreaming Core, all these
*                         tables are going to be acquired in only one
*                         xconnection (live-viewing or live-pause), so
*                         the application doesn't have to give the xconnection
*                         number.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.32  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:48:56  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#ifndef CLOCKS_PER_SEC
#include <time.h>
#endif /* CLOCKS_PER_SEC */
#ifdef ENABLE_EMD_SUPPORT
#include <stdint.h>
#endif /*ENABLE_EMD_SUPPORT */


/*General  Include */
#include "type.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
#include "xtvtypes.h"
#include "x37_ctlg.h"

/*HDI Include*/
#include "hditype.h"
#include "hdisectn.h"
#include "device.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

#ifdef ENABLE_EMD_SUPPORT
#include "system_common.h"
#endif /*ENABLE_EMD_SUPPORT */

/*API Include*/
#include "apitype.h"
#include "apidbm.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apiinit.h"
#include "api_cmm.h"
#if (defined(CDB_USED) || defined(EITSC_FLASH_STORAGE))
#include "apisienq.h"
#include "apidbm.h"
#include "apicdb.h"
#endif

#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"

#include "apisienq.h"
#include "apicdb.h"/*remove this once cdb api is moved to engine*/
#include "dbm_svm.h"
#include "locator.h"
#ifdef ENABLE_EMD_SUPPORT
#include "service_common.h"
#endif /*ENABLE_EMD_SUPPORT */

/*Intermodule Include*/
#include "coredbg.h"
#include "xt_t048.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dbconfig.h"
#include "rtc.h"
#include "database.h"
#include "ca_core.h"
#include "xconn.h"
#include "enqutils.h"
#include "dvb.h"
#include "core_cfg.h"
#if (defined(CDB_USED) || defined(EITSC_FLASH_STORAGE))
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "cdb.h"
#endif
#ifdef NORTH_AMERICAN_CABLE
#include "oob_nq.h"
#endif /* NORTH_AMERICAN_CABLE */
#include "svmmhsi.h"
#include "coredbg.h"
#include "private_data.h"
#include "sienq.h"
#ifdef ENABLE_EITDB_SUPPORT
#include "eitdb_norm.h"
#endif
#include "si_nq.h"
#include "oob.h"
#include "mem_obj.h"
#include "crcommon.h"
#include "cal_sienq.h"
#include "cal_common.h"
#include "nwplbsi.h"
#include "dbm_if.h"

#ifdef ENABLE_EMD_SUPPORT
#include "db_client_api.h"
#include "service_db_cfg.h"
#include "service_api.h"
#include "xtt_833.h"
#include "service_internal.h"
#include "service_db.h"
#endif /*ENABLE_EMD_SUPPORT */


/*Intramodule Include*/
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "dbman.h"
#ifdef PPV_MULTIOFFER_SUPPORT
#include "cmi_cmm.h"
#include "moextend.h"
#endif /* PPV_MULTIOFFER_SUPPORT */

#include "bat_tb.h"

#ifdef  EITSC_FAST_LOAD
#include "apisienq.h"
#include "eitscfl.h"
SVC_LIST svc_list_head[MAX_NUM_SERVICES] = {{{0,0,0},{0,0,0,0},0,NULL}};
#endif

#if (defined (ENABLE_EITPF_OTHERS_SUPPORT) || defined (EITSC_OPEN_FILTER_MONITORING))
#include "ts_db.h"
#include "svc_db.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT/EITSC_OPEN_FILTER_MONITORING */

#include "eitsc_tb.h"

#ifdef SKEVT_B_SCHEDULE
#include "skevtb_tb.h"
#endif

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
#include "eitpfo_tb.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef IP_CMDC_SI_CLIENT
#include "null_cons_desc.h"
#endif

/* NIT passphrase */
NIT_PASSPHRASE mw_nit_passphrase[MAX_NUM_NIT_PASSPHRASES];

/* Signed NIT feature is not supported by default. This flag will be set to TRUE only upon
 * registration of first passphrase by application */
BOOLEAN signed_nit_feature_support = FALSE;

/* BAT passphrase */
BAT_PASSPHRASE mw_bat_passphrase[MAX_NUM_BAT_PASSPHRASES];

/* Signed BAT feature is not supported by default. This flag will be set to TRUE only upon
 * registration of first passphrase by application */
BOOLEAN signed_bat_feature_support = FALSE;

/* CQ 881507 */
#define MSG_Q_MAX_NO_OF_RETRY   (3)   /* Maximum number of retries allowed for EIT Fast load. */

/* Handle to manage PMT requested using CASM interface when xconnection is playback */
typedef struct
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t id;
#else
    unsigned int id;
#endif
    ST_AVAILABLE_FN_CLBCK FnSTAvailable;
    XCONNECTION xconnection;
    DB_ACCESS_CONTROL access;
    USHORT table_id_extension;
} PLAYBACK_HANDLE;

#define NUM_PLAYBACK_HANDLES      (4)    /* To support multiple playback support. This is equal to MAX_CONTEXT */
PLAYBACK_HANDLE playback_handles[NUM_PLAYBACK_HANDLES] =
{
    {
        0,
        NULL,
        XCONNECTION_INVALID,
        {
            NULL,
            NULL,
            NULL,
            0,
            0,
        },
        0
    }
};


#define NUM_SUB_TABLE_HANDLES 64 /* preferably make a power of 2 */
SUB_TABLE_HANDLE subtable_handles[NUM_SUB_TABLE_HANDLES] =
{
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    },
    {
        0,
        NULL,
        NULL
    }
};


#ifdef ENABLE_NWFILE_PLAYBACK
#define NUM_NWF_PBK_SUB_TABLE_HANDLES (8)
NWF_PLBK_ST_HANDLE nwf_pbk_sub_table_handles[NUM_NWF_PBK_SUB_TABLE_HANDLES] = {{0},};
#endif /* ENABLE_NWFILE_PLAYBACK */

/* variable to assign new handle id without reusing numbers untill overflow */
static unsigned int global_handle_id = 0;

#ifndef ENABLE_MHSI_SUPPORT
static BOOLEAN global_subtables_added = FALSE;
/* CQ 1477442: MiniGuide feature */
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
static BOOLEAN global_eitpfo_subtables_added = FALSE;
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#endif /* ENABLE_MHSI_SUPPORT */

static USHORT current_bouquet_id = 0;

extern STATUS GetFrontendTypes(FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types);


#ifndef CORE_DISABLE_DVBSI
ULONG g_number_eit_sched_sub_tables = 0;

static STATUS ProcessScheduleOrder(TABLE_ACCESS start_use_end, SERVICE_REF *service_ref);
#endif /* !CORE_DISABLE_DVBSI */
STATUS PostScheduleMessage(const SERVICE_REF *service_ref, TABLE_TYPE table);
/* Playback implementation of SI generic access functions */
static HANDLE EnableSISubTablePlayback(TAG connection, UBYTE table_id, USHORT table_id_extension, void (*FnSTAvailable)(HANDLE handle));
static void DisableSISubTablePlayback(HANDLE handle);
BOOLEAN SubTablePlayback(HANDLE handle);
static STATUS CreateSection(SECTION **section, UBYTE *section_data);

#ifdef EITSC_FAST_LOAD
static STATUS AddToSvcListHead(const SERVICE_REF * service_ref);
STATUS RemoveFromSvcListHead(const SERVICE_REF * service_ref);
static BOOLEAN FindInSvcListHead(const SERVICE_REF *service_ref);
static STATUS RemoveAllFromSvcListHead();
static void InitSvcNode(SVC_LIST *svc_node, const SERVICE_REF *service_ref);

SVC_LIST *svc_list_head_ptr = NULL;
#endif

#ifdef AZ_MODULE
extern STATUS EnableAzTable(USHORT identity,TABLE_TYPE table);
extern STATUS DisableAzTable(USHORT identity,TABLE_TYPE table);
#endif

STATUS EnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table);

#ifdef ENABLE_EMD_SUPPORT
STATUS DisableAllEitServices(TABLE_TYPE table, EIT_LIST_TYPE eit_list_types);
#else
STATUS DisableAllEitServices(TABLE_TYPE table);
#endif

#ifdef ENABLE_NWFILE_PLAYBACK

static void AssocNwfPbkSubtableToHandle(NWF_PLBK_ST_HANDLE *sub_table_handle, PMT_NWF_PLBK_CTRL *pmt_control);


static void ResetNwfPbkSubTableHandle(NWF_PLBK_ST_HANDLE * handle);
NWF_PLBK_ST_HANDLE *GetFreeNwfHandle(void (*FnSTAvailable)(HANDLE tag));
#endif /* ENABLE_NWFILE_PLAYBACK */

static void SetCurrentBouquetID(ADDITIONAL_BOUQUET_INFO*  bouquet_info);
#ifdef ENABLE_MHSI_SUPPORT
static STATUS MHSIEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table);
#endif /* ENABLE_MHSI_SUPPORT */

#ifdef IP_CMDC_SI_CLIENT
static STATUS CMDCEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table);
#endif /* IP_CMDC_SI_CLIENT */

extern STATUS XCGetNwProducerSubTypeByXconn(XCONNECTION xconnection, NWF_PLAYBACK_TYPE *nw_prod_sub_type);

BOOLEAN IsService3rdParty(USHORT network_id);
/*******************************************************************************
 *
 *  Function Name : DBM_GetBouquetId
 *  Description   : Get the current bouquet id
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : bouquet ID
 *
 ******************************************************************************/
USHORT DBM_GetBouquetId(void)
{
    return(current_bouquet_id);
}

/*******************************************************************************
 *
 *  Function Name : DBM_SetBouquetId
 *  Description   : Set the current bouquet id
 *
 *  Parameters    : bouquet_id
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void DBM_SetBouquetId(USHORT bouquet_id)
{
    current_bouquet_id = bouquet_id;
}

/*******************************************************************************
 *
 *  Function Name : APIEnableBouquet
 *  Description   : Enable the acquisition of the BAT.
 *
 *  Parameters    : USHORT bouquet_id
 *  Changes       : None. They will be done by the "Action" function.
 *  Returns       : Value returned by the "Action" function.
 *
 ******************************************************************************/
STATUS APIEnableBouquet(USHORT bouquet_id)
{
  STATUS status;
  STATUS api_status = ERROR;
  DBM_PL_ENABLE_BOUQUET ev_pl;
  ULONG ret_ev;
  DBM_PL_SYNC_RETURN ret_pl;

  CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIEnableBouquet","Register Bouquet Id(%u)",bouquet_id));

  ev_pl.bouquet_id = bouquet_id;

  status = OSQEasyPostSync(&ev_pl,
                           sizeof(ev_pl),
                           DBM_EV_QUEUE,
                           APP_TASK,
                           DBM_TASK,
                           DBM_EV_ENABLE_BOUQUET,
                           &ret_ev,
                           &ret_pl,
                           sizeof(ret_pl));

  if(status == OK)
  {
    api_status = ret_pl.status;

    if(api_status == OK)
    {
      current_bouquet_id = bouquet_id;
    }
  }

  CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIEnableBouquet","Exit"));
  return(api_status);
}


/*******************************************************************************
*
*  Function Name : APIEnableBouquetEx
*  Description   : Enable/Disable the acquisition of the BAT.
*  Parameters    : [in] ADDITIONAL_BOUQUET_INFO* bouquets,
*                  [in] USHORT no_of_bouquets
*  Returns       : Value returned by the "Action" function.
*  Comments      : Asynchronous
*******************************************************************************/
STATUS APIEnableBouquetEx(ADDITIONAL_BOUQUET_INFO* bouquets, USHORT no_of_bouquets)
{
    STATUS ret_status = ILLEGAL_PARAMETER;
    DBM_PL_ENABLE_BOUQUET_EX ev_pl;
    USHORT indx;
    DBM_PL_DISABLE_BOUQUET ev_disable_pl;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN ret_pl;

    /* currently max no_of_bouquets supporrted is 2 */
    if((bouquets != NULL) && (no_of_bouquets > 0) && (no_of_bouquets <= MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED))
    {
        for(indx = 0; indx < no_of_bouquets; indx++)
        {
            if(bouquets[indx].action == COMMENCE_BOUQUET)
            {
                if(SetBouquetInfo(&bouquets[indx]) == OK)
                {
                    (void)memset(&ev_pl, 0, sizeof(ev_pl));

                    ev_pl.bouquet_id = bouquets[indx].bouquet_id;
                    ev_pl.source = bouquets[indx].source;
                    ev_pl.action = bouquets[indx].action;

                    SetCurrentBouquetID(&bouquets[indx]);

                    (void)OSQEasyPost(&ev_pl, sizeof(ev_pl), DBM_EV_QUEUE, APP_TASK, DBM_TASK, DBM_EV_ENABLE_BOUQUET_EX);

                    ret_status = OK;
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIEnableBouquetEx", "ERROR: SetBouquetInfo Failed"));
                }
            }
            else if(bouquets[indx].action == FREE_BOUQUET)
            {
                if(ResetBouquetInfo(&bouquets[indx]) == OK)
                {
#ifdef IP_CMDC_SI_CLIENT
                    if(bouquets[indx].source == IP_FRONTEND )
                    {
                        /* TO DO: remove BAT aquired out of band */
                        ret_status = PostDisableBouquetToCalTask();
                    }
                    else
#endif /*IP_CMDC_SI_CLIENT*/
                    {
                        /* currently there can be only one bouquet which is not ip,
                        in future, if multiple bouquet ids of supported, this needs to be modified */
                        /*ULive01126832:-CLONE of 995320: [Port to Main]Not able to complete FTI*/
                        ev_disable_pl.bouquet_id = bouquets[indx].bouquet_id;
                        ret_status = OSQEasyPostSync(&ev_disable_pl,
                                                        sizeof(ev_disable_pl),
                                                        DBM_EV_QUEUE,
                                                        APP_TASK,
                                                        DBM_TASK,
                                                        DBM_EV_DISABLE_BOUQUET,
                                                        &ret_ev,
                                                        &ret_pl,
                                                        sizeof(ret_pl));

                        if(OK == ret_status)
                        {
                            ret_status = ret_pl.status;
                        }
                }
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIEnableBouquetEx", "ERROR: ResetBouquetInfo Failed"));
                }
            }
        }/* end of for loop */
    }

    return ret_status;
}

/*******************************************************************************
*
*  Function Name : APITOTOffsetReceivedFromGatway
*  Description   : Receive updated TOT offset from Gateway .
*  Parameters    : [in] new tot offset value,
*
*  Returns       : Value returned by the "Action" function.
*  Comments      : Asynchronous
*******************************************************************************/

STATUS APISetTOTOffsetReceivedFromGatway(COUNTRY_CODE country, UBYTE region,LONG totOffset)
{
#ifndef ENABLE_MGW_IPC_TIME_SUPPORT
    STATUS ret_status = ILLEGAL_FEATURE;
#else
    STATUS ret_status = OK;
    DBM_PL_IPC_TOT_UPDATE ev_pl;

    ev_pl.country = country;
    ev_pl.region = region;
    ev_pl.tot_offset = totOffset;
    (void)OSQEasyPost(&ev_pl, sizeof(ev_pl), DBM_EV_QUEUE, APP_TASK, DBM_TASK, DBM_EV_IPC_TOT_UPDATE);
#endif
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : SetCurrentBouquetID
 *  Description   : Sets the Current Bouque Id if the Source is not IP_FRONTEND
 *
 *  Parameters    : None
 *  Changes       : None. They will be done by the "Action" function.
 *  Returns       : Value returned by the "Action" function.
 *
 ******************************************************************************/
static void SetCurrentBouquetID(ADDITIONAL_BOUQUET_INFO*  bouquet_info)
{
    if (IP_FRONTEND != bouquet_info->source)
    {
        DBM_SetBouquetId(bouquet_info->bouquet_id);
    }
}

/*******************************************************************************
 *
 *  Function Name : APIDisableBouquet
 *  Description   : Disable the acquisition of the BAT.
 *
 *  Parameters    : None
 *  Changes       : None. They will be done by the "Action" function.
 *  Returns       : Value returned by the "Action" function.
 *
 ******************************************************************************/
STATUS APIDisableBouquet(void)
{
  STATUS status;
  STATUS api_status = ERROR;
  DBM_PL_DISABLE_BOUQUET ev_pl;
  ULONG ret_ev;
  DBM_PL_SYNC_RETURN ret_pl;

  ev_pl.bouquet_id = current_bouquet_id;

  status = OSQEasyPostSync(&ev_pl,
                           sizeof(ev_pl),
                           DBM_EV_QUEUE,
                           APP_TASK,
                           DBM_TASK,
                           DBM_EV_DISABLE_BOUQUET,
                           &ret_ev,
                           &ret_pl,
                           sizeof(ret_pl));

  if(status == OK)
  {
    api_status = ret_pl.status;
  }
  return(api_status);
}

#ifdef EITSC_FAST_LOAD
/*****************************************************************************
Function:       FindInSvcListHead
Description:    Searches the service reference in service list
Parameters:     service_ref
Returns:        TRUE - if found
                FALSE - if not found
******************************************************************************/
static BOOLEAN FindInSvcListHead(const SERVICE_REF *service_ref)
{
    SVC_LIST *curr= svc_list_head_ptr;
    BOOLEAN status_found = FALSE;
    while (curr != NULL)
    {
        if ((service_ref->service_id == curr->svc_ref.service_id) &&
             (service_ref->transport_stream_id == curr->svc_ref.transport_stream_id) &&
            (service_ref->original_network_id == curr->svc_ref.original_network_id))
        {
                status_found = TRUE; /* found */
                break;
        }
        curr = curr->next;
    }
    return status_found; /* not found */
}

/*****************************************************************************
Function:       InitSvcNode
Description:    Initialise the sevice node.
Parameters:     svc_node,service_ref
Returns:        none
******************************************************************************/

static void InitSvcNode(SVC_LIST *svc_node, const SERVICE_REF *service_ref)
{
    svc_node->service_acq_status = SVC_LIST_STATE_ENABLED;
    svc_node->svc_ref.service_id = service_ref->service_id;
    svc_node->svc_ref.transport_stream_id= service_ref->transport_stream_id;
    svc_node->svc_ref.original_network_id= service_ref->original_network_id;
    svc_node->state[0] = (SERVICE_STATE)SVC_EMPTY; /*Day Offset 0 Acquistion Status*/
    svc_node->state[1] = (SERVICE_STATE)SVC_EMPTY;/*Day Offset 1 Acquistion Status*/
    svc_node->state[2] = (SERVICE_STATE)SVC_EMPTY;/*Day Offset 2 Acquistion Status*/
    svc_node->state[3] = (SERVICE_STATE)SVC_EMPTY;/*Day Offset 3 Acquistion Status*/
    svc_node->next = NULL;
}

/*****************************************************************************
Function:       AddToSvcListHead
Description:    Adds to the list
Parameters:     none
Returns:        OK - if successful
                ERROR - if timer not set
******************************************************************************/
static STATUS AddToSvcListHead(const SERVICE_REF *service_ref)
{
    USHORT main_index;
    USHORT status = ERROR;
    /* insert front operation */
    if (NULL != svc_list_head_ptr)
    {
        if (FindInSvcListHead(service_ref) == FALSE)
        {
            for(main_index=0;main_index<MAX_NUM_SERVICES;main_index++)
            {
                /* CQ 881507 : On bootup or language change from menu, find the svc list free slot
                 * and addit into service list head */
                if (!STATUS_SET(svc_list_head[main_index].service_acq_status, SVC_LIST_STATE_ENABLED))
                {
                    break;
                }
            }
            if (main_index < MAX_NUM_SERVICES)
            {

                EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddToSvcListHead","Added Service %d @ index %d\n",service_ref->service_id, main_index));

                /* CQ 881507 : On bootup or language change from menu update the service status as YES */
                InitSvcNode(&svc_list_head[main_index], service_ref);
                svc_list_head[main_index].next = svc_list_head_ptr;
                svc_list_head_ptr = &svc_list_head[main_index];
                g_svc_count++;
                status = OK;
            }
        }
    }
    else
    {
        svc_list_head_ptr = &svc_list_head[0];
        /* On bootup or language change from menu update the service status as YES */
        InitSvcNode(svc_list_head_ptr, service_ref);
        g_svc_count++;
        status = OK;
    }
    return status;
}

/*****************************************************************************
Function:       RemoveFromSvcListHead
Description:    Removes from the list
Parameters:     none
Returns:        OK - if successful
                ERROR - if failed
******************************************************************************/
STATUS RemoveFromSvcListHead(const SERVICE_REF *service_ref)
{
    USHORT status = ERROR;
    SVC_LIST *curr, *prev;

    prev = curr = svc_list_head_ptr;
    if (NULL == svc_list_head_ptr)
    {
        return status;
    }
    /* if it is first node */
    /* If the service triplet matches in the list, remove the same
     * and update the count appropriately
     */
    while (curr != NULL)
    {
        if ((curr->svc_ref.service_id == service_ref->service_id) &&
            (curr->svc_ref.transport_stream_id == service_ref->transport_stream_id) &&
            (curr->svc_ref.original_network_id == service_ref->original_network_id))
        {
            prev->next = curr->next;
            /* CQ 881507 : Reset the service status in the service list to NO while
                removing the services */
            curr->service_acq_status = SVC_LIST_STATE_DISABLED;
            status = OK;
            g_svc_count--;
            break;
        }
        prev = curr;
        curr = curr->next;
    }
    /*Check if the required node matches with the head node,
     *if it is matches head ptr needs to point to next node
     *as we remove the current node
     */
    if(curr == svc_list_head_ptr)
    {
        svc_list_head_ptr = svc_list_head_ptr->next;
    }
    return status;
}

/*****************************************************************************
Function:       RemoveAllFromSvcListHead
Description:    Removes All the services from the list
Parameters:     none
Returns:        OK - if successful
                ERROR - if failed
******************************************************************************/
static STATUS RemoveAllFromSvcListHead()
{
    SVC_LIST *curr;
    g_svc_count = 0;
    curr = svc_list_head_ptr;
    while(curr != NULL)
    {
        /* CQ 881507 : Update all service status as NO on removing
         * all services in the service list */
        curr->service_acq_status = SVC_LIST_STATE_DISABLED;
        curr = curr->next;
    }
    svc_list_head_ptr = NULL;

    return(OK);
}
#endif /*EITSC_FAST_LOAD*/

#ifdef ENABLE_MHSI_SUPPORT
/*****************************************************************************
Function:       MHSIEnableEitService
Description:
Parameters:     service_ref, table_type
Returns:        OK - if successful
                ERROR - if failed
******************************************************************************/
static STATUS MHSIEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    STATUS api_status = ERROR;

    if(table == EIT_SCHED)
    {
        if(SVM_MHSI_AddService(service_ref) == OK)
        {
            api_status = OK;
        }
    }
    else
    {
        api_status = EnableEitService(service_ref, table);
    }

    return(api_status);
}
#endif /* ENABLE_MHSI_SUPPORT */

#ifdef IP_CMDC_SI_CLIENT
/*****************************************************************************
Function:       CMDCEnableEitService
Description:
Parameters:     service_ref, table_type
Returns:        OK - if successful
                ERROR - if failed
******************************************************************************/
static STATUS CMDCEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    STATUS              api_status = ERROR;
    IP_DELIVERY_DESC_EX delivery_params = {0};
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    USHORT installation_mode = INVALID_MODE;
#endif

        /* check whether this is CMDC service */
        if((EIT_SCHED == table)&&
#ifdef ENABLE_EMD_SUPPORT
          /*ULive02344204 : Cal_EnableEITService should be
          called even for the broadcast services which are part of CMDC.
          For the service which are part of both broadcast as well as CMDC
          with same service reference EIT should be collected from CMDC for
          rich metadata as well as from broadcast*/
          (TRUE == DBS_DB_IsServiceTypeMatched(service_ref, DBS_DB_SERVICE_TYPE_IP)))
#else /*ENABLE_EMD_SUPPORT */
           (OK == GetNwfDeliveryParams(service_ref, &delivery_params)))
#endif
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "CMDCEnableEitService",
                        "Calling EnableEitService for IP"));

            api_status = Cal_EnableEitService(service_ref);
        }
#ifdef ENABLE_EMD_SUPPORT
        if (TRUE == DBS_DB_IsServiceTypeMatched(service_ref, DBS_DB_SERVICE_TYPE_SAT))
#else /*ENABLE_EMD_SUPPORT */
        else
#endif
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "CMDCEnableEitService",
                        "Calling EnableEitService for SAT"));
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
            APIGetInstallationMode(&installation_mode);
            if(IPMC_OTT_MODE == installation_mode)
            {
                api_status = Cal_EnableEitService(service_ref);
            }
            else
#endif
            {
                api_status = EnableEitService(service_ref, table);
            }
        }

    return(api_status);
        }
#endif /* IP_CMDC_SI_CLIENT */

/*******************************************************************************
 *
 *  Function Name : APIEnableEitService
 *  Description   : Enable the acquisition of the EIT subtable with the
 *                  infomation of the service given as parameter.
 *                  EIT-SCH and EIT-REF are being acquired as global tables
 *                  (no xconnecion necessary). The EIT-PF can be acquired in
 *                  several xconnections internally but from the application point of
 *                  view, it is a common table.
 *  Parameters    : SERVICE_REF *service_ref
 *                  TABLE_TYPE table
 *  Changes       : database table structures, scheduler strutures, etc.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    STATUS api_status = ERROR;
    /* 1117279 */
    /* NULL check for service_ref is handled*/
    if((service_ref != NULL) && (0 != service_ref->service_id))
    {
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIEnableEitService", "Enable EIT for ServRef(%u,%u,%u) TableType(%x)",
                service_ref->service_id,
                service_ref->transport_stream_id,
                service_ref->original_network_id,
                table));
#if defined (ENABLE_MHSI_SUPPORT)
        api_status = MHSIEnableEitService(service_ref, table);
#elif defined (IP_CMDC_SI_CLIENT)
        api_status = CMDCEnableEitService(service_ref, table);
#else
        api_status = EnableEitService(service_ref, table);
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
    }

    return(api_status);
}


/*******************************************************************************
 *
 *  Function Name : APIDisableEitService
 *  Description   : Disable the acquisition of the EIT subtable with the
 *                  infomation of the service given as parameter.
 *                  EIT-SCH and EIT-REF are being acquired as global tables
 *                  (no xconnecion necessary). The EIT-PF can be acquired in
 *                  several xconnections internally but from the application point of
 *                  view, it is a common table.
 *
 *  Parameters    : SERVICE_REF *service_ref
 *                  TABLE_TYPE table
 *  Changes       : database table structures, scheduler strutures, etc.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIDisableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    STATUS status = NOT_OK;
    STATUS api_status = ERROR;
    DBM_PL_DISABLE_EIT_SERVICE ev_pl;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN ret_pl;

#ifdef FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE
    if(EIT_SCHED == table)
    {
        status = RemoveOverridenAudioLangDataFromStorage(service_ref);
    }
#endif

#ifndef ENABLE_MHSI_SUPPORT
/*ULive01129497-CLONE of 586605: [Porting to main]Event list cached, needs to be updated,
whenever there is a change in epg language */
#if defined (IP_CMDC_SI_CLIENT)

    if((EIT_SCHED == table)&&
       (OK == Cal_DisableEitService(service_ref)))
    {/* cmdc service */
        CAL_MSG_L2((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "APIDisableEitService",
                    "calling Cal_DisableEitService"));

            ev_pl.service_reference.service_id = service_ref->service_id;
            ev_pl.service_reference.transport_stream_id = service_ref->transport_stream_id;
            ev_pl.service_reference.original_network_id = service_ref->original_network_id;
            ev_pl.table = table;
            ev_pl.xconnection = XCONNECTION_INVALID;  /* common xconn number will be used */

            /*ULive01730203*/
            status = OSQEasyPostSyncTimeout(&ev_pl,
                                     sizeof(ev_pl),
                                     DBM_EV_QUEUE,
                                     APP_TASK,
                                     DBM_TASK,
                                     DBM_EV_DISABLE_CAL_EIT_SERVICE,
                                     &ret_ev,
                                     &ret_pl,
                                     sizeof(ret_pl),
                                     OS_NO_TIMEOUT);

           if(status == OK)
           {
               api_status = ret_pl.status;
           }
    }
    else
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
    {
#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
    int main_index, sub_index;
#endif

        /* Service ID 0 is invalid and should not be allowed, if allowed it may lead to crash during FAST LOAD */
        if (service_ref->service_id != 0)
    {
        ev_pl.service_reference.service_id = service_ref->service_id;
        ev_pl.service_reference.transport_stream_id = service_ref->transport_stream_id;
        ev_pl.service_reference.original_network_id = service_ref->original_network_id;
        ev_pl.table = table;
        ev_pl.xconnection = XCONNECTION_INVALID;  /* common xconn number will be used */

        /*CQ:1115610 */
        status = OSQEasyPostSyncTimeout(&ev_pl,
                                 sizeof(ev_pl),
                                 DBM_EV_QUEUE,
                                 APP_TASK,
                                 DBM_TASK,
                                 DBM_EV_DISABLE_EIT_SERVICE,
                                 &ret_ev,
                                 &ret_pl,
                                 sizeof(ret_pl),
                                 OS_NO_TIMEOUT);

       if(status == OK)
       {
           api_status = ret_pl.status;
#ifdef EITSC_FAST_LOAD
           if (table == EIT_SCHED)
           {
#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
              for(main_index = 0; main_index < sec_acq_index; main_index++)
              {
                  if ((sec_acq_time[main_index].svcId == service_ref->service_id) &&
                     (sec_acq_time[main_index].ts_id == service_ref->transport_stream_id) &&
                     (sec_acq_time[main_index].network_id == service_ref->original_network_id))
                  {
                     sec_acq_time[main_index].svcId = 0;
                     sec_acq_time[main_index].ts_id= 0;
                     sec_acq_time[main_index].network_id= 0;
                     sec_acq_time[main_index].action = 0;
                     sec_acq_time[main_index].sec_count_day_0_3= 0;
                     sec_acq_time[main_index].sec_count_day_4_7 = 0;
                     for(sub_index=main_index;sub_index<sec_acq_index;sub_index++)
                     {
                         sec_acq_time[sub_index].svcId = sec_acq_time[sub_index+1].svcId;
                         sec_acq_time[sub_index].ts_id= sec_acq_time[sub_index+1].ts_id;
                         sec_acq_time[sub_index].network_id= sec_acq_time[sub_index+1].network_id;
                         sec_acq_time[sub_index].action = sec_acq_time[sub_index+1].action;
                         sec_acq_time[sub_index].sec_count_day_0_3= sec_acq_time[sub_index+1].sec_count_day_0_3;
                         sec_acq_time[sub_index].sec_count_day_4_7 = sec_acq_time[sub_index+1].sec_count_day_4_7;
                     }
                  }
              }
#endif
              if (g_svc_count > 0)
              {
                    RemoveFromSvcListHead( service_ref);
              }
           }
#endif
         }
    }

}
#else
    /* ULive00778449:
     * On every channel change APIEnableEitService will be called for PF
     * and Service Removal should happen only if called for SCHED.
     * The PF processing should be same as in DVB
     */
    if ((service_ref->service_id == 0) &&
        (service_ref->transport_stream_id == 0) &&
        (service_ref->original_network_id == 0))
    {
        /* Invalid Service */
    }
    else
    {
        if (table == EIT_SCHED)
        {
            if(SVM_MHSI_RemoveService(service_ref) == OK)
            {
                api_status = OK;
            }
        }
        /* CQ875812: Post an event to DBM task for EIT_SCHED as well, so that we notify to XTV from there
         * about the disabled service events */
        ev_pl.service_reference.service_id = service_ref->service_id;
        ev_pl.service_reference.transport_stream_id = service_ref->transport_stream_id;
        ev_pl.service_reference.original_network_id = service_ref->original_network_id;
        ev_pl.table = table;
        ev_pl.xconnection = XCONNECTION_INVALID;  /* common xconn number will be used */

        status = OSQEasyPostSync(&ev_pl,
                                 sizeof(ev_pl),
                                 DBM_EV_QUEUE,
                                 APP_TASK,
                                 DBM_TASK,
                                 DBM_EV_DISABLE_EIT_SERVICE,
                                 &ret_ev,
                                 &ret_pl,
                                 sizeof(ret_pl));
        if(status == OK)
        {
            api_status = ret_pl.status;
        }
    }
#endif
    return(api_status);
}


/*******************************************************************************
 *
 *  Function Name : APIDisableAllEitServices
 *  Description   : Disable the acquisition of all the EIT tables the
 *                  requested by the application before.
 *
 *  Parameters    : TABLE_TYPE table
 *  Changes       : database table structures, scheduler strutures, etc.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIDisableAllEitServices(TABLE_TYPE table)
{
    STATUS api_status = ERROR;

    api_status = DBMAN_DisableAllEitServices(table, EIT_LIST_TYPE_ALL);

    return(api_status);
}

/*******************************************************************************
 *
 *  Function Name : DisableAllEitScServices
 *  Description   : Disable the acquisition of all the EITSc tables
 *                  requested by the application before.
 *
 *  Parameters    : TABLE_TYPE table, EIT_LIST_TYPE eit_list_types
 *  Changes       : database table structures, scheduler strutures, etc.
 *  Returns       : STATUS
 *
 ******************************************************************************
 * CQ1491349: When change the entry point (in satellite mode),
 *            the schedule is not re-acquired.
 ******************************************************************************/
STATUS DBMAN_DisableAllEitServices(TABLE_TYPE table, EIT_LIST_TYPE eit_list_types)
{
    STATUS status = ERROR;
#ifdef ENABLE_MHSI_SUPPORT
    if (table == EIT_SCHED)
    {
        MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DBMAN_DisableAllEitServices",
                    "Calling SVM_MHSI_Stop"));
        if(SVM_MHSI_RemoveAllServices() == OK)
        {
            status = OK;
        }
        MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DBMAN_DisableAllEitServices",
                    "SVM_MHSI_Stop status 0x%X", status));
    }
    else
    {
#ifdef ENABLE_EMD_SUPPORT
        status = DisableAllEitServices(table, eit_list_types);
#else
        status = DisableAllEitServices(table);
#endif

    }
#else
/*ULive01129497-CLONE of 586605: [Porting to main]Event list cached,
needs to be updated, whenever there is a change in epg language */
#ifdef IP_CMDC_SI_CLIENT
    if( (table == EIT_SCHED) && (eit_list_types & EIT_LIST_TYPE_IP) )
    {
        status = Cal_DisableAllEitServices();
        Cal_ClearEventListTimer();

        eit_list_types &= (~EIT_LIST_TYPE_IP);
    }
#endif /* IP_CMDC_SI_CLIENT */

    if( ( eit_list_types > EIT_LIST_TYPE_NONE ) &&
        ( eit_list_types <= EIT_LIST_TYPE_ALL ) )
    {
#ifdef ENABLE_EMD_SUPPORT
        status = DisableAllEitServices(table, eit_list_types);
#else
        status = DisableAllEitServices(table);
#endif
        global_subtables_added = FALSE;

        /* CQ 1477442: MiniGuide feature */
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
        global_eitpfo_subtables_added = FALSE;
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
    }
#endif

    return status;
}
/*ULive01915719*/
#ifdef ENABLE_NWFILE_PLAYBACK
/*******************************************************************************
 *
 *  Function Name : GetFreeNwfHandle
 *  Description   : Get a free handle from the global array "subtable_handles"
 *                  and assign the given callback function.
 *
 *  Parameters    : void (*FnSTAvailable)(HANDLE sub_table_tag)
 *  Changes       :
 *  Returns       : NWF_PLBK_ST_HANDLE *
 *
 ******************************************************************************/
NWF_PLBK_ST_HANDLE *GetFreeNwfHandle(void (*FnSTAvailable)(HANDLE tag))
{
    /*
     * the following algorithm cycles subtable_handles
     * starting from the handle immediately following
     * the most recently/previously allocated.
     * Adv. in general number of iterations reduced.
     * Dis. requires persistence in i, hence static specifier in declaration.
     */

    static int i = 0;
    NWF_PLBK_ST_HANDLE* handle;
	NWF_PLBK_ST_HANDLE* ret_handle = NULL;
    int loop_count = 1;
    UBYTE error;

    OSSemPend(pdt_subtable_sync_sem, 0, &error);
    do
    {
        i = (i + 1) % NUM_NWF_PBK_SUB_TABLE_HANDLES;
        handle = &nwf_pbk_sub_table_handles[i];
        if HANDLE_FREE(handle)
        {
            ret_handle = handle;
            /*
            IPDTH-55980 ASTRO [CTR-16738] - [ULTI] Black screen with buffering icon is
            displayed when starting playback of VOD content with preroll Ad

            check for overflow and for each new handle id returned, increment global_handle_id
            by NUM_SUB_TABLE_HANDLES to maintain unique handle id wrt GetFreeHandle()
             */
            if (((global_handle_id += NUM_SUB_TABLE_HANDLES) & (0xFFFFFF)) == 0)
            {
                /* wrapping through zero - handle id always non-zero */
                global_handle_id = NUM_SUB_TABLE_HANDLES;
            }
            ret_handle->FnSTAvailable = FnSTAvailable;
            ret_handle->id = (global_handle_id + i) << 8; /* left shift into 24 most significant bits */
            break;
        }

    } while (loop_count++ < NUM_NWF_PBK_SUB_TABLE_HANDLES);
    OSSemPost(pdt_subtable_sync_sem);

    return ret_handle;
}
#endif /*ENABLE_NWFILE_PLAYBACK*/
/*******************************************************************************
 *
 *  Function Name : GetFreeHandle
 *  Description   : Get a free handle from the global array "subtable_handles"
 *                  and assign the given callback function.
 *
 *  Parameters    : void (*FnSTAvailable)(HANDLE sub_table_tag)
 *  Changes       :
 *  Returns       : SUB_TABLE_HANDLE *
 *
 ******************************************************************************/
SUB_TABLE_HANDLE *GetFreeHandle(void (*FnSTAvailable)(HANDLE sub_table_tag))
{
    /*
     * the following algorithm cycles subtable_handles
     * starting from the handle immediately following
     * the most recently/previously allocated.
     * Adv. in general number of iterations reduced.
     * Dis. requires persistence in i, hence static specifier in declaration.
     */

    static int i = 0;
    SUB_TABLE_HANDLE* ret_handle = NULL;
    SUB_TABLE_HANDLE *handle;
    int loop_count = 1;
    UBYTE error;

    OSSemPend(pdt_subtable_sync_sem, 0, &error);
    do
    {

        i = (i + 1) % NUM_SUB_TABLE_HANDLES;
        handle = &subtable_handles[i];
        if HANDLE_FREE(handle)
        {
            ret_handle = handle ;
            /* check for overflow */
            if (((global_handle_id += NUM_SUB_TABLE_HANDLES) & (0xFFFFFF)) == 0)
            {
                /* wrapping through zero - handle id always non-zero */
                global_handle_id = NUM_SUB_TABLE_HANDLES;
            }
            ret_handle->FnSTAvailable = FnSTAvailable;
            ret_handle->id = (global_handle_id + i) << 8; /* left shift into 24 most significant bits */
            ret_handle->sub_table = NULL;
            break;
        }

    } while (loop_count++ < NUM_SUB_TABLE_HANDLES);
        OSSemPost(pdt_subtable_sync_sem);

    return ret_handle;
}


/*******************************************************************************
 *
 *  Function Name : DerefHandle
 *  Description   : Get handle structure given handle id.
 *  Parameters    : HANDLE handle
 *
 *  Changes       :
 *  Returns       : SUB_TABLE_HANDLE *
 *
 ******************************************************************************/
SUB_TABLE_HANDLE *DerefHandle(HANDLE handle)
{
    SUB_TABLE_HANDLE *sub_table_handle;
#ifdef ENABLE_LP64_SUPPORT
	uintptr_t handle_id,i;
	/*CQ872998*/
	handle_id = (uintptr_t)handle >> 8; /* normalise handle - only interested in 24 left most bits */
#else
    unsigned int handle_id, i;
    /*CQ872998*/
    handle_id = (unsigned int)handle >> 8; /* normalise handle - only interested in 24 left most bits */
#endif /* ENABLE_LP64_SUPPORT */


    for (i = 0; i < NUM_SUB_TABLE_HANDLES; i++)
    {
        sub_table_handle = &subtable_handles[i];

        if (handle_id == sub_table_handle->id >> 8)
        {
            return sub_table_handle;
        }
    }
    return NULL;
}


/*******************************************************************************
 *
 *  Function Name : CORE_EnableSISubTable
 *  Description   : Allocates SI filtering resource to a specified subtable in
 *                  the xconnection given as parameter. FnSTAvailable is a
 *                  callback functions which is called when the table arrives
 *                  or if it is not available. Table PID is required in case
 *                  of private tables, otherwise is automatically set. It
 *                  returns a handle to be used from now on to access this table.
 *
 *  Parameters    : TAG connection,
 *                  SUB_TABLE_ID *sub_table_id,
 *                  USHORT table_id_extension,
 *                  void (*FnSTAvailable)(HANDLE handle)
 *  Changes       :
 *  Returns       : HANDLE
 *
 ******************************************************************************/
HANDLE CORE_EnableSISubTable(TAG connection,
                             USHORT PID,
                            const SUB_TABLE_ID *sub_table_id,
                            void (*FnSTAvailable)(HANDLE handle))
{
    DBM_PL_ENABLE_PDT_SUB_TABLE pdt_payload = {0};
    USHORT section_PID = INVALID_PID;
    XCONNTYPE xconn_type = (XCONNTYPE)0xFF;
    STATUS xconn_status = OK;
    SUB_TABLE_HANDLE *sub_table_handle = NULL;


#ifdef ENABLE_NWFILE_PLAYBACK
    /* CQ 897288*/
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;
    NWF_PLBK_ST_HANDLE *nw_plbk_st_handle = NULL;
#endif /* ENABLE_NWFILE_PLAYBACK */

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(XCONN_BASED_PDT) && (defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT))
    /* When XCONN_BASED_PDT is enabled, EnableServicePDT depends on connection
     * being XCONNECTION_INVALID to consider request as ComnXConnBased. But
     * CaMultiPricingTable (TID_MULTI_PRICINGS) must have ComnXConnBased set.
     * So do not set connection for PDT tables (PID_NDS_PDT).
     */
    if (PID != PID_NDS_PDT)
#endif
    {
        /* XCONNECTION_INVALID can be used for requesting generic tables: EIT-PF, etc */
        if (connection == XCONNECTION_INVALID)
        {
            connection = (TAG) GetCommonXconnectionNumber();
        }
    }
/* END_IRIS_DATA_PDT */

    if (connection != XCONNECTION_INVALID)
    {
        xconn_status = XCGetXconnType((XCONNECTION)connection, &xconn_type);
    }

    if ((xconn_status == OK) &&
        ((xconn_type == XCONNTYPE_PLAYBACK)
            || (xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
            || (xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)))
    {
        /* playback is a special case, only PMT is available and it is managed
        in the Service Monitor */
        return(EnableSISubTablePlayback(connection, sub_table_id->table_id,
            sub_table_id->table_id_extensions.extension_1, FnSTAvailable));
    }
#ifdef ENABLE_NWFILE_PLAYBACK
    else if((xconn_status == OK)&&(sub_table_id->table_id != TID_EIT_PF_ACTUAL)&&((XCGetNwProducerSubTypeByXconn((XCONNECTION)connection, &nw_prod_sub_type) == OK)&&
            ((nw_prod_sub_type == HTTP_ABR_PLAYBACK)||(nw_prod_sub_type == HTTP_ABR_VOD_PLAYBACK)||(nw_prod_sub_type == HTTP_NONTS_PLAYBACK)||(nw_prod_sub_type == HTTP_NONTS_PLAYBACK_SECURE))))
    {
        /* In case of HTTP_ABR_PLAYBACK and HTTP_NONTS_PLAYBACK, Media streamer
        will only filter out the PMT and then pass it to CORE through SHIM,
        Hence in CORE we do not need to schedule it through filter control */

        pdt_payload.xconnection = (XCONNECTION)connection;
        pdt_payload.sub_table_id.sub_table_id_mask  = sub_table_id->sub_table_id_mask;
        pdt_payload.sub_table_id.table_id_extensions.extension_1 = sub_table_id->table_id_extensions.extension_1;
        pdt_payload.sub_table_id.table_id_extensions.extension_2 = sub_table_id->table_id_extensions.extension_2;
        pdt_payload.sub_table_id.table_id_extensions.extension_3 = sub_table_id->table_id_extensions.extension_3;
        pdt_payload.sub_table_id.table_id = sub_table_id->table_id;
        pdt_payload.FnSTAvailable = FnSTAvailable;

        /*ULive01915719*/
        if ((nw_plbk_st_handle = GetFreeNwfHandle(pdt_payload.FnSTAvailable)) != NULL)
        {
            nw_plbk_st_handle->xconnection = pdt_payload.xconnection;
            nw_plbk_st_handle->table_id_extension = pdt_payload.sub_table_id.table_id_extensions.extension_1;

            pdt_payload.nw_plbk_st_handle = (void*)nw_plbk_st_handle;

            if(OSQEasyPost(&pdt_payload, sizeof(pdt_payload), DBM_EV_QUEUE,
                           OSGetTaskID(), DBM_TASK, DBM_EV_ENABLE_NTW_PLBK_SUB_TABLE) == OK)
            {
                return ((HANDLE)nw_plbk_st_handle->id );
            }
            else
            {
                /* clean if unable to enable sub-table */
                FREE_HANDLE(nw_plbk_st_handle);
            }
        }
    }
#endif /* ENABLE_NWFILE_PLAYBACK */
    else if (xconn_status == OK)
    {
        /* We can be at this point even if connection is XCONNECTION_INVALID. This
        means that there are no common xconnection running. This can happen at the
        beginning of the execution. The request will be stored in the database
        and the table will be scheduled as soon as the common xconnection is running */
        pdt_payload.xconnection = (XCONNECTION)connection;

        switch (sub_table_id->table_id)
        {
            case TID_CAT:
                    section_PID = PID_CAT;
                break;
            case TID_PMT:
                    /* nothing need be done here, PID retrieved from PAT */
                break;
            case TID_EIT_PF_ACTUAL:
                    /* nothing need be done here.*/
                CAL_MSG_L2((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "CORE_EnableSISubTable",
                            "connection %u",
                            (XCONNECTION)connection));

                    CAL_MSG_L2((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "CORE_EnableSISubTable",
                                "Generate PF"));

                 break;
            case TID_EIT_PF_OTHER:
                    /* nothing need be done here, PID inferred in dedicated EIT control object */
                break;
            default:
                if (sub_table_id->table_id < MIN_USER_TABLE_ID ||
                    sub_table_id->table_id > MAX_USER_TABLE_ID )
                {
                    /* table_id out of range of ISO allocated user table range */
                    return NULL; /* return with NULL handle */
                }

#ifdef NORTH_AMERICAN_CABLE
                if(sub_table_id->table_id == FIRST_FECM_TABLE_ID)
                {
                    /*
                     * get the OOB FECM and place it into the DBM before
                     * normal processing of section
                     */
                    TID_EXTENSIONS tid_extensions;

                    tid_extensions.table_id_extension_1 = sub_table_id->table_id_extensions.extension_1;
                    tid_extensions.table_id_extension_2 = sub_table_id->table_id_extensions.extension_2;
                    tid_extensions.table_id_extension_3 = sub_table_id->table_id_extensions.extension_3;

                    GetOnDemandFecm(&tid_extensions);
                }
#endif /* NORTH_AMERICAN_CABLE */

                /* otherwise, PID contains actual PID of user table sections */
                section_PID = PID;
                break;
        }

        pdt_payload.PID = section_PID; /* ignored for PMT and EIT P/F enquiries */
        pdt_payload.sub_table_id.sub_table_id_mask  = sub_table_id->sub_table_id_mask;
        pdt_payload.sub_table_id.table_id_extensions.extension_1 = sub_table_id->table_id_extensions.extension_1;
        pdt_payload.sub_table_id.table_id_extensions.extension_2 = sub_table_id->table_id_extensions.extension_2;
        pdt_payload.sub_table_id.table_id_extensions.extension_3 = sub_table_id->table_id_extensions.extension_3;
        pdt_payload.sub_table_id.table_id = sub_table_id->table_id;

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
        if(sub_table_id->req_type == ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS)
        {
            pdt_payload.sub_table_id.req_type = sub_table_id->req_type;
            pdt_payload.sub_table_id.filter_params.control= sub_table_id->filter_params.control;
            pdt_payload.sub_table_id.filter_params.timeout = sub_table_id->filter_params.timeout;
            memcpy(&pdt_payload.sub_table_id.filter_params.value, sub_table_id->filter_params.value, DEMUX_SECT_FILTER_CONFIG_LENGTH);
            memcpy(&pdt_payload.sub_table_id.filter_params.mask, sub_table_id->filter_params.mask, DEMUX_SECT_FILTER_CONFIG_LENGTH);
            memcpy(&pdt_payload.sub_table_id.filter_params.mode, sub_table_id->filter_params.mode, DEMUX_SECT_FILTER_CONFIG_LENGTH);
        }
        else
        {
            pdt_payload.sub_table_id.req_type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;
        }
#endif
/* END_IRIS_DATA_PDT */

        pdt_payload.FnSTAvailable = FnSTAvailable;

        if ((sub_table_handle = GetFreeHandle(pdt_payload.FnSTAvailable)) != NULL)
        {
            pdt_payload.sub_table_handle = (void*)sub_table_handle;

            /*ULive01731121-Kernel Oops seen for NSK EMM filter.*/
            if(OSQEasyPost(&pdt_payload, sizeof(pdt_payload), DBM_EV_QUEUE,
                           OSGetTaskID(), DBM_TASK, DBM_EV_ENABLE_PDT_SUB_TABLE) == OK)
            {
                return ((HANDLE)sub_table_handle->id);
            }
            else
            {
                /* clean if unable to enable sub-table */
                FREE_HANDLE(sub_table_handle);
            }
        }
    }

    return NULL;
}


/*******************************************************************************
 *
 *  Function Name : CORE_DisableSISubTable
 *  Description   : Deallocates SI filtering resource from the specified sub-table,
 *
 *  Parameters    : HANDLE handle
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void CORE_DisableSISubTable(HANDLE handle)
{
    DBM_PL_DISABLE_PDT_SUB_TABLE payload;
    ULONG return_event;
    DBM_PL_SYNC_RETURN return_payload;

    if ( NULL != handle )
    {

#if (defined(NORTH_AMERICAN_CABLE) || defined(PSEUDO_PF))

            SUB_TABLE_HANDLE *sub_table_handle;

            /* if this is EIT PF then invalidate the current service so we stop generating
             * the pseudo EIT PF and remove the current EIT PF.
             */
            sub_table_handle = DerefHandle(handle);

            if ((sub_table_handle != NULL) && (sub_table_handle->sub_table != NULL))
            {
                if ((sub_table_handle->sub_table->parent->type == EIT_PF) &&
                      STATUS_SET(sub_table_handle->sub_table->status, ST_SUPPLEMENTARY))
                {
                    RESET_STATUS(sub_table_handle->sub_table->status, ST_SUPPLEMENTARY);
                    InvalidateCurrentService(sub_table_handle->sub_table->xconnection);
                }
            }

#endif

#ifdef ENABLE_NWFILE_PLAYBACK
        if( (!SubTablePlayback(handle)) && (IsNwfPbkSubTable(handle) == FALSE))
#else /* !ENABLE_NWFILE_PLAYBACK */
        if(!SubTablePlayback(handle))
#endif /* ENABLE_NWFILE_PLAYBACK */
        {
            if (handle)
            {
                payload.handle = handle;
                OSQEasyPostSync(&payload, sizeof(payload), DBM_EV_QUEUE, OSGetTaskID(), DBM_TASK,
                    DBM_EV_DISABLE_PDT_SUB_TABLE, &return_event, &return_payload, sizeof(return_payload));
            }
        }
#ifdef ENABLE_NWFILE_PLAYBACK
        else if(IsNwfPbkSubTable(handle) == TRUE)
        {
                payload.handle = handle;
                OSQEasyPostSync(&payload, sizeof(payload), DBM_EV_QUEUE, OSGetTaskID(), DBM_TASK,
                    DBM_EV_DISABLE_NTW_PLBK_SUB_TABLE, &return_event, &return_payload, sizeof(return_payload));
        }
#endif /* ENABLE_NWFILE_PLAYBACK */
        else
        {
            DisableSISubTablePlayback(handle);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : APICommenceScheduleOrder
 *  Description   : Clear the list of services from which the sorted service
 *                  list is generated, make schedule ordering active and return
 *                  with a STATUS of OK.
 *
 *  Parameters    : void
 *  Changes       : internal variables in ProcessSchedulerOrder.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICommenceScheduleOrder(void)
{
  STATUS api_status = OK;
#ifndef ENABLE_MHSI_SUPPORT
  SERVICE_REF null_ref = {0,0,0};
#endif /* ENABLE_MHSI_SUPPORT */

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
  USHORT installation_mode = INVALID_MODE;
#endif

#ifdef ENABLE_MHSI_SUPPORT
  MHSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICommenceScheduleOrder", "Entry"));
  if(SVM_MHSI_CommenceTranscation() == OK)
  {
    api_status = OK;
  }
  MHSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICommenceScheduleOrder", "api_status %u", api_status));
#else

#if !defined(IP_CMDC_EIT_CLIENT) || defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
  APIGetInstallationMode(&installation_mode);
  if ( IPMC_OTT_MODE != installation_mode)
#endif
  {
    api_status = ProcessScheduleOrder(COMMENCE,
                                    &null_ref);
  }
#endif

#ifdef IP_CMDC_SI_CLIENT
    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "APICommenceScheduleOrder",
             "calling Cal_CommenceScheduleOrder"));

    (void)Cal_CommenceScheduleOrder();
#endif /* IP_CMDC_SI_CLIENT */

#endif
  return(api_status);
}


/*******************************************************************************
 *
 *  Function Name : APIFinishScheduleOrder
 *  Description   : Sort the services in the list that has been built up since
 *                  APICommenceScheduleOrder was last called according to the
 *                  original_network_id and service_id elements of their SERVICE_REF
 *                  data structures.
 *                  Set up the Database Manager to acquire the EIT schedule sub-table
 *                  for each service in turn. If resources are available to acquire
 *                  all the sub-tables then return with a STATUS of OK. If resources
 *                  are not available to acquire all the sub-tables then set up the
 *                  Database Manager to acquire as many of the sub-tables as
 *                  possible and return with a non-zero error code STATUS.
 *                  If the request cannot be processed internally within a reasonable
 *                  timescale then return with a non-zero error code STATUS.
 *
 *  Parameters    : void
 *  Changes       : database and scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIFinishScheduleOrder(void)
{
    STATUS api_status = OK;
    #ifdef IP_CMDC_SI_CLIENT
    UBYTE descriptor = 0;
    #endif

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    USHORT installation_mode = INVALID_MODE;
#endif

#ifdef ENABLE_MHSI_SUPPORT
    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIFinishScheduleOrder",
                "Calling SVM_MHSI_Start"));
    if(SVM_MHSI_FinishTranscation() == OK)
    {
        api_status = OK;
    }
    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIFinishScheduleOrder",
                "SVM_MHSI_Start status 0x%X", api_status));
#else

#ifdef IP_CMDC_SI_CLIENT/*1291112*/
    descriptor = GetNULLConsDesTagInAPIDesTagFormat();
    if (IP_DELIVERY_TAG != descriptor)
#endif /* IP_CMDC_SI_CLIENT */
  {
#if !defined(IP_CMDC_EIT_CLIENT) || defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    APIGetInstallationMode(&installation_mode);
    if ( IPMC_OTT_MODE != installation_mode)
#endif
    {
      SERVICE_REF null_ref = {0,0,0};
      api_status = ProcessScheduleOrder(FINISH,
                                    &null_ref);
    }
#endif
  }
#ifdef IP_CMDC_SI_CLIENT
    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "APIFinishScheduleOrder",
             "Calling Cal_FinishScheduleOrder"));

    Cal_FinishScheduleOrder();
#endif /* IP_CMDC_SI_CLIENT */

#endif

#ifdef ENABLE_MHC_SDLM_CLIENT
    SVM_SDLM_Start();
#endif


    return(api_status);
}

#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name : ProcessScheduleOrder
 *  Description   : Control of EIT-SC subtables being requested.
 *
 *  Parameters    : TABLE_ACCESS start_use_end, SERVICE_REF *service_ref
 *  Changes       : Internal variables and database-scheduler structures.
 *  Returns       : STATUS.
 *
 ******************************************************************************/
static STATUS ProcessScheduleOrder(TABLE_ACCESS start_use_end, SERVICE_REF *service_ref)
{
    static BOOLEAN sched_order = FALSE;
    static SERVICE_REF sched_sub_tables[NUM_OF_EIT_SC_SUB_TABLES];
    STATUS api_status = ERROR;
#ifdef EITSC_FAST_LOAD
    STATUS status = ERROR;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN ret_pl;
#endif /* EITSC_FAST_LOAD*/
    SERVICE_REF temp_ref, *RowMin_p, *RowCur_p, *RowNext_p, *RowEnd_p;
#if (defined(EITSC_FAST_LOAD) || defined(ENABLE_EITPF_OTHERS_SUPPORT))
    DBM_PL_ENABLE_EIT_OPEN_FILTER ev_pl;
#endif /* ENABLE_EITPF_OTHERS_SUPPORT/EITSC_FAST_LOAD */

    if(start_use_end == COMMENCE)
    {
#ifdef THIRD_PARTY
        if (FALSE == IsService3rdParty(service_ref->original_network_id))
#endif
        {
            g_number_eit_sched_sub_tables = 0;
        }
        api_status = OK;
        sched_order = TRUE;
    }
    else if(start_use_end == UTALISE)
    {
        if(sched_order == TRUE)
        {
            if(g_number_eit_sched_sub_tables < table_eit_sc.max_number_services)
            {
                sched_sub_tables[g_number_eit_sched_sub_tables].service_id = service_ref->service_id;
                sched_sub_tables[g_number_eit_sched_sub_tables].transport_stream_id = service_ref->transport_stream_id;
                sched_sub_tables[g_number_eit_sched_sub_tables].original_network_id = service_ref->original_network_id;
                g_number_eit_sched_sub_tables++;
                api_status = OK;
            }
        }
        else
        {
            if(g_number_eit_sched_sub_tables < table_eit_sc.max_number_services)
            {
                api_status = PostScheduleMessage(service_ref, EIT_SCHED);
                g_number_eit_sched_sub_tables++;
            }
        }
    }
    else if(start_use_end == FINISH)
    {
        if(sched_order == TRUE)
        {
            sched_order = FALSE;
            RowEnd_p = sched_sub_tables + g_number_eit_sched_sub_tables;
            for(RowCur_p = sched_sub_tables; RowCur_p < RowEnd_p; RowCur_p++)
            {
                RowMin_p = RowCur_p;

                for(RowNext_p = RowCur_p; RowNext_p < RowEnd_p; RowNext_p++)
                {
                    if((RowNext_p->original_network_id < RowMin_p->original_network_id) ||
                    ((RowNext_p->original_network_id == RowMin_p->original_network_id) &&
                    (RowNext_p->service_id < RowMin_p->service_id)))
                    {
                        RowMin_p = RowNext_p;
                    }
                }

                if(RowMin_p != RowCur_p)
                {
                    temp_ref = *RowCur_p;
                    *RowCur_p = *RowMin_p;
                    *RowMin_p = temp_ref;
                }
            }

            api_status = OK;

            RowCur_p = sched_sub_tables;

#ifdef CDB_USED
            /*In case of CDB_USED, scheduling for the service subtables happens here*/
            /*CQ 666245*/
            api_status = CDB_CCI_UpdateBATServiceList(sched_sub_tables, RowEnd_p, EIT_SCHED);
            RowCur_p = RowEnd_p;
#endif

            while(RowCur_p < RowEnd_p)
            {
                api_status |= PostScheduleMessage(RowCur_p, EIT_SCHED);
                RowCur_p++;
            }
 /* CQ 1477442: MiniGuide feature */
            /*If ENABLE_EITPF_OTHERS_SUPPORT is enabled then EITPFO collection will be
                *enabled for the services requested for EIT SCH through EnableEitService*/
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
            if(global_eitpfo_subtables_added == FALSE)
            {
                ev_pl.table = EIT_PFO;
                status = OSQEasyPostSync(&ev_pl, sizeof(ev_pl), DBM_EV_QUEUE, APP_TASK, DBM_TASK,
                                        DBM_EV_ENABLE_EIT_OPEN_FILTER, &ret_ev, &ret_pl, sizeof(ret_pl));
                if(status == OK)
                {
                    api_status = ret_pl.status;
                }
                global_eitpfo_subtables_added = TRUE;
            }
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#ifdef EITSC_FAST_LOAD
            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessScheduleOrder","Service Count %d\n",g_svc_count));
            if(global_subtables_added == FALSE)
            {
                temp_ref.service_id = 0;
                ev_pl.table = EIT_SCHED;
                status = OSQEasyPostSync(&ev_pl, sizeof(ev_pl), DBM_EV_QUEUE, APP_TASK, DBM_TASK,
                                                DBM_EV_ENABLE_EIT_OPEN_FILTER, &ret_ev, &ret_pl, sizeof(ret_pl));
                if(status == OK)
                {
                  api_status = ret_pl.status;
                }
                global_subtables_added = TRUE;
            }
#endif
        }
        else
        {
            api_status = OK;
        }
    }
    else
    {
        api_status = NOT_OK;
    }
    return(api_status);
}
#endif /* !CORE_DISABLE_DVBSI */

/*******************************************************************************
 *
 *  Function Name : PostScheduleMessage
 *  Description   : Send event to the DBM requesting the acquisition of the
 *                  EIT subtable with the information of the service given
 *                  as parameter. Although EIT-PF is internally managed as
 *                  a table to be acquired in several xconections. From
 *                  the application point of view, it is a common table.
 *
 *  Parameters    : SERVICE_REF *service_ref
 *                  TABLE_TYPE table
 *  Changes       : database and scheduler structures.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS PostScheduleMessage(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
  STATUS status;
  STATUS api_status = ERROR;
  DBM_PL_ENABLE_EIT_SERVICE ev_pl;
  ULONG ret_ev;
  DBM_PL_SYNC_RETURN ret_pl;

  ev_pl.service_reference.service_id = service_ref->service_id;
  ev_pl.service_reference.transport_stream_id = service_ref->transport_stream_id;
  ev_pl.service_reference.original_network_id = service_ref->original_network_id;
  ev_pl.table = table;

  /* This event is also used from other parts of the core (Triggers) so it has
  xconnection number. With XCONNECTION_INVALID we are saying the database
  manager that we want to use the common xconnection to acquire this table
  (live-viewing or live-pause if some of them exists). */
  ev_pl.xconnection = XCONNECTION_INVALID;

  status = OSQEasyPostSync(&ev_pl,
                           sizeof(ev_pl),
                           DBM_EV_QUEUE,
                           APP_TASK,
                           DBM_TASK,
                           DBM_EV_ENABLE_EIT_SERVICE,
                           &ret_ev,
                           &ret_pl,
                           sizeof(ret_pl));
  if(status == OK)
  {
    api_status = ret_pl.status;
  }
  return(api_status);
}


/*******************************************************************************
 *
 *  Function Name : APISetCountryAndRegion
 *  Description   : This function informs the Core of the country and region
 *                  in which the STB is located so that the Core can extract
 *                  the appropriate information from the Time Offset Table.
 *
 *  Parameters    : COUNTRY_CODE country, UBYTE region
 *  Changes       : TOT structures
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISetCountryAndRegion(COUNTRY_CODE country, UBYTE region)
{
    STATUS status;
    STATUS api_status = ERROR;
    DBM_PL_ENABLE_TOT ev_pl;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN ret_pl;

    ev_pl.country = country;
    ev_pl.region = region;

    status = OSQEasyPostSync(&ev_pl,
                       sizeof(ev_pl),
                       DBM_EV_QUEUE,
                       APP_TASK,
                       DBM_TASK,
                       DBM_EV_ENABLE_TOT_SUB_TABLE,
                       &ret_ev,
                       &ret_pl,
                       sizeof(ret_pl));

    if(status == OK)
    {
        api_status = ret_pl.status;
        if(api_status == OK)
        {
            SetRtcCountryInitialised();
        }
    }

#ifdef IP_CMDC_SI_CLIENT
    status |= Cal_setCountryRegion(&ev_pl,sizeof(ev_pl));
#endif

    return(api_status);
}


/*******************************************************************************
 *
 *  Function Name : EnableSISubTablePlayback
 *  Description   : Enable PMT notifications when new PMTs are detected in playback.
 *
 *  Parameters    : TAG connection, UBYTE table_id, USHORT table_id_extension,
 *                  void (*FnSTAvailable)(HANDLE handle)
 *  Changes       :
 *  Returns       : HANDLE
 *
 ******************************************************************************/
HANDLE EnableSISubTablePlayback(TAG connection, UBYTE table_id, USHORT table_id_extension, void (*FnSTAvailable)(HANDLE handle))
{
    USHORT i;
    UBYTE error;

    if (table_id == TID_PMT)
    {
        /* Look for an empty handle */
        for (i=0; i<NUM_PLAYBACK_HANDLES; i++)
        {
            if (playback_handles[i].id == 0)
            {
                break;
            }
        }

        if (i<NUM_PLAYBACK_HANDLES)
        {
            /* assign handle id using global variable */
            /*ULive01915719*/
            /* global_handle_id is being used for three different places
                so we are protecting  it with semaphore pdt_subtable_sync_sem
                to avoid race conflicts */
            OSSemPend(pdt_subtable_sync_sem, 0, &error);

            if ( ((global_handle_id += NUM_SUB_TABLE_HANDLES) & 0xFFFFFF) == 0) /* check for overflow */
            {
                /* wrapping through zero - handle id always non-zero */
                global_handle_id = NUM_SUB_TABLE_HANDLES;
            }
            playback_handles[i].id = global_handle_id << 8; /* left shift into 24 most significant bits */

            OSSemPost(pdt_subtable_sync_sem);
            playback_handles[i].FnSTAvailable = FnSTAvailable;
            playback_handles[i].xconnection = (XCONNECTION)connection;
            playback_handles[i].table_id_extension = table_id_extension;

            /* In case of playback, PMT is always available,
            so we can call the callback function */
            playback_handles[i].id |= SUB_TABLE_AVAILABLE;
            (*FnSTAvailable)((HANDLE)playback_handles[i].id);

            return((HANDLE)playback_handles[i].id);
        }
    }

    return NULL;
}


#ifdef ENABLE_NWFILE_PLAYBACK
/*******************************************************************************
 *
 *  Function Name : EnableNwfPbkSISubTable
 *  Description   : Enable PMT notifications when new PMTs are detected in playback.
 *
 *  Parameters    : TAG connection, UBYTE table_id, USHORT table_id_extension,
 *                  void (*FnSTAvailable)(HANDLE handle)
 *  Changes       :
 *  Returns       : HANDLE
 *
 ******************************************************************************/

STATUS EnableNwfPbkSISubTable(void *payload)
{
    DBM_PL_ENABLE_PDT_SUB_TABLE *pdt_payload = (DBM_PL_ENABLE_PDT_SUB_TABLE *)payload;
    PMT_NWF_PLBK_CTRL *pmt_control = NULL;
    STATUS status = NOT_OK;

    if (pdt_payload->sub_table_id.table_id == TID_PMT)
    {

        /* Do callback, if PMT is already available for this xconnection */
        pmt_control = FindNwfPlbkCtrl(pdt_payload->xconnection);

        if((pmt_control != NULL) && (pdt_payload->FnSTAvailable != NULL))
        {
            if(pmt_control->primary_pmt_tag != NULL)
            {
                /* PMT is available, do callback */
                ((NWF_PLBK_ST_HANDLE *)(pdt_payload->nw_plbk_st_handle))->id |= SUB_TABLE_AVAILABLE;

                (pdt_payload->FnSTAvailable)((HANDLE)(((NWF_PLBK_ST_HANDLE *)(pdt_payload->nw_plbk_st_handle))->id));
            }

            /* Associate ABR subtable handle with ABR PMT control */
            AssocNwfPbkSubtableToHandle(((NWF_PLBK_ST_HANDLE *)(pdt_payload->nw_plbk_st_handle)), pmt_control);

            status = OK;
        }
        else
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_WARNING,
                       INS_FILE_LINE,
                       "EnableNwfPbkSISubTable",
                       "ERROR:"));
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : AssocNwfPbkSubtableToHandle
 *  Description   : Registeres ABR sub table handle with ABR PMT control, callback
 *                  will be done only after PMT is acquired
 *
 *  Parameters    : NWF_PLBK_ST_HANDLE *sub_table_handle
 *                  PMT_NWF_PLBK_CTRL *pmt_control: for the xconnection
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static void AssocNwfPbkSubtableToHandle(NWF_PLBK_ST_HANDLE *sub_table_handle, PMT_NWF_PLBK_CTRL *pmt_control)
{
    USHORT indx;

    for(indx = 0; indx < MAX_NUM_NWF_PLBK_ST_CLBCK_FNS; indx++)
    {
        if(pmt_control->nwf_sub_table_handle[indx] == NULL)
        {
            pmt_control->nwf_sub_table_handle[indx] = sub_table_handle;
            break;
        }
    }

    return;
}
/*******************************************************************************
 *
 *  Function Name : DissocNwfPbkSubtableToHandle
 *  Description   : DeRegisteres ABR sub table handle with ABR PMT control
 *
 *  Parameters    : PMT_NWF_PLBK_CTRL *pmt_control: for the xconnection
 *              USHORT id: index for nwf_pbk_sub_table_handles
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static void DissocNwfPbkSubtableToHandle(PMT_NWF_PLBK_CTRL *pmt_control, ULONG id)
{
    USHORT indx = 0;

    for(indx = 0; indx< MAX_NUM_NWF_PLBK_ST_CLBCK_FNS; indx++)
    {
        if((NULL != pmt_control->nwf_sub_table_handle[indx])&&
           (id == pmt_control->nwf_sub_table_handle[indx]->id))
        {
            pmt_control->nwf_sub_table_handle[indx] = NULL;
            break;
        }
    }

    return;
}

/*******************************************************************************
 *
 *  Function Name : DisableNwfPbkSISubTable
 *  Description   :
 *
 *  Parameters    : HANDLE handle
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void DisableNwfPbkSISubTable(HANDLE handle)
{
    USHORT indx = 0;
    PMT_NWF_PLBK_CTRL *pmt_control = NULL;

    for(indx = 0; indx < NUM_NWF_PBK_SUB_TABLE_HANDLES; indx++)
    {
        if(!HANDLE_CMP(nwf_pbk_sub_table_handles[indx].id, handle))
        {
            pmt_control = FindNwfPlbkCtrl(nwf_pbk_sub_table_handles[indx].xconnection);

            if(NULL != pmt_control)
            {
                /* Dissociate subtable from PMT control */
                DissocNwfPbkSubtableToHandle(pmt_control, nwf_pbk_sub_table_handles[indx].id);
            }

            /* ULive01284948: STB lost AV on OTT channels on performing few channel
               zap's(10 to 20) - Recovery is to reboot */
            ResetNwfPbkSubTableHandle(&nwf_pbk_sub_table_handles[indx]);

            break;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : ResetNwfPbkSubTableHandle
 *  Description   : Resets nwf pbk sub table handle
 *
 *  Parameters    : NWF_PLBK_ST_HANDLE * handle
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void ResetNwfPbkSubTableHandle(NWF_PLBK_ST_HANDLE * handle)
{
    handle->id  = 0;
    handle->xconnection = XCONNECTION_INVALID;
    handle->FnSTAvailable = NULL;
    handle->table_id_extension = 0;
}


/*******************************************************************************
 *
 *  Function Name : LockNwfPbkSISubTable
 *  Description   :
 *
 *  Parameters    : HANDLE subtable_tag
 *  Changes       :
 *  Returns       : UBYTE *
 *
 ******************************************************************************/
UBYTE* LockNwfPbkSISubTable(HANDLE subtable_tag)
{
    USHORT indx;
    UBYTE *section = NULL;
    XC_PMT_TABLE_ACCESS pmt_access;

    for(indx = 0; indx < NUM_NWF_PBK_SUB_TABLE_HANDLES; indx++)
    {
        if(!HANDLE_CMP(nwf_pbk_sub_table_handles[indx].id, subtable_tag))
        {
            if(XCGetPmtContext(nwf_pbk_sub_table_handles[indx].xconnection, &pmt_access) == OK)
            {
                /* Lock PMT and get pointer */
                (void)(*(pmt_access.Lock))(nwf_pbk_sub_table_handles[indx].xconnection,
                                          &section, NULL,
                                          nwf_pbk_sub_table_handles[indx].table_id_extension);

                break;
            }
        }
    }

    return section;
}


/*******************************************************************************
 *
 *  Function Name : UnlockNwfPbkSISubTable
 *  Description   :
 *
 *  Parameters    : HANDLE subtable_tag
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void UnlockNwfPbkSISubTable(HANDLE subtable_tag)
{
    USHORT indx;
    XC_PMT_TABLE_ACCESS pmt_access;

    for(indx = 0; indx < NUM_NWF_PBK_SUB_TABLE_HANDLES; indx++)
    {
        if(!HANDLE_CMP(nwf_pbk_sub_table_handles[indx].id, subtable_tag))
        {
            if(XCGetPmtContext(nwf_pbk_sub_table_handles[indx].xconnection, &pmt_access) == OK)
            {
                /* Free pmt */
                (*(pmt_access.Unlock))(nwf_pbk_sub_table_handles[indx].xconnection, NULL);
            }
            break;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : IsNwfPbkSubTable
 *  Description   : Check if given handle is being used to get PMT for abr
 *
 *  Parameters    : HANDLE handle
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN IsNwfPbkSubTable(HANDLE handle)
{
    BOOLEAN sub_table_found = FALSE;
    USHORT indx;

    for(indx = 0; indx < NUM_NWF_PBK_SUB_TABLE_HANDLES; indx++)
    {
        if(!HANDLE_CMP(nwf_pbk_sub_table_handles[indx].id, handle))
        {
            sub_table_found = TRUE;
            break;
        }
    }

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "IsNwfPbkSubTable",
                       "sub_table_found = %d",
                       sub_table_found));

    return sub_table_found;
}

#endif /* ENABLE_NWFILE_PLAYBACK */


/*******************************************************************************
 *
 *  Function Name : SubTablePlayback
 *  Description   : Check if given handle is being used to get PMT in a playback
 *                  xconnection.
 *
 *  Parameters    : HANDLE handle
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN SubTablePlayback(HANDLE handle)
{
    USHORT i;

    for (i=0; i<NUM_PLAYBACK_HANDLES; i++)
    {
        if (!HANDLE_CMP(playback_handles[i].id, handle))
        {
            return(TRUE);
        }
    }
    return(FALSE);
}


/*******************************************************************************
 *
 *  Function Name : LockSISubTablePlayback
 *  Description   :
 *
 *  Parameters    : HANDLE subtable_tag
 *  Changes       :
 *  Returns       : UBYTE *
 *
 ******************************************************************************/
UBYTE * LockSISubTablePlayback(HANDLE subtable_tag)
{
    USHORT i;
    UBYTE *section;
    STATUS status;
    XC_PMT_TABLE_ACCESS pmt_access;

    for (i=0; i<NUM_PLAYBACK_HANDLES; i++)
    {
        if (!HANDLE_CMP(playback_handles[i].id, subtable_tag))
        {
            status = XCGetPmtContext(playback_handles[i].xconnection,&pmt_access);
            if (status == OK)
            {
              /* Lock PMT and get pointer */
                status = (*(pmt_access.Lock))(playback_handles[i].xconnection,
                    &section, &playback_handles[i].access,
                    playback_handles[i].table_id_extension);

                if (status == OK)
                {
                    return(section);
                }

            }
        }
    }

    return(NULL);
}


/*******************************************************************************
 *
 *  Function Name : UnlockSISubTablePlayback
 *  Description   :
 *
 *  Parameters    : HANDLE subtable_tag
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void UnlockSISubTablePlayback(HANDLE subtable_tag)
{
    USHORT i;
    XC_PMT_TABLE_ACCESS pmt_access;

    for (i=0; i<NUM_PLAYBACK_HANDLES; i++)
    {
        if (!HANDLE_CMP(playback_handles[i].id, subtable_tag))
        {
            if (XCGetPmtContext(playback_handles[i].xconnection, &pmt_access) == OK)
            {
                /* Free pmt */
                (*(pmt_access.Unlock))(playback_handles[i].xconnection, &playback_handles[i].access);
            }
            break;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : NextSISubTableSectionPlayback
 *  Description   :
 *
 *  Parameters    : HANDLE subtable_tag
 *  Changes       :
 *  Returns       : UBYTE *
 *
 ******************************************************************************/
UBYTE * NextSISubTableSectionPlayback(HANDLE subtable_tag)
{
    subtable_tag = subtable_tag; /*To remove Lint warning 715*/
    /* In playback we only allow PMT acquisition and PMT has only one section */
    return(NULL);
}


/*******************************************************************************
 *
 *  Function Name : DisableSISubTablePlayback
 *  Description   :
 *
 *  Parameters    : HANDLE handle
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void DisableSISubTablePlayback(HANDLE handle)
{
    USHORT i;

    for (i=0; i<NUM_PLAYBACK_HANDLES; i++)
    {
        if (!HANDLE_CMP(playback_handles[i].id, handle))
        {
            playback_handles[i].id = 0; /* free handle */
            playback_handles[i].xconnection = XCONNECTION_INVALID;
            playback_handles[i].FnSTAvailable = NULL;
            break;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : ProccessNewPMTPlaybackAvailable
 *  Description   :
 *
 *  Parameters    : HANDLE handle
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ProcessNewPMTPlaybackAvailable(void *payload)
{
    USHORT i;
    XCONNECTION xconnection = ((DBM_PL_NEW_PLAYBACK_PMT *)payload)->xconnection;

    for (i=0; i<NUM_PLAYBACK_HANDLES; i++)
    {
        if (playback_handles[i].xconnection == xconnection)
        {
            playback_handles[i].id |= SUB_TABLE_NEW_VERSION;
            (*playback_handles[i].FnSTAvailable)((HANDLE)playback_handles[i].id);

            return OK;
        }
    }

    return NOT_OK;
}

/****************************************************************************
 *
 *  Function Name : APISetNetworkId
 *  Description   : Sets the network id to be used during the step scan search
 *
 *  Arguments In  : network id - broadcaster's network id
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                    SEARCH_IN_PROGRESS if a step scan is currently being performed.
 *                    CALLING_PARAMETER_ERROR
 *
 ******************************************************************************/

STATUS APISetNetworkId(USHORT network_id)
{
    STATUS api_status = ERROR;
    DBM_PL_SET_NETWORK_ID ev_pl;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN ret_pl;

    /* set up payload */
    ev_pl.network_id = network_id;
    /* inform DB manager of change */
    if (OSQEasyPostSync(&ev_pl, sizeof(ev_pl), DBM_EV_QUEUE, APP_TASK, DBM_TASK, DBM_EV_SET_NETWORK_ID, &ret_ev, &ret_pl, sizeof(ret_pl)) == OK)
    {
        api_status = ret_pl.status;
    }

    return (api_status);
}

/*******************************************************************************
 *
 *  Function Name : APIRegisterSupplementarySection
 *  Description   : Although Core4 is still not compatible with North American
 *                  cable, we need to support this function to link with
 *                  iEngine. It will be properly implemented when we add all the
 *                  North American cable stuff.
 *
 *  Parameters    : UBYTE *section - pointer to application section buffer
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
STATUS APIRegisterSupplementarySection(UBYTE *section)
{
        DBM_PL_SYNC_RETURN ret_pl;
        DBM_PL_ADD_SUPPLEMENTARY_SECTION pld;
        SECTION *p_section;
        STATUS status = ERROR;
        ULONG ret_ev;

        if((section != NULL) && (DBMAN_IsStepScanSearching() == FALSE))
        {
            if(section[0] == TID_NIT_OTHER)
            {
                if(CreateSection(&p_section, section) == OK)
                {
                    pld.section = (TAG)p_section;
                    pld.xconnection = XCONNECTION_INVALID;

                    if(OSQEasyPostSync(&pld,
                                       sizeof(pld),
                                       DBM_EV_QUEUE,
                                       OSGetTaskID(),
                                       DBM_TASK,
                                       DBM_EV_ADD_SUPPLEMENTARY_SECTION,
                                       &ret_ev,
                                       &ret_pl,
                                       sizeof(ret_pl)) == OK)
                    {
                        status = ret_pl.status;
                    }
                }
            }
            /*else
            {
                status = ILLEGAL_PARAMETER;
            }
            */
        }

        return(status);
}


/*******************************************************************************
 *
 *  Function Name : CreateSection
 *  Description   : This function will create a new section object for addition
 *                : to the section list of a sub-table.
 *
 *  Parameters    : SECTION **section   - SECTION object to be created
 *                : UBYTE *section_data - data to write to new section object
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CreateSection(SECTION **section, UBYTE *section_data)
{
    UBYTE *section_data_pointer;
    STATUS status = NOT_OK;
    USHORT section_length;

    section_length = ((section_data[SECTION_LENGTH_OFFSET] & 0x0F) * BYTE_OFFSET) +
                     section_data[SECTION_LENGTH_OFFSET + 1];
    section_length += LEN_SEC_START;
    /*CQ 882883 - separating the section memory pool from the existing section memory pool*/
    if(GetSupplementarySectionBuffer(section_length, &section_data_pointer, (void**)section) == OK)
    {
        memcpy(section_data_pointer, section_data, section_length);

        status = OK;
    }

    return(status);
}

#ifdef AZ_MODULE
/*******************************************************************************
 *
 *  Function Name : EnableAzTable
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EnableAzTable(USHORT identity,TABLE_TYPE table)
{

    STATUS status = NOT_OK;
    DBM_PL_ENABLE_AZ_TABLE ev_pl;

    ev_pl.table = table;
    ev_pl.code = identity;
    ev_pl.xconnection = XCONNECTION_INVALID;

    status = OSQEasyPost(&ev_pl,
                           sizeof(ev_pl),
                           DBM_EV_QUEUE,
                           OSGetTaskID(),
                           DBM_TASK,
                           DBM_EV_ENABLE_AZ_TABLE);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DisableAzTable
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS DisableAzTable(USHORT identity,TABLE_TYPE table)
{
    STATUS status = NOT_OK;
    DBM_PL_DISABLE_AZ_TABLE ev_pl;

    ev_pl.table = table;
    ev_pl.code = identity;
    ev_pl.xconnection = XCONNECTION_INVALID;

    status = OSQEasyPost(&ev_pl,
                           sizeof(ev_pl),
                           DBM_EV_QUEUE,
                           OSGetTaskID(),
                           DBM_TASK,
                           DBM_EV_DISABLE_AZ_TABLE);
    return (status);
}
#endif

/*******************************************************************************
*
*  Function Name : APISetTablePID
*  Description   : To set Non Standard PID values to the tables
*
*  Parameters    :TABLE_TYPE table_type - Table Type
*                 USHORT pid - Table PID value
*
*  Changes       :
*  Returns       : STATUS
*
******************************************************************************/
STATUS APISetTablePID(TABLE_TYPE table_type, USHORT pid)
{
    return (SetTablePID(table_type, pid));
}

STATUS APISetTableTimeOut(TABLE_TYPE table_type,BOOLEAN Other, USHORT timeout)
{
   return (SetTableTimeout(table_type,Other, timeout));
}

/*******************************************************************************
*
*  Function Name : APIGetTableTimeOut
*  Description   : To get table timeout
*
*  Parameters    : TABLE_TYPE table_type - Table Type
*                  BOOLEAN Other -it will be FALSE if Table is of Type ACTUAL
*                  and TRUE if Table Type is  OTHERS
*                  USHORT *timeout
*
*  Changes       : timeout
*  Returns       : STATUS
*
******************************************************************************/
STATUS APIGetTableTimeOut(TABLE_TYPE table_type,BOOLEAN Other, USHORT *timeout)
{
   return (GetTableTimeout(table_type, Other, timeout));
}

#ifdef PPV_MULTIOFFER_SUPPORT

/*******************************************************************************
*
*  Function Name : APIRequestEventInfo()
*  Description   : This API gives offer extended information for the given offer ID
*
*  Parameters    :TAG *tag
*                :EVENT_INFO_REQ *event_info_req
*                :EVENT_INFO_RES *event_info_res
*  Changes       :
*  Returns       : STATUS
*
******************************************************************************/

STATUS APIRequestEventInfo (TAG *tag, EVENT_INFO_REQ *event_info_req, EVENT_INFO_RES *event_info_res)
{
   STATUS status = DATA_NOT_AVAILABLE;
   STATUS internal_return_status = NOT_OK;
   if ( ( *tag == NULL ) && (event_info_req != NULL ))
   {
       /* This is an Async call */
       DBM_PL_PPV_MULTIOFFER_EXT offer_ext_pl;

       MOExtend_GetNewMoxAcqusitionTag( event_info_req->event_info_req_query.multioffer_ext_info_req.offer_id, tag );

       offer_ext_pl.request_tag = (TAG)*tag;
       offer_ext_pl.offer_id = event_info_req->event_info_req_query.multioffer_ext_info_req.offer_id;
       offer_ext_pl.xconnection = XCONNECTION_INVALID;

       internal_return_status = OSQEasyPost(&offer_ext_pl,
                                   sizeof(offer_ext_pl),
                                   DBM_EV_QUEUE,
                                   OSGetTaskID(),
                                   DBM_TASK,
                                   DBM_EV_MOFFER_EXT_ENABLE_ACQ );
       if (internal_return_status == OK)
       {
          status = STATUS_ASYNC;
       }
   }
   else if ( ( *tag != NULL ) && ( event_info_res != NULL ) )
   {
      USHORT loc_offer_id;
      /*
       * This is sync call. EV_EVENT_REQ_STATUS is already received Now retrieve
       * the offer extended info from cache and expose same to application
       *
       * Extract the offer_id by passing the tag and check whether event_info_res
       * holds this offer_id
       */
       MOExtend_GetMoxAcqusitionOfferId( *tag, &loc_offer_id );

       event_info_res->event_info_res_data.multioffer_ext_info_res.offer_id = loc_offer_id;

       internal_return_status = MOExtend_GetOfferExtendedInfo( &(event_info_res->event_info_res_data.multioffer_ext_info_res) );
       if (internal_return_status == OK)
       {
           status = STATUS_SYNC;
       }
   }
   return (status);
}

/*******************************************************************************
*
*  Function Name : APICancelEventRequest()
*  Description   : This API can be used to cancel an ongoing asynchronous request
*                  or all the ongoing asynchronous requests
*
*  Parameters    : ULONG Flag {QUERY_ SPECIFIED, QUERY_ALL} ;
*                : TAG tag - tag retrieved by calling APIEventRequestInfo
*
*  Changes       :
*  Returns       : STATUS
*
******************************************************************************/

STATUS APICancelEventRequest( ULONG flag, TAG tag )
{
   STATUS status = NOT_OK;
   DBM_PL_PPV_MULTIOFFER_EXT offer_ext_pl;

   flag = flag; /*To remove Lint warning 715*/

   MOExtend_GetMoxAcqusitionOfferId( tag, &offer_ext_pl.offer_id );
   offer_ext_pl.request_tag =  tag;
   offer_ext_pl.xconnection = XCONNECTION_INVALID;

   status = OSQEasyPost(&offer_ext_pl,
                         sizeof(offer_ext_pl),
                         DBM_EV_QUEUE,
                         OSGetTaskID(),
                         DBM_TASK,
                         DBM_EV_MOFFER_EXT_DISABLE_ACQ );

   return (status);
}

#else

STATUS APIRequestEventInfo (TAG *tag, EVENT_INFO_REQ *event_info_req, EVENT_INFO_RES *event_info_res)
{
    tag = tag;
    event_info_req = event_info_req;
    event_info_res = event_info_res; /*To remove Lint warning 715*/

    return (FEATURE_NOT_SUPPORTED);
}

STATUS APICancelEventRequest( ULONG flag, TAG tag )
{
    flag = flag;
    tag = tag;      /*To remove Lint warning 715*/
    return (FEATURE_NOT_SUPPORTED);
}

#endif /* PPV_MULTIOFFER_SUPPORT */

/*******************************************************************************
*
*  Function Name : APIRegisterNITPassphrase()
*  Description   : This API is used to register NIT passphrase to support Signed NIT
*                : feature in Core
*  Parameters    : UBYTE num_nit_passphrases - Number of NIT passphrases that are
*                :     to be registered with this call.
*                : NIT_PASSPHRASE *nit_passphrase - pointer to filled NIT passphrase
*                :     structure
*
*  Changes       :
*  Returns       : OK - Success
*                : NOT_OK - If the passphrase_length of any one passphrase is greater
*                :   than MAX_NIT_PASSPHRASE_LENGTH
*
******************************************************************************/
STATUS APIRegisterNITPassphrase(UBYTE num_nit_passphrases, NIT_PASSPHRASE *nit_passphrase)
{
   UBYTE passphrase_count = 0;
   STATUS status = OK;

   /* Make sure that num_nit_passphrases is less than MAX_NUM_NIT_PASSPHRASES */
   if (num_nit_passphrases > MAX_NUM_NIT_PASSPHRASES)
   {
      status = NOT_OK;
   }

   if (status == OK)
   {
      /* Next make sure that passpharse lengths of all the passpharses are less than or equal to
       * MAX_NIT_PASSPHRASE_LENGTH */
      for (passphrase_count = 0; passphrase_count < num_nit_passphrases; ++passphrase_count)
      {
         if (nit_passphrase[passphrase_count].passphrase_length > MAX_NIT_PASSPHRASE_LENGTH)
         {
            status = INVALID_PARAMETER;
            break;
         }
      }
   }

   if (status == OK)
   {
      for (passphrase_count = 0; passphrase_count < MAX_NUM_NIT_PASSPHRASES; ++passphrase_count)
      {
         /* Initialise length only once */
         mw_nit_passphrase[passphrase_count].passphrase_length = INVALID_PASSPHRASE_LENGTH;
      }
      /* Upon first registration, signed NIT feature gets enabled. Once this feature is enabled, there is no way
       * to disable it */
      signed_nit_feature_support = TRUE;
      for (passphrase_count = 0; passphrase_count < num_nit_passphrases; ++passphrase_count)
      {
         mw_nit_passphrase[passphrase_count].passphrase_length = nit_passphrase[passphrase_count].passphrase_length;
         memcpy(mw_nit_passphrase[passphrase_count].passphrase, nit_passphrase[passphrase_count].passphrase,
            sizeof(UBYTE) * nit_passphrase[passphrase_count].passphrase_length);
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIRegisterNITPassphrase","Passphrase Registered[%d]", passphrase_count+1));
      }
   }
   return (status);
}

/*******************************************************************************
 *
*  Function Name : APIRegisterBATPassphrase
*  Description   : This API is used to register BAT passphrase to support
*                : Signed BAT feature in Core.
*  Parameters    : UBYTE num_bat_passphrases - Number of BAT passphrases that are
*                :     to be registered with this call.
*                : BAT_PASSPHRASE *bat_passphrase - pointer to filled BAT
*                : passphrase structure
*
*  Changes       :
*  Returns       : OK - Success
*                : NOT_OK - If the passphrase_length of any one passphrase is
*                : greater than MAX_BAT_PASSPHRASE_LENGTH
*
******************************************************************************/
STATUS APIRegisterBATPassphrase(UBYTE num_bat_passphrases, BAT_PASSPHRASE *bat_passphrase)
{
   UBYTE passphrase_count = 0;
   STATUS status = OK;

   /* Make sure that num_bat_passphrases is less than MAX_NUM_BAT_PASSPHRASES */
   if (num_bat_passphrases > MAX_NUM_BAT_PASSPHRASES)
   {
      status = NOT_OK;
   }

   /* NULL Check for the pointer  */
   if ((OK == status) && (NULL == bat_passphrase))
   {
       status = INVALID_PARAMETER;
   }

   if (status == OK)
   {
      /* Next make sure that passpharse lengths of all the passpharses are less than or equal to
       * MAX_BAT_PASSPHRASE_LENGTH */
      for (passphrase_count = 0; passphrase_count < num_bat_passphrases; ++passphrase_count)
      {
         if (bat_passphrase[passphrase_count].passphrase_length > MAX_BAT_PASSPHRASE_LENGTH)
         {
            status = INVALID_PARAMETER;
            break;
         }
      }
   }

   if (status == OK)
   {
      for (passphrase_count = 0; passphrase_count < MAX_NUM_BAT_PASSPHRASES; ++passphrase_count)
      {
         /* Initialise length only once */
         mw_bat_passphrase[passphrase_count].passphrase_length = INVALID_PASSPHRASE_LENGTH;
      }
      /* Upon first registration, signed BAT feature gets enabled. Once this feature is enabled, there is no way
       * to disable it */
      signed_bat_feature_support = TRUE;
      for (passphrase_count = 0; passphrase_count < num_bat_passphrases; ++passphrase_count)
      {
          mw_bat_passphrase[passphrase_count].passphrase_length = bat_passphrase[passphrase_count].passphrase_length;
          memcpy(mw_bat_passphrase[passphrase_count].passphrase, bat_passphrase[passphrase_count].passphrase,
          sizeof(UBYTE) * bat_passphrase[passphrase_count].passphrase_length);
          CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIRegisterBATPassphrase","Passphrase Registered[%d]", passphrase_count+1));
      }
   }
   return (status);
}


/*******************************************************************************
 *
 *  Function Name : EnableBouquet
 *  Description   : Posts the enable bouquet event to DBMAN, *without* updating the current_bouquet.
 *                       Used by APISetCoreConfigParam when the second BAT is requested (containing
 *                       volume control information).
 *                       Still executes in the application thread context (typically via APISetCoreConfig)
 *  Parameters    : bouquet_id - the 'magic' bouquet containing volume adjustments.
 *  Changes       : Nothing
 *  Returns       : OK if all hunky-dory, error code otherwise.
 *
 ******************************************************************************/
STATUS EnableCoreBouquet(USHORT bouquet_id)
{
#ifdef ENABLE_SARFT_SUPPORT
    return (OK);
#else
    STATUS status = ERROR;
    DBM_PL_ENABLE_BOUQUET ev_pl;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN ret_pl;

    ev_pl.bouquet_id = bouquet_id;
    status = OSQEasyPostSync(&ev_pl, sizeof(ev_pl), DBM_EV_QUEUE, APP_TASK, DBM_TASK, DBM_EV_ENABLE_BOUQUET, &ret_ev, &ret_pl, sizeof(ret_pl));
    if (status == OK)
    {
        status = ret_pl.status;
    }
    return (status);
#endif /* ENABLE_SARFT_SUPPORT */
}

/*******************************************************************************
 *
 *  Function Name : DisableBouquet
 *  Description   : Posts the disable bouquet event to DBMAN, *without* updating the current_bouquet.
 *                       Used by APISetCoreConfigParam when the second BAT is disabled.
 *                       (That is, volume adjustment per service is no longer required).
 *                       Still executes in the application thread context (typically from APISetCoreConfig)
 *  Parameters    : bouquet_id - the 'magic' bouquet containing volume adjustments.
 *  Changes       : Nothing
 *  Returns       : OK if all hunky-dory, error code otherwise.
 *
 ******************************************************************************/
STATUS DisableCoreBouquet(USHORT bouquet_id)
{
    STATUS status;
    STATUS api_status = ERROR;
    DBM_PL_DISABLE_BOUQUET ev_pl;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN ret_pl;

    ev_pl.bouquet_id = bouquet_id;
    status = OSQEasyPostSync(&ev_pl, sizeof(ev_pl), DBM_EV_QUEUE, APP_TASK, DBM_TASK, DBM_EV_DISABLE_BOUQUET, &ret_ev, &ret_pl, sizeof(ret_pl));
    if (status == OK)
    {
        api_status = ret_pl.status;
    }
    return (api_status);
}

/*******************************************************************************
 *
 *  Function Name : CORE_GetGlobalSIConnection
 *  Description   : Returns the common xconnection used for common SI collection
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : common xconnection
 *
 ******************************************************************************/
ULONG CORE_GetGlobalSIConnection(void)
{
    return ((ULONG)GetCommonXconnectionNumber());
}

/*******************************************************************************
 *
 *  Function Name : EnableEitService
 *  Description   : Enable the acquisition of the EIT subtable with the
 *                  infomation of the service given as parameter.
 *                  EIT-SCH and EIT-REF are being acquired as global tables
 *                  (no xconnecion necessary). The EIT-PF can be acquired in
 *                  several xconnections internally but from the application point of
 *                  view, it is a common table.
 *
 *  Parameters    : SERVICE_REF *service_ref
 *                  TABLE_TYPE table
 *  Changes       : database table structures, scheduler strutures, etc.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    STATUS status = NOT_OK;
#ifdef EITSC_FAST_LOAD
    SERV_INFO service_info;

  if(table == EIT_SCHED)
  {
#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
        if (sec_acq_index < DBG_LIST_SIZE)
        {
            sec_acq_time[sec_acq_index].svcId = service_ref->service_id;
            sec_acq_time[sec_acq_index].ts_id= service_ref->transport_stream_id;
            sec_acq_time[sec_acq_index].network_id= service_ref->original_network_id;
            sec_acq_time[sec_acq_index].action = 0;
            sec_acq_time[sec_acq_index].sec_count_day_0_3= 0;
            sec_acq_time[sec_acq_index].sec_count_day_4_7 = 0;
            sec_acq_index++;
        }
#endif
        status = APIServiceInfo(service_ref, &service_info);

        /* Add only the services for which:
         * 1. SDT is not yet acquired
         * 2. SDT is acquired and EITSC_FLAG is true
         */
        if(((status != OK)  || ((status == OK) && (service_info.eitsc_flag)))
            && (g_svc_count < MAX_NUM_SERVICES))
        {
            AddToSvcListHead((SERVICE_REF *)service_ref);
        }

        status = ProcessScheduleOrder(UTALISE, (SERVICE_REF *)service_ref);
#ifdef ENABLE_EITDB_SUPPORT
        if(status == OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Adding Service ref: <%d,%d,%d>",service_ref->original_network_id,service_ref->transport_stream_id,service_ref->service_id));
            AddToEITDBSvcList((SERVICE_REF *)service_ref);
        }
#endif
      }
      else
      {
        status = PostScheduleMessage(service_ref, table);
      }
#else /* #ifdef EITSC_FAST_LOAD */
#ifndef CORE_DISABLE_DVBSI
    if(table == EIT_SCHED)
    {
    /*If ENABLE_EITPF_OTHERS_SUPPORT is enabled then EITPFO collection will be
    *enabled for the services requested for EIT SCH*/
    status = ProcessScheduleOrder(UTALISE, (SERVICE_REF *)service_ref);

#ifdef ENABLE_EITDB_SUPPORT
    if(status == OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Adding Service ref: <%d,%d,%d>",service_ref->original_network_id,service_ref->transport_stream_id,service_ref->service_id));
        AddToEITDBSvcList((SERVICE_REF *)service_ref);
    }
#endif
  }
  else
#endif /* !CORE_DISABLE_DVBSI */
  {
    status = PostScheduleMessage(service_ref, table);
  }
#endif
  return (status);
}

/*******************************************************************************
 *
 *  Function Name : DisableAllEitServices
 *  Description   : Disable the acquisition of all the EIT tables the
 *                  requested by the application before.
 *
 *  Parameters    : TABLE_TYPE table, EIT_LIST_TYPE eit_list_types
 *  Changes       : database table structures, scheduler strutures, etc.
 *  Returns       : STATUS
 *
 ******************************************************************************/
#ifdef ENABLE_EMD_SUPPORT
STATUS DisableAllEitServices(TABLE_TYPE table, EIT_LIST_TYPE eit_list_types)
#else
STATUS DisableAllEitServices(TABLE_TYPE table)
#endif
{
    DBM_PL_SYNC_RETURN ret_pl;
    DBM_PL_DISABLE_ALL_EIT_SERVICES ev_pl;
    ULONG ret_ev;
    STATUS status;
#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
    int main_index;
#endif
    UBYTE  no_of_retries = MSG_Q_MAX_NO_OF_RETRY; /* CQ881507 */

    ev_pl.table = table;
    ev_pl.xconnection = XCONNECTION_INVALID;  /* common xconn number will be used */
#ifdef ENABLE_EMD_SUPPORT
    ev_pl.eit_list_types = eit_list_types;
#endif

    /* CQ 881507 : Bug : Since we used OSQEasyPostSync() earlier, if DBMAN was
     * not able to receive this msg with in the timeout period 1 sec, service list
     * and its status will not be reset, because of which SI Loss can happen
     * Fix : OSQEasyPostSyncTimeout() used instead of OSQEasyPostSync() also retry
     * mechanism applied */
    for (; no_of_retries > 0; no_of_retries--)
    {
        status = OSQEasyPostSyncTimeout(&ev_pl,
                           sizeof(ev_pl),
                           DBM_EV_QUEUE,
                           APP_TASK,
                           DBM_TASK,
                           DBM_EV_DISABLE_ALL_EIT_SERVICES,
                           &ret_ev,
                           &ret_pl,
                             sizeof(ret_pl),
                             OS_NO_TIMEOUT);

        if (status != OS_COULD_NOT_POST)
        {
            break;
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "APIDisableAllEitServices",
                        "SUSPICIOUS!!! DBMAN QUEUE FULL, hence retrying. Retries left : %d",
                        (no_of_retries - 1)));
            OSTimeDly(10);
        }
    }

    if(status == OK)
    {
        status = ret_pl.status;
#ifdef EITSC_FAST_LOAD
        if (table == EIT_SCHED)
        {
#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
            for(main_index = 0; main_index < sec_acq_index; main_index++)
            {
                sec_acq_time[main_index].svcId = 0;
                sec_acq_time[main_index].ts_id= 0;
                sec_acq_time[main_index].network_id= 0;
                sec_acq_time[main_index].action = 0;
                sec_acq_time[main_index].sec_count_day_0_3= 0;
                sec_acq_time[main_index].sec_count_day_4_7 = 0;
            }
            sec_acq_index = 0;
#endif
            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableAllEitServices","Remove All the services from svc_list_head \n"));
            RemoveAllFromSvcListHead();
        }
#endif
    }
    return (status);
}

/******************************************************************************************
 *
 *  Function Name : GetBouquetID
 *  Description   : This function returns the bouquet ID as set by APIEnableBouquetID/
 *                        APIEnableBouquetIDEx.
 *                       a) If the STB is in non-hybrid mode, it will return the bouquet
 *                          set through APIEnableBouquetID
 *                       b) If the STB is in hybrid mode , with multiple bouquets set, it
 *                          will return the non-IP default bouquet
 *                       c) If the STB is in IP mode , with only the IP bouquet set, it
 *                          will return the IP bouquet
 *  Parameters   : none
 *  Returns       : USHORT - bouquet id
 *
 *******************************************************************************************/
USHORT GetBouquetID(void)
{
    USHORT bouquet_id = current_bouquet_id;
    USHORT ip_bouquet_id = 0;
    FRONTEND_TYPE front_end_types[MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED] = {0};
    UBYTE num_of_frontend_types = 0;

    (void)GetFrontendTypes(front_end_types, &num_of_frontend_types);

    /*CQ1732457*/
    if ((num_of_frontend_types == 1) && (IP_FRONTEND == front_end_types[0]))
    {
        /*STB is in IP mode,return the IP bouquet*/
        if (OK == GetBouquetIdBySourceType(IP_FRONTEND, &ip_bouquet_id))
        {
            bouquet_id = ip_bouquet_id;
        }
    }

    return bouquet_id;
}


/******************************************************************************************
 *
 *  Function Name : IsService3rdParty
 *  Description   : This function checks if the service is a home service or third party service
 *                  by checking if the network id matches the home network id or not.
 *  Parameters    : network_id
 *  Returns       : TRUE - if the service is 3rd party (network id doesnt belong to the home broadcaster)
 *                  FALSE - if the service is not 3rd party
 *******************************************************************************************/
BOOLEAN IsService3rdParty(USHORT network_id)
{
        USHORT *nw_ids = NULL;
        UBYTE no_of_nw_ids = 0;
        BOOLEAN third_party_status = TRUE;
        UBYTE i = 0;

        if (OK == CLIENT_GetBroadcasterNetworkIdList(&nw_ids,&no_of_nw_ids))
        {
            for (i = 0; i < no_of_nw_ids; i ++)
            {
                if (network_id == nw_ids[i])
                {
                    third_party_status = FALSE;
                    break;
                }
            }
        }
    return (third_party_status);
}

/*******************************************************************************
 *
 *  Function Name : APIEnableSKEVTBTableAcquisition
 *  Description   : Enable the acquisition of the SKEVTB subtable with the
 *                  infomation of the service given as parameter.
 *                  SKEVTB-SCH  is being acquired as global tables
 *                  (no xconnecion necessary).
 *  Parameters    : TABLE_TYPE table
 *  Changes       : database table structures, scheduler strutures, etc.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIEnableSKEVTBTableAcquisition(TABLE_TYPE table)
{
    STATUS api_status = ERROR;
#ifdef SKEVT_B_SCHEDULE
    STATUS status;
    DBM_PL_ENABLE_SKEVTB_TABLE_ACQUISITION ev_pl;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN ret_pl;
    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIEnableSKEVTBTableAcquistion",
                "Enable SKEVTB for TableType(%x)", table));

    ev_pl.table = table;

    ev_pl.xconnection = XCONNECTION_INVALID;
    status = OSQEasyPostSync(&ev_pl,
                             sizeof(ev_pl),
                             DBM_EV_QUEUE,
                             OSGetTaskID(),
                             DBM_TASK,
                             DBM_EV_ENABLE_SKEVTB_TABLE_ACQUISITION,
                             &ret_ev,
                             &ret_pl,
                             sizeof(ret_pl));
    if(status == OK)
    {
       api_status = ret_pl.status;
    }
#endif /*SKEVT_B_SCHEDULE*/

    return(api_status);
}

/*******************************************************************************
 *
 *  Function Name : APIDisableSKEVTBTableAcquisition
 *  Description   : Disable the acquisition of the SKEVTB subtable with the
 *                  infomation of the service given as parameter.
 *                  SKEVTB is being acquired.
 *
 *  Parameters    : TABLE_TYPE table
 *  Changes       : database table structures, scheduler strutures, etc.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIDisableSKEVTBTableAcquisition(TABLE_TYPE table)
{
    STATUS api_status = ERROR;
#ifdef SKEVT_B_SCHEDULE
    STATUS status = NOT_OK;
    DBM_PL_DISABLE_SKEVTB_TABLE_ACQUISITION ev_pl;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN ret_pl;

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIDisableSKEVTBTableAcquistion",
                 "Disable SKEVTB TableType(%x)", table));

    ev_pl.table = table;
    ev_pl.xconnection = XCONNECTION_INVALID;  /* common xconn number will be used */

    status = OSQEasyPostSyncTimeout(&ev_pl,
                                    sizeof(ev_pl),
                                    DBM_EV_QUEUE,
                                    OSGetTaskID(),
                                    DBM_TASK,
                                    DBM_EV_DISABLE_SKEVTB_TABLE_ACQUISITION,
                                    &ret_ev,
                                    &ret_pl,
                                    sizeof(ret_pl),
                                    OS_NO_TIMEOUT);

        if(status == OK)
        {
            api_status = ret_pl.status;
        }

#endif /*SKEVT_B_SCHEDULE*/
    return(api_status);
}

/****************************************************************************
*
*  Function Name : APISetBDLServicesForSKEVTBAcquisition
*
******************************************************************************/
/*!
*  \brief This function send BDL service references to skevtb section parsing.
*
*  \param[in] SERVICE_REF of type BDL service reference type pointer.
*  \param[in] num_bdl_services of type Number of BDL services in bouquet.
*  \return STATUS OK,  after posting BDL service reference in queue.
*  \sa apidbm_return_types
*
******************************************************************************/

STATUS APISetBDLServicesForSKEVTBAcquisition(const SERVICE_REF *service_ref,
                                                     USHORT num_bdl_services)
{
    STATUS api_status = ERROR;

#ifdef SKEVT_B_SCHEDULE
    STATUS status;
    DBM_PL_BDL_SET_SERVICES_FOR_SKEVTB_ACQUISITION ev_pl;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN ret_pl;

    if(service_ref != NULL)
    {
        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "APISetBDLServicesForSKEVTBAcquisition",
                             " ServRef[%u] num_bdl_services[%hu]",
                             service_ref, num_bdl_services));

        ev_pl.service_reference = service_ref;
        ev_pl.num_bdl_services = num_bdl_services;

        status = OSQEasyPostSync(&ev_pl,
                                 sizeof(ev_pl),
                                 DBM_EV_QUEUE,
                                 OSGetTaskID(),
                                 DBM_TASK,
                                 DBM_EV_SET_BDL_SERVICES_FOR_SKEVTB_ACQUISITION,
                                 &ret_ev,
                                 &ret_pl,
                                 sizeof(ret_pl));

        if(status == OK)
        {
            api_status = ret_pl.status;
        }
    }

#endif /*SKEVT_B_SCHEDULE*/

    return(api_status);

}

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
/*******************************************************************************
 *
 *  Function Name : CORE_EnableSISubTableBySectFiltParams
 *  Description   : Set to Demux filter to start acquiring private data sections
 *  Parameters    : TAG xconn - Media connection from ASM
                  : USHORT PID - PIDS (RULES/SPLICE)
                  : USHORT tableID - Table ID
                  : PROCESS_SECTION_DATA processSectionsdata - Response Callback
 *  Returns       : HANDLE - Section request handle
 *
 ******************************************************************************/
HANDLE CORE_EnableSISubTableBySectFiltParams(
    ULONG xconn,
    USHORT PID,
    USHORT tableID,
    SECTION_FILTER_REQ_PARAMS *sect_filt_params,
    PROCESS_SECTION_DATA processSectionsdataClbk)
{
    SUB_TABLE_ID sub_table_id = {0};
    HANDLE request_Handle = NULL;

    if((sub_table_id.table_id != 0xFF) && (PID != NOT_PRESENT))
    {
        sub_table_id.table_id = tableID;
        sub_table_id.sub_table_id_mask = EXTENSIONS_NONE;

        if(sect_filt_params != NULL)
        {
            sub_table_id.req_type = ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS;
            sub_table_id.filter_params.control = sect_filt_params->control;
            sub_table_id.filter_params.timeout = sect_filt_params->timeout;
            memcpy(&sub_table_id.filter_params.value, sect_filt_params->value, DEMUX_SECT_FILTER_CONFIG_LENGTH);
            memcpy(&sub_table_id.filter_params.mask, sect_filt_params->mask, DEMUX_SECT_FILTER_CONFIG_LENGTH);
            memcpy(&sub_table_id.filter_params.mode, sect_filt_params->mode, DEMUX_SECT_FILTER_CONFIG_LENGTH);
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"TMS_SendSectionRequest", "tms_sect_filt_params is NULL"));

        }
        if((request_Handle = CORE_EnableSISubTable((TAG)xconn,PID, &sub_table_id, processSectionsdataClbk)) == NULL)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"TMS_SendSectionRequest", "Request handle is NULL"));
        }
    }
    return request_Handle;
}

/*******************************************************************************
 *
 *  Function Name : CORE_GetNormalizedRequestHandle
 *  Description   : Remove subtable mask from section handle request
 *  Parameters    : HANDLE hSectionRequest - Section request handle
 *  Returns       : HANDLE - Request handle without subtable mask
 *
 ******************************************************************************/
HANDLE CORE_GetNormalizedRequestHandle(HANDLE hSectionRequest)
{
    ULONG section_Request_Handle = (ULONG)hSectionRequest;

    if (section_Request_Handle & SUB_TABLE_AVAILABLE)
    {
        section_Request_Handle &= ~SUB_TABLE_AVAILABLE;
        if(section_Request_Handle & SUB_TABLE_NEW_VERSION)
        {
            section_Request_Handle &= ~SUB_TABLE_NEW_VERSION;
        }
    }
    return ((HANDLE)section_Request_Handle);
}

/*******************************************************************************
 *
 *  Function Name : CORE_FreeSubtableSections
 *  Description   : Free subtable sections
 *  Parameters    : HANDLE hSectionRequest - Section request handle
 *  Returns       : STATUS - OK/ERROR
 *
 ******************************************************************************/
USHORT CORE_FreeSubtableSections(HANDLE hSectionRequest)
{
    DBM_PL_FREE_PDT_SUB_TABLE_SECTIONS payload;
    STATUS status = NOT_OK;

    if (hSectionRequest)
    {
        payload.handle = hSectionRequest;

            if (OS_NO_ERR == OSQEasyPost(&payload, sizeof(payload), DBM_EV_QUEUE,OSGetTaskID(), DBM_TASK, DBM_EV_FREE_PDT_SUB_TABLE_SECTIONS))
            {
                status = OK;
            }
    }
    return status;
}
#endif
/* END_IRIS_DATA_PDT */

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
/****************************************************************************
*
*  Function Name : APIRegisterSIUpdateNotification
*
******************************************************************************/
/*!
*  \brief This function register the new SI (NIT or PMT or SDT or SDTA update
*          notification via NotifyNewNitAvailableCallback function.
*
*  \param[in] TABLE_TYPE si_table_type
*  \param[in] TID_EXTENSIONS tid_extensions
*  \param[in] XCONNECTION_HANDLE xconnection
*  \param[in] NotifySIAvailableCallback notifySIAvailableCallback
*
******************************************************************************/
STATUS APIRegisterSIUpdateNotification(TABLE_TYPE si_table_type,
               TID_EXTENSIONS tid_extensions, XCONNECTION_HANDLE xconnection,
               NotifySIAvailableCallback notifySIAvailableCallback)
{
    STATUS status;
    STATUS api_status = ERROR;
    ULONG ret_ev;

    DBM_PL_SYNC_RETURN ret_pl = {0};
    DBM_PL_SI_UPDATE_REGISTRATION ev_pl = {0};

    ev_pl.si_table_type = si_table_type;
    ev_pl.pmt_info.service_id = tid_extensions.table_id_extension_1;
    ev_pl.pmt_info.xconnection = xconnection;
    ev_pl.notifySIAvailableCallback = notifySIAvailableCallback;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIRegisterSIUpdateNotification"
                                                 "ev_pl[%p]", &ev_pl));

    status = OSQEasyPostSync(&ev_pl,
                             sizeof(ev_pl),
                             DBM_EV_QUEUE,
                             OSGetTaskID(),
                             DBM_TASK,
                             DBM_EV_SI_UPDATE_REGISTRATION,
                             &ret_ev,
                             &ret_pl,
                             sizeof(ret_pl));

    if(status == OK)
    {
        api_status = ret_pl.status;
    }

    return(api_status);

}

/****************************************************************************
*
*  Function Name : APIUnRegisterSIUpdateNotification
*
******************************************************************************/
/*!
*  \brief This function un register the all SI callbacks (NIT or PMT or SDT


*         or SDTA).
*
*  \param[in] TABLE_TYPE table_type.
*
******************************************************************************/
STATUS APIUnRegisterSIUpdateNotification(TABLE_TYPE table_type)
{
    STATUS status;
    STATUS api_status = ERROR;
    ULONG ret_ev;

    DBM_PL_SYNC_RETURN ret_pl = {0};

    status = OSQEasyPostSync(&table_type,
                             sizeof(TABLE_TYPE),
                             DBM_EV_QUEUE,
                             OSGetTaskID(),
                             DBM_TASK,
                             DBM_EV_SI_UPDATE_UNREGISTRATION,
                             &ret_ev,
                             &ret_pl,
                             sizeof(ret_pl));
    if(status == OK)
    {
        api_status = ret_pl.status;
    }

    return(api_status);

}
/* END_IRIS_DATA_SER_DISCOVERY */
