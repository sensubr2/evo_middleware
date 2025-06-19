/*****************************************************************************
*  Copyright (c) 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IKONIC APPLICATION
*  Task/Module Name    :  
*  File Name           :  natdvbstringutil.h
*  Author              :  
*  Originated          :  11/June/2008
*
*  Description         :  Utilities for the Native interface
*                      :  
*                      :
*
******************************************************************************/

#ifndef NATDVBSTRINGUTIL_H
#define NATDVBSTRINGUTIL_H



typedef struct
  _JNI_DVB_STRING
  {
    jstring dvbString;
    jstring dvbShortString;
    jstring dvbLongString;
    jint	dvbCharacterSet;
  }JNI_DVB_STRING;  


#ifndef FEATURE_STANDARD_JNI
	typedef JNI_DVB_STRING * JNI_DVB_STRING_OBJREF;
#else
	typedef jobject JNI_DVB_STRING_OBJREF;
#endif 

#define NATUTIL_natGetDVBStringFromDVBByteArray    \
        Java_com_nds_core_epg_appbase_DVBStringUtilImpl_natGetDVBStringFromDVBByteArray

#define NATUTIL_natGetDVBByteArrayFromDVBString    \
        Java_com_nds_core_epg_appbase_DVBStringUtilImpl_natGetDVBByteArrayFromDVBString

#define NATUTIL_natGetDVBByteArrayFromUNICodeString    \
        Java_com_nds_core_epg_appbase_DVBStringUtilImpl_natGetDVBByteArrayFromUNICodeString 


STATUS
   NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(NatEnv *env,jobject jObjDvbString,DVB_STRING *dvb_str);

STATUS 
    NATDVBSTRINGUTIL_DeSerialiseDVBStringToEngineDVBString(
    _in_ NatEnv *env, _in_ jobject jObjDvbString, _out_ DVB_STRING *dvb_str);

STATUS NATDVBSTRINGUTIL_DeSerialiseDVBStringObjToEngineDVBString(
    _in_ NatEnv *env, _in_ jobject jObjDvbString, _out_ DVB_STRING *dvb_str);

#endif /* NATDVBSTRINGUTIL_H */


