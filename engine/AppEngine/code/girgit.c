/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  AppEngine part of Du Module                         *
*  File Name           :  du.c                                                *
*  Author              :  Arunkumar C                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module to deal with Targeting                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                      $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include <time.h>
#include <string.h>

#include "type.h"
#include "apitype.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apirtc.h"
#include "xtvtypes.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apisvm.h"
#include "apimodem.h"
#include "apigui.h"
#include "apicontext.h"
#include "appmgr.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "data2ird.h"
#include "girgit.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "parental.h"
#include "videoguard.h"
#include "favourites.h"
#include "onsim.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
		#define EPGE_DBG(params)   EPGE_GIRGIT_DBG(params)

#else
	#define EPGE_DBG(params)

#endif

#ifdef FEATURE_GIRGIT_1_0

#ifdef FEATURE_TRANSIENT_DU_TARGETING
NVRAM_DU_DIAGNOSTICS		g_du_diag;
#endif /* FEATURE_TRANSIENT_DU_TARGETING */

extern Data2IRDHandler NotifyData2IRDHandler;

#ifdef FEATURE_DU_TARGETING
/*Structure to represent payload from Core*/
typedef struct _DU_EMM
{
	UBYTE action_type;
	UBYTE payload_length;
	DU_CFG cfg;
}DU_EMM;

/*Static declaration section*/
static BOOLEAN GetValidEMMFromPayload(_in_ UBYTE *payload, _out_ DU_EMM *emm_data);
static void GetLongFromByteArray(_in_ UBYTE *data, _out_ ULONG *value);
static void GetShortFromByteArray(_in_ UBYTE *data, _out_ USHORT *value);

static ULONG f_curr_cfg_ver = INVALID_DU_VERSION;
static ULONG f_girgit_proj_id;
static ULONG f_girgit_proj_ver;

static UBYTE	f_girgit_action	= 0;
static ULONG	f_new_cfg_ver	= 0;

#endif /* FEATURE_DU_TARGETING */

/*Engine API section*/
#ifdef FEATURE_DU_TARGETING
STATUS ENGAPIGirgitGetDuControl(_out_ NVRAM_DU_CFG *nv_du_cfg)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGirgitGetDuControl()"));

    status = STORAGE_GetDUCfg(nv_du_cfg);

    EPGE_DBG(("ENGAPIGirgitGetDuControl() <out param> tuning_mode[%d] original_network_id[%d]\n transport_stream_id[%d] service_id[%d]",
    			nv_du_cfg->cfg.tuning_mode,
    			nv_du_cfg->cfg.tuning_params.ser_ref.original_network_id,
    			nv_du_cfg->cfg.tuning_params.ser_ref.transport_stream_id,
    			nv_du_cfg->cfg.tuning_params.ser_ref.service_id ));

/*To support transient DU*/
#ifdef FEATURE_TRANSIENT_DU_TARGETING
	nv_du_cfg->curr_cfg_ver = f_curr_cfg_ver;
    EPGE_DBG(("ENGAPIGirgitGetDuControl() <Transient DU. overwrite curr_cfg_ver> curr_cfg_ver =[%d]", f_curr_cfg_ver));
#endif /* FEATURE_TRANSIENT_DU_TARGETING */

	EPGE_DBG(("ENGAPIGirgitGetDuControl() <Reutrn status> status =[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIGirgitGetDuControl()"));

    return status;
}

