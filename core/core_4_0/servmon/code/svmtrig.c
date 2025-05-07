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
*  Project Name        :  CORE 3.0
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmtrig.c
*  Author              :  Nick Howroyd
*  Originated          :
*
*  Description         :  Nds Private Trigger Component control and monitoring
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
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apicontext.h"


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

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "compctrl.h"
#include "servctrl.h"


/* Function Prototypes */
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
void InitSVMNDSPrivateTriggerModule(void);
MODULE * GetSVMNDSPrivateTriggerModule (UBYTE module_indx);
static HDI_STATUS StartNdsPrivateTrigger(MODULE *self);
static HDI_STATUS StopNdsPrivateTrigger(MODULE *self);
static void GetNdsPrivateTriggerPid(MODULE *self, USHORT service_id, USHORT *es_pid);

static struct ComponentControl f_nds_private_trigger_control =
{
    NULL,
    StartNdsPrivateTrigger,
    StopNdsPrivateTrigger,
    IsPidValidDefault
};
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
static struct UpdateMethods f_update_nds_private_trigger_methods[XC_MAX_NUM_CONSUMERS];
static struct ModuleMethods f_nds_private_trigger_methods[XC_MAX_NUM_CONSUMERS];

/* NDS_PRIVATE_TRIGGER MODULE */
static MODULE f_nds_private_trigger_module[XC_MAX_NUM_CONSUMERS];

/*******************************************************************************
 *
 *  Function Name : InitSVMNDSPrivateTriggerModule
 *  Description   : Used to initialise NDS Private Trigger module in SVM
 *  Arguments     : None
 *  Modifies      : f_nds_private_trigger_module
 *  Returns       : Nothing
 *
 ******************************************************************************/
void InitSVMNDSPrivateTriggerModule(void)
{
	UBYTE module_indx;
	EXTRA_MODULE_DATA temp_extra_mod_data = {0};

	for (module_indx= 0; module_indx < XC_MAX_NUM_CONSUMERS; module_indx++)
	{
		/*Populate methods in Private Trigger module structure*/
		f_update_nds_private_trigger_methods[module_indx].Pids	= UpdatePid;
		f_update_nds_private_trigger_methods[module_indx].pids.Get			= GetNdsPrivateTriggerPid;
		f_update_nds_private_trigger_methods[module_indx].pids.GetDefault	= GetNdsPrivateTriggerPid;
		f_nds_private_trigger_methods[module_indx].Disable	= DisableModule;
		f_nds_private_trigger_methods[module_indx].update	= &f_update_nds_private_trigger_methods[module_indx];
		f_nds_private_trigger_methods[module_indx].control	= &f_nds_private_trigger_control;
		f_nds_private_trigger_methods[module_indx].status	= NULL;
		f_nds_private_trigger_module[module_indx].method			= &f_nds_private_trigger_methods[module_indx];

		f_nds_private_trigger_module[module_indx].type				= CT_PRIVATE_TRIGGER;
		f_nds_private_trigger_module[module_indx].running_status	= CS_NOT_RUNNING;
		f_nds_private_trigger_module[module_indx].pdc				= NULL;
		f_nds_private_trigger_module[module_indx].extra_module_data	= temp_extra_mod_data;
		f_nds_private_trigger_module[module_indx].current_es_pid	= NOT_PRESENT;
		f_nds_private_trigger_module[module_indx].waiting_running_timeout	= 0;
		f_nds_private_trigger_module[module_indx].stream_type				= DT_PRIVATE_TRIGGER;
		f_nds_private_trigger_module[module_indx].component_tag				= 0;
		f_nds_private_trigger_module[module_indx].api_component_enabled		= (UBYTE)TRUE;
		f_nds_private_trigger_module[module_indx].timer_id					= NULL_TIMER;
	}
}

/*******************************************************************************
 *
 *  Function Name : GetSVMNDSPrivateTriggerModule
 *  Description   : Returns pointer to NDSPrivateTrigger module corresponding to module_indx
 *  Arguments     : module_indx
 *  Modifies      : None
 *  Returns       : MODULE *
 *
 ******************************************************************************/
MODULE * GetSVMNDSPrivateTriggerModule (UBYTE module_indx)
{
	/* This interface shall only be called during svmtask init*/
	MODULE *private_trig_module = NULL;

	if(module_indx < XC_MAX_NUM_CONSUMERS)
	{
		private_trig_module = &f_nds_private_trigger_module[module_indx];
	}
	return private_trig_module;
}


/*******************************************************************************
 *
 *  Function Name : GetNdsPrivateTriggerPid
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void GetNdsPrivateTriggerPid(MODULE *self, USHORT service_id, USHORT *es_pid)
{
    ExtractNdsPrivateTriggerPid(service_id, es_pid, self->pdc->cons.pcc->xconnection );
}


/*******************************************************************************
 *
 *  Function Name : StartNdsPrivateTrigger
 *  Description   : Send an enable event to the the Nds Private Trigger Handler
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static HDI_STATUS StartNdsPrivateTrigger(MODULE *self)
{
    DSM_PL_ENABLE_TRIGGER_HANDLER nds_private_trigger_payload;

    nds_private_trigger_payload.es_pid = self->current_es_pid;

    GetCurrentServiceRef(self->pdc->cons.pcc, &nds_private_trigger_payload.service_ref);

    OSQEasyPostDlyLoop(&nds_private_trigger_payload, sizeof(DSM_PL_ENABLE_TRIGGER_HANDLER), DSM_EV_QUEUE, SVM_TASK,
    				   DSM_TASK, DSM_EV_ENABLE_TRIGGER_HANDLER, 1, 0);
    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : StopNdsPrivateTrigger
 *  Description   : Send a disable event to the Nds Private Trigger Handler
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static HDI_STATUS StopNdsPrivateTrigger(MODULE *self)
{
    OSQEasyPostDlyLoop(NULL, 0, DSM_EV_QUEUE, SVM_TASK, DSM_TASK, DSM_EV_DISABLE_TRIGGER_HANDLER, 1, 0);
    return(OK);
}


