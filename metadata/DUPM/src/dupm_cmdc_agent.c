/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : UPM(User Profile Manager)
*  File Name         : dupm_cmdc_agent.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiprov.h"
#include "xtvtypes.h"
#include "device.h"
#include "apisvm.h"
#include "content_util.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "memman.h"
#include "netutils.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig.h"
#include "systemutil_dlist.h"
#include "http_api_async.h"
#include "dupm_api.h"
#include "dupm_task.h"
#include "dupm_int.h"
#include "dupm_cmdc_agent.h"
/*For debug*/
#include "coredbg.h"
#include "apixdbg.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/


#define DUPM_CMDC_CLIENT_NAME               "DUPM"
#define CARD_ID_MAX_LEN                     (20)
#define NUM_CMDC_FILTER_FOR_USER_RATING     (5)
#define NUM_CMDC_FILTER_FOR_USER_RATING_POST    (7)
#define MAX_PROFILE_ID_LENGTH               (15)
#define DUPM_CMDC_CFG_SECTION               "DUPM_CMDC_CONFIG"
#define DUPM_CMDC_CFG_USER_RATING_ALIAS_ID  "DUPM_UR_ALIAS_ID"
#define DUPM_CMDC_CFG_UR_MAX_ALIAS_ID_LEN   (31)
#define REQUIRED_FILTERS_FOR_USER_RATING    (DUPM_CMDC_CONTENT_IDENTIFIER_FILTER|DUPM_CMDC_PANEL_ID_FILTER|DUPM_CMDC_PROFILE_ID_FILTER)


/*CMDC filters required for Setting User Rating*/
#define DUPM_CMDC_PROFILE_ID_FILTER             (0x01)
#define DUPM_CMDC_PANEL_ID_FILTER               (0x02)
#define DUPM_CMDC_CONTENT_IDENTIFIER_FILTER     (0x04)

typedef enum
{
    DUPM_CMDC_INIT_LEVEL_NONE,
    DUPM_CMDC_INIT_LEVEL_PB_INIT,
    DUPM_CMDC_INIT_LEVEL_DONE,
}DUPM_CMDC_INIT_LEVEL;

static CMDC_API_Client_Handle f_dupm_cmdc_client_hdl;
static DUPM_CMDC_INIT_LEVEL f_dupm_cmdc_init_level;
static BOOLEAN f_dupm_cmdc_client_info_set = FALSE;
static DUPM_API_CA_CARD_STAT g_smard_card_stat = DUPM_API_CA_CARD_STAT_UNDEF;
static SYSTEM_STATUS DUPM_SetClientInfo(uint32_t card_id,uint8_t *household_id);

static DUPM_API_CA_CARD_STAT DUPM_GetSmartCardStatus( void );
static void DUPM_SetSmartCardStatus( DUPM_API_CA_CARD_STAT card_stat );

extern SYSTEMUTIL_DLIST_List_t f_dupm_request_list;

/*******************************************************************************
 *  Function Name : DUPM_InitCMDC
 *  Description   : Initialises CMDC for communicating to CMDC server
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK => Success else SYSTEM_STATUS_NOT_OK
 ******************************************************************************/
SYSTEM_STATUS DUPM_InitCMDC()
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    DUPM_CMDC_INIT_LEVEL *init_level = &f_dupm_cmdc_init_level;

    DUPM_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"DUPM_InitCMDC","Initializing CMDC"));

    do
    {
        sys_status = CMDC_API_PB_Init();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,*init_level,DUPM_CMDC_INIT_LEVEL_PB_INIT);

        sys_status = CMDC_API_Register_Client(DUPM_CMDC_CLIENT_NAME,&f_dupm_cmdc_client_hdl);
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,*init_level,DUPM_CMDC_INIT_LEVEL_DONE);

    }while(FALSE);

    if(!SYSTEM_STATUS_IS_OK(sys_status))
    {
        switch(*init_level)
        {
            case DUPM_CMDC_INIT_LEVEL_PB_INIT:
                CMDC_API_PB_Terminate();
                /*lint -fallthrough*/
            default:
                break;
        }
    }

    DUPM_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"DUPM_InitCMDC","init level: %d",*init_level));

    return sys_status;
}

/*******************************************************************************
 *  Function Name : DUPM_SetClientInfo
 *  Description   : Set the client info CMDC client to once the provisioning info
 *                  is received
 *
 *  Parameters    : [in] card_id => smart card id
 *                  [in] household_id => Household id
 *  Changes       :
 *  Returns       : OK => Success else SYSTEM_STATUS_NOT_OK
 ******************************************************************************/
