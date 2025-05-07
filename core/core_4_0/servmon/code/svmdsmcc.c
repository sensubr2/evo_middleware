/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 2.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmdsmcc.c
*  Author              :  Paul Duplock
*  Originated          :
*
*  Description         :  DSMCC Component control and monitoring
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.20  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:54:52  $
*
******************************************************************************/
/*ANSI includes*/
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdifront.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "ca_core.h"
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
#include "coredbg.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "compctrl.h"
#include "servctrl.h"

/* Function Prototypes */
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
void InitSVMDsmccModule(void);
MODULE *GetSVMDsmccModule (UBYTE module_indx);

static HDI_STATUS StartDsmcc(MODULE *self);
static HDI_STATUS StopDsmcc(MODULE *self);
static void GetDsmccPid(MODULE *self, USHORT service_id, USHORT *es_pid);
#if (defined(ENABLE_SARFT_SUPPORT) && defined(CORE_CONFIG_SARFT_AIT_SUPPORT))
static void UpdatePidFromAit(MODULE *self, USHORT service_id);
#endif
static void DsmccNotRunning(MODULE *self);

static struct ComponentControl f_dsmcc_control =
{
    NULL,
    StartDsmcc,
    StopDsmcc,
    IsPidValidModule
};

/*CQ:1277469:PIP Enabling multiple decoder based component control*/
static struct ModuleMethods f_dsmcc_methods[XC_MAX_NUM_CONSUMERS];
static struct UpdateMethods f_update_dsmcc_methods[XC_MAX_NUM_CONSUMERS];
static MODULE f_dsmcc_module[XC_MAX_NUM_CONSUMERS];

static struct DecodeStatus dsmcc_decode_status =
{
    ComponentRunning,
    DsmccNotRunning
};
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
/*******************************************************************************
 *
 *  Function Name : InitSVMDsmccModule
 *  Description   : Used to initialise DSMCC module in SVM
 *  Arguments     : None
 *  Modifies      : f_dsmcc_module
 *  Returns       : Nothing
 *
 ******************************************************************************/
void InitSVMDsmccModule(void)
{
    UBYTE module_indx;
    EXTRA_MODULE_DATA temp_extra_mod_data = {0};

    for (module_indx = 0; module_indx < XC_MAX_NUM_CONSUMERS; module_indx++)
    {
        /*Populate methods in DSMCC module structure*/
#if (defined(ENABLE_SARFT_SUPPORT) && defined(CORE_CONFIG_SARFT_AIT_SUPPORT))
        f_update_dsmcc_methods[module_indx].Pids                = UpdatePidFromAit;
#else
        f_update_dsmcc_methods[module_indx].Pids                = UpdatePid;        
#endif
        f_update_dsmcc_methods[module_indx].pids.Get            = GetDsmccPid;
        f_update_dsmcc_methods[module_indx].pids.GetDefault     = GetDsmccPid;
        
        f_dsmcc_methods[module_indx].Disable                    = DisableModule;
        f_dsmcc_methods[module_indx].update                     = &f_update_dsmcc_methods[module_indx];
        f_dsmcc_methods[module_indx].control                    = &f_dsmcc_control;
        f_dsmcc_methods[module_indx].status                     = &dsmcc_decode_status;
        
        f_dsmcc_module[module_indx].method                      = &f_dsmcc_methods[module_indx];
        f_dsmcc_module[module_indx].type                        = CT_DSMCC;
        f_dsmcc_module[module_indx].running_status              = CS_NOT_RUNNING;
        f_dsmcc_module[module_indx].pdc                         = NULL;
        f_dsmcc_module[module_indx].extra_module_data           = temp_extra_mod_data;
        f_dsmcc_module[module_indx].current_es_pid              = NOT_PRESENT;
        f_dsmcc_module[module_indx].waiting_running_timeout     = 0;
        f_dsmcc_module[module_indx].stream_type                 = DSMCC_DATA;
        f_dsmcc_module[module_indx].component_tag               = 0;
        f_dsmcc_module[module_indx].api_component_enabled       = (UBYTE)TRUE;
        f_dsmcc_module[module_indx].timer_id                    = NULL_TIMER;
    }
}