STATUS
	ENGAPIGirgitUpdateCurrCfgVer()
	{
		STATUS status = ERROR;
		NVRAM_DU_CFG nv_du_cfg = {0};
#ifndef FEATURE_TRANSIENT_DU_TARGETING
        	NVRAM_DU_DIAGNOSTICS nv_du_diag = {0};
#endif /* !FEATURE_TRANSIENT_DU_TARGETING */
		NVRAM_DU_DIAGNOSTICS *ptr_du_diag = NULL;

		EPGE_ENTRY_DBG(("ENGAPIGirgitUpdateCurrCfgVer()"));

		status = STORAGE_GetDUCfg(&nv_du_cfg);
		EPGE_DBG(("ENGAPIGirgitGetDuControl() <status of STORAGE_GetDUCfg> status =[%d]", status ));

#ifdef FEATURE_TRANSIENT_DU_TARGETING
		ptr_du_diag = &g_du_diag;
#else
		ptr_du_diag = &nv_du_diag;
		status |= STORAGE_GetDUDiagnostics(ptr_du_diag);
		EPGE_DBG(("ENGAPIGirgitGetDuControl() <status of STORAGE_GetDUDiagnostics> status =[%d]", status ));
#endif /* FEATURE_TRANSIENT_DU_TARGETING */

		if(status == OK)
	       {
			EPGE_DBG(("ENGAPIGirgitUpdateCurrCfgVer() <b4 updateding curr_cfg_ver new_cfg_ver>\n curr_cfg_ver =[%d] new_cfg_ver =[%d]",
				nv_du_cfg.curr_cfg_ver, nv_du_cfg.new_cfg_ver));

			ptr_du_diag->curr_cfg_ver = nv_du_cfg.curr_cfg_ver = nv_du_cfg.new_cfg_ver;
			ptr_du_diag->curr_girgit_action = nv_du_cfg.cfg.girgit_action;
			ptr_du_diag->curr_update_mode = nv_du_cfg.cfg.update_mode;
			ptr_du_diag->curr_start_date = nv_du_cfg.cfg.start_date;
			ptr_du_diag->curr_end_date = nv_du_cfg.cfg.end_date;
			ptr_du_diag->curr_tuning_mode = nv_du_cfg.cfg.tuning_mode;
			memcpy(&(ptr_du_diag->curr_tuning_params), &nv_du_cfg.cfg.tuning_params, sizeof(USHORT) * 3);
#ifndef FEATURE_TRANSIENT_DU_TARGETING
			status  = STORAGE_PutDUDiagnostics(ptr_du_diag);
			status |= STORAGE_PutDUCfg(&nv_du_cfg);
            if(status == OK)
#endif /* !FEATURE_TRANSIENT_DU_TARGETING */
            {
                f_curr_cfg_ver = nv_du_cfg.curr_cfg_ver;
            }
			EPGE_DBG(("ENGAPIGirgitUpdateCurrCfgVer() <after update> curr_cfg_ver =[%d] new_cfg_ver =[%d]",
				 nv_du_cfg.curr_cfg_ver, nv_du_cfg.new_cfg_ver));

		}
		else
		{
			EPGE_DBG(("ENGAPIGirgitUpdateCurrCfgVer() <Error Unable to get DU CFG from NVRAM>"));
		}

		EPGE_DBG(("ENGAPIGirgitUpdateCurrCfgVer() <Reutrn status> status =[%d]", status));
		EPGE_EXIT_DBG(("ENGAPIGirgitUpdateCurrCfgVer()"));
		return status;
	}