static SYSTEM_STATUS DUPM_SetClientInfo(uint32_t card_id,uint8_t *household_id)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMSTRING_Handle card_id_handle = NULL;
    SYSTEMSTRING_Handle household_id_handle = NULL;
    uint8_t card_id_buff[CARD_ID_MAX_LEN];
    SYSTEMLANG_ISO639 language;

    SYSTEMLANG_MapIso639((const uint8_t *)"eng",&language);
    snprintf((char *)card_id_buff,CARD_ID_MAX_LEN,"%u",card_id);

    /*Create system string handle for CARD ID*/
    status = SYSTEMSTRING_Create(card_id_buff,strlen((char *)card_id_buff),
                                        SYSTEMSTRING_ENCODING_UTF8,language,
                                        false,&card_id_handle);

    status |= SYSTEMSTRING_Create(household_id,strlen((char *)household_id),
                                        SYSTEMSTRING_ENCODING_UTF8,language,
                                        false,&household_id_handle);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = CMDC_API_PB_SetClientInfo(card_id_handle,household_id_handle);
        if(SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"DUPM_SetClientInfo","CMDC Client info set=> %u,%s",
                                                                           card_id,household_id));
            f_dupm_cmdc_client_info_set = TRUE;
        }
    }

    /*CMDC copies the CARD id and the household id. So destroy the handled used for them*/
    if(card_id_handle != NULL)
    {
        SYSTEMSTRING_Destroy(card_id_handle);
    }
    if(household_id_handle != NULL)
    {
        SYSTEMSTRING_Destroy(household_id_handle);
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MapCUContentTypeToCMDCSource
 *  Description   : Map content utility content type to CMDC source type
 *
 *  Parameters    : [in] content_type => Content utility content type
 *  Changes       :
 *  Returns       : Returns the CMDC source type
 ******************************************************************************/
static uint32_t MapCUContentTypeToCMDCSource(CU_CONTENT_TYPE content_type)
{
    uint32_t cmdc_source;
    switch(content_type)
    {
        case CU_CONTENT_TYPE_PVR:
            cmdc_source = CMDC_API_PB_CONTENT_SOURCE_PVR;
            break;
        case CU_CONTENT_TYPE_VOD:
            cmdc_source = CMDC_API_PB_CONTENT_SOURCE_VOD;
            break;
        case CU_CONTENT_TYPE_LINEAR:
            cmdc_source = CMDC_API_PB_CONTENT_SOURCE_LTV;
            break;
        case CU_CONTENT_TYPE_GROUP:
            cmdc_source = CMDC_API_PB_CONTENT_SOURCE_GROUP;
            break;
        case CU_CONTENT_TYPE_DLNA:
            cmdc_source = CMDC_API_PB_CONTENT_SOURCE_HN;
            break;
        default:
            cmdc_source = CMDC_API_PB_CONTENT_SOURCE_UNDEF;
            break;
    }

    return cmdc_source;
}


/*******************************************************************************
 *  Function Name : DUPM_CreateSysLocFromStr
 *  Description   : Creates a system locator from a passed string
 *
 *  Parameters    : [in] property_id => System locator property id
 *                  [in] loc_type => System locator type
 *                  [in] protocol_type => System locator protocol type
 *                  [in] prop_str => Input String
 *                  [out] p_sys_handle => System locator handle
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_OK => Success else SYSTEM_STATUS_NOT_OK
 ******************************************************************************/
static SYSTEM_STATUS DUPM_CreateSysLocFromStr(SYSTEMLOCATOR_Propid property_id,
                                              SYSTEMLOCATOR_Type loc_type,
                                              SYSTEMLOCATOR_Protocol protocol_type,
                                              uint8_t *prop_str,
                                              SYSTEMLOCATOR_Handle *p_sys_handle)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle sys_loc_hdl = SYSTEMLOCATOR_NULL_HANDLE;

    status = SYSTEMLOCATOR_CreateEmpty(protocol_type,loc_type,&sys_loc_hdl);
    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = SYSTEMLOCATOR_SetStringProperty(sys_loc_hdl,property_id,prop_str);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            (void)SYSTEMLOCATOR_Delete(sys_loc_hdl);
        }
        else
        {
            *p_sys_handle = sys_loc_hdl;
            status = SYSTEM_STATUS_OK;
        }
    }
    return status;
}


