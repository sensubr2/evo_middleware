
#include <stdio.h>
#include <string.h>

#include "type.h"

#include "type.h"
#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "hditype.h"
#include "apitype.h"
#include "apiinit.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "device.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "appmgr.h"

#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "stream.h"

/* Netfront Engine header files */
#include "nfengine_intf.h"
#include "nfengine_inc.h"

/* Netfront Adaptation header files */
#include "netappdef.h"
#include "netfunctdec.h"
#include "netfrontmemory.h"
#include "nfavcomp.h"

#include "netfrontdebug.h"

#ifdef SLIM_CONFIG_USE_HBBTV

#ifdef NF_DEBUG
    #define NF_DBG(params)              NF_HBBTV_DBG(params)
#else
    #define NF_DBG(params)              /* NOP */
#endif /* NF_DEBUG */

static STATUS GetAudioDescription(_in_ ENGINE_AUDIO_DESC* audio_desc, _out_ TOIPFAVComponentProperty *property);
static STATUS GetComponentEncoding(_in_ AVCOMP_TYPE comp_type, _in_ LONG comp_index, 
    _out_ TOIPFAVComponentProperty *property);
static STATUS GetAudioChannels(_in_ ENGINE_AUDIO_DESC* audio_desc,  _out_ TOIPFAVComponentProperty *property);


slim_int OIPFVideoBroadcast_GetNumAVComponentsPeer(TOIPFContext in_ctx, 
    TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType)
{
    slim_int num_of_comp = 0;

    NF_ENTRY_DBG(("OIPFVideoBroadcast_GetNumAVComponentsPeer"));
    NF_PARAM_DBG(("OIPFVideoBroadcast_GetNumAVComponentsPeer: in_componentType[%d]",
        in_componentType));
    
    num_of_comp = (slim_int)NFAVCOMP_GetNumAVComponents(in_componentType);

    NF_DBG(("OIPFVideoBroadcast_GetNumAVComponentsPeer: num_of_comp[%d]", num_of_comp));

    NF_EXIT_DBG(("OIPFVideoBroadcast_GetNumAVComponentsPeer"));
    return num_of_comp;
}

slim_int OIPFVideoBroadcast_GetAVComponentIDByIndexPeer(TOIPFContext in_ctx, 
    TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, 
    slim_int in_index, OIPFString *out_avComponentID)
{
    slim_int oipf_result = SLIM_E_GENERIC;
    STATUS status = ERROR;
    UBYTE comp_id[AVCOMP_ID_MAX_LEN] = {0};

    NF_ENTRY_DBG(("OIPFVideoBroadcast_GetAVComponentIDByIndexPeer"));
    NF_PARAM_DBG(("OIPFVideoBroadcast_GetAVComponentIDByIndexPeer: in_componentType[%d] "
        "in_index[%d]", in_componentType, in_index));

    status = NFAVCOMP_GetComponentID(in_componentType, in_index, comp_id, AVCOMP_ID_MAX_LEN);
    if (status == OK)
    {
        *out_avComponentID = OIPF_AllocateString(comp_id, slim_strlen(comp_id));
        oipf_result = SLIM_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("OIPFVideoBroadcast_GetAVComponentIDByIndexPeer: status[0x%x]", status));
    }

    NF_EXIT_DBG(("OIPFVideoBroadcast_GetAVComponentIDByIndexPeer"));
    return oipf_result;
}

