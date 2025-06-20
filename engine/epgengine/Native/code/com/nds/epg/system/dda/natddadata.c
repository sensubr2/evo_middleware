/********************************************************************************
 *           Copyright (c) 2019 Synamedia. All rights reserved.                 *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in Synamedia.                       *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        : VMEngine                                              *
 *  Task/Module Name    : Native part of dda module                             *
 *  File Name           : natddadata.c  (dda->Detect Distrupt Agent)            *
 *  Author              : Basavantakumar                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : This interface gives the methods to set the dda data  *
 *                                                                              *
 ********************************************************************************/
/*  System common headers  */
#include "type.h"
#include "device.h"

/* Middleware specific headers */
#include "apitype.h"
#include "ddadata.h"
#include "appenglog.h"

/* VMEngine specific headers */
#include "nat.h"
#include "nds_comm.h"
#include "natutil.h"
#include "natddadata.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_DDADATA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*************************** EXTERNAL FUNCTIONS *******************************/
NATEXPORT void NATCALL NATDDADATA_natLogDDAData(_in_ NatEnv *env,
    _in_ jobject jDDADataLogObj, _in_ jobject jDDAData)
{
    JNI_DDA_DATA_REF jni_dda_data = NULLVAL;
    DDA_DATA dda_data = {0};

    if ((env != NULL) && (jDDADataLogObj != 0) && (jDDAData != 0))
    {
        jni_dda_data = (JNI_DDA_DATA_REF)NAT_GET_OBJREF(env,jDDAData);

        if (jni_dda_data != NULLVAL)
        {
            dda_data.action_id = NAT_GET_INT(env, jni_dda_data, actionId);
            dda_data.act_of_change = NAT_GET_INT(env, jni_dda_data, actOfChange);
            ENGAPILogDdaData(&dda_data);
        }
    }
}