/*******************************************************************************
 *  Function Name : FillCMDCFilterParams
 *  Description   : Generic function to fill CMDC filters
 *                  NOTE: This function currently accepts only one value per property
 *
 *  Parameters    : [out] filter => Filter to fill
 *                  [in] param_id => CMDC parameter id
 *                  [in] num_params => Number of values for the property.
 *                  [in] params => Values for the property
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void FillCMDCFilterParams(CMDC_API_Filter_Info_t *filter,CMDC_API_Filter_Params_t param_id,
                                                                uint32_t num_params,void *params)
{
    STATUS status = OK;
    switch(param_id)
    {
        case CMDC_API_FILTER_I_CONTENT_RATING:
        case CMDC_API_FILTER_I_STAR_RATING:
        case CMDC_API_FILTER_I_PANEL:
        case CMDC_API_FILTER_I_SOURCE:
            filter->value.int_value = (uint32_t *)params;
            break;
        case CMDC_API_FILTER_S_CLIENT_ID:
        case CMDC_API_FILTER_S_PROFILE_ID:
            filter->value.str_handle = (SYSTEMSTRING_Handle *)params;
            break;
        case CMDC_API_FILTER_SYSLOC_CONTENT_ID:
        case CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID:
            filter->value.sysloc_handle = (SYSTEMLOCATOR_Handle *)params;
            break;
        case CMDC_API_FILTER_B_LIKE_OR_DISLIKE_CONTENT:
            filter->value.bool_value = ( CMDC_API_Boolean_Type_t *)params;
            break;
        default:
            status = NOT_OK;
            break;
    }

    if(status == OK)
    {
        filter->filter_param_id = param_id;
        filter->num_of_values = num_params;
    }
}

/*******************************************************************************
 *  Function Name : CreateCMDCProfileIDFilter
 *  Description   : Create CMDC Proflie filter
 *
 *  Parameters    : [in] profile_id_value => Value for the property
 *                  [out] filter => Filter to fill
 *                  [out] string_handle => Handle for CMDC profile ID string
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS CreateCMDCProfileIDFilter(uint32_t profile_id_value,CMDC_API_Filter_Info_t *filter,SYSTEMSTRING_Handle *string_handle)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status;
    uint8_t profile_id[MAX_PROFILE_ID_LENGTH];
    SYSTEMLANG_ISO639 default_lang = SYSTEMLANG_TO_NUMBER('e','n','g');

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CreateCMDCProfileIDFilter","Setting profile id filter. Value: %u",profile_id_value));

    snprintf((char *)profile_id,MAX_PROFILE_ID_LENGTH,"%u",profile_id_value);

    sys_status = SYSTEMSTRING_Create(profile_id,strlen((char *)profile_id),
                                     SYSTEMSTRING_ENCODING_UTF8,
                                     default_lang,
                                     true,string_handle);
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        FillCMDCFilterParams(filter,CMDC_API_FILTER_S_PROFILE_ID,1,string_handle);
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : CreateCMDCSourceIDFilter
 *  Description   : Create CMDC Source ID filter
 *
 *  Parameters    : [in] content_identifier => Content identifier
 *                  [out] filter => Filter to fill
 *                  [out] cmdc_content_source => CMDC content source
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS CreateCMDCSourceIDFilter(uint8_t *content_identifier,CMDC_API_Filter_Info_t *filter,uint32_t *cmdc_content_source)
{
    STATUS status = NOT_OK;
    CU_CONTENT_TYPE content_type;

    status = CU_GetContentType(content_identifier,&content_type);
    if(status == OK)
    {
        *cmdc_content_source = MapCUContentTypeToCMDCSource(content_type);

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CreateCMDCSourceIDFilter","Setting source filter. Value: %d",
                                                                                  cmdc_content_source));

        FillCMDCFilterParams(filter,CMDC_API_FILTER_I_SOURCE,1,cmdc_content_source);
    }
    return status;
}

/*******************************************************************************
 *  Function Name : CreateCMDCContentIDFilter
 *  Description   : Create CMDC Content ID filter
 *
 *  Parameters    : [in] content_identifier => Content identifier
 *                  [out] filter => Filter to fill
 *                  [out] content_id_handle => content id handle
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS CreateCMDCContentIDFilter(uint8_t *content_identifier,CMDC_API_Filter_Info_t *filter,
                                                                    SYSTEMLOCATOR_Handle *content_id_handle)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status;
    uint8_t *content_id_buffer = NULL;

    content_id_buffer = (uint8_t *)DUPMC_MALLOC(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    if(content_id_buffer)
    {
        status = CU_GetContentReference(content_identifier,CU_GET_REF_TYPE_CONTENT_ID,
                               content_id_buffer,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if(status == OK)
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CreateCMDCContentIDFilter","Setting content_filter filter. Value: %s",
                                                                                   content_id_buffer));
            sys_status = DUPM_CreateSysLocFromStr(SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                  SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                                  SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                  content_id_buffer,
                                                  content_id_handle);
            if(sys_status == SYSTEM_STATUS_OK)
            {
                FillCMDCFilterParams(filter,CMDC_API_FILTER_SYSLOC_CONTENT_ID,1,content_id_handle);
            }
            else
            {
                status = NOT_OK;
            }
        }
        DUPMC_FREE(content_id_buffer);
    }
    return status;
}

/*******************************************************************************
 *  Function Name : CreateCMDCContentInstIDFilter
 *  Description   : Create CMDC Content Inst ID filter
 *
 *  Parameters    : [in] content_identifier => Content identifier
 *                  [out] filter => Filter to fill
 *                  [out] content_id_handle => content id handle
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS CreateCMDCContentInstIDFilter(uint8_t *content_identifier,CMDC_API_Filter_Info_t *filter,
                                                                    SYSTEMLOCATOR_Handle *content_id_handle)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status;
    uint8_t *content_inst_id_buffer = NULL;

    content_inst_id_buffer = (uint8_t *)DUPMC_MALLOC(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    if(content_inst_id_buffer)
    {
        /* Creating the list of handles for content instance id */
        memset(content_inst_id_buffer, 0x0U, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        status = CU_GetContentReference(content_identifier,CU_GET_REF_TYPE_CONTENT_INST_ID,
                                                          content_inst_id_buffer,
                                                          MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if(status == OK)
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CreateCMDCContentIDFilter","Setting content_filter filter. Value: %s",
                                                                                   content_inst_id_buffer));
            sys_status = DUPM_CreateSysLocFromStr(SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                           SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                                           SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                           content_inst_id_buffer,
                                                           content_id_handle);

            FillCMDCFilterParams(filter,CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,1,content_id_handle);
        }
        DUPMC_FREE(content_inst_id_buffer);
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : SetCMDCUserRatingCommParams
 *  Description   : Sets the communication parameter for Secure Gateway required to set the
 *                  User rating
 *
 *  Parameters    : [in] cmdc_req_handle => CMDC request handle
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS SetCMDCUserRatingCommParams(CMDC_API_Request_Handle cmdc_req_handle)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status;
    CMDC_API_Comm_Options_t cmdc_comm_options;
    CMDC_API_Comm_Option_value_t option_value;
    SYSTEMSTRING_Handle string_handle = 0;
    SYSTEMCONFIG_HANDLE file_hdl;
    uint32_t alias_id_length = DUPM_CMDC_CFG_UR_MAX_ALIAS_ID_LEN - 1;
    char alias_id[DUPM_CMDC_CFG_UR_MAX_ALIAS_ID_LEN] = {0};
    SYSTEMLANG_ISO639 default_lang = SYSTEMLANG_TO_NUMBER('e','n','g');

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetCMDCUserRatingFilters","Setting CMDC_Comm Params"));

    sys_status = SYSTEMCONFIG_OpenFile(DUPM_CONFIG_FILE,&file_hdl);
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        sys_status = SYSTEMCONFIG_GetStringValue(file_hdl,DUPM_CMDC_CFG_SECTION,DUPM_CMDC_CFG_USER_RATING_ALIAS_ID,
                                                 &alias_id_length,alias_id);

        SYSTEMCONFIG_CloseFile(file_hdl);
    }

    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetCMDCUserRatingFilters","Alias ID: %s",alias_id));

        sys_status = SYSTEMSTRING_Create((const uint8_t*)alias_id,alias_id_length,SYSTEMSTRING_ENCODING_UTF8,
                                         default_lang,true,&string_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        cmdc_comm_options.option = CMDC_API_COMM_S_HTTP_REQ_HOST_HEADER;
        cmdc_comm_options.num_values = 1;
        option_value.string_value = string_handle;
        cmdc_comm_options.option_value = &option_value;

        sys_status = CMDC_API_Set_CommunicationParams(cmdc_req_handle,1,&cmdc_comm_options);
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            status = OK;
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetCMDCUserRatingFilters","CMDC_Comm Params set successfully"));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetCMDCUserRatingFilters","CMDC_Comm Params not set successfully"));
        }
        SYSTEMSTRING_Destroy(string_handle);
    }

    return status;
}


