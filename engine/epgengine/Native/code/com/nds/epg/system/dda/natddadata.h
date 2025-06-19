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
 *  File Name           : natddadata.h  (dda->Detect Distrupt Agent)            *
 *  Author              : Basavantakumar                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : This interface gives the methods to set the dda data  *
 *                                                                              *
 ********************************************************************************/
#ifndef _NAT_DDADATA_H_
#define _NAT_DDADATA_H_

typedef struct _JNI_DDA_DATA
{
    jint actionId;
    jint actOfChange;
}JNI_DDA_DATA;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_DDA_DATA* JNI_DDA_DATA_REF;
#else
    typedef jobject JNI_DDA_DATA_REF;
#endif

/* Native Methods of DDADataLogImpl */
#define NATDDADATA_natLogDDAData        \
        Java_com_nds_core_epg_system_dda_DDADataLogImpl_natLogDDAData
#endif /* _NAT_DDADATA_H_ */

