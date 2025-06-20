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
*  Project Name        :  Karakatoa phase 2
*  Task/Module Name    :  java.io.FileinputStream native methods
*  File Name           :  FileIPS.c
*  Author              :  James Wilson
*  Originated          :  James Wilson
*
*  Description         :  
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   WILSONJ  $$Date:   Apr 19 2002 11:09:36  $
*
******************************************************************************/

#include "vm_defs.h"
#include "mchai.h"

#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "nds_comm.h"
#include "nat.h"

/* See comment in corefile.c !!*/
NATEXPORT jint NATCALL Java_java_io_FileInputStream_natGetCoreFileSemaphore(NatEnv* env, jclass thisClass)
{
    return g_CoreFileSemaphore;
}

NATEXPORT void NATCALL Java_java_io_FileInputStream_natSetCoreFileSemaphore(NatEnv* env, jclass thisClass, jint value)
{
    g_CoreFileSemaphore = value;
}

NATEXPORT jobject NATCALL Java_java_io_FileInputStream_natGetCoreFileObject(NatEnv* env, jclass thisClass)
{
    return g_CoreFileObject;
}

