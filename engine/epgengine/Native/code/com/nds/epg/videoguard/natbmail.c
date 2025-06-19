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
*  Task/Module Name    :  Native part of CA Bamil Module                      *
*  File Name           :  natBamil.c                                          *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG CAManager                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.7  $$Author:   ramarajb  $$Date:   12 Oct 2006 21:12:46  $ *
*                                                                             *
******************************************************************************/

#ifdef FEATURE_BMAIL
/* System common headers */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"

#include "apisvm.h"
#include "apisienq.h"
/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
#include "bmail.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natutil.h"
#include "natlocator.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "natbmail.h"


static NatEnv * gEnv = NULLVAL;
static jobject   BmailcallbackObj   = 0;
static NAT_METHOD BmailcallbackMeth  = NULLVAL;

void
    com_nds_core_epg_videoguard_bmail_shutdown(void);

void
    NotifyJava_BMailStatusChange(jbyte bmailStatus);
/************************************************************************/
/*                STATIC FUNCTION DECELERATION                          */
/************************************************************************/

static
    STATUS SerializeBmailStatus(NatEnv *env, jobject jBmailStatusObj, BMAIL_STATUS_IMPL *bmail_status);
static
    STATUS SerializeBmail(NatEnv *env, jobject jBmailObj, BMAIL *bmail);
static
    STATUS SerializeBmailId(NatEnv *env, jobject jBmailObj, USHORT *bmail_id);
static
    STATUS DeSerializeBmail(NatEnv *env, jobject jBmailObj, BMAIL *bmail);


/************************************************************************/
/*                MODULE FUNCTION DEFINITION                            */
/************************************************************************/

void
    com_nds_core_epg_videoguard_bmail_shutdown(void)
    {
        BmailcallbackObj  = 0;
        BmailcallbackMeth = NULLVAL;
        ENGAPIBmailRegisterBmailStatusHandler(NULL);
	 gEnv = NULL;
    }

void
    NotifyJava_BMailStatusChange(jbyte bmailStatus)
    {
        if(BmailcallbackMeth != NULLVAL)
        {
			CALL_VOID_METHOD_NPARAMS(gEnv, BmailcallbackMeth, BmailcallbackObj, 0, 1, bmailStatus);
        }
    }

NATEXPORT void NATCALL NATBMAIL_natSetBmailStatusCallback(NatEnv *env, jclass thisClass , jobject callbackObject)
    {
	int meth_index = 0;
        if (callbackObject == 0 )
        {
            ENGAPIBmailRegisterBmailStatusHandler(NULL);
			if(BmailcallbackObj != 0)
       		{
				NAT_CLEAR_PERSIST_OBJECT(env, BmailcallbackObj);
			}
		BmailcallbackMeth = NULLVAL;
            BmailcallbackObj = 0;
        }
        else
        {
			NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
            BmailcallbackObj  = callbackObject;
		if(clsp != NULL)
		{
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			BmailcallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "event", "(B)V");
			if(BmailcallbackObj != (jobject)0)
			{
				BmailcallbackObj = NAT_SET_PERSIST_OBJECT(env, BmailcallbackObj);
			}
			gEnv = env;
			ENGAPIBmailRegisterBmailStatusHandler(NotifyJava_BMailStatusChange);
		}
        }
    }

NATEXPORT jint NATCALL NATBMAIL_natGetBmailStatus(NatEnv *env, jclass thisClass, jobject jBmailStatusObj)
    {
        STATUS                  status              =       ERROR       ;
        jint                    retVal              =       JNI_ERROR   ;
        BMAIL_STATUS_IMPL       bmail_status        =       {0}         ;

        status = ENGAPIBmailGetCurrentBmailStatus(&bmail_status);

        if(status == OK)
        {
            status = SerializeBmailStatus(env, jBmailStatusObj, &bmail_status);
                if(status == OK)
                {
                    retVal = JNI_OK;
                }
            }

            return retVal;
        }

NATEXPORT jint NATCALL NATBMAIL_natCreateBmailList(NatEnv *env, jclass thisClass, jint jBmailFilter, jcharArray jDestinations, jint jSlotMask)
    {
        jint            jBmailListLen               = JNI_ERROR                 ;
        STATUS          status                      = ERROR                     ;
        USHORT          bmail_list_len              = NUMBER_OF_BMAIL_SLOTS     ;
        USHORT          len_destinations            = 0                         ;
        USHORT          *destinations               = NULL                      ;

        if(jDestinations != 0)
        {
		len_destinations = NAT_GET_ARRAY_LEN(env, jDestinations);
		destinations = (USHORT*)NAT_GET_CHARARRAY_ELEMENTS(env, jDestinations);
        }

	if(destinations != NULL)
	{
        status = ENGAPIBmailCreateBmailList((USHORT)jBmailFilter, destinations, (USHORT)jSlotMask, len_destinations, &bmail_list_len);

        if(status == OK)
        {
            jBmailListLen = (jint)bmail_list_len;
        }

		NAT_RELEASE_CHARARRAY_ELEMENTS(env, jDestinations, destinations);
	}
        return jBmailListLen;
    }