slim_int OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(TOIPFContext in_ctx, 
    TOIPFInstanceID *in_instance, slim_char *in_AVComponentID, TOIPFAVComponentProperty *inout_property)
{
    slim_int oipf_result = SLIM_E_GENERIC;
    LONG comp_index = -1;
    AVCOMP_TYPE comp_type = OIPF_COMPONENT_TYPE_VIDEO;
    STATUS status = ERROR;
    UBYTE lang[AVCOMP_ID_MAX_LEN] = {0};
    ENGINE_AUDIO_DESC audio_desc = {0};
    AVCOMP_VIDEO_INFO video_info = {0};

    NF_ENTRY_DBG(("OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer"));
    NF_PARAM_DBG(("OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer: "
        "in_AVComponentID[%s] inout_property->fPropertyType[%d]", 
        in_AVComponentID, inout_property->fPropertyType));

    status = NFAVCOMP_ParseComponentId(in_AVComponentID, &comp_type, &comp_index);
    if ((status == OK) && (comp_index >= 0))
    {
        switch (inout_property->fPropertyType)
        {
            case AVCOMPONENT_PROPERTY_TYPE:
                inout_property->fPropertyValue.fType = comp_type;  
                oipf_result = SLIM_E_OK;
                break;

            case AVCOMPONENT_PROPERTY_AUDIOCHANNELS:
                /* NOTE: This information is present in the the compoenent_descriptor 
                   which is part of SDT or EIT, but SPTS files may not have 
                   this, this information has to be give as default value */
                if (comp_type == OIPF_COMPONENT_TYPE_AUDIO)
                {
                    status = NFAVCOMP_GetAudioInfo(comp_index, &audio_desc);
                    if (status == OK)
                    {
                        GetAudioChannels(&audio_desc, inout_property);
                    }
                }
                else
                {
                    NF_ERROR_DBG(("OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer"
                        "AVCOMPONENT_PROPERTY_AUDIODESCRIPTION not supported for "
                        "component id [%s]", in_AVComponentID));
                    status = ERROR;
                }
                break;
            
            case AVCOMPONENT_PROPERTY_ENCODING:
                status = GetComponentEncoding(comp_type, comp_index, inout_property);
                break;
            
            case AVCOMPONENT_PROPERTY_ENCRYPTED:
                /* TODO: This is not supported */
                status = ERROR;
                NF_ERROR_DBG(("OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer: "
                    "AVCOMPONENT_PROPERTY_ENCRYPTED - Not Supported"));
                break;
            
            case AVCOMPONENT_PROPERTY_ASPECTRATIO:
                if (comp_type == OIPF_COMPONENT_TYPE_VIDEO)
                {
                    status = NFAVCOMP_GetVideoInfo(comp_index, &video_info);
                    if (status == OK)
                    {
                        NF_DBG(("OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer: "
                            "AspectRatio[%d]", video_info.aspect_ratio));
                        if (video_info.aspect_ratio == AR16_9)
                        {
                            inout_property->fPropertyValue.fAspectRatio = (slim_double)16 / 9;
                        }
                        else
                        {
                            inout_property->fPropertyValue.fAspectRatio = (slim_double)4 / 3;
                        }
                    }
                }
                else
                {
                    NF_ERROR_DBG(("OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer"
                        "AVCOMPONENT_PROPERTY_ASPECTRATIO not supported for "
                        "component id [%s]", in_AVComponentID));
                    status = ERROR;
                }
                break;

            case AVCOMPONENT_PROPERTY_AUDIODESCRIPTION:
                /* NOTE: This information is present in the the compoenent_descriptor 
                   which is part of SDT or EIT, but SPTS files may not have 
                   this, this information has to be give as default value */
                if (comp_type == OIPF_COMPONENT_TYPE_AUDIO)
                {
                    status = NFAVCOMP_GetAudioInfo(comp_index, &audio_desc);
                    if (status == OK)
                    {
                        GetAudioDescription(&audio_desc, inout_property);
                    }
                }
                else
                {
                    NF_ERROR_DBG(("OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer"
                        "AVCOMPONENT_PROPERTY_AUDIODESCRIPTION not supported for "
                        "component id [%s]", in_AVComponentID));
                    status = ERROR;
                }
                break;

            case AVCOMPONENT_PROPERTY_HEARINGIMPAIRED:
                /* NOTE: This information is present in the the compoenent_descriptor 
                   which is part of SDT or EIT, but SPTS files may not have 
                   this, this information has to be give as default value */
                if (comp_type == OIPF_COMPONENT_TYPE_SUBTITLE)
                {
                    NF_ERROR_DBG(("OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer: "
                        "AVCOMPONENT_PROPERTY_HEARINGIMPAIRED - Not Supported"));
                    inout_property->fPropertyValue.fHearingImpaired = slim_false;
                }
                else
                {
                    NF_ERROR_DBG(("OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer"
                        "AVCOMPONENT_PROPERTY_HEARINGIMPAIRED not supported for "
                        "component id [%s]", in_AVComponentID));
                    status = ERROR;
                }
                break;

            case AVCOMPONENT_PROPERTY_LANGUAGE:
                status = NFAVCOMP_GetComponentLanguage(comp_type, comp_index, lang);
                if (status == OK)
                {
                    NF_DBG(("OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer: Lang[%s]", lang));
                    inout_property->fPropertyValue.fLanguage = OIPF_AllocateString(lang, slim_strlen(lang));
                }
                break;
            
            default:
                NF_ERROR_DBG(("AVCOMP_GetComponentDesc: inout_property->fPropertyType[%d] "
                    "is not supported", inout_property->fPropertyType));
                break;
        }
    }

    if (status == OK)
    {
        oipf_result = SLIM_E_OK;
    }

    NF_EXIT_DBG(("OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer"));
    return oipf_result;
}

slim_int OIPFVideoBroadcast_GetNumActiveAVComponentsPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType)
{
    /* simulate, that we have AVCOMPONENT_MAX-1 AVComponent are active */
    NF_ERROR_DBG(("OIPFVideoBroadcast_GetActiveAVComponentIDByIndexPeer: Not Implemented"));
    return 0;
}