/*******************************************************************************
 *  Function Name : DUPM_SetCMDCUserRatingFilters
 *  Description   : Sets the filters required for setting User rating to CMDC
 *
 *  Parameters    : [in] cmdc_req_handle => CMDC request handle
 *                  [in] prop_data => user rating informtion passed by Application
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS DUPM_SetCMDCUserRatingFilters(CMDC_API_Request_Handle cmdc_req_handle,DUPM_API_USER_RATING_INFO *prop_data)
{
    SYSTEM_STATUS sys_status;
    STATUS status = NOT_OK;
    CMDC_API_Filter_Info_t filter[NUM_CMDC_FILTER_FOR_USER_RATING];
    DUPM_API_FILTER_CONFIG_PARAMS *dupm_filter_params = prop_data->filter_params;
    uint8_t filter_idx = 0;
    uint8_t rating_filter_idx = 0;
    CU_CONTENT_SOURCE content_source;
    SYSTEMLOCATOR_Handle content_id_handle = 0;
    UBYTE filters_received = 0;
    SYSTEMSTRING_Handle string_handle = NULL;
    uint32_t cmdc_content_source = 0;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetCMDCUserRatingFilters","Entry. Number of filter configs: %d",
                                                                               prop_data->number_of_config));
    /*Set the filter params*/
    /*Allocate the memory for filter params*/
    if((prop_data->number_of_config)&&\
        (DUPM_API_CA_CARD_STAT_CONFIGURED == DUPM_GetSmartCardStatus()))
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetCMDCUserRatingFilters","Setting filter for rating. Rating value: %d",
                                                                                   prop_data->rating_value));

        for(filter_idx = 0;filter_idx < prop_data->number_of_config;filter_idx++,dupm_filter_params++)
        {
            switch(dupm_filter_params->filter_type)
            {
                case DUPM_API_FILTER_TYPE_PROFILE_ID:
                    {
                        status = CreateCMDCProfileIDFilter(*(dupm_filter_params->config_info.value.p_uint_value),&filter[rating_filter_idx],
                                                           &string_handle);
                        if(status == OK)
                        {
                            rating_filter_idx++;
                            filters_received |= DUPM_CMDC_PROFILE_ID_FILTER;
                        }
                        break;
                    }
                case DUPM_API_FILTER_TYPE_PANEL_ID:
                    {
                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetCMDCUserRatingFilters","Setting panel id filter. Value: %u",
                                                                   *(dupm_filter_params->config_info.value.p_uint_value)));

                        FillCMDCFilterParams(&filter[rating_filter_idx],CMDC_API_FILTER_I_PANEL,
                                                                dupm_filter_params->config_info.num_of_values,
                                                                dupm_filter_params->config_info.value.p_uint_value);
                        rating_filter_idx++;
                        filters_received |= DUPM_CMDC_PANEL_ID_FILTER;
                        break;
                    }
                case DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER:
                    {
                        /*Get the source and for the system locator*/
                        CU_GetContentSource(dupm_filter_params->config_info.value.p_char_value,
                                            &content_source);
                        if(content_source == CU_CONTENT_SOURCE_CMDC)
                        {
                            status = CreateCMDCSourceIDFilter(dupm_filter_params->config_info.value.p_char_value,&filter[rating_filter_idx],
                                                              &cmdc_content_source);

                            rating_filter_idx++;

                            status |= CreateCMDCContentIDFilter(dupm_filter_params->config_info.value.p_char_value,&filter[rating_filter_idx],
                                                                &content_id_handle);
                            if(status == OK)
                            {
                                rating_filter_idx++;
                                filters_received |= DUPM_CMDC_CONTENT_IDENTIFIER_FILTER;
                            }
                        }
                    }
                    break;
                default:
                    break;
            }

            if(filters_received == REQUIRED_FILTERS_FOR_USER_RATING)
            {
                /*We have received all the required filters for setting user rating. So break*/
               break;
            }
        }

        status = NOT_OK;
        if(filters_received == REQUIRED_FILTERS_FOR_USER_RATING)
        {
            /*Set the filter param for rating*/
            FillCMDCFilterParams(&filter[rating_filter_idx],CMDC_API_FILTER_I_CONTENT_RATING,1,&(prop_data->rating_value));

            /*Set Filter Parameters*/
            sys_status = CMDC_API_Set_FilterParams(cmdc_req_handle,NUM_CMDC_FILTER_FOR_USER_RATING,filter);
            if(SYSTEM_STATUS_IS_OK(sys_status))
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetCMDCUserRatingFilters","CMDC filters set successfully"));
                status = SetCMDCUserRatingCommParams(cmdc_req_handle);
            }
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetCMDCUserRatingFilters","CMDC Filters not set. filters_received: %X",
                                                        filters_received));
        }

        if(string_handle != NULL)
        {
            SYSTEMSTRING_Destroy(string_handle);
        }

        if(content_id_handle != 0)
        {
            SYSTEMLOCATOR_Delete(content_id_handle);
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : SetCMDCUserRatingPostFilters
 *  Description   : Sets the filters required for setting User rating to CMDC
 *
 *  Parameters    : [in] cmdc_req_handle => CMDC request handle
 *                  [in] prop_data => user rating informtion passed by Application
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS SetCMDCUserRatingPostFilters(CMDC_API_Request_Handle cmdc_req_handle,DUPM_API_USER_RATING_POST_INFO *prop_data)
{
    SYSTEM_STATUS sys_status;
    STATUS status = NOT_OK;
    CMDC_API_Filter_Info_t filter[NUM_CMDC_FILTER_FOR_USER_RATING_POST];
    DUPM_API_FILTER_CONFIG_PARAMS *dupm_filter_params = prop_data->filter_params;
    uint8_t filter_idx = 0;
    uint8_t rating_filter_idx = 0;
    CU_CONTENT_SOURCE content_source;
    SYSTEMLOCATOR_Handle content_id_handle = 0;
    SYSTEMLOCATOR_Handle content_inst_id_handle = 0;
    SYSTEMSTRING_Handle profile_string_handle = NULL;
    SYSTEMSTRING_Handle client_id_string_handle = NULL;
    uint32_t cmdc_content_source = 0;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetCMDCUserRatingPostFilters","Entry. Number of filter configs: %d",
                                                                               prop_data->number_of_config));

    /*Set the filter params*/
    /*Allocate the memory for filter params*/
    if((prop_data->number_of_config)&&\
        (DUPM_API_CA_CARD_STAT_CONFIGURED == DUPM_GetSmartCardStatus()))
    {
        for(filter_idx = 0;filter_idx < prop_data->number_of_config;filter_idx++,dupm_filter_params++)
        {
           SYSTEMLANG_ISO639 default_lang = SYSTEMLANG_TO_NUMBER('e','n','g');

            switch(dupm_filter_params->filter_type)
            {
                case DUPM_API_FILTER_TYPE_PROFILE_ID:
                    status = CreateCMDCProfileIDFilter(*(dupm_filter_params->config_info.value.p_uint_value),&filter[rating_filter_idx],
                                                        &profile_string_handle);

                    if(status == OK)
                    {
                        rating_filter_idx++;
                    }
                    break;
                case DUPM_API_FILTER_TYPE_PANEL_ID:
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetCMDCUserRatingPostFilters","Setting panel id filter. Value: %u",
                                                               *(dupm_filter_params->config_info.value.p_uint_value)));

                    FillCMDCFilterParams(&filter[rating_filter_idx],CMDC_API_FILTER_I_PANEL,
                                                            dupm_filter_params->config_info.num_of_values,
                                                            dupm_filter_params->config_info.value.p_uint_value);
                    rating_filter_idx++;
                    break;
                case DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER:
                    /*Get the source and for the system locator*/
                    CU_GetContentSource(dupm_filter_params->config_info.value.p_char_value,
                                        &content_source);
                    if(content_source == CU_CONTENT_SOURCE_CMDC)
                    {
                        status = CreateCMDCSourceIDFilter(dupm_filter_params->config_info.value.p_char_value,&filter[rating_filter_idx],
                                                           &cmdc_content_source);

                        rating_filter_idx++;

                        status |= CreateCMDCContentIDFilter(dupm_filter_params->config_info.value.p_char_value,&filter[rating_filter_idx],
                                                             &content_id_handle);
                        rating_filter_idx++;

                        status |= CreateCMDCContentInstIDFilter(dupm_filter_params->config_info.value.p_char_value,&filter[rating_filter_idx],
                                                             &content_inst_id_handle );
                        rating_filter_idx++;
                     }
                     break;
                case DUPM_API_FILTER_TYPE_CLIENT_ID:
                    /*Set the filter param for client ID*/
                    sys_status = SYSTEMSTRING_Create(dupm_filter_params->config_info.value.p_char_value,strlen((char*)dupm_filter_params->config_info.value.p_char_value),
                                                         SYSTEMSTRING_ENCODING_UTF8,
                                                         default_lang,
                                                         true,&client_id_string_handle);
                    FillCMDCFilterParams(&filter[rating_filter_idx],CMDC_API_FILTER_S_CLIENT_ID,1,&client_id_string_handle);
                    rating_filter_idx++;
                    break;
                case DUPM_API_FILTER_TYPE_STAR_RATING_VALUE:
                    /*Set the filter param for rating*/
                    FillCMDCFilterParams(&filter[rating_filter_idx],CMDC_API_FILTER_I_STAR_RATING,dupm_filter_params->config_info.num_of_values,dupm_filter_params->config_info.value.p_uint_value);
                    rating_filter_idx++;
                    break;
                case DUPM_API_FILTER_TYPE_LIKE_OR_DISLIKE_BOOLEAN:
                    FillCMDCFilterParams(&filter[rating_filter_idx],CMDC_API_FILTER_B_LIKE_OR_DISLIKE_CONTENT,dupm_filter_params->config_info.num_of_values,dupm_filter_params->config_info.value.p_bool_value);
                    rating_filter_idx++;
                    break;
                default:
                    break;
            }
        }
        status = NOT_OK;
        if(rating_filter_idx > 0)
        {
            /*Set Filter Parameters*/
            sys_status = CMDC_API_Set_FilterParams(cmdc_req_handle,rating_filter_idx,filter);
            status = SetCMDCUserRatingCommParams(cmdc_req_handle);
            if(SYSTEM_STATUS_IS_OK(sys_status))
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetCMDCUserRatingPostFilters","CMDC filters set successfully"));
            }
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetCMDCUserRatingPostFilters","CMDC Filters not set."));
        }

        if(client_id_string_handle != NULL)
        {
            SYSTEMSTRING_Destroy(client_id_string_handle);
        }

        if(profile_string_handle != NULL)
        {
            SYSTEMSTRING_Destroy(profile_string_handle);
        }

        if(content_id_handle != 0)
        {
            SYSTEMLOCATOR_Delete(content_id_handle);
        }
        if(content_inst_id_handle != 0)
        {
            SYSTEMLOCATOR_Delete(content_inst_id_handle);
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : MapCMDCResponseToDUPMResponse
 *  Description   : maps CMDC response code to DUPM response code
 *
 *  Parameters    : [in] cmdc_status => CMDC response status
 *  Changes       :
 *  Returns       : Returns the corresponding DUPM response code
 ******************************************************************************/
static DUPM_API_PROPERTY_STATUS MapCMDCResponseToDUPMResponse(SYSTEM_STATUS cmdc_status)
{
    DUPM_API_PROPERTY_STATUS status = DUPM_API_PROPERTY_STATUS_UNDEF;

    switch(cmdc_status)
    {
        case CMDC_API_STATUS_OK:
            status = DUPM_API_PROPERTY_STATUS_OK;
            break;
        case CMDC_API_STATUS_REQUEST_IN_PROGRESS:
        case CMDC_API_STATUS_PARTIAL:
            status = DUPM_API_PROPERTY_STATUS_AWAITING_RESPONSE;
            break;
        case CMDC_API_STATUS_INVALID_PARAMETER:
        case CMDC_API_STATUS_FAILED:
        case CMDC_API_STATUS_TIMEOUT:
        case CMDC_API_STATUS_NOT_SUPPORTED:
        case CMDC_API_STATUS_UNAVAILABLE:
            status = DUPM_API_PROPERTY_STATUS_ERROR_SERVICE_UNAVAILABLE;
            break;
        case CMDC_API_STATUS_MEMORY_UNAVAILABLE:
        case CMDC_API_STATUS_PARSER_ERROR:
        case CMDC_API_STATUS_HTTP_COMM_ERROR:
        case CMDC_API_STATUS_SERVER_ERROR:
            status = DUPM_API_PROPERTY_STATUS_ERROR_INTERNAL_SERVER_ERROR;
            break;
        default:
            break;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : FindPropertyInRequestNode
 *  Description   : Finds the property for which reponse is received in the reques node
 *
 *  Parameters    : [in] req_node => Request node
 *                  [in] prop => DUPM Property
 *  Changes       :
 *  Returns       : Returns the property response structure if found else NULL
 ******************************************************************************/
static DUPM_API_PROPERTY_INFO* FindPropertyInRequestNode(DUPM_CLIENT_REQUEST_NODE *req_node,DUPM_API_PROPERTY prop)
{
    DUPM_API_PROPERTY_INFO* prop_info = req_node->property_request;
    ULONG prop_req_idx = 0;

    for(;prop_req_idx < req_node->num_of_prop_requested;prop_req_idx++,prop_info++)
    {
        if(prop_info->type == prop)
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"FindPropertyInRequestNode","Property found in the request node"));
            break;
        }
    }

    if(prop_req_idx == req_node->num_of_prop_requested)
    {
        prop_info = NULL;
        /*Property request not found in the request node. Don't handle the response*/
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"FindPropertyInRequestNode","Property not found in the request node. Returning...."));
    }

    return prop_info;
}