NATEXPORT jint NATCALL NATBMAIL_natGetBmailList(NatEnv *env, jclass thisClass, jobjectArray jBmailIdArray, jint jSize)
    {
        jint        retVal              =   JNI_ERROR   ;
        STATUS      status              =   ERROR       ;
        USHORT      index               =   0           ;
        USHORT      *bmail_id           =   NULL        ;

        status = ENGAPIBmailGetBmailIdList(&bmail_id);
        if(status == OK && bmail_id != NULL)
        {
		if(jBmailIdArray != 0)
            {
                for(index = 0; index<(USHORT)jSize; index++)
                {
                       status = SerializeBmailId(env,NAT_GET_OBJECTARRAY_ELEMENT(env, jBmailIdArray, index), (bmail_id + index));
                    if(status != OK)
                    {
                        break;
                    }
                }

                if(status == OK)
                {
                    retVal = JNI_OK;
                }
            }
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATBMAIL_natGetBmail(NatEnv *env, jclass thisClass, jobject jBmail)
    {
        jint        retVal      =   JNI_ERROR;
        STATUS      status      =   ERROR;
        BMAIL       bmail       =   {0};

        status = DeSerializeBmail(env, jBmail, &bmail);
        status |= ENGAPIBmailGetBmail(&bmail);

        if(status == OK)
        {
            status = SerializeBmail(env, jBmail, &bmail );

            if(status == OK)
            {
                retVal = JNI_OK;
            }
        }

        return retVal;
    }

NATEXPORT jstring NATCALL NATBMAIL_natTitleText(NatEnv *env, jclass thisClass, jint jBmailID)
    {
        jstring ret                 = 0;
        UBYTE   *msg_header         = NULL;

        msg_header  = ENGAPIBmailGetMsg((USHORT)jBmailID, HEADER);

        if(msg_header != NULL)
        {
            ret = allocateJavaStringFromDVBString(env, msg_header);
        }
        return ret;
    }

NATEXPORT jstring NATCALL NATBMAIL_natBodyText(NatEnv *env, jclass thisClass, jint jBmailID)
    {
        jstring ret         = 0;
        UBYTE   *msg_body   = NULL;

        msg_body  = ENGAPIBmailGetMsg((USHORT)jBmailID, BODY);

        if(msg_body != NULL)
        {
            ret = allocateJavaStringFromDVBString(env, msg_body);
        }

        return ret;
    }

NATEXPORT jint NATCALL NATBMAIL_natBodyTextCharSet(NatEnv *env, jclass thisClass,jint jBmailID)
{

	return ENGAPIBmailGetCharacterSet((USHORT)jBmailID,BODY);
}


NATEXPORT jint NATCALL NATBMAIL_natTitleTextCharSet(NatEnv *env, jclass thisClass,jint jBmailID)
{
	return ENGAPIBmailGetCharacterSet((USHORT)jBmailID,HEADER);
}


NATEXPORT jbyteArray NATCALL NATBMAIL_natGetBmailbodyTextAsByteArray(NatEnv *env, jclass thisClass, jint jBmailID)
	{
		jbyteArray jret         = 0;
        UBYTE   *msg_body   = NULL;

        msg_body  = ENGAPIBmailGetMsg((USHORT)jBmailID, BODY);

        if(msg_body != NULL)
        {
            jret = JavaByteArrayFromCDataArray(env, msg_body,BMAIL_MAX_MSG_LEN);
        }
        return jret;
	}

NATEXPORT jbyteArray NATCALL NATBMAIL_natRawDataText(NatEnv *env, jclass thisClass, jint jBmailID)
    {
        jbyteArray jret         = 0;
        UBYTE msg[BMAIL_MAX_MSG_LEN] = {0};
	STATUS  status      = ERROR;

       	status = ENGAPIBmailGetRawDataText((USHORT)jBmailID,msg);

       	if(status == OK)
	   	{
	   		jret = JavaByteArrayFromCDataArray(env, msg,BMAIL_MAX_MSG_LEN);
	   	}
        return jret;
    }

NATEXPORT jint NATCALL NATBMAIL_natDelete(NatEnv *env, jclass thisClass, jint jBmailID)
    {
        jint    ret         = JNI_ERROR;
        STATUS  status      = ERROR;

        status = ENGAPIBmailDeleteBmail((USHORT)jBmailID,TRUE);
        if(status == OK)
        {
            ret = JNI_OK;
        }

        return ret;
    }

NATEXPORT jint NATCALL NATBMAIL_natMarkAsRead(NatEnv *env, jclass thisClass,jint jBmailID)
    {

        jint    ret         = JNI_ERROR;
        STATUS  status      = ERROR;

        status = ENGAPIBmailMarkBmailAsRead((USHORT)jBmailID,TRUE);
        if(status == OK)
        {
            ret = JNI_OK;
        }

        return ret;
    }

NATEXPORT jint NATCALL NATBMAIL_natCanBeShownOnChannelNum(NatEnv *env, jclass thisClass, jint jBmailId, jint jChannelNumber)
    {
        jint    retVal          =  JNI_ERROR;
        BOOLEAN can_be_shown    =  FALSE;

        can_be_shown = ENGAPIBmailCanBmailBeShownOnChannelNum((USHORT) jBmailId,(USHORT)jChannelNumber);
        if(can_be_shown == TRUE)
        {
            retVal = JNI_OK;
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATBMAIL_natCanBeShownOnService(NatEnv *env, jclass thisClass, jint jBmailId, jobject jLocator)
    {
        STATUS  status              =   ERROR         ;
        BOOLEAN can_be_shown        =   FALSE         ;
        LOCATOR loc                 =   {0}           ;
        jint    retVal              =   JNI_ERROR     ;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jLocator, &loc);
        if(status == OK)
        {
            can_be_shown = ENGAPIBmailCanBmailBeShownOnService((USHORT)jBmailId, loc);
            if(can_be_shown == TRUE)
            {
                retVal = JNI_OK;
            }
        }

        return retVal;
    }

/************************************************************************/
/*                  STATIC FUNCTION DEFINETION                          */
/************************************************************************/

static STATUS
    DeSerializeBmail(NatEnv *env, jobject jBmailObj, BMAIL *bmail)
    {
        STATUS      status      =   ERROR   ;
  		JNI_BMAIL_OBJREF jni_bmail  =   NULLVAL;

        if(bmail != NULL && jBmailObj != 0)
        {
		jni_bmail = (JNI_BMAIL_OBJREF)NAT_GET_OBJREF(env, jBmailObj);
            if(jni_bmail != NULLVAL)
            {
      			  bmail->bmail_id  = (USHORT)NAT_GET_INT(env, jni_bmail, bmailId);
                status = OK;
            }
        }

        return status;
    }

static STATUS
    SerializeBmailStatus(NatEnv *env, jobject jBmailStatusObj, BMAIL_STATUS_IMPL *bmail_status)
    {
        STATUS status = ERROR;
	     JNI_BMAIL_STATUS_IMPL_OBJREF jni_bmail_status = NULLVAL;// TO DO CHECK IF ITS FINE...
	if(jBmailStatusObj != (jobject)0)
	{
		jni_bmail_status = (JNI_BMAIL_STATUS_IMPL_OBJREF)NAT_GET_OBJREF(env, jBmailStatusObj);

		if(jni_bmail_status != NULLVAL && bmail_status != NULL)
        {
			NAT_SET_INT(env, jni_bmail_status, totalNumBmails, bmail_status->Total_Num_Bmails);
			NAT_SET_INT(env, jni_bmail_status, numUnreadBmails, bmail_status->Num_Unread_Bmails);
			NAT_SET_INT(env, jni_bmail_status, numUnreadUrgentBmails, bmail_status->Num_Unread_Urgent_Bmails);

            status = OK;
        }
	}
        return status;
    }

static STATUS
    SerializeBmail(NatEnv *env, jobject jBmailObj, BMAIL *bmail)
    {
        STATUS      status      =   ERROR   ;
		JNI_BMAIL_OBJREF jni_bmail  =   NULLVAL;

        if(bmail != NULL && jBmailObj != 0)
        {
            jni_bmail = (JNI_BMAIL_OBJREF)NAT_GET_OBJREF(env, jBmailObj);
            if(jni_bmail != NULLVAL)
            {
				NAT_SET_INT(env, jni_bmail, bmailId, bmail->bmail_id);
				NAT_SET_INT(env, jni_bmail, dest1, bmail->destination1);
				NAT_SET_INT(env, jni_bmail, expirationDate, bmail->expiration_date);
				NAT_SET_INT(env, jni_bmail, transmissionDate, bmail->transmission_date);
				NAT_SET_INT(env, jni_bmail, dest2, bmail->destination2);
				NAT_SET_INT(env, jni_bmail, isDeleteable, bmail->is_deleteable);
				NAT_SET_INT(env, jni_bmail, isRead, bmail->is_read);
				NAT_SET_INT(env, jni_bmail, isUnicode, bmail->is_unicode);
				NAT_SET_INT(env, jni_bmail, isUrgent, bmail->is_urgent);

                status = OK;
            }
        }

        return status;
    }

static
    STATUS SerializeBmailId(NatEnv *env, jobject jBmailIdObj, USHORT *bmail_id)
    {
        STATUS status = ERROR;
	    JNI_INTEGER_OBJREF jni_integer = NULLVAL;
		if(jBmailIdObj != (jobject)0)
		{
			jni_integer = (JNI_INTEGER_OBJREF)NAT_GET_OBJREF(env, jBmailIdObj);

			if(jni_integer != NULLVAL && bmail_id != NULL)
	        {
				NAT_SET_INT(env, jni_integer, value, *bmail_id);
	            status = OK;
	        }
		}

        return status;
    }
#endif /* FEATURE_BMAIL */