slim_int OIPFVideoBroadcast_GetActiveAVComponentIDByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString *out_avComponentID)
{
    *out_avComponentID = slim_nil ;
    NF_ERROR_DBG(("OIPFVideoBroadcast_GetActiveAVComponentIDByIndexPeer: Not Implemented"));
    return SLIM_E_GENERIC;
}

slim_int OIPFVideoBroadcast_SelectComponentPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID)
{
    STATUS status = ERROR;
    slim_int oipf_result = SLIM_E_GENERIC;

    NF_ENTRY_DBG(("OIPFVideoBroadcast_SelectComponentPeer"));
    NF_PARAM_DBG(("OIPFVideoBroadcast_SelectComponentPeer:  in_componentID[%s]",
        in_componentID));

    if ((slim_nil != in_instance) && (slim_nil != in_componentID) && (NULL != in_instance->fUserData))
    {
         status = NFAVCOMP_SelectComponent(in_componentID);

        if (status == OK)
        {
            oipf_result = SLIM_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFVideoBroadcast_SelectComponentPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFVideoBroadcast_SelectComponentPeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFVideoBroadcast_SelectComponentPeer"));
    return(oipf_result);
 }

slim_int OIPFVideoBroadcast_UnselectComponentPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID)
{
    STATUS status = ERROR;
    slim_int oipf_result = SLIM_E_GENERIC;

    NF_ENTRY_DBG(("OIPFVideoBroadcast_SelectComponentPeer"));
    NF_PARAM_DBG(("OIPFVideoBroadcast_SelectComponentPeer:  in_componentID[%s]",
        in_componentID));

    if ((slim_nil != in_instance) && (slim_nil != in_componentID) && (NULL != in_instance->fUserData))
    {
         status = NFAVCOMP_UnselectComponent(in_componentID);

        if (status == OK)
        {
            oipf_result = SLIM_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFVideoBroadcast_SelectComponentPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFVideoBroadcast_SelectComponentPeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFVideoBroadcast_SelectComponentPeer"));
    return(oipf_result);
}

static STATUS GetAudioChannels(_in_ ENGINE_AUDIO_DESC* audio_desc,  _out_ TOIPFAVComponentProperty *property)
{
    NF_DBG(("GetAudioChannels: Audio COntent Type[%d]", audio_desc->content_type));

    /* NOTE: This information is present in the the compoenent_descriptor 
       which is part of SDT or EIT, but SPTS files may not have 
       this, this information has to be give as default value */

    if ((AUDIO_COMPONENT_CONTENT_TYPE_DUAL_MONO == audio_desc->content_type) ||
       (AUDIO_COMPONENT_CONTENT_TYPE_SINGLE_MONO == audio_desc->content_type))
    {
        property->fPropertyValue.fAudioChannels = 1;
    }
    else
    {
        property->fPropertyValue.fAudioChannels = 2;
    }
    return OK;
}

static STATUS GetComponentEncoding(_in_ AVCOMP_TYPE comp_type, _in_ LONG comp_index, 
    _out_ TOIPFAVComponentProperty *property)
{
    STATUS status = ERROR;
    ENGINE_AUDIO_DESC audio_desc;
    AVCOMP_VIDEO_INFO video_info;
    UBYTE encoding[NF_AVCOMP_ENCODING_STR_LEN] = {0}; 

    if (comp_type == OIPF_COMPONENT_TYPE_AUDIO)
    {
        status = NFAVCOMP_GetAudioInfo(comp_index, &audio_desc);
        if (status == OK)
        {
            status = NFAVCOMP_GetAudioEncoding(audio_desc.type, (UBYTE *)&encoding);
            if(status == OK)
            {
                property->fPropertyValue.fEncoding = OIPF_AllocateString(
                    (slim_char*)encoding, slim_strlen((slim_char*)encoding));
            }
        }
    }
    else if (comp_type == OIPF_COMPONENT_TYPE_VIDEO)
    {
        status = NFAVCOMP_GetVideoInfo(comp_index, &video_info);
        if (status == OK)
        {
            status = NFAVCOMP_GetVideoEncoding(video_info.encoding, (UBYTE *)&encoding);
            if(OK == status)
            {
                property->fPropertyValue.fEncoding = OIPF_AllocateString(
                    (slim_char*)encoding, slim_strlen((slim_char*)encoding));
            }
        }
    }

    return status;
}

static STATUS GetAudioDescription(_in_ ENGINE_AUDIO_DESC* audio_desc, _out_ TOIPFAVComponentProperty *property)
{
    NF_DBG(("GetAudioDescription: Audio Description Type[%d]", audio_desc->content_type));
    if (AUDIO_COMPONENT_CONTENT_TYPE_VISUALLY_IMPAIRED == audio_desc->content_type)
    {
        property->fPropertyValue.fAudioDescription = TRUE;
    }
    else
    {
        property->fPropertyValue.fAudioDescription = FALSE;
    }

    return OK;
}


#endif /*SLIM_CONFIG_USE_HBBTV*/
