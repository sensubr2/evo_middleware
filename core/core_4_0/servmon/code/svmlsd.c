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
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmlsd.c
*  Author              :  John Wood
*  Originated          :  17/01/96 16:07:21
*
*  Description         :  Low Speed Data Component control and monitoring
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.28  $$Author:   bharathirajak  $$Date:   Jul 17 2007 21:39:12  $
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
#include "hdifront.h"
#include "hdivideo.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"


/* Intermodule includes*/
#include "xt_t048.h"
#include "coretask.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "ca_core.h"
#include "dfiltbuf.h"
#include "low_spd.h"
#include "dvb.h"
#include "svmevent.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "svmlsd.h"
#include "compctrl.h"
#include "servctrl.h"

/* Function Prototypes */
static HDI_STATUS StartLowSpeedData(MODULE *self);
static HDI_STATUS StopLowSpeedData(MODULE *self);
static void LowSpeedNotRunning(MODULE *self);
static void GetLowSpeedPid(MODULE *self, USHORT service_id, USHORT *es_pid);
extern void ComponentRunning(MODULE *self);

/* LOW SPEED DATA MODULE */
/* This module is not used anymore. So we are setting all module poinbters to NULL*/
static struct ComponentControl f_low_speed_control =
{
    NULL,   /* do not have a SetDemuxPid() function */
    StartLowSpeedData,
    StopLowSpeedData,
    IsPidValidDefault
};

static struct DecodeStatus decode_status =
{
    ComponentRunning,
    LowSpeedNotRunning
};
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
static struct UpdateMethods f_update_lowspd_methods[XC_MAX_NUM_CONSUMERS];
static struct ModuleMethods f_lowspd_methods[XC_MAX_NUM_CONSUMERS];
static struct LSDData f_lowspd_data[XC_MAX_NUM_CONSUMERS];

static MODULE f_low_speed_module[XC_MAX_NUM_CONSUMERS];

/*******************************************************************************
 *
 *  Function Name : InitSVMLowSpdModule
 *  Description   : Initializes LowSpd module in SVM
 *  Arguments     : None
 *  Modifies      : Nothing
 *  Returns       : None
 *
 ******************************************************************************/
void InitSVMLowSpdModule(void)
{
    UBYTE module_indx;
	struct LSDData lsdData ={FALSE};

    for (module_indx= 0; module_indx < XC_MAX_NUM_CONSUMERS; module_indx++)
    {
		f_update_lowspd_methods[module_indx].Pids   = UpdatePid;
        f_update_lowspd_methods[module_indx].pids.GetDefault    = GetLowSpeedPid;
        f_update_lowspd_methods[module_indx].pids.Get           = GetLowSpeedPid;

        f_lowspd_data[module_indx] = lsdData;    /* Structure Copy */

        f_lowspd_methods[module_indx].Disable   = DisableModule;
        f_lowspd_methods[module_indx].update    = &f_update_lowspd_methods[module_indx];
        f_lowspd_methods[module_indx].control   = &f_low_speed_control;
        f_lowspd_methods[module_indx].status    = &decode_status;
        f_low_speed_module[module_indx].method = &f_lowspd_methods[module_indx];

		f_low_speed_module[module_indx].type             = CT_DATA;
        f_low_speed_module[module_indx].running_status   = CS_NOT_RUNNING;
        f_low_speed_module[module_indx].pdc              = NULL;
        f_low_speed_module[module_indx].extra_module_data.lsd_data = &f_lowspd_data[module_indx];
        f_low_speed_module[module_indx].current_es_pid           = NOT_PRESENT;
        f_low_speed_module[module_indx].waiting_running_timeout  = LOW_SPEED_RUNNING_MAX_WAIT;
        f_low_speed_module[module_indx].stream_type              = ASYNC_DATA_232;
        f_low_speed_module[module_indx].component_tag            = 0;
        f_low_speed_module[module_indx].api_component_enabled    = (UBYTE)TRUE;
        f_low_speed_module[module_indx].timer_id                 = NULL_TIMER;
    }
}

