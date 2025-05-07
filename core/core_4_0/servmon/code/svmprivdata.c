/************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 4.0
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmprivdata.c
*  Author              :  Mujammil Basha S
*  Originated          :
*
*  Description         :  Nds Private Data Component control and monitoring
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:54:54  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"


/* XTV includes */
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apiplay.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
#include "apihdtv.h"
#include "apigui.h"


/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "dvb.h"
#include "cmi_cmm.h"
#include "dsmevent.h"
#include "coretask.h"
#include "si_nq.h"
#include "apixdbg.h"
#include "coredbg.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "compctrl.h"
#include "servctrl.h"


#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT

/* Function Prototypes */
MODULE * GetSVMUserPrivateDataModule (UBYTE module_indx);
void InitSVMUserPrivateDataModule(void);
void GetAuxDataSubtableHandle(COMPONENT_TYPE comp_type, HANDLE *handle);

/* static function Prototypes */
static HDI_STATUS StartUserPrivateData(MODULE * self);
static HDI_STATUS StopUserPrivateData(MODULE * self);
static void GetUserPrivateDataPid(MODULE * self, USHORT service_id, USHORT *es_pid);
static void StoreAuxDataSubtableHandle(COMPONENT_TYPE comp_type, HANDLE handle);
static void ResetAuxDataSubtableHandle(COMPONENT_TYPE comp_type);

/* static variable to hold the private data sub table handles */
static HANDLE Aux_Data_SubTable_Handle[PDT_MAX];

/* private data module control functions */
static struct ComponentControl f_nds_private_data_control =
{
    NULL, /* Currently for Private data, ES_PID is not set to the Demux */
    StartUserPrivateData,
    StopUserPrivateData,
    IsPidValidModule
};

/*CQ:1277469:PIP Enabling multiple decoder based component control*/
static struct UpdateMethods f_update_user_private_data_methods[XC_MAX_NUM_CONSUMERS];
static struct ModuleMethods f_user_private_data_methods[XC_MAX_NUM_CONSUMERS];

/* NDS_PRIVATE_DATA MODULE */
static MODULE f_user_private_data_module[XC_MAX_NUM_CONSUMERS];
/* "f_user_private_data_module" single instance of module pointer is used, 
        the above array can be replaced to single oject instead of XC_MAX_NUM_CONSUMERS */

/*******************************************************************************
 *
 *  Function Name : InitSVMUserPrivateDataModule
 *  Description   : Used to initialise NDS Private Data module in SVM
 *  Arguments     : None
 *  Modifies      : f_user_private_data_module
 *  Returns       : Nothing
 *
 ******************************************************************************/
void InitSVMUserPrivateDataModule(void)
{
    UBYTE module_indx = 0;
    EXTRA_MODULE_DATA temp_extra_mod_data = {0};

/*   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"svmprivdata",
    " InitSVMUserPrivateDataModule")); */

    /* XC_MAX_NUM_CONSUMERS can be removed, as only one MODULE instance is used */
    for (module_indx= 0; module_indx < XC_MAX_NUM_CONSUMERS; module_indx++)
    {
        /*Populate methods in Private Data module structure*/
        f_update_user_private_data_methods[module_indx].Pids = UpdatePid;
        f_update_user_private_data_methods[module_indx].pids.Get = GetUserPrivateDataPid;
        f_update_user_private_data_methods[module_indx].pids.GetDefault = GetUserPrivateDataPid;
        f_user_private_data_methods[module_indx].Disable = DisableModule;
        f_user_private_data_methods[module_indx].update = &f_update_user_private_data_methods[module_indx];
        f_user_private_data_methods[module_indx].control = &f_nds_private_data_control;
        f_user_private_data_methods[module_indx].status = NULL;
        f_user_private_data_module[module_indx].method = &f_user_private_data_methods[module_indx];

        f_user_private_data_module[module_indx].type = CT_PRIVATE_DATA;
        f_user_private_data_module[module_indx].running_status = CS_NOT_RUNNING;
        f_user_private_data_module[module_indx].pdc = NULL;
        f_user_private_data_module[module_indx].extra_module_data = temp_extra_mod_data;
        f_user_private_data_module[module_indx].current_es_pid = NOT_PRESENT;
        f_user_private_data_module[module_indx].waiting_running_timeout = 0;
        f_user_private_data_module[module_indx].stream_type = CLIENT_GetAuxPrivateDataStreamType();
        f_user_private_data_module[module_indx].component_tag = 0;
        f_user_private_data_module[module_indx].api_component_enabled = (UBYTE)TRUE;
        f_user_private_data_module[module_indx].timer_id = NULL_TIMER;
    }
}


/*******************************************************************************
 *
 *  Function Name : GetSVMUserPrivateDataModule
 *  Description   : Returns pointer to NDSPrivateData module corresponding to module_indx
 *  Arguments     : module_indx
 *  Modifies      : None
 *  Returns       : MODULE *
 *
 ******************************************************************************/
MODULE * GetSVMUserPrivateDataModule (UBYTE module_indx)
{
/*    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"svmprivdata",
    " GetSVMUserPrivateDataModule")); */

    /* This interface shall only be called during svmtask init*/
    MODULE * private_data_module = NULL;

    /* This function can be modified to return a single module pointer, 
        for all requests, instead of the loop for XC_MAX_NUM_CONSUMERS */
    if(module_indx < XC_MAX_NUM_CONSUMERS)
    {
        private_data_module = &f_user_private_data_module[module_indx];
    }

    return private_data_module;
}