/*******************************************************************************
 *  Function Name : ValidateCMDCResponse
 *  Description   : Validates the response received from CMDC. It also checks whether the property
 *                  for which reponse is received is actually requested or not.
 *
 *  Parameters    : [in] req_node => Request node
 *                  [in] cmdc_response => CMDC response
 *  Changes       :
 *  Returns       : Returns the property response structure if found else NULL
 ******************************************************************************/
static DUPM_API_PROPERTY_INFO* ValidateCMDCResponse(DUPM_CLIENT_REQUEST_NODE *req_node,
                                                    CMDC_API_Notify_Response_t *cmdc_response)
{
    DUPM_API_PROPERTY_INFO* prop_info = NULL;

    switch(cmdc_response->responseType)
    {
        case CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING:
            prop_info = FindPropertyInRequestNode(req_node,DUPM_API_PROPERTY_USER_RATING);
            break;
        case CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST:
            prop_info = FindPropertyInRequestNode(req_node,DUPM_API_PROPERTY_USER_RATING_POST);
            break;
        default:
            break;
    }
    return prop_info;
}

/*******************************************************************************
 *  Function Name : DUPMC_HandleCMDCResponse
 *  Description   : Handles for responses received from CMDC
 *
 *  Parameters    : [in] msg => Payload holding the response
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
STATUS DUPMC_HandleCMDCResponse(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = NOT_OK;
    CMDC_API_Notify_Response_t *response = msg->payload;
    SYSTEMUTIL_DLIST_ListNode_t node;
    DUPM_CLIENT_REQUEST_NODE *request_node = NULL;
    DUPM_API_PROPERTY_INFO *prop_info = NULL;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HandleCMDCResponse","Request Node: %#X",response->user_tag));

    /*Find the request node in the request pool to see if the request is still valid*/
    node = SYSTEMUTIL_DLIST_Find(f_dupm_request_list,(const void *)response->user_tag,DUPM_MatchResponseWithRequestNode);
    if(node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        request_node = (DUPM_CLIENT_REQUEST_NODE *)SYSTEMUTIL_DLIST_NodeGet(node);
        if(request_node != NULL)
        {
            prop_info = ValidateCMDCResponse(request_node,response);
        }

        if(prop_info != NULL)
        {
            prop_info->prop_status = MapCMDCResponseToDUPMResponse(response->status);

            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HandleCMDCResponse","Request found in UPM request list"));
            HandlePropertyResponse(request_node,node);
            status = OK;
        }
    }

    /*After the response is received for the correspoding request, destroy the request*/
    CMDC_API_Destroy_Request(response->request_handle);

    /*Free the payload buffer*/
    DUPMC_FREE(msg->payload);

    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_CMDCRepsonseHandler
 *  Description   : Callback registered with CMDC for receiving responses. This post
 *                  a message to DUPM Task to process the message
 *
 *  Parameters    : [in] response => CMDC response
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static void DUPM_CMDCRepsonseHandler(CMDC_API_Notify_Response_t *response)
{
    PL_DUPM_TASK_MSG msg;
    ULONG msg_size = 0;
    SYSTEM_STATUS status;
    if(response != NULL)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_CMDCRepsonseHandler","Got a response from CMDC"));
        msg_size = sizeof(*response);
        /*Post the response to UPM task to handle the response*/
        msg.payload = DUPMC_MALLOC(msg_size);
        if(msg.payload != NULL)
        {
            msg.event = DUPM_EV_HANDLE_CMDC_RESPONSE;
            memcpy(msg.payload,response,msg_size);

            status = DUPM_PostEvent(&msg);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DUPMC_FREE(msg.payload);
            }
        }
    }
}