/*******************************************************************************
 *
 *  Function Name : GetSVMLowSpdModule
 *  Description   : Returns pointer to LowSpd module corresponding to module_indx
 *  Arguments     : module_indx
 *  Modifies      : None
 *  Returns       : MODULE *
 *
 ******************************************************************************/
MODULE* GetSVMLowSpdModule (UBYTE module_indx)
{
	/* This interface shall only be called during svmtask init*/
	MODULE *lsd_module = NULL;

	if(module_indx < XC_MAX_NUM_CONSUMERS)
	{
		lsd_module = &f_low_speed_module[module_indx];
	}
	return lsd_module;
}

/*******************************************************************************
 *
 *  Function Name : GetLowSpeedPid
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void GetLowSpeedPid(MODULE *self, USHORT service_id, USHORT *es_pid)
{
    UBYTE component_tag;

    ExtractEsPid(service_id, ASYNC_DATA_232, es_pid, &component_tag, self->pdc->cons.pcc->xconnection);
}


/***************************************************************************
 Name:          ActionNewLsdDataStatus
 Function:      Acts on the arrival of a change of state in Low speed data.
 Parameters:    Message payload containing the sequence header info.
 Changes:       .
 Returns:       None.
 ***************************************************************************/

STATUS ActionNewLspDataStatus (void *payload)
{
    SVM_PL_NEW_LSPDATA_STATUS_XT *low_speed;
    CORE_CONNECTION *pcc = NULL;
    MODULE *low_speed_mod;

    low_speed = (SVM_PL_NEW_LSPDATA_STATUS_XT *)payload;

    if (XCGetCoreConnDemux(low_speed->demux_no, &pcc) == OK)
    {
        low_speed_mod =((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_DATA];
        ProcessDecodeStatus(low_speed_mod, low_speed->running);
        return(OK);
    }

    return NOT_OK;
}


/*******************************************************************************
 *
 *  Function Name : LowSpeedNotRunning
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void LowSpeedNotRunning(MODULE *self)
{
    USHORT service_id;

    /* low speed data has been disabled by the low speed task - corrupted packet */
    /* must reflect this in state machine */
    GetCurrentServiceId(self->pdc->cons.pcc, &service_id);
    self->method->Disable(self);
    /* now attempting to re-start LSD */
    if (self->api_component_enabled)
    {
        self->method->update->Pids(self, service_id);
    }
}


/*******************************************************************************
 *
 *  Function Name : StartLowSpeedData
 *  Description   : Send an enable event to the Low Speed Data task
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static HDI_STATUS StartLowSpeedData(MODULE *self)
{
    LSD_PL_NEW_DATA_STREAM_PID new_pid;

    if (self->extra_module_data.lsd_data->enabled == FALSE)
    {
        XCGetLock();
        self->extra_module_data.lsd_data->enabled = TRUE;
        XCFreeLock();

        new_pid.data_pid = self->current_es_pid;

        OSQEasyPostDlyLoop(&new_pid, sizeof(LSD_PL_NEW_DATA_STREAM_PID), LSD_EV_QUEUE, SVM_TASK,
                           LSD_TASK, LSD_EV_NEW_DATA_STREAM_PID, 1, 0);
    }
    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : StopLowSpeedData
 *  Description   : Send a disable event to the Low Speed Data task
 *
 *  Parameters    : es_pid
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static HDI_STATUS StopLowSpeedData(MODULE *self)
{
    if (self->extra_module_data.lsd_data->enabled == TRUE)
    {
        XCGetLock();
        self->extra_module_data.lsd_data->enabled = FALSE;
        XCFreeLock();
        OSQEasyPostDlyLoop(NULL, 0, LSD_EV_QUEUE, SVM_TASK, LSD_TASK, LSD_EV_DISABLE_LOW_SPEED, 1, 0);
    }
    return(OK);
}