STATUS
    ENGAPIGirgitResetCurrCfgVer()
    {
        STATUS status = ERROR;
        NVRAM_DU_CFG nv_du_cfg = {0};
#ifndef FEATURE_TRANSIENT_DU_TARGETING
	NVRAM_DU_DIAGNOSTICS nv_du_diag = {0};
#endif /* !FEATURE_TRANSIENT_DU_TARGETING */

        EPGE_ENTRY_DBG(("ENGAPIGirgitResetCurrCfgVer()"));

        status = STORAGE_GetDUCfg(&nv_du_cfg);
		EPGE_DBG(("ENGAPIGirgitResetCurrCfgVer() <status of STORAGE_GetDUCfg> status =[%d]", status ));
        if(status == OK)
        {
#ifdef FEATURE_TRANSIENT_DU_TARGETING
		nv_du_cfg.curr_cfg_ver = INVALID_DU_VERSION;
#else
		nv_du_cfg.curr_cfg_ver = 0;

			EPGE_DBG(("ENGAPIGirgitResetCurrCfgVer() <Reset current cfg version> curr_cfg_ver=[%d]", nv_du_cfg.curr_cfg_ver ));

            status = STORAGE_PutDUCfg(&nv_du_cfg);
			EPGE_DBG(("ENGAPIGirgitResetCurrCfgVer() <status of STORAGE_PutDUCfg> status =[%d]", status ));
            if(status == OK)
#endif /* FEATURE_TRANSIENT_DU_TARGETING */
            {
                EPGE_DBG(("ENGAPIGirgitResetCurrCfgVer() DU cfg version is reset to [%ld]. Previous DU cfg version [%ld]", nv_du_cfg.curr_cfg_ver, f_curr_cfg_ver));
                f_curr_cfg_ver = nv_du_cfg.curr_cfg_ver;

#ifndef FEATURE_TRANSIENT_DU_TARGETING
                status = STORAGE_PutDUDiagnostics(&nv_du_diag);
#endif /* !FEATURE_TRANSIENT_DU_TARGETING */
            }

            if(status != OK)
            {
                EPGE_DBG(("ENGAPIGirgitResetCurrCfgVer() <ERROR Unable to write DU Cfg & DU Diagnostics to NVRAM>"));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIGirgitResetCurrCfgVer() <ERROR Unable to get DU CFG from NVRAM>"));
        }

		EPGE_DBG(("ENGAPIGirgitResetCurrCfgVer() <Reutrn status> status =[%d]", status));
        EPGE_EXIT_DBG(("ENGAPIGirgitResetCurrCfgVer()"));
        return status;
    }

void
    ENGAPIGirgitSetGID(_in_ ULONG girgit_proj_id, _in_ ULONG girgit_proj_ver)
    {
        f_girgit_proj_id = girgit_proj_id;
        f_girgit_proj_ver = girgit_proj_ver;
    }

STATUS ENGAPIGirgitSetDuStatus(_in_ DU_STATUS du_status)
{
    STATUS status = ERROR;
    NVRAM_DU_CFG nv_du_cfg = {0};

    EPGE_ENTRY_DBG(("ENGAPIGirgitSetDuStatus()"));
    EPGE_DBG(("ENGAPIGirgitSetDuStatus: called with du_status [%d]", du_status));

    switch (du_status)
    {
    case DU_LOADED:
        /* Will be handled on requirement.*/
        status = OK;
        break;

    case DU_PERSISTED:
        /* Will be handled on requirement.*/
        status = OK;
        break;

    case DU_REMOVED:
        status = STORAGE_GetDUCfg(&nv_du_cfg);
        EPGE_DBG(("ENGAPIGirgitSetDuStatus: STORAGE_GetDUCfg() status [%d]", status));
        if ((OK == status) && (nv_du_cfg.cfg.girgit_action != GIRGIT_ACTION_REMOVE_DU))
        {
            nv_du_cfg.cfg.girgit_action = GIRGIT_ACTION_REMOVE_DU;
            status = STORAGE_PutDUCfg(&nv_du_cfg);
            if(status == OK)
            {
                f_girgit_action = GIRGIT_ACTION_REMOVE_DU;
            }
            EPGE_DBG(("ENGAPIGirgitSetDuStatus: STORAGE_PutDUCfg() status [%d]", status));
        }
        break;

    case DU_LOAD_FAILED:
        /* Will be handled on requirement.*/
        status = OK;
        break;

    default:
        break;
    }

    EPGE_DBG(("ENGAPIGirgitSetDuStatus: Exit status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIGirgitSetDuStatus()"));
    return status;
}

#endif /* FEATURE_DU_TARGETING */

STATUS
	ENGAPIGirgitIsTunerAvailable(_in_ LONG seconds, _out_ BOOLEAN *is_tuner_available)
	{
		STATUS status = ERROR;

		EPGE_ENTRY_DBG(("ENGAPIGirgitIsTunerAvailable()"));

		EPGE_DBG(("ENGAPIGirgitIsTunerAvailable() <input param> seconds =[%ld]", seconds ));

		if(NULL != is_tuner_available)
		{
			status = ENGAPIXtvEimIsTunerAvailable(seconds, GUARD_TIME_MASK_NONE, is_tuner_available);
			EPGE_DBG(("ENGAPIGirgitResetCurrCfgVer() <status of ENGAPIXtvEimIsTunerAvailable> status =[%d]", status ));
			EPGE_DBG(("ENGAPIGirgitResetCurrCfgVer() is_tuner_available =[%d]", *is_tuner_available ));
		}
		else
		{
			EPGE_DBG(("ENGAPIGirgitIsTunerAvailable() <ERROR is_tuner_available is NULL>"));
		}

		EPGE_DBG(("ENGAPIGirgitIsTunerAvailable() <Reutrn status> status =[%d]", status));
		EPGE_EXIT_DBG(("ENGAPIGirgitIsTunerAvailable()"));
		return status;
	}

STATUS
    ENGAPIGirgitGetNextAvailableTunerSlot(_in_ LONG seconds, _out_ ULONG *ansi_time)
    {
		STATUS status = ERROR;

		EPGE_ENTRY_DBG(("ENGAPIGirgitGetNextAvailableTunerSlot()"));
		EPGE_DBG(("ENGAPIGirgitGetNextAvailableTunerSlot() <input param> seconds =[%ld]", seconds ));

		if(NULL != ansi_time)
		{
			status = ENGAPIXtvEimGetNextAvailableTunerSlot(seconds, GUARD_TIME_MASK_NONE, ansi_time);
			EPGE_DBG(("ENGAPIGirgitGetNextAvailableTunerSlot() <status of ENGAPIXtvEimGetNextAvailableTunerSlot> status =[%d]", status ));
			EPGE_DBG(("ENGAPIGirgitGetNextAvailableTunerSlot() ansi_time =[%ld]", *ansi_time ));
		}
		else
		{
			EPGE_DBG(("ENGAPIGirgitGetNextAvailableTunerSlot() <ERROR ansi_time is NULL>"));
		}

		EPGE_DBG(("ENGAPIGirgitGetNextAvailableTunerSlot() <Reutrn status> status =[%d]", status));
		EPGE_EXIT_DBG(("ENGAPIGirgitGetNextAvailableTunerSlot()"));
		return status;
    }

/*AppEngine methods*/

#ifdef FEATURE_DU_TARGETING
STATUS
	Girgit_HandleDUCfgMessage(_in_ void *data)
	{
        STATUS status = OK;
        DU_EMM emm_data = {0};
        NVRAM_DU_CFG nv_du_cfg = {0};
        BOOLEAN is_notify = FALSE;
        BOOLEAN is_update_nvram = FALSE;
        BOOLEAN is_gid_matching = FALSE;

        EPGE_ENTRY_DBG(("Girgit_HandleDUCfgMessage()"));

        if(f_new_cfg_ver == 0)
        {
            /*Get the DU Cfg from NVRAM*/
            status = STORAGE_GetDUCfg(&nv_du_cfg);
            EPGE_DBG(("Girgit_HandleDUCfgMessage() <status of STORAGE_GetDUCfg> status =[%d]", status ));

            /*We cache these values because we don't want to read them from the NVRAM
              every time we get the EMM till the box is rebooted.*/
            f_new_cfg_ver = nv_du_cfg.new_cfg_ver;
#ifndef FEATURE_TRANSIENT_DU_TARGETING
            f_curr_cfg_ver = nv_du_cfg.curr_cfg_ver;
#endif /* !FEATURE_TRANSIENT_DU_TARGETING */
            f_girgit_action = nv_du_cfg.cfg.girgit_action;
            EPGE_ENTRY_DBG(("Girgit_HandleDUCfgMessage() <Initiate static variables> f_new_cfg_ver =[%ld] f_girgit_action =[%d]",
                    f_new_cfg_ver, f_girgit_action));

        }
        if(status == OK)
        {
            is_gid_matching = GetValidEMMFromPayload((UBYTE *)data, &emm_data);
            if(is_gid_matching)
            {
                /*If EMM is for Load DU, update NVRAM and notify EPG only if the EMM CFG version
                  is more than the NVRAM EMM version.*/

                if(emm_data.cfg.girgit_action == GIRGIT_ACTION_LOAD_DU && emm_data.cfg.cfg_ver > f_new_cfg_ver)
                {
                    EPGE_DBG(("Girgit_HandleDUCfgMessage() <New cfg version> cfg_ver =[%ld] f_new_cfg_ver =[%ld]",
                            emm_data.cfg.cfg_ver,  f_new_cfg_ver));

                    is_update_nvram = TRUE;
                    is_notify = TRUE;
                }

                /*If EMM is for Unload DU, update NVRAM only if the EMM in NVRAM is for Load DU
                  and the EMM CFG version is equal to NVRAM EMM version.This means that an EMM
                  to load the same DU has been stored in NVRAM earlier. */
                else if(emm_data.cfg.girgit_action == GIRGIT_ACTION_REMOVE_DU && f_girgit_action == GIRGIT_ACTION_LOAD_DU && emm_data.cfg.cfg_ver == f_new_cfg_ver)
                {
					EPGE_DBG(("Girgit_HandleDUCfgMessage() <GIRGIT_ACTION_REMOVE_DU>" ));

                    is_update_nvram = TRUE;
                    /*Notify EPG only if it has loaded this update*/
                    if(emm_data.cfg.cfg_ver == f_curr_cfg_ver)
                    {
						EPGE_DBG(("Girgit_HandleDUCfgMessage() <Remove the loaded DU>" ));
                        is_notify = TRUE;
                        /*We need to reset the DU cfg version in NVRAM when we write an unload EMM
                          This is done in order to make the EMM cfg version different from the DU
                          cfg version,so that EPG gets return value as true from the API isUpdateable()
                          in case of unload EMM.Then EPG calls updateCurrCfgVer()API to update the DU
                          cfg version so that the next time EPG checks for the remove update validity,
                          we return false and EPG does not try to clear the updates from FFS again*/
                        f_curr_cfg_ver = 0;
                        nv_du_cfg.curr_cfg_ver = 0;
                    }
                    else
                    {
						EPGE_DBG(("Girgit_HandleDUCfgMessage() <No DU to remove>" ));
                        /*If EPG has not loaded the update, remove DU EMM has to be stored in NVRAM,
                          but the DU cfg version has to be made equal to EMM cfg version, so that EPG
                          gets return value as false from the API isUpdateable() which is the expected
                          behaviour because EPG has not processed the load DU EMM yet. EPG does not try
                          to clear the updates from FFS in this case. */
                        f_curr_cfg_ver = nv_du_cfg.curr_cfg_ver = f_new_cfg_ver;
                    }
                }
            }

            if(is_update_nvram)
            {
                EPGE_DBG(("Girgit_HandleDUCfgMessage() <Updating DU_CFG in NVRAM>" ));

                f_new_cfg_ver = emm_data.cfg.cfg_ver;
                f_girgit_action = emm_data.cfg.girgit_action;
                memcpy(&nv_du_cfg.cfg,&(emm_data.cfg),sizeof(DU_CFG));
                nv_du_cfg.new_cfg_ver = emm_data.cfg.cfg_ver;

                EPGE_DBG(("Girgit_HandleDUCfgMessage() new_cfg_ver =[%ld] cfg_ver =[%ld] girgit_action =[%d] update_mode =[%d] tuning_mode =[%d]",
                        nv_du_cfg.new_cfg_ver, nv_du_cfg.cfg.cfg_ver, nv_du_cfg.cfg.girgit_action, nv_du_cfg.cfg.update_mode, nv_du_cfg.cfg.tuning_mode));

                EPGE_DBG(("Girgit_HandleDUCfgMessage() girgit_proj_id =[%ld] girgit_proj_ver =[%ld] start_date =[%ld] end_date =[%ld]",
                        nv_du_cfg.cfg.girgit_proj_id, nv_du_cfg.cfg.girgit_proj_ver, nv_du_cfg.cfg.start_date, nv_du_cfg.cfg.end_date));

                /*Write the EMM into NVRAM and update new_cfg_ver*/
                status = STORAGE_PutDUCfg(&nv_du_cfg);
                EPGE_DBG(("Girgit_HandleDUCfgMessage() <status of STORAGE_PutDUCfg> status =[%d]", status ));

                if(is_notify)
                {
                    if(status == OK &&
                       NotifyData2IRDHandler != NULL)
                    {   /*Notify application*/
                        switch(emm_data.cfg.girgit_action)
                        {
                            case GIRGIT_ACTION_LOAD_DU:
                            case GIRGIT_ACTION_REMOVE_DU:
                                EPGE_DBG(("Girgit_HandleDUCfgMessage() <Notify to client>"));
                                NotifyData2IRDHandler(DATA2IRD_DU);
                                break;

                            case GIRGIT_ACTION_LOAD_THEMES:
                            case GIRGIT_ACTION_REMOVE_THEMES:
                                break;
                        }
                    }
                }
            }
            else
            {
                if(!is_gid_matching)
                {
                    EPGE_DBG(("Girgit_HandleDUCfgMessage() <ERROR GID of the EMM does not match the base GID>"));
                }
                else
                {
                    EPGE_DBG(("Girgit_HandleDUCfgMessage() <This EMM is already present in NVRAM>"));
                }
            }
        }

        EPGE_DBG(("Girgit_HandleDUCfgMessage() <Reutrn status> status =[%d]", status));
        EPGE_EXIT_DBG(("Girgit_HandleDUCfgMessage()"));
        return status;
    }
#endif /* FEATURE_DU_TARGETING */

/*Static Methods*/

#ifdef FEATURE_DU_TARGETING
static void GetLongFromByteArray(_in_ UBYTE *data, _out_ ULONG *value)
{
    /*
     * ULive00902545 - Removed the #ifdef logic of Little-Endian and Big-Endian.
     * The Girgit EMM will be received as Little-Endian format ONLY and the
     * input data is a BYTE pointer, so always reversing the byte values
     * irrespective of Little-Endian or Big-Endian systems.
     */
    *value = (*(data+3)<<24)|(*(data+2)<<16)|(*(data+1)<<8)|(*data);
}

static void GetShortFromByteArray(_in_ UBYTE *data, _out_ USHORT *value)
{
    /*
     * ULive00902545 - Removed the #ifdef logic of Little-Endian and Big-Endian.
     * The Girgit EMM will be received as Little-Endian format ONLY and the
     * input data is a BYTE pointer, so always reversing the byte values
     * irrespective of Little-Endian or Big-Endian systems.
     */
    *value = (*(data+1)<<8)|(*data);
}

static BOOLEAN GetValidEMMFromPayload(_in_ UBYTE *payload, _out_ DU_EMM *emm_data)
{
    BOOLEAN is_gid_matching = FALSE;
    BYTE offset = 0;

    emm_data->action_type = *(payload+offset);
    offset += sizeof(UBYTE);
	EPGE_DBG(("GetValidEMMFromPayload() action_type[%d]", emm_data->action_type));

    emm_data->payload_length = *(payload+offset);
    offset += sizeof(UBYTE);
    emm_data->cfg.girgit_action = *(payload+offset);
    offset += sizeof(UBYTE);
	EPGE_DBG(("GetValidEMMFromPayload() girgit_action[%d]", emm_data->cfg.girgit_action));

    GetLongFromByteArray((payload+offset), &(emm_data->cfg.cfg_ver));
        offset += sizeof(ULONG);
        emm_data->cfg.update_mode = *(payload+offset);
        offset += sizeof(UBYTE);
		EPGE_DBG(("GetValidEMMFromPayload() update_mode[%d]", emm_data->cfg.update_mode));

    GetLongFromByteArray((payload+offset), &(emm_data->cfg.girgit_proj_id));
    offset += sizeof(ULONG);
    GetLongFromByteArray((payload+offset), &(emm_data->cfg.girgit_proj_ver));
    if(emm_data->cfg.girgit_proj_id == f_girgit_proj_id && emm_data->cfg.girgit_proj_ver == f_girgit_proj_ver)
    {

		EPGE_DBG(("GetValidEMMFromPayload() is_gid_matching[TRUE]"));

        is_gid_matching = TRUE;
    offset += sizeof(ULONG);
        GetLongFromByteArray((payload+offset), &(emm_data->cfg.start_date));
        offset += sizeof(ULONG);
        GetLongFromByteArray((payload+offset), &(emm_data->cfg.end_date));
        offset += sizeof(ULONG);
        emm_data->cfg.tuning_mode = *(payload+offset);
        offset += sizeof(UBYTE);
		EPGE_DBG(("GetValidEMMFromPayload() tuning_mode[%d]", emm_data->cfg.tuning_mode));


        switch(emm_data->cfg.tuning_mode)
        {
            case TUNING_MODE_BAT:
            case TUNING_MODE_NIT:
                GetLongFromByteArray((payload+offset), &(emm_data->cfg.tuning_params.linkage_id));
				EPGE_DBG(("GetValidEMMFromPayload() linkage_id[%ld]", emm_data->cfg.tuning_params.linkage_id));
                break;

            case TUNING_MODE_SERVICE_REF:
                GetShortFromByteArray((payload+offset), &(emm_data->cfg.tuning_params.ser_ref.original_network_id));
                offset += sizeof(USHORT);
                GetShortFromByteArray((payload+offset), &(emm_data->cfg.tuning_params.ser_ref.transport_stream_id));
                offset += sizeof(USHORT);
                GetShortFromByteArray((payload+offset), &(emm_data->cfg.tuning_params.ser_ref.service_id));

				EPGE_DBG(("GetValidEMMFromPayload() original_network_id[%d] transport_stream_id[%d] service_id[%d]",
						emm_data->cfg.tuning_params.ser_ref.original_network_id,
						emm_data->cfg.tuning_params.ser_ref.transport_stream_id,
						emm_data->cfg.tuning_params.ser_ref.service_id));

                break;


            case TUNING_MODE_URI_REF:
                emm_data->cfg.tuning_params.URI.uriLen = *(payload+offset);
                offset += sizeof(UBYTE);
                memcpy(&(emm_data->cfg.tuning_params.URI.URI[0]),
                        (payload+offset),
                        emm_data->cfg.tuning_params.URI.uriLen);
				EPGE_DBG(("GetValidEMMFromPayload() URI[%s]", emm_data->cfg.tuning_params.URI.URI));

                break;
            default:
				EPGE_DBG(("GetValidEMMFromPayload() <ERROR tuning mode not supported> tuning_mode[%d]", emm_data->cfg.tuning_mode));
                break;
        }
    }
    return is_gid_matching;
}
#endif /* FEATURE_DU_TARGETING */
#endif /* FEATURE_GIRGIT_1_0 */

STATUS
	ENGAPIGirgitGetDUServiceLocator(_in_ ULONG tuning_mode, _in_ ULONG linkage_id, _out_ LOCATOR *serv_loc)
	{
		STATUS status = ERROR;
		UBYTE buffer;
		USHORT length = 0;
		USHORT bouquet_id = 0;
       	USHORT network_id = 0;
        SERVICE_REF serv_ref = {0};

		EPGE_ENTRY_DBG(("ENGAPIGirgitGetDUServiceLocator()"));

		EPGE_DBG(("ENGAPIGirgitGetDuControl() <input param> tuning_mode =[%d] linkage_id =[%ld]", tuning_mode, linkage_id));

		switch(tuning_mode)
		{
			case TUNING_MODE_BAT:
				status = VIDEOGUARD_GetBouquetID(&bouquet_id);
				if(status == OK)
				{
					status = APIGetReplacementServiceBATLinkage(bouquet_id, (UBYTE)linkage_id, &buffer, &length, &serv_ref);
					EPGE_DBG(("ENGAPIGirgitGetDuControl() <status of APIGetReplacementServiceBATLinkage> status =[%d]", status ));
                    serv_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
                    serv_loc->loc.srv_ref = serv_ref;

					EPGE_DBG(("ENGAPIGirgitGetDuControl ()service_id =[%d] transport_stream_id =[%d] original_network_id =[%d]", serv_ref.service_id, serv_ref.transport_stream_id, serv_ref.original_network_id));
				}
				break;

			case TUNING_MODE_NIT:
				status = ENGAPIStorageGetNetworkId(&network_id);
				if(status == OK)
				{
					status = APIGetNITLinkageDescriptor(network_id, (UBYTE)linkage_id, & buffer,& length, &serv_ref);
					EPGE_DBG(("ENGAPIGirgitGetDuControl() <status of APIGetNITLinkageDescriptor> status =[%d]", status ));
                    serv_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
                    serv_loc->loc.srv_ref = serv_ref;
					EPGE_DBG(("ENGAPIGirgitGetDuControl() service_id =[%d] transport_stream_id =[%d] original_network_id =[%d]", serv_ref.service_id, serv_ref.transport_stream_id, serv_ref.original_network_id));
				}
				break;

            default:
				EPGE_DBG(("ENGAPIGirgitGetDuControl() <Tuning mode not supported> tuning_mode =[%d]", tuning_mode ));
                break;
		}
		EPGE_DBG(("ENGAPIGirgitGetDUServiceLocator() <Reutrn status> status =[%d]", status));

		EPGE_EXIT_DBG(("ENGAPIGirgitGetDUServiceLocator()"));
		return status;
	}


