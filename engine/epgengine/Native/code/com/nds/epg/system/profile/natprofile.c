/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGEngine                                            *
*  Task/Module Name    :  Native part of Profile Module                        *
*  File Name           :  NatProfile.c                                         *
*  Author              :  Shruthi H.M                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal profiling calls from EPG                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/
/*	System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidlddg.h"
#include "api_ieng.h"
#include "apidld.h"
#include "api_dvci.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "storage.h"
#include "system.h"


/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#include "vm_profiling.h"
#endif
#include "natprofile.h"
#include "natutil.h"





NATEXPORT void NATCALL NATPROFILE_natEnableGraphicsProfiling(_in_ NatEnv *env, jclass thisClass )
    {
       APIDavinci_EnableGraphicsProfiling();
    }

NATEXPORT void NATCALL NATPROFILE_natDisableGraphicsProfiling(_in_ NatEnv *env, jclass thisClass )
    {
       APIDavinci_DisableGraphicsProfiling();
    }

NATEXPORT void NATCALL NATPROFILE_natPrintGraphicsProfilingData(_in_ NatEnv *env, jclass thisClass )
    {
       APIDavinci_PrintGraphicsProfilingData();
    }

NATEXPORT void NATCALL NATPROFILE_natClearGraphicsProfilingData(_in_ NatEnv *env, jclass thisClass )
    {
       APIDavinci_ClearGraphicsProfilingData();
    }

NATEXPORT jintArray NATCALL NATPROFILE_natGetSupportedProfiles(_in_ NatEnv *env, jclass thisClass )
    {
       ULONG profileIndex;
       ULONG supported_profiles[MAX_PROFILES_SUPPORTED-1] = {0};
       jintArray jsupported_profiles = 0;

       for(profileIndex=1; profileIndex < MAX_PROFILES_SUPPORTED; profileIndex++)
       {
           switch(profileIndex)
          {
              case GRAPHICS_PROFILE:
                  if (APIDavinci_IsProfilingSupported() == TRUE)
                  {
                      supported_profiles[profileIndex-1] = GRAPHICS_PROFILE;
                  }
                  break;
              case VM_OBJECT_PROFILE:
                  if (Mchai_is_object_profiling_supported() == TRUE)
                  {
                      supported_profiles[profileIndex-1] = VM_OBJECT_PROFILE;
                  }
                  break;
              default:
                  break;
          }

       }
       jsupported_profiles = JavaIntArrayFromCLongArray (env, (ULONG *)supported_profiles,sizeof(supported_profiles)/sizeof(ULONG));
       return jsupported_profiles;
    }

NATEXPORT void NATCALL NATPROFILE_natEnableVMObjectProfiling(_in_ NatEnv *env, _in_ jclass thisClass)
    {
        enable_event_mchai_object_profiling();
    }

NATEXPORT void NATCALL NATPROFILE_natDisableVMObjectProfiling(_in_ NatEnv *env, _in_ jclass thisClass)
    {
        disable_event_mchai_object_profiling();
    }

NATEXPORT void NATCALL NATPROFILE_natClearVMObjectProfilingData(_in_ NatEnv *env, _in_ jclass thisClass)
    {
        clear_event_mchai_object_profiling();
    }

NATEXPORT void NATCALL NATPROFILE_natPrintVMObjectProfilingData(_in_ NatEnv *env, _in_ jclass thisClass)
    {
        print_event_mchai_object_profiling();
    }
NATEXPORT void NATCALL NATPROFILE_natPrintAllVMObjectProfilingData(_in_ NatEnv *env, _in_ jclass thisClass)
    {
		print_event_mchai_object_profilingAll();
    }

NATEXPORT jlong NATCALL NATPROFILE_natGetMCHAITotalSize(_in_ NatEnv *env, _in_ jclass thisClass)
    {
        jlong    returnValue = {0};
        ULONG   total_size = 0;
        total_size = get_mchai_object_profiling_total_size();
        NAT_SET_LONG_VAL(returnValue, 0, total_size);

        return returnValue;
    }

