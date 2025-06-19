/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VmEngine
 *  Task/Module Name    :   
 *  File Name           :  natclassloader.c
 *  Author              :  Satish Ambati
 *  Originated          :  This module deals with native part of class loading
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Satisha  $$Date:   Jun 02 2009 15:32:58  $
 *
 ******************************************************************************/

#ifdef STBS
#include <string.h>				/* To remove error C2183: translation unit is empty */
#endif

#ifdef FEATURE_DYNAMIC_CLASS_LOADING

/* System common headers */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"

/* VMEngine specific headers */
#include "nat.h"
#include "vm_defs.h"
#include "nds_comm.h"

#include "natdata.h"  

typedef enum 
    _CLASSLOADING_ERROR_STATUS
    {
        CLASSLOADING_ERROR_EXCEEDS_FDR_LIMIT        = -50,
        CLASSLOADING_ERROR_NO_MEMORY                = -51,
        CLASSLOADING_ERROR_UNKNOWN_FORMAT           = -52,
        CLASSLOADING_ERROR_VM_ERROR                 = -53,
        CLASSLOADING_ERROR_INVALID_FDR_HANDLE       = -54,
        CLASSLOADING_ERROR_EXCEEDS_CLASS_LIMIT      = -55,
        CLASSLOADING_ERROR_NONE                     = 0
    } CLASSLOADING_ERROR_STATUS;


NATEXPORT jint NATCALL Java_com_nds_core_lang_ClassLoaderImpl_natLoadClasses(NatEnv *env, jclass thisClass, jobject jObjCoreFile)
{
    jint    jRet        = 0;
    u16     fdr_handle  = INVALID_FDR_HANDLE;
    MCError vm_error    = MCErr_no_error;
    UBYTE   *src        = NULL;
    ULONG   len         = 0;
    
    coreFileGetData(jObjCoreFile, &src, &len);

    vm_error = Mchai_LoadFDR(src,len,&fdr_handle);
    if(vm_error == MCErr_no_error && fdr_handle != INVALID_FDR_HANDLE)
    {
        jRet = fdr_handle;
    }
    else
    {
        /* Handle the error codes */
        switch(vm_error) 
        {
        case MCErrGrp_nomem: 
            jRet = CLASSLOADING_ERROR_NO_MEMORY;
            break;

        case MCErr_base_FD_file_wrong_byte_order: 
            jRet = CLASSLOADING_ERROR_UNKNOWN_FORMAT;
            break;

        case MCErr_exceed_max_dyn_fdr_limit: 
            jRet = CLASSLOADING_ERROR_EXCEEDS_FDR_LIMIT;
            break;
        
        case MCErr_exceed_max_class_limit: 
            jRet = CLASSLOADING_ERROR_EXCEEDS_CLASS_LIMIT;
            break;

        default:
            jRet = CLASSLOADING_ERROR_VM_ERROR;
            break;
        }
    }

    return jRet;
}

NATEXPORT jint NATCALL Java_com_nds_core_lang_ClassLoaderImpl_natUnloadClasses(NatEnv *env, jclass thisClass, jint jFdrHandle)
{
    jint		jRet        = 0;
    MCError     vm_error    = MCErr_no_error;
    
    vm_error = Mchai_UnloadFDR(jFdrHandle);

    if(vm_error != MCErr_no_error)
    {
        /* Handle the error codes */
        switch(vm_error) 
        {
        case MCErrGrp_nomem: 
            jRet = CLASSLOADING_ERROR_NO_MEMORY;
            break;

        case MCErrGrp_fderr: 
            jRet = CLASSLOADING_ERROR_INVALID_FDR_HANDLE;
            break;
            
        default:
            jRet = CLASSLOADING_ERROR_VM_ERROR;
            break;
        }
    }

    return jRet;
}
#endif /* FEATURE_DYNAMIC_CLASS_LOADING */

