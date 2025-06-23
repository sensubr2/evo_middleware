/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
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
*  File Name           :  persist.c
*  Author              :  James Wilson
*  Originated          :  
*
*  Description         :  Implementation of com.nds.lang.Persist native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   WILSONJ  $$Date:   Apr 16 2002 13:51:40  $
*
******************************************************************************/
#include "natdata.h"
#include "nat.h"
#include "jni.h"

NATEXPORT void NATCALL Java_com_nds_lang_Persistent_setPersistent(NatEnv* env, jclass thisClass, jobject o)
{
    if (o != 0)
    {
        NAT_SET_PERSIST_OBJECT(env, o);
    }
}

NATEXPORT void NATCALL Java_com_nds_lang_Persistent_clearPersistent(NatEnv* env, jclass thisClass, jobject o)
{
    if (o != 0)
    {
        NAT_CLEAR_PERSIST_OBJECT(env, o);
    }
}
