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
*  File Name           :  svmttext.c
*  Author              :  Paul Duplock
*  Originated          :
*
*  Description         :  Teletext Component control and monitoring
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.17  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:54:54  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "hdisectn.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apisienq.h"
#include "apixdbg.h"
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
#include "coredbg.h"
#include "drv_adapt.h"

#ifdef ENABLE_STB_TTXT_SUPPORT
#include "subevent.h"
#include "coretask.h"
#endif /*ENABLE_STB_TTXT_SUPPORT*/

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "compctrl.h"
#ifdef ENABLE_STB_TTXT_SUPPORT
#include "svmsub.h"
#include "svmttxt.h"
#include "ttxt_if.h"
#endif /*ENABLE_STB_TTXT_SUPPORT*/

/* Function Prototypes */
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
void InitSVMTeletextModule(void);
MODULE * GetSVMTeletextModule (UBYTE module_indx);
void SuspendTeletext(void);
void ResumeTeletext(void);
static HDI_STATUS SetTeletextPid(MODULE *self);
static HDI_STATUS StartTeletext(MODULE *self);
static HDI_STATUS StopTeletext(MODULE *self);
static void GetTeletextPid(MODULE *self, USHORT service_id, USHORT *es_pid);

#ifdef ENABLE_STB_TTXT_SUPPORT
static STATUS SendTeletextMagazineEnable(MODULE *self);
static STATUS SendTeletextMagazineDisable(MODULE *self);
#ifdef CORE_FUTURE_USE
static STATUS GetTeletextStatus( void );
#endif /* CORE_FUTURE_USE */
#endif /*ENABLE_STB_TTXT_SUPPORT*/

static struct ComponentControl f_teletext_control =
{
    SetTeletextPid,
    StartTeletext,
    StopTeletext,
    IsPidValidModule
};
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
static struct UpdateMethods f_update_teletext_methods[XC_MAX_NUM_CONSUMERS];
static struct ModuleMethods f_teletext_methods[XC_MAX_NUM_CONSUMERS];

#ifdef ENABLE_STB_TTXT_SUPPORT
static struct TeletextData f_teletext_data[XC_MAX_NUM_CONSUMERS];
#endif

/* TELETEXT MODULE */
static MODULE f_teletext_module[XC_MAX_NUM_CONSUMERS];


/*******************************************************************************
 *
 *  Function Name : InitSVMTeletextModule
 *  Description   : Used to initialise Teletext module in SVM
 *  Arguments     : None
 *  Modifies      : f_teletext_module
 *  Returns       : Nothing
 *
 ******************************************************************************/
void InitSVMTeletextModule(void)
{
	UBYTE module_indx;

	for (module_indx= 0; module_indx < XC_MAX_NUM_CONSUMERS; module_indx++)
	{
		/*Populate teletext data in telextext module structure*/
#ifdef ENABLE_STB_TTXT_SUPPORT
		f_teletext_data[module_indx].osd_tag = (TAG)FALSE;
		f_teletext_data[module_indx].sdf_enabled = FALSE;
		f_teletext_module[module_indx].extra_module_data.teletext_data = &f_teletext_data[module_indx];
#endif
		/*Populate teletext methods in teletext module structure*/
		f_update_teletext_methods[module_indx].Pids		= UpdatePid;
		f_update_teletext_methods[module_indx].pids.GetDefault	= GetTeletextPid;
		f_update_teletext_methods[module_indx].pids.Get			= GetTeletextPid;
		f_teletext_methods[module_indx].Disable		= DisableModule;
		f_teletext_methods[module_indx].update		= &f_update_teletext_methods[module_indx];
		f_teletext_methods[module_indx].control		= &f_teletext_control;
		f_teletext_methods[module_indx].status		= NULL;
		f_teletext_module[module_indx].method = &f_teletext_methods[module_indx];

		f_teletext_module[module_indx].type = CT_TELETEXT;
		f_teletext_module[module_indx].running_status = CS_NOT_RUNNING;
		f_teletext_module[module_indx].pdc = NULL;
		f_teletext_module[module_indx].current_es_pid = NOT_PRESENT;
		f_teletext_module[module_indx].waiting_running_timeout = 0;
		f_teletext_module[module_indx].stream_type = STREAM_PRIVATE_DATA;
		f_teletext_module[module_indx].component_tag = 0;
		f_teletext_module[module_indx].api_component_enabled = (UBYTE)TRUE;
		f_teletext_module[module_indx].timer_id = NULL_TIMER;
	}
}

/*******************************************************************************
 *
 *  Function Name : GetSVMTeletextModule
 *  Description   : Returns pointer to Teletext module corresponding to module_indx
 *  Arguments     : module_indx
 *  Modifies      : None
 *  Returns       : MODULE *
 *
 ******************************************************************************/
MODULE * GetSVMTeletextModule (UBYTE module_indx)
{
	/* This interface shall only be called during svmtask init*/
	MODULE *teletext_module = NULL;

	if(module_indx < XC_MAX_NUM_CONSUMERS)
	{
		teletext_module = &f_teletext_module[module_indx];
	}
	return teletext_module;
}


