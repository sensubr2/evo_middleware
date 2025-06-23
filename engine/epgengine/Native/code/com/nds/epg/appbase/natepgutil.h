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
*  Project Name        :  
*  Task/Module Name    :  
*  File Name           :  natepgutil.h
*  Author              :  
*  Originated          :  09/sep/2008
*
*  Description         :  Utilities for the Native interface
*                      :  
*                      :
*
******************************************************************************/

#ifndef EPGUTIL_H
#define EPGUTIL_H

#ifdef FEATURE_STANDARD_JNI
#include "nat.h"
#endif

/* This struct represents the object from class
   com.nds.core.oig.asset.FECM.java
*/


typedef struct _JNI_FECM_DATA {

    jstring physicalContentId;
    jbyteArray payLoad;
    jbyteArray privateData;
    jint offerNo;

}JNI_FECM_DATA;
/* This struct represents the object from class
   com.nds.core.oig.asset.PurchaseInitialisationStatus.java
*/
typedef struct _JNI_PURCHASE_INIT_STATUS{

    jobject fecm;
    jint status;

}JNI_PURCHASE_INIT_STATUS;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_PURCHASE_INIT_STATUS * JNI_PURCHASE_INIT_STATUS_OBJREF;
	typedef JNI_FECM_DATA * JNI_FECM_DATA_OBJREF;
#else
	typedef jobject JNI_PURCHASE_INIT_STATUS_OBJREF;
	typedef jobject JNI_FECM_DATA_OBJREF;
#endif

#define NATEPGUTIL_natGetFecmData \
		Java_com_nds_epg_appbase_EPGUtil_natGetFecmData

#define NATEPGUTIL_natConvertMJDToUTC \
		Java_com_nds_epg_appbase_EPGUtil_natConvertMJDToUTC

#define NATEPGUTIL_natGetShuffleIds \
		Java_com_nds_epg_appbase_EPGUtil_natGetShuffleIds
#endif /* EPGUTIL_H */


