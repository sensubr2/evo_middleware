

/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Plugin - Service selection
*  File Name           :  nfp_utility.c
*  Author              :  sheetanshuB
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "device.h"

#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"

/* NetFront Engine specific headers */
#include "nfengine_intf.h"
#include "nfengine_inc.h"

/* XTV specific headers */
#include "xtv1_037.h"


/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "hditype.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"

#include "hditype.h"
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "device.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidld.h"
#include "apicontext.h"
#include "appmgr.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appevent.h"
#include "appbase.h"
#include "states.h"
#include "storage.h"
#include "system.h"
#include "dvbsim.h"
#include "stream.h"

#include "appams.h"

/* NetFront Adaptation layer specific headers */
#include "netappdef.h"
#include "nfplugin.h"

#include "netfunctdec.h"
#include "netfrontmemory.h"
#include "nfavcomp.h"
#include "nfp_utility.h"

#include "netfrontdebug.h"


#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif


/*********************************static declarations******************************************/

static slim_bool CheckPluginType(TNDCObjectInfo *in_obj);

static slim_bool CheckStreamState();

/***********************************************************************************************/



/*****************************************************************************
* Function Name :   NFUtility_GetComponents
* Description   :   Method for getting list of available Audio/Video/Subtitle components
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
slim_int NFUtility_GetComponents(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    STATUS           status      = ERROR;
    slim_int         ret_status  = SLIM_E_OK;
    LONG             num_of_comp = -1;
    AVCOMP_TYPE      comp_type   = AVCOMP_TYPE_VIDEO;
    UBYTE            *data_buf   = NULL;

    NF_ENTRY_DBG(("NFUtility_GetComponents"));

    if ((COMP_NUMBER_OF_ARG_ONE == in_argc) && (NULL != in_argv[0]))
    {
        if (slim_true == CheckPluginType(in_obj))
        {
            comp_type = (AVCOMP_TYPE)(slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil));

            if ((comp_type >= AVCOMP_TYPE_VIDEO) && (comp_type <= AVCOMP_TYPE_SUBTITLE))
            {
                num_of_comp = NFAVCOMP_GetNumAVComponents(comp_type);

                if (num_of_comp > 0)
                {
                    data_buf = NetfrontMemory_Malloc((slim_int)(JSON_STR_LEN_FOR_ONE_COMP * num_of_comp));

                    if (NULL != data_buf)
                    {
                        memset(data_buf, 0x00, JSON_STR_LEN_FOR_ONE_COMP * num_of_comp);

                        status = NFAVCOMP_GetCompsPropsAndCreateJsonString(comp_type, num_of_comp, data_buf);

                        if(OK != status)
                        {
                            NF_ERROR_DBG(("NFUtility_GetComponents: Error in creating JSON String status[%d]", status));
                        }
                    }
                    else
                    {
                        ret_status = SLIM_E_NOMEM;
                        NF_ERROR_DBG (("NFUtility_GetComponents: data_buf is null, error in malloc"));
                    }
                }
                else
                {
                    NF_ERROR_DBG(("NFUtility_GetComponents: Component number less than one"));
                }
                if (OK == status)
                {
                    out_result->uEval.fType = SLIM_NDC_VALUE_TYPE_EVAL;
                    out_result->uEval.fEval = String_NewCS(SLIM_T(data_buf));
                }
                else
                {
                    out_result->uEval.fType = SLIM_NDC_VALUE_TYPE_EVAL;
                    out_result->uEval.fEval = String_NewCS(SLIM_T("[]"));
                }
            }
            else
            {
                NF_ERROR_DBG(("NFUtility_GetComponents: Invalid comp_type[%d]", comp_type));
                out_result->uNull.fType = SLIM_NDC_VALUE_TYPE_NULL;
            }
        }
        else
        {
            NF_ERROR_DBG(("NFUtility_GetComponents: Not in proper state"));
            out_result->uNull.fType = SLIM_NDC_VALUE_TYPE_NULL;
        }
    }
    else
    {
        NF_ERROR_DBG(("NFUtility_GetComponents: Invalid argument"));
        ret_status = SLIM_E_GENERIC;
    }
    if (NULL != data_buf)
    {
        NetfrontMemory_Free(data_buf);
        data_buf = NULL;
    }
    NF_EXIT_DBG(("NFUtility_GetComponents"));
    return ret_status;
}

/*****************************************************************************
* Function Name :   NFUtility_GetCurrentActiveComponents
* Description   :   Method for getting currently selected/active Audio/Video/Subtitle component
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
slim_int NFUtility_GetCurrentActiveComponents(NPP instance,
    TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc,
    slim_char **in_argv, TNDCValue *out_result)
{
    STATUS      status      = ERROR;
    USHORT      comp_index  = 0;
    LONG        num_of_comp = -1;
    AVCOMP_TYPE comp_type   = AVCOMP_TYPE_VIDEO;
    UBYTE       *data_buf   = NULL;

    NF_ENTRY_DBG(("NFUtility_GetCurrentActiveComponents"));

    if ((COMP_NUMBER_OF_ARG_ONE == in_argc) && (NULL != in_argv[0]))
    {
        if (slim_true == CheckPluginType(in_obj))
        {
            comp_type = (AVCOMP_TYPE)(slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil));

            if ((comp_type >= AVCOMP_TYPE_VIDEO) && (comp_type <= AVCOMP_TYPE_SUBTITLE))
            {
                num_of_comp = NFAVCOMP_GetNumAVActiveComponents(comp_type, &comp_index);
                if (num_of_comp > 0)
                {
                    data_buf = NetfrontMemory_Malloc((slim_int)(JSON_STR_LEN_FOR_ONE_COMP * num_of_comp));
                    if (NULL != data_buf)
                    {
                        memset(data_buf, 0x00, JSON_STR_LEN_FOR_ONE_COMP * num_of_comp);
                        status = NFAVCOMP_GetCurrentActiveCompsPropsAndCreateJsonString(comp_type, num_of_comp, comp_index, data_buf);
                        if (OK == status)
                        {
                            out_result->uEval.fType = SLIM_NDC_VALUE_TYPE_EVAL;
                            out_result->uEval.fEval = String_NewCS(SLIM_T(data_buf));
                        }
                        NetfrontMemory_Free(data_buf);
                        data_buf = NULL;
                    }
                    else
                    {
                        NF_ERROR_DBG(("NFUtility_GetCurrentActiveComponents: data_buf is null, error in malloc"));
                    }
                }
                if (OK != status)
                {
                    NF_ERROR_DBG(("NFUtility_GetCurrentActiveComponents: Component number less than one"));
                    out_result->uEval.fType = SLIM_NDC_VALUE_TYPE_EVAL;
                    out_result->uEval.fEval = String_NewCS((slim_char *)SLIM_C("[]"));
                }
            }
            else
            {
                NF_ERROR_DBG(("NFUtility_GetCurrentActiveComponents: Invalid comp_type[%d]", comp_type));
                out_result->uNull.fType = SLIM_NDC_VALUE_TYPE_NULL;
            }
        }
        else
        {
            NF_ERROR_DBG(("NFUtility_GetCurrentActiveComponents: Not in proper state"));
            out_result->uNull.fType = SLIM_NDC_VALUE_TYPE_NULL;
        }
    }
    else
    {
        NF_ERROR_DBG(("NFUtility_GetCurrentActiveComponents: Invalid argument"));
        out_result->uNull.fType = SLIM_NDC_VALUE_TYPE_NULL;
    }
    NF_EXIT_DBG(("NFUtility_GetCurrentActiveComponents"));
    return SLIM_E_OK;
}

/*****************************************************************************
* Function Name :   NFUtility_SelectComponent
* Description   :   Method for selecting a Audio/Video/Subtitle component
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
slim_int NFUtility_SelectComponent(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    STATUS      status      = ERROR;
    slim_int    ret_status  = SLIM_E_OK;

    NF_ENTRY_DBG(("NFUtility_SelectComponent"));

    if ((COMP_NUMBER_OF_ARG_ONE == in_argc) && (NULL != in_argv[0]))
    {
        if (slim_true == CheckPluginType(in_obj))
        {
            status = NFAVCOMP_SelectComponent((UBYTE*)in_argv[0]);
        }
        else
        {
            status = ERROR;
            NF_ERROR_DBG(("NFUtility_SelectComponent: Not in play state"));
        }
    }
    else
    {
        status = ERROR;
        NF_ERROR_DBG(("NFUtility_SelectComponent: Invalid argument"));
    }
    if (OK == status)
    {
        out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_result->uBool.fBool = slim_true;
        NF_DBG(("NFUtility_SelectComponent: Success in selecting component"));
    }
    else
    {
        out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_result->uBool.fBool = slim_false;
        NF_ERROR_DBG(("NFUtility_SelectComponent: Failure in selecting component status[%d]", status));
    }

    NF_EXIT_DBG(("NFUtility_SelectComponent"));
    return ret_status;
}

/*****************************************************************************
* Function Name :   NFUtility_UnselectComponent
* Description   :   Method for unselecting the selected Audio/Video/Subtitle component
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/

slim_int NFUtility_UnselectComponent(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    STATUS      status      = ERROR;
    slim_int    ret_status  = SLIM_E_OK;

    NF_ENTRY_DBG(("NFUtility_UnselectComponent"));

    if ((COMP_NUMBER_OF_ARG_ONE == in_argc) && (NULL != in_argv[0]))
    {
        if (slim_true == CheckPluginType(in_obj))
        {
            status = NFAVCOMP_UnselectComponent((UBYTE*)in_argv[0]);
        }
        else
        {
            status = ERROR;
            NF_ERROR_DBG(("NFUtility_UnselectComponent: Not in play state"));
        }
    }
    else
    {
        status = ERROR;
        NF_ERROR_DBG(("NFUtility_UnselectComponent: Invalid arguments"));
    }
    if (OK == status)
    {
        out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_result->uBool.fBool = slim_true;
        NF_DBG(("NFUtility_UnselectComponent: Success in unselecting component"));
    }
    else
    {
        out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_result->uBool.fBool = slim_false;
        NF_ERROR_DBG(("NFUtility_UnselectComponent: Failure in unselecting component status[%d]", status));
    }

    NF_EXIT_DBG(("NFUtility_UnselectComponent"));
    return ret_status;
}

/* Utility Functions */
static slim_bool CheckStreamState()
{
    slim_bool   ret_value         = slim_false;
    XSTATUS     xstatus           = XSTATUS_ERROR;
    XCONNECTION xconn             = XCONNECTION_INVALID;
    STREAM_TYPE stream_type       = STREAM_TYPE_NONE;

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);

    if (XSTATUS_OK == xstatus)
    {
        if ((stream_type == STREAM_TYPE_LIVE) || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)
            || (stream_type == STREAM_TYPE_REVIEWBUFFER))
        {
             NF_DBG(("CheckStreamState: State is Live/ReviewBuffer"));
             ret_value = slim_true;
        }
    }

    return ret_value;
}

static slim_bool CheckPluginType(TNDCObjectInfo *in_obj)
{
    slim_bool ret_value = slim_false;

    if (NULL != in_obj)
    {
        if((slim_int)in_obj->fUserData == NF_PLUGIN_PLAYER)
        {
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
            if(slim_true == NFPlayer_IsPlaying())
            {
                ret_value = slim_true;
                NF_DBG(("CheckPluginType: State is Live/ReviewBuffer"));
            }
#endif
        }
        else if((slim_int)in_obj->fUserData == NF_PLUGIN_SERVICE_SELECTION)
        {
            if(slim_true == CheckStreamState())
            {
                ret_value = slim_true;
                NF_DBG(("CheckPluginType: State is Live/ReviewBuffer"));
            }
        }
        else
        {
            NF_ERROR_DBG(("CheckPluginType: Invalid plugin Type"));
        }
    }

    return ret_value;
}