/*******************************************************************************
 *
 *  Function Name : GetSVMDsmccModule
 *  Description   : Returns pointer to DSMCC module corresponding to module_indx
 *  Arguments     : module_indx
 *  Modifies      : None
 *  Returns       : MODULE *
 *
 ******************************************************************************/
MODULE *GetSVMDsmccModule (UBYTE module_indx)
{
	/* This interface shall only be called during svmtask init*/
	MODULE *dsmcc_module = NULL;

	if(module_indx < XC_MAX_NUM_CONSUMERS)
	{
		dsmcc_module = &f_dsmcc_module[module_indx];
	}
	return dsmcc_module;
}


/*******************************************************************************
 *
 *  Function Name : GetDsmccPid
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void GetDsmccPid(MODULE *self, USHORT service_id, USHORT *es_pid)
{
    UBYTE component_tag;
    STATUS status;

    status = ExtractEsPid(service_id, DSMCC_DATA, es_pid, &component_tag, self->pdc->cons.pcc->xconnection);
    if (status == OK)
    {
        self->component_tag = component_tag;
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDsmccPid",
                "DSMCC Module current PID: %lu component_tag: %lu for service ID: %lu",
                *es_pid, component_tag, service_id));

}


/*******************************************************************************
 *
 *  Function Name : StartDsmcc
 *  Description   : Send an enable event to the DSMCC carousel task
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static HDI_STATUS StartDsmcc(MODULE *self)
{
    DSM_PL_ENABLE_DSMCC_CAROUSEL dsmcc_payload;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"StartDsmcc", "DSMCC Module started with PID: %lu", self->current_es_pid));

	dsmcc_payload.es_pid = self->current_es_pid;
	dsmcc_payload.component_tag = self->component_tag;

    GetCurrentServiceRef(self->pdc->cons.pcc, &dsmcc_payload.service_ref);

    OSQEasyPostDlyLoop(&dsmcc_payload, sizeof(DSM_PL_ENABLE_DSMCC_CAROUSEL), DSM_EV_QUEUE, SVM_TASK,
    				   DSM_TASK, DSM_EV_ENABLE_DSMCC_CAROUSEL, 1, 0);
    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : StopDsmcc
 *  Description   : Send a disable event to the DSMCC carousel task
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static HDI_STATUS StopDsmcc(MODULE *self)
{
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"StopDsmcc", "DSMCC Module stoped for PID: %lu", self->current_es_pid));

    OSQEasyPostDlyLoop(NULL, 0, DSM_EV_QUEUE, SVM_TASK, DSM_TASK, DSM_EV_DISABLE_DSMCC_CAROUSEL, 1, 0);
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : DsmccNotRunning
 *  Description   : Updates Not Running status of the DSMCC module
 *
 *  Parameters    : MODULE *self
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void DsmccNotRunning(MODULE *self)
{
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"DSMCCNotRunning", "DSMCC Module stoped for PID: %lu", self->current_es_pid));

    UpdateComponentStatus(self,CS_RUNNING_TIMEOUT);

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"StopDsmcc", "EXIT status CS_RUNNING_TIMEOUT "));
}

#if (defined(ENABLE_SARFT_SUPPORT) && defined(CORE_CONFIG_SARFT_AIT_SUPPORT))
/*******************************************************************************
 *
 *  Function Name : UpdatePidFromAit
 *  Description   : As DSI pids are obtained from PMT based on the input component tag
 *  				for the given xconnection, set only the demux pid.
 *
 *  Parameters    : MODULE *self, USHORT service_id
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
static void UpdatePidFromAit(MODULE *self, USHORT service_id)
{
    if (self->method->control->SetDemuxPid)
    {
        (void)(*self->method->control->SetDemuxPid)(self);
    }
}
#endif