/*******************************************************************************
 *
 *  Function Name : SetTeletextPid
 *  Description   : Sets teletext pid
 *
 *  Parameters    : ptr to MODULE
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static HDI_STATUS SetTeletextPid(MODULE *self)
{
    ESDESC pid_list;

    pid_list.es_pid = self->current_es_pid;
    pid_list.type = ESD_TELETEXT;

/* BEGIN_IRIS_LIVE_FIX_AVOID_TTXT_CFG */
/* PURPOSE: skip teletext config for teletext unsupported platform */
/*if this "ENABLE_STB_TTXT_SUPPORT" not supported.So the Teletext configuration also avoided*/
#if defined(AVOID_TELETEXT_CONFIG) || defined(IRIS_LIVE_FIX_AVOID_TTXT_CFG)
  return(OK);
#else
   /* CR 1273069 - IP PVR - Demux Sharing support */
  return (SetConsumerPids  (self->pdc->cons.pcc->pdemux->demux_device.dev_no,
                            self->pdc->cons.pcc->xconnection,
                            1,
                            &pid_list));
#endif
/* END_IRIS_LIVE_FIX_AVOID_TTXT_CFG */

}

/*******************************************************************************
 *
 *  Function Name : GetTeletextPid
 *  Description   :  Gets teletext pid
 *
 *  Parameters    : ptr to module, service id, ptr to es_pid, ptr to ca_desc
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void GetTeletextPid(MODULE *self, USHORT service_id, USHORT *es_pid)
{
    ExtractTeletextPid(service_id, es_pid, self->pdc->cons.pcc->xconnection);
}


/*******************************************************************************
 *
 *  Function Name : StartTeletext
 *  Description   :   starts teletext
 *
 *  Parameters    : ptr to MODULE
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/

static HDI_STATUS StartTeletext(MODULE *self)
{
/* BEGIN_IRIS_LIVE_FIX_AVOID_TTXT_CFG */
/* PURPOSE: skip teletext config for teletext unsupported platform */
#if defined(AVOID_TELETEXT_CONFIG) || defined(IRIS_LIVE_FIX_AVOID_TTXT_CFG)
    return(OK);
#else
    self = self;    /*To remove Lint warning 715*/
    return(HDISetTeletextMode(TTXT_MODE_ON));
#endif
/* END_IRIS_LIVE_FIX_AVOID_TTXT_CFG */
}


/*******************************************************************************
 *
 *  Function Name : StopTeletext
 *  Description   : stops teletext
 *
 *  Parameters    : ptr to MODULE
 *  Changes       :
 *  Returns       :HDI_STATUS
 *
 ******************************************************************************/

static HDI_STATUS StopTeletext(MODULE *self)
{
#ifdef ENABLE_STB_TTXT_SUPPORT
    /* Stop STB decoding if started */
    SendTeletextMagazineDisable(self);
#endif /*ENABLE_STB_TTXT_SUPPORT */

/* BEGIN_IRIS_LIVE_FIX_AVOID_TTXT_CFG */
/* PURPOSE: skip teletext config for teletext unsupported platform */
#if defined(AVOID_TELETEXT_CONFIG) || defined(IRIS_LIVE_FIX_AVOID_TTXT_CFG)
    return(OK);
#else
    return(HDISetTeletextMode(TTXT_MODE_OFF));
#endif
/* END_IRIS_LIVE_FIX_AVOID_TTXT_CFG */
}

