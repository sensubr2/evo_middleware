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
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of Du Module                            *
*  File Name           :  natdu.c                                             *
*  Author              :  Arunkumar C                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  JNI module to deal with Targeting                   *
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
#include "type.h"

#ifdef FEATURE_GIRGIT_1_0

#include "apitype.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* Middleware specific headers */
#include "apisvm.h"
#include "apirtc.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "girgit.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "natgirgit.h"
#include "natlocator.h"
#include "natutil.h"
#include "jni.h"


NATEXPORT jboolean NATCALL NATGIRGIT_natIsTunerAvailable(NatEnv *env, jclass thisClass, jint seconds)
{
	jboolean	ret 			= JNI_FALSE	;
	STATUS		status  		= ERROR	;
	BOOLEAN 	is_tuner_free 	= FALSE;

	status = ENGAPIGirgitIsTunerAvailable((LONG)seconds, &is_tuner_free);
	if(status == OK)
	{
		ret = (jboolean)is_tuner_free;
	}

	return ret;
}

NATEXPORT jint NATCALL NATGIRGIT_natGetNextTunerSlot(NatEnv *env, jclass thisClass, jint seconds)
{
	jint 	ret 		= JNI_ERROR	;
	STATUS 	status 		= ERROR		;
	ULONG 	ansi_time 	= 0			;

	status = ENGAPIGirgitGetNextAvailableTunerSlot(seconds, &ansi_time);
	if(status == OK)
	{
		ret = (jint)ansi_time;
	}

	return ret;
}

#ifdef FEATURE_DU_TARGETING

STATUS NATGIRGIT_SerialiseDuControlFromEngineDuControl(NatEnv *env,  jobject jObjDu,
        NVRAM_DU_CFG *nv_du_cfg)
{
    STATUS status = ERROR;
//    JNI_DU_CONTROL *jni_du = NULL;
	JNI_DU_CONTROL_TYPE jni_du = NULLVAL;
    	LOCATOR serv_loc = {0};
	jstring jtempUri = 0;
	jobject service_loc = 0;
//    jni_du = (JNI_DU_CONTROL *)GET_OBJPTR(env, jObjDu);
	jni_du  = (JNI_DU_CONTROL_TYPE)NAT_GET_OBJREF(env, jObjDu);

    if((nv_du_cfg != NULL) && (jni_du != NULLVAL))
    {

	NAT_SET_INT(env, jni_du, emmCfgVer, nv_du_cfg->new_cfg_ver);
	NAT_SET_INT(env, jni_du, duCfgVer, nv_du_cfg->curr_cfg_ver);
	NAT_SET_INT(env, jni_du, girgitAction, nv_du_cfg->cfg.girgit_action);
	NAT_SET_INT(env, jni_du, updateMode, nv_du_cfg->cfg.update_mode);
	NAT_SET_INT(env, jni_du, tuningMode, nv_du_cfg->cfg.tuning_mode);
	NAT_SET_INT(env, jni_du, startDate, nv_du_cfg->cfg.start_date);
	NAT_SET_INT(env, jni_du, endDate, nv_du_cfg->cfg.end_date);

//        switch(jni_du->tuning_mode)
	    switch(NAT_GET_INT(env, jni_du, tuningMode))
        {
            case TUNING_MODE_BAT:
            case TUNING_MODE_NIT:
//                jni_du->linkage_id = nv_du_cfg->cfg.tuning_params.linkage_id;
			NAT_SET_INT(env, jni_du, linkageId, nv_du_cfg->cfg.tuning_params.linkage_id);
                status = OK;
                break;

            case TUNING_MODE_SERVICE_REF:
                serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                serv_loc.loc.srv_ref = nv_du_cfg->cfg.tuning_params.ser_ref;
		  service_loc = NAT_GET_OBJECT(env, jni_du, servLoc, "Lcom/nds/epg/si/service/ServiceLocator;");
                status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, service_loc, &serv_loc);
                break;

            case TUNING_MODE_URI_REF:
                /* Warning: JavaStringFromCDataArray() supports only MAX_STRING_LENGTH */
				jtempUri = JavaStringFromCDataArray(
									                env,
									                nv_du_cfg->cfg.tuning_params.URI.URI,
									                nv_du_cfg->cfg.tuning_params.URI.uriLen);
	//			jni_du = (JNI_DU_CONTROL *)GET_OBJPTR(env, jObjDu);
				jni_du = (JNI_DU_CONTROL_TYPE)NAT_GET_OBJREF(env, jObjDu);
				 if (jni_du != NULLVAL)
                {
	//			jni_du->uri= jtempUri;
			 	NAT_SET_OBJECT(env, jni_du, duURL,"Ljava/lang/String;", jtempUri);
				}

                status = OK;
                break;
        }
    }

    return status;
}

NATEXPORT jint NATCALL NATGIRGIT_natGetDuControl(NatEnv *env, jclass thisClass, jobject jObjDu)
{
    STATUS status = ERROR;
	jint ret = JNI_ERROR;
    NVRAM_DU_CFG nv_du_cfg = {0};

    status = ENGAPIGirgitGetDuControl(&nv_du_cfg);
    status |= NATGIRGIT_SerialiseDuControlFromEngineDuControl(env, jObjDu, &nv_du_cfg);
    if(status == OK)
    {
        ret = JNI_OK;
    }
    return ret;
}

NATEXPORT jint NATCALL NATGIRGIT_natGetDUServiceLocator(NatEnv *env, jclass thisClass, jint jTuningMode, jint jLinkageId, jobject jObjLocator)
{
	STATUS  status  = ERROR;
	jint ret = JNI_ERROR;
	LOCATOR serv_loc = {0};

	status = ENGAPIGirgitGetDUServiceLocator((ULONG)jTuningMode, (ULONG)&jLinkageId, &serv_loc);
    status |= NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjLocator, &serv_loc);
	if(status == OK)
	{
		ret = JNI_OK;
	}

	return ret;
}

NATEXPORT jint NATCALL NATGIRGIT_natUpdateCurrCfgVer(NatEnv *env, jclass thisClass)
{
	STATUS  status  = ERROR;
	jint ret = JNI_ERROR;

	status = ENGAPIGirgitUpdateCurrCfgVer();
	if(status == OK)
	{
		ret = JNI_OK;
	}
	return ret;
}

NATEXPORT jint NATCALL NATGIRGIT_natResetCurrCfgVer(NatEnv* env, jclass thisClass)
{
	STATUS  status  = ERROR;
	jint ret = JNI_ERROR;

	status = ENGAPIGirgitResetCurrCfgVer();
	if(status == OK)
	{
		ret = JNI_OK;
	}
	return ret;
}

NATEXPORT void NATCALL NATGIRGIT_natSetGirgitId(NatEnv *env, jclass thisClass,  jint jGirgitProjId, jint jGirgitProjVer)
{
    ENGAPIGirgitSetGID((ULONG)jGirgitProjId, (ULONG)jGirgitProjVer);
}

NATEXPORT jint NATCALL NATGIRGIT_natSetDUStatus(NatEnv *env, jclass thisClass, jint jDUStatus)
{
    STATUS status = ERROR;
    jint ret = JNI_ERROR;

    status = ENGAPIGirgitSetDuStatus((DU_STATUS)jDUStatus);

    if(OK == status)
    {
        ret = JNI_OK;
    }

    return ret;
}

#endif /* FEATURE_DU_TARGETING */

#endif /* FEATURE_GIRGIT_1_0 */

