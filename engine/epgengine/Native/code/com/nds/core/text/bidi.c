/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.  
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  bidi.c
*  Author              :  James Wilson
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.BiDi native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   amits  $$Date:   Jun 05 2006 21:09:32  $
*
******************************************************************************/
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif 

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "natdata.h"
#include "nat.h"
#include "com_nds.h"
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_BIDI_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*
typedef STATUS (*APPMGR_MODIFY_TEXT_BUFFER_FN)(UBYTE *pTextBufIn,
							                   UBYTE *pTextBufOut,
							                   USHORT usStringOutLen,
							                   BOOLEAN bRightToLeftText);
*/

NATEXPORT jstring NATCALL Java_com_nds_core_text_BiDi_nat_1reverse(NatEnv* env, jclass thisClass, jint charset, jstring src)
{
      jstring ret = 0;
      EPGE_ENTRY_DBG(("text_BiDi_nat_1reverse"));
      ret = reverseString(env, (int)charset, src);
      EPGE_EXIT_DBG(("text_BiDi_nat_1reverse"));
      return ret;

}

/* Currently not used - shape() declared private */
NATEXPORT jstring NATCALL Java_com_nds_core_text_BiDi_nat_1shape(NatEnv* env, jclass thisClass, jint charset, jstring src)
{
    /*
    APPMGR_MODIFY_TEXT_BUFFER_FN pfPreModify = NULL;
    APPMGR_MODIFY_TEXT_BUFFER_FN pfPostModify = NULL;
    STATUS status;
    */
    jstring ret = 0;
    /*
    status =  APPMGRGetTextModifiers(charset,
							         &pfPreModify,
							         &pfPostModify);
    */
    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_text_BiDi_nat_1determineDVBCharacterSet(NatEnv* env, jclass thisClass, jstring string)
{
	u16 *chars = NAT_GET_STRING_CHARS(env, string);
	jsize len = NAT_GET_STRING_LEN(env, string);
    jint ret = 0;

	EPGE_ENTRY_DBG(("text_BiDi_nat_1determineDVBCharacterSet"));
    if ((chars != NULL) && (len != 0))
    {
        ret = (jint)determineDVBCharset(chars, len);
		NAT_RELEASE_STRING_CHARS(env,string,chars);
    }

	EPGE_EXIT_DBG(("text_BiDi_nat_1determineDVBCharacterSet"));
    return ret;
}

NATEXPORT void NATCALL Java_com_nds_core_text_BiDi_natSetAutoReverse(NatEnv* env, jclass thisClass, jboolean setBidiVar)
{
	EPGE_ENTRY_DBG(("text_BiDi_natSetAutoReverse"));
	APPMGRSetAutoBiDiProceeeing((BOOLEAN)setBidiVar);
	EPGE_EXIT_DBG(("text_BiDi_natSetAutoReverse"));
}

NATEXPORT jboolean NATCALL Java_com_nds_core_text_BiDi_natGetAutoReverse(NatEnv* env, jclass thisClass)
{
	BOOLEAN autoReverse;
	EPGE_ENTRY_DBG(("text_BiDi_natGetAutoReverse"));
	APPMGRGetAutoBiDiProceeeing(&autoReverse);
	EPGE_EXIT_DBG(("text_BiDi_natGetAutoReverse"));
	return (jboolean)autoReverse;
}