/*******************************************************************************
 *
 *  Function Name : GetUserPrivateDataPid
 *  Description   : Retrives the private data PID value.
 *
 *  Parameters    : MODULE *self _IN_ PARAM, USHORT service_id _IN_ PARAM, USHORT *es_pid _OUT_ PARAM
 *  Changes       : Nothing
 *  Returns       : void
 *
 ******************************************************************************/
static void GetUserPrivateDataPid(MODULE * self, USHORT service_id, USHORT *es_pid)
{
    AUX_PDT_PARSE_INFO ParseInfo = {0};

/*    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"svmprivdata",
    " GetUserPrivateDataPid")); */

    if((self != NULL) && (es_pid != NULL))
    {
        *es_pid = PID_NOT_PRESENT;

        if(self->pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
        {
            /* Parse the PMT for to get the private data PID, 
                currently getting Private data PID is based on the first matching stream type 
                in the PMT ES loop , stream type is obtained from client configuration */
            ParseInfo.AuxDataParseTag = AUX_PARSE_BY_DEFAULT;

            ExtractNdsPrivateDataPid(service_id, es_pid, self->pdc->cons.pcc->xconnection, &ParseInfo);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : StartUserPrivateData
 *  Description   : Send an enable event to the the Nds auxillary Private Data Handler
 *
 *  Parameters    : Module pointer
 *  Changes       : Schedules the Private Data PID
 *  Returns       : status
 *
 ******************************************************************************/
static HDI_STATUS StartUserPrivateData(MODULE * self)
{
    SUB_TABLE_ID sub_table_id = {0};
    HANDLE handle_temp = NULL;
    HDI_STATUS status = NOT_OK;

/*    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"svmprivdata",
    " StartUserPrivateData")); */

    if(self)
    {
        if(self->pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
        {
            /* Get the Auxillary data Component Table ID Configured */
            sub_table_id.table_id = CLIENT_GetStreamAuxPrivateDataTableId();

            if((sub_table_id.table_id != 0xFF) && (self->current_es_pid != NOT_PRESENT))
            {
                /* Check if valid SubTable ID is available */
                sub_table_id.sub_table_id_mask = EXTENSIONS_NONE;

/*  CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE," Private data table",
    " scheduled")); */

                /* Schedule the Private Data PID */
                handle_temp = CORE_EnableSISubTable((TAG)self->pdc->cons.pcc->xconnection,self->current_es_pid, &sub_table_id, ProcessServiceAudioAuxData);
                if(NULL != handle_temp)
                {
                    /* Store the subtable handle */
                    StoreAuxDataSubtableHandle(self->type, handle_temp);
                    status = OK;
                }
                else
                {
/*                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StartUserPrivateData",
    "Error in scheduling table")); */
                }
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : StopUserPrivateData
 *  Description   : Send a disable event to the Nds Private Data Handler
 *
 *  Parameters    : Module pointer
 *  Changes       : Deschedules the Private Data PID.
 *  Returns       : status
 *
 ******************************************************************************/
static HDI_STATUS StopUserPrivateData(MODULE * self)
{
    HDI_STATUS status = NOT_OK;

/*    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"svmprivdata",
    " StopUserPrivateData")); */

    if(self)
    {
        if(self->pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
        {
            HANDLE Aux_Data_Handle = NULL;

            /* Get the Private Data Handle */
            GetAuxDataSubtableHandle(CT_PRIVATE_DATA, &Aux_Data_Handle);
            if(Aux_Data_Handle)
            {
/*                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Private data table",
    " De-scheduled")); */

                /* Deschedule the Prvate Data PID collection */
                CORE_DisableSISubTable(Aux_Data_Handle);

                /* Reset the handle to NULL */
                ResetAuxDataSubtableHandle(self->type); /* CT_PRIVATE_DATA */
                status = OK;
            }
            else
            {
/*                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Inavalid Sub table",
        " handle retrieved")); */
            }
        }
    }
    else
    {
/*        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StopUserPrivateData ",
    " ILLEGAL_PARAMETER")); */
        status = ILLEGAL_PARAMETER;
    }
    return(OK);
}

/*************Function to handle the Private data sub table *****************/
/* store the auxillary private data sub table handle for the given component type */
static void StoreAuxDataSubtableHandle(COMPONENT_TYPE comp_type, HANDLE handle)
{
/*    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"svmprivdata",
    " StoreAuxDataSubtableHandle")); */

    switch(comp_type)
    {
        case CT_PRIVATE_DATA:
            /* Store the audio component, other auxillary data 
                components are currently not supported */
            Aux_Data_SubTable_Handle[PDT_AUX_DATA] = handle;
            break;
        default:
            break;
    }
}

/* Retrieve the auxillary private data sub table handle for the given component type */
void GetAuxDataSubtableHandle(COMPONENT_TYPE comp_type, HANDLE *handle)
{
/*    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"svmprivdata",
    " GetAuxDataSubtableHandle")); */

    switch(comp_type)
    {
        case CT_PRIVATE_DATA:
            /* Retrieve only the audio component, other auxillary data 
                components are currently not supported */
            *handle = Aux_Data_SubTable_Handle[PDT_AUX_DATA];
            break;
        default:
            break;
    }
}

/* Reset the auxillary private data sub table handle for the given component type */
static void ResetAuxDataSubtableHandle(COMPONENT_TYPE comp_type)
{
/*    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"svmprivdata",
    " ResetAuxDataSubtableHandle")); */

    switch(comp_type)
    {
        case CT_PRIVATE_DATA:
            /* Reset only the audio component, other auxillary data 
                components are currently not supported */
            Aux_Data_SubTable_Handle[PDT_AUX_DATA] = NULL;
            break;
        default:
            break;
    }
}

#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

