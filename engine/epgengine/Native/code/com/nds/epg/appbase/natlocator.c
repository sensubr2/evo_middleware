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
*  Task/Module Name    :  Native part of Locator Module                       *
*  File Name           :  natLocator.c                                        *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with various EPG module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.6  $$Author:   ramarajb  $$Date:   28 Nov 2006 00:13:56  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"

#include "apisienq.h"

#include "content_util.h"
/* AppEngine specific headers */
#include "appbase.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif

#include "natdata.h"
#include "natlocator.h"
#include "natutil.h"

/************************** Static Function declaration*******************************/
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
STATUS DeSerializeLocatorCreationParam(_in_ NatEnv *env,
    _in_ jobject jLocCreationParam, _out_ LOCATOR_CREATION_PARAM *loc_creation_param);

/*****************************************************************************/
NATEXPORT jint NATCALL NATLOCATOR_natFillLocator(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jstring jContentIdentifier, _out_ jobject jToLoc)
{
    STATUS status = ERROR;
    UBYTE content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH + PREFIX_AND_TER_LEN] = {0};
    LOCATOR loc = {0};

    if ((jContentIdentifier == 0) || (jToLoc == 0))
    {
        return status;
    }

    JavaStringToCUBYTEArray(env, jContentIdentifier, content_identifier, EPGE_MAX_LOCATOR_URI_LENGTH);

    status = APPBASE_GetLocatorFromCU(content_identifier, &loc);
    if (OK == status)
    {
        status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jToLoc, &loc);
    }

    return (jint)(status == OK ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATLOCATOR_natFillLocatorEx(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jLocCreationParam, _out_ jobject jToLoc)
{
    STATUS status = ERROR;
    LOCATOR_CREATION_PARAM loc_creation_param = {{0,},};
    LOCATOR loc = {0};

    if ((env == 0) || (jLocCreationParam == 0) || (jToLoc == 0))
    {
        return status;
    }

    //Deserialize LocCreation Param
    if (OK == DeSerializeLocatorCreationParam(env, jLocCreationParam, &loc_creation_param))
    {
        loc.loc_type = loc_creation_param.loc_type;
        loc.origin_type = loc_creation_param.origin_type;

        // get the content identifier from locator param.
        status = ENGAPIAppBaseGetContentIdentifierFromLocatorParam(&loc_creation_param, loc.content_identifier);

        if (OK == status)
        {
            status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jToLoc, &loc);
        }
    }

    return (jint)((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATLOCATOR_natGetType(_in_ NatEnv *env, _in_ jclass thisClass,
    _in_ jstring jContentIdentifier)
{
    STATUS status = ERROR;
    UBYTE content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH + PREFIX_AND_TER_LEN] = {0};
    LOCATOR_TYPE loc_type = LOCATOR_TYPE_UNKNOWN;

    if (jContentIdentifier == 0)
    {
        return status;
    }

    JavaStringToCUBYTEArray(env, jContentIdentifier, content_identifier, EPGE_MAX_LOCATOR_URI_LENGTH);
    status = APPBASE_GetLocatorTypeFromCU(content_identifier, &loc_type);

    return (jint)(status == OK ? loc_type : JNI_ERROR);
}
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

STATUS
    NATLOCATOR_DeSerialiseLocator (NatEnv *env, jobject jObjLocator,
        JNI_LOCATOR *jni_loc)
    {
        STATUS status = ERROR;
	    JNI_LOCATOR_OBJREF jni_loc_2 = NULLVAL;

	     jni_loc_2 = (JNI_LOCATOR_OBJREF)NAT_GET_OBJREF(env, jObjLocator);

#ifndef FEATURE_STANDARD_JNI
        if((jni_loc_2 != NULLVAL) && (jni_loc != NULL))
        {
            jni_loc->locType = NAT_GET_INT(env, jni_loc_2, locType);
            jni_loc->originType = NAT_GET_INT(env, jni_loc_2, originType);
            if ((jni_loc->originType == ORIGIN_TYPE_UNDEF) || (jni_loc->originType == ORIGIN_TYPE_LAST_VALUE))
            {
                jni_loc->originType = ORIGIN_TYPE_LOCAL;
            }

            jni_loc->contentIdentifier = jni_loc_2->contentIdentifier;
            jni_loc->jObjLocator = jni_loc_2->jObjLocator;
            status = OK;
        }
		return status;
#else
        if((jni_loc_2 != NULLVAL) && (jni_loc != NULL))
        {
                jni_loc->locType = NAT_GET_INT(env, jni_loc_2, locType);
                jni_loc->originType = NAT_GET_INT(env, jni_loc_2, originType);
                if ((jni_loc->originType == ORIGIN_TYPE_UNDEF) ||
                    (jni_loc->originType == ORIGIN_TYPE_LAST_VALUE))
                {
                    jni_loc->originType = ORIGIN_TYPE_LOCAL;
                }
                jni_loc->contentIdentifier = NAT_GET_OBJECT(env,  jni_loc_2, contentIdentifier, "Ljava/lang/String;");

                switch(jni_loc->locType)
                {
                    case LOCATOR_TYPE_DVB_SERVICE:
                    case LOCATOR_TYPE_DVB_REF_SERVICE:
                    case LOCATOR_TYPE_DVB_TS_SERVICE:

                    jni_loc->jObjLocator.jObjDvbServiceLoc.onId =
                        NAT_GET_INT(env, jni_loc_2, onId);

                    jni_loc->jObjLocator.jObjDvbServiceLoc.tsId =
                        NAT_GET_INT(env, jni_loc_2, tsId);

                    jni_loc->jObjLocator.jObjDvbServiceLoc.svcId =
                       NAT_GET_INT(env, jni_loc_2, svcId);

                    jni_loc->jObjLocator.jObjDvbServiceLoc.cacheType =
                       NAT_GET_INT(env, jni_loc_2, cacheType);

                    jni_loc->jObjLocator.jObjDvbServiceLoc.cacheIndex =
                        NAT_GET_INT(env, jni_loc_2, cacheIndex);
                    status = OK;
                    break;

                    case LOCATOR_TYPE_DVB_EVENT:
                    case LOCATOR_TYPE_DVB_REF_EVENT:

                    jni_loc->jObjLocator.jObjDvbEventLoc.evtId =
                        NAT_GET_INT(env, jni_loc_2, evtId);

                    jni_loc->jObjLocator.jObjDvbEventLoc.evtOnId =
                        NAT_GET_INT(env, jni_loc_2, evtOnId);

                    jni_loc->jObjLocator.jObjDvbEventLoc.evtTsId =
                        NAT_GET_INT(env, jni_loc_2, evtTsId);

                    jni_loc->jObjLocator.jObjDvbEventLoc.evtSvcId =
                        NAT_GET_INT(env, jni_loc_2, evtSvcId);

                    jni_loc->jObjLocator.jObjDvbEventLoc.cacheType =
                        NAT_GET_INT(env, jni_loc_2, cacheType);

                    jni_loc->jObjLocator.jObjDvbEventLoc.cacheIndex =
                        NAT_GET_INT(env, jni_loc_2, cacheIndex);

                    status = OK;
                    break;

                    case LOCATOR_TYPE_DVB_TS_EVENT:  //doubtful about corresponding java structure

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtId =
                        NAT_GET_INT(env, jni_loc_2, nvodRefEvtId);

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtOnId =
                        NAT_GET_INT(env, jni_loc_2, nvodRefEvtOnId);

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtTsId =
                        NAT_GET_INT(env, jni_loc_2, nvodRefEvtTsId);

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtSvcId =
                        NAT_GET_INT(env, jni_loc_2, nvodRefEvtSvcId);

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtEvtId =
                        NAT_GET_INT(env, jni_loc_2, nvodTsEvtEvtId);

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtOnId =
                        NAT_GET_INT(env, jni_loc_2, nvodTsEvtOnId);

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtTsId =
                        NAT_GET_INT(env, jni_loc_2, nvodTsEvtTsId);

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtSvcId =
                        NAT_GET_INT(env, jni_loc_2, nvodTsEvtSvcId);

                    status = OK;
                    break;

                    case LOCATOR_TYPE_XTV_EVENT:

                    jni_loc->jObjLocator.jObjXtvEventLoc.xtvEvtId =
                    NAT_GET_INT(env, jni_loc_2, xtvEvtId);
                    status = OK;
                    break;


                    case LOCATOR_TYPE_IP_EVENT:

                     jni_loc->jObjLocator.jObjIPEventLoc.assetCatalogId =
                        NAT_GET_INT(env, jni_loc_2, assetCatalogId);

                     jni_loc->jObjLocator.jObjIPEventLoc.assetProgId =
                        NAT_GET_INT(env, jni_loc_2, assetProgId);

                     jni_loc->jObjLocator.jObjIPEventLoc.groupProgramId =
                        NAT_GET_INT(env, jni_loc_2, groupProgramId);
                    status = OK;
                    break;

                    case LOCATOR_TYPE_LINK_EVENT:
                    case LOCATOR_TYPE_GROUP_CONTENT:
                    status = OK;
                    break;
                    /* add the new locator implementation for newly added locator */

                    default:
                    break;
            }

        status = OK;
    }
        return status;
#endif
    }

STATUS
    NATLOCATOR_SerialiseLocator (NatEnv *env, jobject jObjLocator, JNI_LOCATOR *jni_loc)// TO DO THIRD ARGUMENT MOASTLY NOT REQ TO CHANGE
    {
        STATUS status = ERROR;
        JNI_LOCATOR_OBJREF jni_loc_2 = NULLVAL;

        jni_loc_2 = (JNI_LOCATOR_OBJREF )NAT_GET_OBJREF(env, jObjLocator);

        if((jni_loc_2 != NULLVAL) && (jni_loc != NULL))
        {
            NAT_SET_INT(env, jni_loc_2, locType, jni_loc->locType);
            NAT_SET_INT(env, jni_loc_2, originType, jni_loc->originType);

            #ifndef FEATURE_STANDARD_JNI
                 jni_loc_2->contentIdentifier = jni_loc->contentIdentifier;
            #else
                NAT_SET_OBJECT(env, jni_loc_2, contentIdentifier, "Ljava/lang/String;", jni_loc->contentIdentifier);
            #endif

            switch( jni_loc->locType)
            {
                case LOCATOR_TYPE_DVB_SERVICE:
                case LOCATOR_TYPE_DVB_REF_SERVICE:
                case LOCATOR_TYPE_DVB_TS_SERVICE:

#ifndef FEATURE_STANDARD_JNI
                    jni_loc_2->jObjLocator.jObjDvbServiceLoc.onId =
                        jni_loc->jObjLocator.jObjDvbServiceLoc.onId;

                    jni_loc_2->jObjLocator.jObjDvbServiceLoc.tsId =
                        jni_loc->jObjLocator.jObjDvbServiceLoc.tsId;

                    jni_loc_2->jObjLocator.jObjDvbServiceLoc.svcId =
                        jni_loc->jObjLocator.jObjDvbServiceLoc.svcId;

                    jni_loc_2->jObjLocator.jObjDvbServiceLoc.cacheType =
                        jni_loc->jObjLocator.jObjDvbServiceLoc.cacheType;

                    jni_loc_2->jObjLocator.jObjDvbServiceLoc.cacheIndex =
                        jni_loc->jObjLocator.jObjDvbServiceLoc.cacheIndex;
#else
                    NAT_SET_INT(env, jni_loc_2, onId, jni_loc->jObjLocator.jObjDvbServiceLoc.onId);
                    NAT_SET_INT(env, jni_loc_2, tsId, jni_loc->jObjLocator.jObjDvbServiceLoc.tsId);
                    NAT_SET_INT(env, jni_loc_2, svcId, jni_loc->jObjLocator.jObjDvbServiceLoc.svcId);
                    NAT_SET_INT(env, jni_loc_2, cacheType, jni_loc->jObjLocator.jObjDvbServiceLoc.cacheType);
                    NAT_SET_INT(env, jni_loc_2, cacheIndex, jni_loc->jObjLocator.jObjDvbServiceLoc.cacheIndex);
#endif
                    status = OK;
                    break;

                case LOCATOR_TYPE_DVB_EVENT:
                case LOCATOR_TYPE_DVB_REF_EVENT:
#ifndef FEATURE_STANDARD_JNI
                    jni_loc_2->jObjLocator.jObjDvbEventLoc.evtId =
                        jni_loc->jObjLocator.jObjDvbEventLoc.evtId;

                    jni_loc_2->jObjLocator.jObjDvbEventLoc.evtOnId =
                        jni_loc->jObjLocator.jObjDvbEventLoc.evtOnId;

                    jni_loc_2->jObjLocator.jObjDvbEventLoc.evtTsId =
                        jni_loc->jObjLocator.jObjDvbEventLoc.evtTsId;

                    jni_loc_2->jObjLocator.jObjDvbEventLoc.evtSvcId =
                        jni_loc->jObjLocator.jObjDvbEventLoc.evtSvcId;

                    jni_loc_2->jObjLocator.jObjDvbEventLoc.cacheType =
                        jni_loc->jObjLocator.jObjDvbEventLoc.cacheType;

                    jni_loc_2->jObjLocator.jObjDvbEventLoc.cacheIndex =
                        jni_loc->jObjLocator.jObjDvbEventLoc.cacheIndex;
#else
                    NAT_SET_INT(env, jni_loc_2, evtId, jni_loc->jObjLocator.jObjDvbEventLoc.evtId);
                    NAT_SET_INT(env, jni_loc_2, evtOnId, jni_loc->jObjLocator.jObjDvbEventLoc.evtOnId);
                    NAT_SET_INT(env, jni_loc_2, evtTsId, jni_loc->jObjLocator.jObjDvbEventLoc.evtTsId);
                    NAT_SET_INT(env, jni_loc_2, evtSvcId, jni_loc->jObjLocator.jObjDvbEventLoc.evtSvcId);
                    NAT_SET_INT(env, jni_loc_2, cacheType, jni_loc->jObjLocator.jObjDvbEventLoc.cacheType);
                    NAT_SET_INT(env, jni_loc_2, cacheIndex, jni_loc->jObjLocator.jObjDvbEventLoc.cacheIndex);
#endif

                    status = OK;
                    break;

                case LOCATOR_TYPE_DVB_TS_EVENT:
#ifndef FEATURE_STANDARD_JNI
                    jni_loc_2->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtId =
                        jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtId;

                    jni_loc_2->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtOnId =
                        jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtOnId ;

                    jni_loc_2->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtTsId =
                        jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtTsId ;

                    jni_loc_2->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtSvcId =
                        jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtSvcId ;

                    jni_loc_2->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtEvtId =
                        jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtEvtId;

                    jni_loc_2->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtOnId =
                        jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtOnId ;

                    jni_loc_2->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtTsId =
                        jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtTsId ;

                    jni_loc_2->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtSvcId =
                        jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtSvcId ;
			#else
			NAT_SET_INT(env, jni_loc_2, nvodRefEvtId,jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtId);
			NAT_SET_INT(env, jni_loc_2, nvodRefEvtOnId,jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtOnId);
			NAT_SET_INT(env, jni_loc_2, nvodRefEvtTsId,jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtTsId);
			NAT_SET_INT(env, jni_loc_2, nvodRefEvtSvcId,jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtSvcId);
			NAT_SET_INT(env, jni_loc_2, nvodTsEvtEvtId,jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtEvtId);
			NAT_SET_INT(env, jni_loc_2, nvodTsEvtOnId,jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtOnId);
			NAT_SET_INT(env, jni_loc_2, nvodTsEvtTsId,jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtTsId);
			NAT_SET_INT(env, jni_loc_2, nvodTsEvtSvcId,jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtSvcId);
			#endif

                    status = OK;
                    break;

                case LOCATOR_TYPE_XTV_EVENT:

			#ifndef FEATURE_STANDARD_JNI
                      jni_loc_2->jObjLocator.jObjXtvEventLoc.xtvEvtId = jni_loc->jObjLocator.jObjXtvEventLoc.xtvEvtId;
			#else
			NAT_SET_INT(env, jni_loc_2, xtvEvtId, jni_loc->jObjLocator.jObjXtvEventLoc.xtvEvtId);
			#endif
                    status = OK;
                    break;

                case LOCATOR_TYPE_IP_EVENT:
			#ifndef FEATURE_STANDARD_JNI
                     jni_loc_2->jObjLocator.jObjIPEventLoc.assetCatalogId =
                        jni_loc->jObjLocator.jObjIPEventLoc.assetCatalogId;

                     jni_loc_2->jObjLocator.jObjIPEventLoc.assetProgId =
                        jni_loc->jObjLocator.jObjIPEventLoc.assetProgId;

                     jni_loc_2->jObjLocator.jObjIPEventLoc.groupProgramId =
                        jni_loc->jObjLocator.jObjIPEventLoc.groupProgramId;
			#else
			NAT_SET_INT(env, jni_loc_2, assetCatalogId, jni_loc->jObjLocator.jObjIPEventLoc.assetCatalogId);
			NAT_SET_INT(env, jni_loc_2, assetProgId, jni_loc->jObjLocator.jObjIPEventLoc.assetProgId);
			NAT_SET_INT(env, jni_loc_2, groupProgramId, jni_loc->jObjLocator.jObjIPEventLoc.groupProgramId);

			#endif
			status = OK;
                    	break;

                    /* add the new locator implementation for newly added locator */

                case LOCATOR_TYPE_LINK_EVENT:
                case LOCATOR_TYPE_GROUP_CONTENT:
                    status = OK;
                    break;

                default:
                    break;
            }
        }

        return status;
    }

STATUS
    NATLOCATOR_EngineLocatorFromJNI(NatEnv *env, JNI_LOCATOR *jni_loc, LOCATOR *loc)
    {
        STATUS status = ERROR;

        if((jni_loc != NULL) && (loc != NULL))
        {
            loc->loc_type = jni_loc->locType;
            loc->origin_type = jni_loc->originType;
            switch(jni_loc->locType)
            {
                case LOCATOR_TYPE_DVB_SERVICE:
                case LOCATOR_TYPE_DVB_REF_SERVICE:
                case LOCATOR_TYPE_DVB_TS_SERVICE:
                    loc->loc.srv_ref.original_network_id =
                        (USHORT)(jni_loc->jObjLocator.jObjDvbServiceLoc.onId);

                    loc->loc.srv_ref.transport_stream_id =
                        (USHORT)(jni_loc->jObjLocator.jObjDvbServiceLoc.tsId);

                    loc->loc.srv_ref.service_id =
                        (SRV_ID_TYPE)(jni_loc->jObjLocator.jObjDvbServiceLoc.svcId);

                    loc->extra_info.cache_info.cache_type =
                        (USHORT)(jni_loc->jObjLocator.jObjDvbServiceLoc.cacheType);

                    loc->extra_info.cache_info.cache_index =
                        (USHORT)(jni_loc->jObjLocator.jObjDvbServiceLoc.cacheIndex);

#if FEATURE_UNIFIED_CONTENT_IDENTIFIER
                    if (jni_loc->contentIdentifier == 0)
                    {
                        APPBASE_GetContentIdentifierFromLocator(loc, loc->content_identifier);
                    }
#endif
                    status = OK;
                    break;

                case LOCATOR_TYPE_DVB_EVENT:
                case LOCATOR_TYPE_DVB_REF_EVENT:
                    loc->loc.evt_ref.event_id =
                        (EVT_ID_TYPE)(jni_loc->jObjLocator.jObjDvbEventLoc.evtId);

                    loc->loc.evt_ref.original_network_id =
                        (USHORT)(jni_loc->jObjLocator.jObjDvbEventLoc.evtOnId);

                    loc->loc.evt_ref.transport_stream_id =
                        (USHORT)(jni_loc->jObjLocator.jObjDvbEventLoc.evtTsId);

                    loc->loc.evt_ref.service_id =
                        (SRV_ID_TYPE)(jni_loc->jObjLocator.jObjDvbEventLoc.evtSvcId);

                    loc->extra_info.cache_info.cache_type=
                        (USHORT)(jni_loc->jObjLocator.jObjDvbEventLoc.cacheType);

                    loc->extra_info.cache_info.cache_index =
                        (USHORT)(jni_loc->jObjLocator.jObjDvbEventLoc.cacheIndex);
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
                    if (jni_loc->contentIdentifier == 0)
                    {
                        /* ULive01464715: DVBEventLocator content identifier is not filled
                        (acquired from core local SI) so Engine need to create
                        content ideintifier and need to fill into locator */
                        APPBASE_GetContentIdentifierFromLocator(loc, loc->content_identifier);
                    }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
                    status = OK;
                    break;

                case LOCATOR_TYPE_DVB_TS_EVENT:
                    loc->loc.evt_ref.event_id =
                        (EVT_ID_TYPE)(jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtId);

                    loc->loc.evt_ref.original_network_id =
                        (USHORT)(jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtOnId);

                    loc->loc.evt_ref.transport_stream_id =
                        (USHORT)(jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtTsId);

                    loc->loc.evt_ref.service_id =
                        (SRV_ID_TYPE)(jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtSvcId);

                    loc->extra_info.ts_evt_ref.event_id =
                        (EVT_ID_TYPE)(jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtEvtId);

                    loc->extra_info.ts_evt_ref.original_network_id =
                        (USHORT)(jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtOnId);

                    loc->extra_info.ts_evt_ref.transport_stream_id =
                        (USHORT)(jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtTsId);

                    loc->extra_info.ts_evt_ref.service_id =
                        (SRV_ID_TYPE)(jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtSvcId);
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
                    if (jni_loc->contentIdentifier == 0)
                    {
                        /* ULive01464715: DVBEventLocator content identifier is not filled
                        (acquired from core local SI) so Engine need to create
                        content ideintifier and need to fill into locator */
                        APPBASE_GetContentIdentifierFromLocator(loc, loc->content_identifier);
                    }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
                    status = OK;
                    break;

                case LOCATOR_TYPE_XTV_EVENT:
                    loc->loc.xtv_prog_id =
                        jni_loc->jObjLocator.jObjXtvEventLoc.xtvEvtId;

#if FEATURE_UNIFIED_CONTENT_IDENTIFIER
                    /*If XTV Event list is populated via Old XTVManager then Content identifier is
                      is not filled.Unified player requires Content Identifier to play content*/
                    if (jni_loc->contentIdentifier == 0)
                    {
                        APPBASE_GetContentIdentifierFromLocator(loc, loc->content_identifier);
                    }
#endif

                    status = OK;
                    break;

                case LOCATOR_TYPE_IP_EVENT:


                    loc->loc.ip_evt_loc.catalogue_id =
                        (USHORT)(jni_loc->jObjLocator.jObjIPEventLoc.assetCatalogId);
                    loc->loc.ip_evt_loc.programme_id =
                        (ULONG)(jni_loc->jObjLocator.jObjIPEventLoc.assetProgId);
                    loc->loc.ip_evt_loc.group_programme_id =
                        (ULONG)jni_loc->jObjLocator.jObjIPEventLoc.groupProgramId;

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
                    if (jni_loc->contentIdentifier == 0)
                    {
                        /* This is required in case of PDL booking through CD,
                        Where engine gives IPEventLocator and APllication gets IPEvent
                        using XTVManager API by passing IPEventLocator,In that content
                        identifier is null,hence creating from content utility in case it is null */
                        APPBASE_GetContentIdentifierFromLocator(loc, loc->content_identifier);
                    }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
			/* Latish - Booking impl - END */

                	status = OK;
                     break;

                case LOCATOR_TYPE_LINK_EVENT:
                case LOCATOR_TYPE_GROUP_CONTENT:
                	status = OK;
                   	break;
                    /* New locator is added for IP Locator */

                default:
                    break;
            }
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            if ((OK == status) && (jni_loc->contentIdentifier != 0))
            {
                JavaStringToCUBYTEArray(env, jni_loc->contentIdentifier, loc->content_identifier, EPGE_MAX_LOCATOR_URI_LENGTH);
            }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
        }

        return status;
    }


STATUS
    NATLOCATOR_JNILocatorFromEngine(NatEnv *env, JNI_LOCATOR *jni_loc, LOCATOR *loc)
    {
        STATUS status = ERROR;

        if((jni_loc != NULL) && (loc != NULL))
        {
            jni_loc->locType = loc->loc_type;
            jni_loc->originType = loc->origin_type;
            switch(loc->loc_type)
            {
                case LOCATOR_TYPE_DVB_SERVICE:
                case LOCATOR_TYPE_DVB_REF_SERVICE:
                case LOCATOR_TYPE_DVB_TS_SERVICE:
                    jni_loc->jObjLocator.jObjDvbServiceLoc.onId =
                        loc->loc.srv_ref.original_network_id;

                    jni_loc->jObjLocator.jObjDvbServiceLoc.tsId =
                        loc->loc.srv_ref.transport_stream_id;

                    jni_loc->jObjLocator.jObjDvbServiceLoc.svcId =
                        loc->loc.srv_ref.service_id;

                    jni_loc->jObjLocator.jObjDvbServiceLoc.cacheType =
                        loc->extra_info.cache_info.cache_type;

                    jni_loc->jObjLocator.jObjDvbServiceLoc.cacheIndex =
                        loc->extra_info.cache_info.cache_index;

                    status = OK;

                    break;

                case LOCATOR_TYPE_DVB_EVENT:
                case LOCATOR_TYPE_DVB_REF_EVENT:
                    jni_loc->jObjLocator.jObjDvbEventLoc.evtId =
                        loc->loc.evt_ref.event_id;

                    jni_loc->jObjLocator.jObjDvbEventLoc.evtOnId =
                        loc->loc.evt_ref.original_network_id;

                    jni_loc->jObjLocator.jObjDvbEventLoc.evtTsId =
                        loc->loc.evt_ref.transport_stream_id;

                    jni_loc->jObjLocator.jObjDvbEventLoc.evtSvcId =
                        loc->loc.evt_ref.service_id;

                    jni_loc->jObjLocator.jObjDvbEventLoc.cacheType =
                        loc->extra_info.cache_info.cache_type;

                    jni_loc->jObjLocator.jObjDvbEventLoc.cacheIndex =
                        loc->extra_info.cache_info.cache_index;

                    status = OK;

                    break;

                case LOCATOR_TYPE_DVB_TS_EVENT:

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtId
                         = loc->loc.evt_ref.event_id;

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtOnId
                        = loc->loc.evt_ref.original_network_id;

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtTsId
                        = loc->loc.evt_ref.transport_stream_id;

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodRefEvtSvcId
                        = loc->loc.evt_ref.service_id;

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtEvtId
                        = loc->extra_info.ts_evt_ref.event_id;

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtOnId =
                        loc->extra_info.ts_evt_ref.original_network_id;

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtTsId =
                        loc->extra_info.ts_evt_ref.transport_stream_id;

                    jni_loc->jObjLocator.jObjDVBTsEventLoc.nvodTsEvtSvcId =
                        loc->extra_info.ts_evt_ref.service_id;

                    status = OK;
                    break;

                case LOCATOR_TYPE_XTV_EVENT:
                     jni_loc->jObjLocator.jObjXtvEventLoc.xtvEvtId =
                         loc->loc.xtv_prog_id;

                    status = OK;
                    break;

                case LOCATOR_TYPE_IP_EVENT:
                     jni_loc->jObjLocator.jObjIPEventLoc.assetCatalogId =
                        (jint)(loc->loc.ip_evt_loc.catalogue_id);
                     jni_loc->jObjLocator.jObjIPEventLoc.assetProgId =
                        (jint)(loc->loc.ip_evt_loc.programme_id);
                    jni_loc->jObjLocator.jObjIPEventLoc.groupProgramId =
                        (jint)(loc->loc.ip_evt_loc.group_programme_id);

                    /* For All PDL downloaded Event Application will get IPEventLocator from XTVEvent,
                    As IPEventLocator content identifier is not filled so Engine need to create content
                    ideintifier and need to fill into the object*/
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
                    if (loc->content_identifier[0] == '\0')
                    {
                        APPBASE_GetContentIdentifierFromLocator(loc, loc->content_identifier);
                    }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
                    status = OK;
                    break;

                case LOCATOR_TYPE_LINK_EVENT:
                case LOCATOR_TYPE_GROUP_CONTENT:
                    status = OK;
                    break;

                    /* add the new locator implementation for newly added locator */

                default:
                    break;
            }

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            if ((OK == status) && (loc->content_identifier[0] != '\0'))
            {
                jni_loc->contentIdentifier = JavaStringFromCByteArray(env, loc->content_identifier);
            }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
        }
        return status;
    }

STATUS
    NATLOCATOR_DeSerialiseLocatorToEngineLocator (NatEnv *env,
        jobject jObjLocator, LOCATOR *loc)
    {
        STATUS status = ERROR;
        JNI_LOCATOR jni_loc = {0};

        status = NATLOCATOR_DeSerialiseLocator(env, jObjLocator, &jni_loc);
        status |= NATLOCATOR_EngineLocatorFromJNI(env, &jni_loc, loc);

        return status;
}

/* As Locator contains content identifier, hence while serializing
   the Java locator, GC may be invoked. Caller's of this function
   should make sure of refreshing the Java object reference
   after calling this method. */
STATUS
    NATLOCATOR_SerialiseLocatorFromEngineLocator (NatEnv *env,
        jobject jObjLocator, LOCATOR *loc)
    {
        STATUS status = ERROR;
        JNI_LOCATOR jni_loc = {0};

        status = NATLOCATOR_JNILocatorFromEngine(env, &jni_loc, loc);
        status |= NATLOCATOR_SerialiseLocator(env, jObjLocator, &jni_loc);

        return status;
    }

STATUS
     NATLOCATOR_DeSerialiseLocatorArray(_in_ NatEnv *env,
         _in_ jobjectArray jObjectArray, _in_out_ LOCATOR *loc_array, _in_ USHORT nb_loc)
 {
     STATUS status = OK;
     USHORT idx = 0;
     jobject jObjLocator = 0;

     if ((0 == jObjectArray) || (NULL == loc_array))
     {
         /* Deserialize the string params array, if any. */
         return ERROR;
     }

     for(idx = 0; (idx < nb_loc) && (status == OK); idx++)
     {
         jObjLocator = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjectArray, idx);
         if (jObjLocator != 0)
         {
             status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjLocator,
                 &loc_array[idx]);
         }
     }
     return status;
 }