/*******************************************************************************
 *
 *  Function Name : SuspendTeletext
 *  Description   : Called from playback task
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
void SuspendTeletext(void)
{
	CORE_CONNECTION 		 *pcc;
	MODULE					 *teletext_mod;

	if(OK == XCGetDefaultContextPcc(&pcc))
	{
		teletext_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_TELETEXT];
		teletext_mod->method->control->StopDecoding(teletext_mod);
	}
	else
	{
		TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SuspendTeletext", "Failed to get default context PCC"));
	}

}

/*******************************************************************************
 *
 *  Function Name : ResumeTeletext
 *  Description   : Called from playback task
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
void ResumeTeletext(void)
{
	CORE_CONNECTION 		 *pcc;
	MODULE					 *teletext_mod;

	if(OK == XCGetDefaultContextPcc(&pcc))
	{
		teletext_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_TELETEXT];
		if(ComponentState(teletext_mod) == CS_RUNNING)
		{
			teletext_mod->method->control->StartDecoding(teletext_mod);
		}
	}
	else
	{
		TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ResumeTeletext", "Failed to get default context PCC"));
	}
}

#ifdef ENABLE_STB_TTXT_SUPPORT
/*******************************************************************************
 *
 *  Function Name : SendTeletextMagazineEnable
 *  Description   : Send an enable event to the SDF task
 *
 *  Parameters    : ptr to MODULE
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

static STATUS SendTeletextMagazineEnable(MODULE *self)
{
    SDF_PL_TTXT_MAGAZINE_SERVICE_CHANGE    ttxt_payload;

    if(self->extra_module_data.teletext_data->sdf_enabled != TRUE)
    {
         ttxt_payload.pid = self->current_es_pid;
         ttxt_payload.osd_tag = self->extra_module_data.teletext_data->osd_tag;

         OSQEasyPostDlyLoop( &ttxt_payload,
                             sizeof(SDF_PL_TTXT_MAGAZINE_SERVICE_CHANGE),
                             SDF_EV_QUEUE,
                             SVM_TASK,
                             SDF_TASK,
                             SDF_EV_TTXT_MAGAZINE_SERVICE_CHANGE,
                             1,
                             0);
         self->extra_module_data.teletext_data->sdf_enabled = TRUE;
    }
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : SendTeletextMagazineDisable
 *  Description   : Sends a disable event to the SDF task
 *
 *  Parameters    : ptr to MODULE
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

static STATUS SendTeletextMagazineDisable(MODULE *self)
{
    if (self->extra_module_data.teletext_data->sdf_enabled)
    {
        self->extra_module_data.teletext_data->sdf_enabled = FALSE;
        OSQEasyPostDlyLoop (    NULL,
                                0,
                                SDF_EV_QUEUE,
                                SVM_TASK,
                                SDF_TASK,
                                SDF_EV_DISABLE_TTXT_MAGAZINE,
                                1,
                                0);
    }
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : ActionActivateTeletext
 *  Description   : Activates the Teletext Magazine
 *  Parameters    : void *payload - the teletext payload (SVM_PL_TELETEXT)
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS ActionActivateTeletext(void *payload)
{
    CORE_CONNECTION *pcc;
    MODULE *teletext_mod;
    SVM_PL_TELETEXT *activate_teletext = payload;
    STATUS status = NOT_OK;

    /* If there is an xconnection running, update parameters */
    if (XCGetCoreConnection(activate_teletext->xconnection, &pcc) == OK)
    {
        /* Allow this only if xconnection has a decoder associated and
        if it is totally configured */
        /* XTV and VOD Playback of teletext is supported */
        if (((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
             (pcc->conn_type == XCONNTYPE_VOD_PLAYBACK) ||
             (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK) ||
             (pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE) ||
            (pcc->conn_type == XCONNTYPE_PLAYBACK)) &&
            (pcc->state > XC_PENDING))
        {
            teletext_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_TELETEXT];

            teletext_mod->extra_module_data.teletext_data->osd_tag = activate_teletext->osd_tag;

                XCGetLock();
                            SuspendSubtitles();
                if (ComponentState(teletext_mod) == CS_RUNNING)
                {
                    SendTeletextMagazineEnable(teletext_mod);
                    status = OK;
                }
                XCFreeLock();
            }
        }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionDeactivateTeletext
 *  Description   : Deactivates the Teletext Magazine
 *  Parameters    : void *payload - the teletext payload (SVM_PL_TELETEXT)
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS ActionDeactivateTeletext(void *payload)
{
    CORE_CONNECTION *pcc;
    MODULE *teletext_mod;
    SVM_PL_TELETEXT *deactvt_teletext = payload;
    STATUS status = NOT_OK;

    /* If there is an xconnection running, update it */
    if (XCGetCoreConnection(deactvt_teletext->xconnection, &pcc) == OK)
    {
        /* Allow this only if xconnection has a decoder associated and
        if it is totally configured */
        if (((pcc->conn_type == XCONNTYPE_LIVE_VIEWING)  ||
        (pcc->conn_type == XCONNTYPE_VOD_PLAYBACK) ||
        (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK) ||
        (pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE) ||
        (pcc->conn_type == XCONNTYPE_PLAYBACK)) &&
        (pcc->state > XC_PENDING))
        {
            teletext_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_TELETEXT];
                XCGetLock();
            SendTeletextMagazineDisable(teletext_mod);
            ResumeSubtitles();
                XCFreeLock();
            status = OK; /* Set API return status to OK */
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ActionSendTeletextKey
 *  Description   : Sending teletext key to the teletext module
 *  Parameters    : void *payload - the teletext payload (SVM_PL_TELETEXT_KEY)
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS ActionSendTeletextKey(void *payload)
{
    SVM_PL_TELETEXT_KEY *teletext_pl = payload;

    HandleTeletextKey(teletext_pl->teletext_key);

    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : ActionSetTeletextTransparencyLevel
 *  Description   : Setting the transparency level for teletext
 *  Parameters    : void *payload - the teletext payload (SVM_PL_SET_TELETEXT_TRANSPARENCY)
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS ActionSetTeletextTransparencyLevel(void *payload)
{
    SVM_PL_SET_TELETEXT_TRANSPARENCY *teletext_pl = payload;

    SetTeletextTransparencyLevel(teletext_pl->transparency_level);

    return(OK);
}

#ifdef CORE_FUTURE_USE
/*******************************************************************************
 *
 *  Function Name : GetTeletextStatus
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS GetTeletextStatus( void )
{
    return (STATUS)(teletext_module.extra_module_data.teletext_data->sdf_enabled);
}
#endif /* CORE_FUTURE_USE */
#endif /*ENABLE_STB_TTXT_SUPPORT*/

