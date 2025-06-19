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
*  Task/Module Name    :  Native part of System Module                        *
*  File Name           :  natSystem.c                                         *
*  Author              :  Raghu G, Dipankar D                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.3  $$Author:   satisha  $$Date:   Apr 13 2007 20:41:20  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apicontext.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "nds_comm.h"
#include "jni.h"

#ifdef FEATURE_SECURE_NVRAM_CLEAR_FROM_EPG
extern void ENGAPISystemSecureNvramClear(void);
#else
extern STATUS CLEARNVRAM_ClearNvRam(void);
#endif

NATEXPORT jint NATCALL Java_com_nds_core_epg_system_NVRAMImpl_natClearNvram(_in_ NatEnv* env, jclass thisClass)
    {
#ifdef FEATURE_SECURE_NVRAM_CLEAR_FROM_EPG
		ENGAPISystemSecureNvramClear();
#else
		CLEARNVRAM_ClearNvRam();
#endif

		return JNI_OK;

    }