NATEXPORT jboolean NATCALL NATLOCATOR_natCompareLocators(_in_ NatEnv *env,
        _in_ jclass thisClass, _in_ jobject jObjectLocator1, _in_ jobject jObjectLocator2)
    {
        STATUS status = ERROR;
        LOCATOR loc_1 = {0};
        LOCATOR loc_2 = {0};
        BOOLEAN is_equal = FALSE;

        if ((0 == jObjectLocator1) || (0 == jObjectLocator2))
        {
            return (jboolean)is_equal;
        }

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                    jObjectLocator1, &loc_1);

        status |= NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                    jObjectLocator2, &loc_2);
        if (status == OK)
        {
            status = ENGAPIAppBaseEqualLocator(&loc_1, &loc_2, &is_equal);
        }

        return (jboolean)is_equal;
    }

/************************** Static Function definitions**********************************/
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
STATUS DeSerializeLocatorCreationParam(_in_ NatEnv *env,
        _in_ jobject jLocCreationParam, LOCATOR_CREATION_PARAM *loc_creation_param)
        {
            JNI_LOCATOR_CREATION_OBJREF jni_loc_creation_param = NULLVAL;
            jstring jTempString1 = 0;
            jstring jTempString2 = 0;
            STATUS status = ERROR;

            if ((env != 0) && (jLocCreationParam != 0) && (loc_creation_param != 0))
            {
                jni_loc_creation_param = (JNI_LOCATOR_CREATION_OBJREF) NAT_GET_OBJREF(env, jLocCreationParam);
                if (jni_loc_creation_param != NULLVAL)
                {
                    status = OK;
                    jTempString1 = NAT_GET_OBJECT(env, jni_loc_creation_param, contentId, NAT_SIG_JSTRING);
                    if (jTempString1 != 0)
                    {
                        JavaStringToCUBYTEArray(env, jTempString1, loc_creation_param->content_id,
                            EPGE_MAX_LOCATOR_URI_LENGTH);
                    }
                    jTempString2 = NAT_GET_OBJECT(env, jni_loc_creation_param, contentInstanceId, NAT_SIG_JSTRING);
                    if (jTempString2 != 0)
                    {
                        JavaStringToCUBYTEArray(env, jTempString2, loc_creation_param->content_instance_id,
                            EPGE_MAX_LOCATOR_URI_LENGTH);
                    }
                    jTempString2 = NAT_GET_OBJECT(env, jni_loc_creation_param, otherIdentifier, NAT_SIG_JSTRING);
                    if (jTempString2 != 0)
                    {
                        JavaStringToCUBYTEArray(env, jTempString2, loc_creation_param->other_identifier,
                            EPGE_MAX_LOCATOR_URI_LENGTH);
                    }

                    loc_creation_param->loc_type    = NAT_GET_INT(env, jni_loc_creation_param, locType);
                    loc_creation_param->origin_type = NAT_GET_INT(env, jni_loc_creation_param, originType);
                }
            }
            return status;
        }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
/*****************************************************************************/