/*******************************************************************************
 *  Function Name : DUPMCConfigureCMDCRequest
 *  Description   : Configures CMDC for processing request
 *
 *  Parameters    : [in] cmdc_req_handle => CMDC request handle
 *                  [in] prop => DUPM property for the request has to be sent
 *                  [in] request_handle => DUPM request handle
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static SYSTEM_STATUS DUPMCConfigureCMDCRequest(CMDC_API_Request_Handle cmdc_req_handle,DUPM_API_PROPERTY prop,
                                                                                DUPM_API_HANDLE request_handle)
{
    SYSTEM_STATUS sys_status;
    CMDC_API_Request_Config_Params_t cmdc_config_params;

    cmdc_config_params.prop_collection_handle = 0U;
    cmdc_config_params.callback = DUPM_CMDCRepsonseHandler;
    cmdc_config_params.prop_set_id = NULL;
    cmdc_config_params.user_tag = request_handle;

    switch(prop)
    {
        case DUPM_API_PROPERTY_USER_RATING:
            cmdc_config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING;
            break;
        case DUPM_API_PROPERTY_USER_RATING_POST:
            cmdc_config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST;
            break;
        default:
            break;
    }

    sys_status = CMDC_API_Configure_Request(cmdc_req_handle,CMDC_API_REQUEST_CONFIG_PARAMS,
                                               &cmdc_config_params);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : DUPM_SendRequestToCMDC
 *  Description   : Sends a request to CMDC
 *
 *  Parameters    : [in] prop_info => property information which needs to be sent to CMDC
 *                  [in] request_handle => DUPM request handle
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
STATUS DUPM_SendRequestToCMDC(DUPM_API_PROPERTY_INFO *prop_info,DUPM_API_HANDLE request_handle)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    CMDC_API_Request_Handle cmdc_req_handle = 0;
    CMDC_API_Notify_Response_t cmdc_response;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToCMDC","Entry"));

    /*Check for the init status of CMDC*/
    if((f_dupm_cmdc_init_level != DUPM_CMDC_INIT_LEVEL_DONE)||(f_dupm_cmdc_client_info_set != TRUE))
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToCMDC","CMDC Init or client info is not set"));
        /*CMDC client for DUPM is not initialised, so returning from here*/
        return status;
    }

    /*Create a request handle*/
    sys_status = CMDC_API_Create_RequestHandle(f_dupm_cmdc_client_hdl,&cmdc_req_handle);

    if(!SYSTEM_STATUS_IS_OK(sys_status))
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToCMDC","CMDC request handle not created"));
        return status;
    }

    switch(prop_info->type)
    {
        case DUPM_API_PROPERTY_USER_RATING:
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToCMDC","Setting CMDC filters for user rating"));
            /*Handle User Rating Property*/
            status = DUPM_SetCMDCUserRatingFilters(cmdc_req_handle,prop_info->property_data.user_rating_info);
            break;
        case DUPM_API_PROPERTY_USER_RATING_POST:
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToCMDC","Setting CMDC filters for user rating"));
            /*Handle new User Rating post Property*/
            status = SetCMDCUserRatingPostFilters(cmdc_req_handle,prop_info->property_data.user_rating_post_info);
            break;
        default:
            break;
    }

    if(status == OK)
    {
        sys_status = DUPMCConfigureCMDCRequest(cmdc_req_handle,prop_info->type,request_handle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            status = NOT_OK;
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToCMDC","CMDC request configured"));
        }
    }

    if(status == OK)
    {
        sys_status = CMDC_API_Perform_Request(cmdc_req_handle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            status = NOT_OK;
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToCMDC","CMDC request performed"));
        }
    }

    /*If the CMDC request fails, destroy the request handle created*/
    if(status == NOT_OK)
    {
        /*Call the response callback to let the client know that the request has failed*/
        cmdc_response.user_tag = request_handle;
        cmdc_response.request_handle = cmdc_req_handle;
        cmdc_response.status = CMDC_API_STATUS_FAILED;
        DUPM_CMDCRepsonseHandler(&cmdc_response);

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToCMDC","Something went wrong. Destroying request handle"));
        CMDC_API_Destroy_Request(cmdc_req_handle);
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_HandleSmartCardInfo
 *  Description   : Set the smart id to CMDC
 *
 *  Parameters    : [in] dupm_sc_info => Smart card details
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/

STATUS DUPM_HandleSmartCardInfo(DUPM_API_PARAM_SMART_CARD_INFO *dupm_sc_info)
{
    STATUS ret_stats = OK;
    SYSTEM_STATUS   sys_stat;
    DUPM_API_CA_CARD_STAT card_status;

    card_status = dupm_sc_info->smart_card_status;

    if(card_status == DUPM_API_CA_CARD_STAT_CONFIGURED)
    {
        sys_stat = DUPM_SetClientInfo(
                    ( uint32_t )dupm_sc_info->smart_card_id,
                    (uint8_t *)"");

        if(!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_HandleSmartCardInfo","Failed DUPM_SetClientInfo"));
            card_status = DUPM_API_CA_CARD_STAT_UNDEF;
            ret_stats = NOT_OK;
        }
    }

    DUPM_SetSmartCardStatus( card_status);

    return ret_stats;
}

/*******************************************************************************
 *  Function Name : DUPM_GetSmartCardStatus
 *  Description   : Get the smart card status.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Return the smart card status.
 ******************************************************************************/

static DUPM_API_CA_CARD_STAT DUPM_GetSmartCardStatus( void )
{
    return g_smard_card_stat;
}

/*******************************************************************************
 *  Function Name : DUPM_SetSmartCardStatus
 *  Description   : Set the smart card status.
 *
 *  Parameters    : card_stat - Smart card status
 *  Changes       :
 *  Returns       : None.
 ******************************************************************************/

static void DUPM_SetSmartCardStatus( DUPM_API_CA_CARD_STAT card_stat )
{
    g_smard_card_stat = card_stat;
}

