/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  Provision Manager
*  File Name           :  confdoc.c
*  Author              :  Alex J
*  Originated          :  30/5/08
*
*  Description         :  This file has all the fucntions used to parse the
                          configuration document
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifdef ENABLE_CONFIG_DOC_SUPPORT

/* ANSI Includes */
#include <string.h>

/* General Includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI Includes */
#include "device.h"

/* API Includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apidev.h"
#include "apiprov.h"
#include "apierror.h"
#include "apixdbg.h"

/* Intermodule Includes */
#include "coredbg.h"
#include "provmgr.h"
#include "ca_core.h"
#include "svmdiags.h"
#include "diagerror.h"

/* Intramodule Includes */
#include "cfgdc_nq.h"

static STATUS RetrieveConfigDocServerInfo(UBYTE *raw_config_doc, USHORT config_doc_size,UBYTE tag,
                                          ULONG protocol, BOOLEAN prov_ex_req, void *provision_info);

static STATUS RetrieveConfigDocEMMGroup(UBYTE *raw_config_doc, USHORT config_doc_size, UBYTE tag,
                                        BOOLEAN prov_ex_req, void *provision_info);

static STATUS RetrieveConfigDocSIGroup(UBYTE *raw_config_doc, USHORT config_doc_size, UBYTE tag,
                                       BOOLEAN prov_ex_req, void *provision_info);

static STATUS RetrieveConfigDocSWDLDGroup(UBYTE *raw_config_doc, USHORT config_doc_size, UBYTE tag,
                                          BOOLEAN prov_ex_req, void *provision_info);

static STATUS RetrieveConfigDocOperatorID(UBYTE *raw_config_doc, USHORT config_doc_size, UBYTE tag,
                                          BOOLEAN prov_ex_req, void *provision_info);

static STATUS RetrieveConfigDocSIRegionID(UBYTE *raw_config_doc, USHORT config_doc_size, UBYTE tag,
                                          BOOLEAN prov_ex_req, void *provision_info);

static STATUS RetrieveConfigDocResourcePKG(UBYTE *raw_config_doc, USHORT config_doc_size, UBYTE tag,
                                           BOOLEAN prov_ex_req, void *provision_info);

static UBYTE RetrieveTLVServerType(UBYTE *tlv);
static USHORT RetrieveTLVCasId(UBYTE *tlv);

static BOOLEAN RetrieveTLVSTBIDMatching(UBYTE *tlv, UBYTE hardware_id, UBYTE manufacturer_id,
                                        UBYTE model_id, USHORT *match_model_index);

static STATUS RetrieveTLVOperatorID(UBYTE *tlv, PRIV_PROV_OPERATOR_ID *operator_id);
static STATUS RetrieveTLVSIRegionID(UBYTE *tlv, PRIV_PROV_SI_REGION_ID *si_region_id_info);
static STATUS RetrieveTLVRsrcPKG(UBYTE *tlv, PRIV_PROV_EPG_RSRC_PKG *epg_rsrc_pkg);
static STATUS RetrieveTLVSWDLDGroupInfoEx(UBYTE *tlv, USHORT match_model_index, PRIV_PROV_SW_DLD_STREAM_INFO *sw_dld_stream_ex);
static STATUS RetrieveTLVSWDLDGroupInfo(UBYTE *tlv, USHORT match_model_index, IPADDRESS_AND_PORT *sw_dld_multicast_ip);
static STATUS RetrieveTLVEMMGroupInfoEx(UBYTE *tlv, IP_ADDRESS_INFO *emm_group_info);
static STATUS RetrieveTLVEMMGroupInfo(UBYTE *tlv, IPADDRESS_AND_PORT *emm_group_info);
static STATUS RetrieveTLVSIGroupInfo(UBYTE *tlv, IPADDRESS_AND_PORT *ip_group_info);
static STATUS RetrieveTLVServerInfo(UBYTE *tlv, PRIV_PROV_SERVER_INFO *server_info);

static ULONG GetNextMatchingTLV(UBYTE *raw_config_doc, ULONG conf_doc_index,
                                USHORT config_doc_size, UBYTE tag);

static STATUS RetrieveTLVVersion(UBYTE *tlv, PRIV_PROV_INFO_VERSION *prov_info_ver);

static STATUS RetrieveConfigDocVersion(UBYTE *raw_config_doc, USHORT config_doc_size,
                        UBYTE tag, BOOLEAN prov_ex_req, void *provision_info);

static STATUS RetrieveTLVSIGroupInfoEx(UBYTE *tlv, SI_STREAM_INFO *si_stream_info);

/*******************************************************************************
 *
 *  Function Name : ConfigDocParser
 *  Description   : This function would retrieve the requested provision
 *                  information from the configuration document
 *
 *  Parameters    : UBYTE *raw_config_doc
 *                :     - Input: The configuration document binary
 *                : USHORT config_doc_size
 *                :     - Input: The size of the config document binary passed
 *                : PRIV_PROV_INFO_TYPE priv_prov_type
 *                :     - Input: Conveys the type of provision information required
 *                : BOOLEAN prov_ex_req
 *                :     - Input: Conveys if extended provision information is required.
 *                               Modules inside CORE would require extended provision
 *                               info and hence would set this parameter to TRUE.
 *                  void *priv_prov_info
 *                       - Input/Output: On success the requested provision information
 *                                       would be copied to this memory passed.
 *  Changes       : priv_prov_info
 *                       On success the requested provision information
 *                       would be copied to this parameter.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS ConfigDocParser(UBYTE *raw_config_doc, USHORT config_doc_size,
                       PRIV_PROV_INFO_TYPE priv_prov_type, BOOLEAN prov_ex_req,
                       void *priv_prov_info)
{
    ULONG protocol = INVALID_SERVER_PROTOCOL;
    DIAG_ERROR_INFO error_info = {0};
    USHORT ret_status = NOT_OK;
    BOOLEAN extended_info_required = FALSE;

    CFGDOC_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ConfigDocParser",
                "priv_prov_type passed = %d prov_ex_req = %d",priv_prov_type,prov_ex_req));

    /* Check whether the function pointer to be registered is NULL */
    if( (PRIV_UNKNOWN_PROV_INFO != priv_prov_type) && (NULL != priv_prov_info))
    {
        /*CQ964348*/
        switch(priv_prov_type)
        {
            /* Here we make the flag extended_info_required as TRUE based on the
               priv_prov_type requested without using prov_ex_req because core sets this
               flag as TRUE even without passing EX structures */

            case PRIV_OIG_INFO_EX:
            case PRIV_SRM_INFO_EX:
            case PRIV_CAMC_INFO_EX:
            case PRIV_ICHANNEL_INFO_EX:
            case PRIV_XTV_SERVER_INFO_EX:
            case PRIV_OQTP_INFO_EX:
            case PRIV_SGW_INFO_EX:
            case PRIV_SW_DW_SERVER_INFO_EX:
            case PRIV_RESOURCE_SERVER_INFO_EX:
            {
                extended_info_required = TRUE;
            }
            break;

            default:
                break;
        }
        /* populate the corresponding protocol field for particular info type requested */
        switch(priv_prov_type)
        {
            case PRIV_OIG_INFO:
            case PRIV_OIG_INFO_EX:
            {
                protocol = OIG_SERVER_PROTOCOL;
            }
            break;

            case PRIV_SRM_INFO:
            case PRIV_SRM_INFO_EX:
            {
                protocol = SRM_SERVER_PROTOCOL;
            }
            break;

            case PRIV_CAMC_INFO:
            case PRIV_CAMC_INFO_EX:
            {
                protocol = CAMC_SERVER_PROTOCOL;
            }
            break;

            case PRIV_ICHANNEL_INFO:
            case PRIV_ICHANNEL_INFO_EX:
            {
                protocol = ICHANNEL_SERVER_PROTOCOL;
            }
            break;

            case PRIV_XTV_SERVER_INFO:
            case PRIV_XTV_SERVER_INFO_EX:
            {
                protocol = PASFE_SERVER_PROTOCOL;
            }
            break;

            case PRIV_OQTP_INFO:
            case PRIV_OQTP_INFO_EX:
            {
                protocol = OQTP_SERVER_PROTOCOL;
            }
            break;

            case PRIV_SGW_INFO:
            case PRIV_SGW_INFO_EX:
            {
                protocol = SGW_SERVER_PROTOCOL;
            }
            break;

            case PRIV_SW_DW_SERVER_INFO:
            case PRIV_SW_DW_SERVER_INFO_EX:
            {
                protocol = SW_DOWNLOAD_SERVER_PROTOCOL;
            }
            break;

            case PRIV_RESOURCE_SERVER_INFO:
            case PRIV_RESOURCE_SERVER_INFO_EX:
            {
                protocol = RESOURCE_SERVER_PROTOCOL;
            }
            break;

            case PRIV_CA_IP_GROUP_TAG_INFO:
            {
                ret_status = RetrieveConfigDocEMMGroup(raw_config_doc, config_doc_size,
                                                       CONFIG_DOC_CA_EMM_TAG, prov_ex_req,
                                                       priv_prov_info);

                if((ret_status!=OK) && (ret_status != STATUS_PROV_OVERFLOW))
                {
                  error_info.error_code = LOCALISE_EMM_GROUP_NOT_DEFINED;
                  StoreDiagErrorInfo(CONF_DOC_ACQUISITION,&error_info,1);
                }
                else
                {
                  error_info.error_code = DIAG_NO_ERROR;
                  StoreDiagErrorInfo(CONF_DOC_ACQUISITION,&error_info,1);
                }

            }
            break;

            case PRIV_SI_IP_GROUP_TAG_INFO:
            {

               ret_status = RetrieveConfigDocSIGroup(raw_config_doc, config_doc_size,
                                                     CONFIG_DOC_CA_SI_TAG, prov_ex_req,
                                                     priv_prov_info);

                if((ret_status!=OK) && (ret_status != STATUS_PROV_OVERFLOW))
                {
                  error_info.error_code = LOCALISE_SI_GROUP_NOT_DEFINED;
                  StoreDiagErrorInfo(CONF_DOC_ACQUISITION,&error_info,1);
                }
                else
                {
                  error_info.error_code = DIAG_NO_ERROR;
                  StoreDiagErrorInfo(CONF_DOC_ACQUISITION,&error_info,1);
                }
            }
            break;

            case PRIV_SW_DW_NAME_TAG_INFO:
            case PRIV_SW_DLD_MCAST_ADDRESS_EX:
             {
               ret_status = RetrieveConfigDocSWDLDGroup(raw_config_doc, config_doc_size,
                                                        CONFIG_DOC_SW_DLD_TAG, prov_ex_req,
                                                        priv_prov_info);

                if((ret_status!=OK) && (ret_status != STATUS_PROV_OVERFLOW))
                {
                    error_info.error_code = LOCALISE_SWDWLD_MCAST_NOT_DEFINED;
                    StoreDiagErrorInfo(CONF_DOC_ACQUISITION,&error_info,1);
                }
                else
                {
                    error_info.error_code = DIAG_NO_ERROR;
                    StoreDiagErrorInfo(CONF_DOC_ACQUISITION,&error_info,1);
                }

            }
            break;

            case PRIV_OPERATOR_IDENTIFIER:
            {
                ret_status = RetrieveConfigDocOperatorID(raw_config_doc, config_doc_size,
                                                         CONFIG_DOC_OP_ID_TAG, prov_ex_req,
                                                         priv_prov_info);
            }
            break;

            case PRIV_SI_REGION_IDENTIFIER:
            {
                ret_status = RetrieveConfigDocSIRegionID(raw_config_doc, config_doc_size,
                                                         CONFIG_DOC_SI_REGION_ID_TAG, prov_ex_req,
                                                         priv_prov_info);
            }
            break;

            case PRIV_EPG_RESOURCE_PKG:
            {
                ret_status = RetrieveConfigDocResourcePKG(raw_config_doc, config_doc_size,
                                                          CONFIG_DOC_RESOURCE_PKG, prov_ex_req,
                                                          priv_prov_info);
            }
            break;

            case PRIV_PROV_INFO_SRC_VERSION:
            {
                ret_status = RetrieveConfigDocVersion(raw_config_doc, config_doc_size,
                                                      CONFIG_DOC_VERSION_TAG, prov_ex_req,
                                                      priv_prov_info);
            }
            break;

             case PRIV_SW_DW_NAME_SOURCE_INFO:
             case PRIV_VGS_PRIMARY_SERVER_INFO:
             case PRIV_VGS_BACKUP_SERVER_INFO:
             default:
                break;
        }

        if(INVALID_SERVER_PROTOCOL != protocol)
        {
            /*CQ964348 here extended info_required will be TRUE if we are requesting info
              in OCT_SERVER_INFORMATION_EX structure else it will be false if OCT_SERVER_INFORMATION is passed */

             ret_status = RetrieveConfigDocServerInfo(raw_config_doc, config_doc_size,
                                                      CONFIG_DOC_SERVER_TAG, protocol,
                                                      extended_info_required, priv_prov_info);

             if((priv_prov_type == PRIV_SW_DW_SERVER_INFO) ||
                (priv_prov_type == PRIV_SW_DW_SERVER_INFO_EX))
             {
                if((ret_status!=OK) && (ret_status != STATUS_PROV_OVERFLOW))
                {
                    error_info.error_code = LOCALISE_SWDWLD_NOT_DEFINED;
                    StoreDiagErrorInfo(CONF_DOC_ACQUISITION,&error_info,1);
                }
                else
                {
                    error_info.error_code = DIAG_NO_ERROR;
                    StoreDiagErrorInfo(CONF_DOC_ACQUISITION,&error_info,1);
                }
             }

             if((priv_prov_type == PRIV_OQTP_INFO) ||
                (priv_prov_type == PRIV_OQTP_INFO_EX))
             {
                if((ret_status!=OK) && (ret_status != STATUS_PROV_OVERFLOW))
                {
                    error_info.error_code = LOCALISE_OIG_NOT_DEFINED;
                    StoreDiagErrorInfo(CONF_DOC_ACQUISITION,&error_info,1);
                }
                else
                {
                    error_info.error_code = DIAG_NO_ERROR;
                    StoreDiagErrorInfo(CONF_DOC_ACQUISITION,&error_info,1);
                }
             }
        }
    }
    else
    {
        CFGDOC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ConfigDocParser"," ERROR !! Invalid  PARAM"));
        ret_status = ILLEGAL_PARAMETER;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : RetrieveConfigDocServerInfo
 *  Description   : This function would retrieve the requested server information
 *                  from the configuration document
 *
 *  Parameters    : UBYTE *raw_config_doc
 *                :     - Input: The configuration document binary
 *                : USHORT config_doc_size
 *                     - Input: The size of the config document binary passed
 *                : UBYTE tag
 *                     - Input: The TAG value identifies the server information in
 *                              the configuration document
 *                : ULONG protocol
 *                      - Input: Identifies the server for which information is required
 *                : BOOLEAN prov_ex_req
 *                :     - Input: Conveys if extended provision information is required.
 *                               Modules inside CORE would require extended provision
 *                               info and hence would set this parameter to TRUE.
 *                  void *server_info_list
 *                       - Input/Output: On success the requested server information
 *                                       would be copied to this memory passed.
 *  Changes       : server_info_list
 *                       On success the requested server information
 *                       would be copied to this parameter.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS RetrieveConfigDocServerInfo(UBYTE *raw_config_doc, USHORT config_doc_size,UBYTE tag,
                                          ULONG protocol, BOOLEAN prov_ex_req,
                                          void *server_info_list)
{
    ULONG conf_doc_index = 0;
    UBYTE entry_num = 0;
    UBYTE entries_copied = 0;
    UBYTE servers_left = 0;
    STATUS status = OK;
    UBYTE *server_list_index;
    UBYTE *server_list_size;
    OCT_SERVER_INFORMATION temp_server_info;
    OCT_SERVER_INFORMATION_EX *server_info = NULL;

    if(NULL != server_info_list)
    {
        /* CQ964348 */
        if(TRUE == prov_ex_req)
        {
            server_list_index = &((OCT_SERVER_INFO_LIST_EX *)server_info_list)->index;
            server_list_size = &((OCT_SERVER_INFO_LIST_EX *)server_info_list)->size;
        }
        else
        {
            server_list_index = &((OCT_SERVER_INFO_LIST *)server_info_list)->index;
            server_list_size = &((OCT_SERVER_INFO_LIST *)server_info_list)->size;
        }

        while((conf_doc_index = GetNextMatchingTLV(&raw_config_doc[0], conf_doc_index, config_doc_size,
                                                    tag) ) != CONFIG_DOC_INVALID_INDEX)
        {
            if(RetrieveTLVServerType(&raw_config_doc[conf_doc_index]) == protocol)
            {
                entry_num++;
                if(entry_num > *server_list_index)
                {
                    if(entries_copied < *server_list_size)
                    {
                        /* CQ964348 */
                        if(TRUE == prov_ex_req)
                        {
                            memset(&temp_server_info,0,sizeof(temp_server_info));

                            RetrieveTLVServerInfo(&raw_config_doc[conf_doc_index],&temp_server_info);

                            server_info = (PRIV_PROV_SERVER_INFO_EX *)(&((PRIV_PROV_SERVER_INFO_LIST_EX *)server_info_list)->oct_server_info_ex[entries_copied]);

                            strncpy((char *)server_info->protocol,
                                    (char *)temp_server_info.protocol,
                                    MAX_PROTOCOL_STR_LEN);

                            strncpy((char *)server_info->server,
                                    (char *)temp_server_info.server,
                                     MAX_SERV_STR_LEN);

                            strncpy((char *)server_info->port,
                                    (char *)temp_server_info.port,
                                    MAX_PORT_STR_LEN);

                            strncpy((char *)server_info->parameter,
                                    (char *)temp_server_info.parameter,
                                    MAX_PARAM_STR_LEN);

                            strncpy((char *)server_info->addInfo,
                                    (char *)temp_server_info.addInfo,
                                     MAX_INFO_STR_LEN);

                            server_info->server_ip_address[0] = 0;

                            server_info->timeout = temp_server_info.timeout;
                            server_info->retries = temp_server_info.retries;
                        }
                        else
                        {
                            RetrieveTLVServerInfo(&raw_config_doc[conf_doc_index],(PRIV_PROV_SERVER_INFO *)
                                                  (&((PRIV_PROV_SERVER_INFO_LIST *)server_info_list)->oct_server_info[entries_copied]));
                        }
                        entries_copied++;
                        (*server_list_index)++;
                    }
                    else
                    {
                        servers_left++; /*OVER FLOW -so count the number of servers left*/
                    }
                }
            }
            conf_doc_index = (conf_doc_index + raw_config_doc[conf_doc_index+1]
                              + CONFIG_DOC_TAG_FIELD_SIZE + CONFIG_DOC_LENGTH_FIELD_SIZE);
        }
        if(servers_left)
        {
            *server_list_size = servers_left;       /*OVERFLOWN*/
            status = STATUS_PROV_OVERFLOW;
        }
        else if(entries_copied)
        {
            *server_list_size = entries_copied;
        }
        else
        {
            *server_list_size = 0;
            *server_list_index = 0;
            status = NOT_OK;
        }
    }

    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveConfigDocEMMGroup
 *  Description   : This function would retrieve the EMM group
 *                  information from the configuration document
 *
 *  Parameters    : UBYTE *raw_config_doc
 *                :     - Input: The configuration document binary
 *                : USHORT config_doc_size
 *                     - Input: The size of the config document binary passed
 *                : UBYTE tag
 *                     - Input: The TAG value identifies the EMM Group information in
 *                              the configuration document
 *                : BOOLEAN prov_ex_req
 *                :     - Input: Conveys if extended provision information is required.
 *                               Modules inside CORE would require extended provision
 *                               info and hence would set this parameter to TRUE.
 *                  void *prov_info
 *                       - Input/Output: On success the requested EMM group information
 *                                       would be copied to this memory passed.
 *  Changes       : server_info_list
 *                       On success the requested EMM group information
 *                       would be copied to this parameter.
 *
 *  Returns       : STATUS
 *
 **************************************************************************************/

static STATUS RetrieveConfigDocEMMGroup(UBYTE *raw_config_doc, USHORT config_doc_size,
                                        UBYTE tag, BOOLEAN prov_ex_req, void *prov_info)
{
    ULONG conf_doc_index = 0;
    UBYTE entry_num = 0;
    UBYTE entries_copied = 0;
    UBYTE servers_left = 0;
    STATUS status = OK;
    USHORT cas_id = 0;
    CA_ATTRIBUTE ca_attr;
    UBYTE *index;
    UBYTE *size;
    void * emm_stream_list = prov_info;

    if(prov_ex_req == TRUE)
    {
        emm_stream_list = ((PRIV_PROV_EMM_STREAM_INFO *)prov_info);
        cas_id = ((PRIV_PROV_EMM_STREAM_INFO *)emm_stream_list)->cas_id;
        index = &((PRIV_PROV_EMM_STREAM_INFO *)emm_stream_list)->index;
        size = &((PRIV_PROV_EMM_STREAM_INFO *)emm_stream_list)->size;
    }
    else
    {
        emm_stream_list = (IP_MULTICAST_GROUP_INFO *)prov_info;
        if(CA_GetAttribute(CA_CA_SYSTEM_ID, &ca_attr) == NULL)
        {
            status = NOT_OK;
        }
        else
        {
            cas_id = ca_attr.ca_system_id;
            index = &((IP_MULTICAST_GROUP_INFO *)emm_stream_list)->index;
            size = &((IP_MULTICAST_GROUP_INFO *)emm_stream_list)->size;
        }
    }

    if(OK == status)
    {
        while((conf_doc_index = GetNextMatchingTLV(&raw_config_doc[0], conf_doc_index,
                                                   config_doc_size, tag) ) != CONFIG_DOC_INVALID_INDEX)
        {
            if(RetrieveTLVCasId(&raw_config_doc[conf_doc_index]) == cas_id)
            {
                entry_num++;
                if( entry_num > *index)
                {
                    if(entries_copied < *size)
                    {
                        if(prov_ex_req == TRUE)
                        {
                            RetrieveTLVEMMGroupInfoEx(&raw_config_doc[conf_doc_index], (IP_ADDRESS_INFO *)
                                                    (&((PRIV_PROV_EMM_STREAM_INFO *)emm_stream_list)->emm_group_info[entries_copied]));
                        }
                        else
                        {
                            RetrieveTLVEMMGroupInfo(&raw_config_doc[conf_doc_index],
                                           (IPADDRESS_AND_PORT *)(&((PROVISION_INFORMATION*)emm_stream_list)->ip_info_list.addr_list[entries_copied]));

                        }
                        entries_copied++;
                        (*index)++;
                    }
                    else
                    {
                        servers_left++; /*OVER FLOW -so count the number of servers left*/
                    }
                }
            }
            conf_doc_index = (conf_doc_index + raw_config_doc[conf_doc_index+1]
                              + CONFIG_DOC_TAG_FIELD_SIZE + CONFIG_DOC_LENGTH_FIELD_SIZE);
        }
        if(servers_left)
        {
            *size = servers_left;       /*OVERFLOWN*/
            status = STATUS_PROV_OVERFLOW;
        }
        else if(entries_copied)
        {
            *size = entries_copied;
        }
        else
        {
            *size = 0;
            *index = 0;
            status = NOT_OK;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RetrieveConfigDocSIGroup
 *  Description   : This function would retrieve the SI group
 *                  information from the configuration document
 *
 *  Parameters    : UBYTE *raw_config_doc
 *                :     - Input: The configuration document binary
 *                : USHORT config_doc_size
 *                     - Input: The size of the config document binary passed
 *                : UBYTE tag
 *                     - Input: The TAG value identifies the SI Group information in
 *                              the configuration document
 *                : BOOLEAN prov_ex_req
 *                :     - Input: Conveys if extended provision information is required.
 *                               Modules inside CORE would require extended provision
 *                               info and hence would set this parameter to TRUE.
 *                  void *provision_info
 *                       - Input/Output: On success the requested SI group information
 *                                       would be copied to this memory passed.
 *  Changes       : server_info_list
 *                       On success the requested SI group information
 *                       would be copied to this parameter.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

static STATUS RetrieveConfigDocSIGroup(UBYTE *raw_config_doc, USHORT config_doc_size,
                                       UBYTE tag, BOOLEAN prov_ex_req, void *provision_info)
{
    ULONG conf_doc_index = 0;
    UBYTE entry_num = 0;
    UBYTE entries_copied = 0;
    UBYTE servers_left = 0;
    STATUS status = OK;
    UBYTE *index;
    UBYTE *size;

    if(prov_ex_req == TRUE)
    {
        index = &((PRIV_PROV_SI_STREAM_INFO *)provision_info)->index;
        size = &((PRIV_PROV_SI_STREAM_INFO *)provision_info)->size;
    }
    else
    {
        index = &(((IP_MULTICAST_GROUP_INFO *)provision_info))->index;
        size = &(((IP_MULTICAST_GROUP_INFO *)provision_info))->size;
    }
    while((conf_doc_index = GetNextMatchingTLV(&raw_config_doc[0], conf_doc_index,
                                               config_doc_size, tag) ) != CONFIG_DOC_INVALID_INDEX)
    {
        entry_num++;
        if( entry_num > *index)
        {
            if(entries_copied < *size)
            {
                if(prov_ex_req == TRUE)
                {
                    RetrieveTLVSIGroupInfoEx(&raw_config_doc[conf_doc_index],
                                             (SI_STREAM_INFO *)(&((PRIV_PROV_SI_STREAM_INFO *)provision_info)->si_stream_info[entries_copied]));
                }
                else
                {
                    RetrieveTLVSIGroupInfo(&raw_config_doc[conf_doc_index],
                                           (IPADDRESS_AND_PORT *)(&((PROVISION_INFORMATION*)provision_info)->ip_info_list.addr_list[entries_copied]));
                }
                entries_copied++;
                (*index)++;
            }
            else
            {
                servers_left++; /*OVER FLOW -so count the number of servers left*/
            }
        }
        conf_doc_index = (conf_doc_index + raw_config_doc[conf_doc_index+1]
                           + CONFIG_DOC_TAG_FIELD_SIZE + CONFIG_DOC_LENGTH_FIELD_SIZE);
    }
    if(servers_left)
    {
        *size = servers_left;       /*OVERFLOWN*/
        status = STATUS_PROV_OVERFLOW;
    }
    else if(entries_copied)
    {
        *size = entries_copied;
    }
    else
    {
        *size = 0;
        *index = 0;
        status = NOT_OK;
    }

    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveConfigDocSWDLDGroup
 *  Description   : This function would retrieve the software download group
 *                  information from the configuration document
 *
 *  Parameters    : UBYTE *raw_config_doc
 *                :     - Input: The configuration document binary
 *                : USHORT config_doc_size
 *                     - Input: The size of the config document binary passed
 *                : UBYTE tag
 *                     - Input: The TAG value representing the software download group
 *                              information in the configuration document
 *                : BOOLEAN prov_ex_req
 *                :     - Input: Conveys if extended provision information is required.
 *                               Modules inside CORE would require extended provision
 *                               info and hence would set this parameter to TRUE.
 *                  void *prov_sw_dld_stream_info
 *                       - Input/Output: On success the requested software download group
 *                                       information would be copied to this memory
 *                                       passed.
 *  Changes       : prov_sw_dld_stream_info
 *                       On success the requested software download group information
 *                       would be copied to this parameter.
 *
 *  Returns       : STATUS
 *
 *****************************************************************************************/

static STATUS RetrieveConfigDocSWDLDGroup(UBYTE *raw_config_doc, USHORT config_doc_size,UBYTE tag,
                                          BOOLEAN prov_ex_req, void *prov_sw_dld_stream_info)
{
    ULONG conf_doc_index = 0;
    STATUS status = OK;
    UBYTE hardware_id;
    UBYTE manufacturer_id;
    UBYTE model_id;
    USHORT match_model_index;
    STB_IDENTITY identity;

    if(prov_ex_req == TRUE)
    {
        hardware_id = ((PRIV_PROV_SW_DLD_STREAM_INFO *)prov_sw_dld_stream_info)->hardware_id;
        manufacturer_id = ((PRIV_PROV_SW_DLD_STREAM_INFO *)prov_sw_dld_stream_info)->manufacturer_id;
        model_id = ((PRIV_PROV_SW_DLD_STREAM_INFO *)prov_sw_dld_stream_info)->model_id;
    }
    else
    {
         EnquirySTBIdentity(&identity);

         hardware_id = identity.hardware_id;
         manufacturer_id = identity.manufacturer_id;
         model_id = identity.model_id;
         (((PROVISION_INFORMATION*)prov_sw_dld_stream_info))->ip_info_list.size = 0;
         (((IP_MULTICAST_GROUP_INFO *)prov_sw_dld_stream_info))->index=0;
    }
    while((conf_doc_index = GetNextMatchingTLV(&raw_config_doc[0], conf_doc_index,config_doc_size, tag) ) != CONFIG_DOC_INVALID_INDEX)
    {
        if(RetrieveTLVSTBIDMatching(&raw_config_doc[conf_doc_index], hardware_id, manufacturer_id, model_id, &match_model_index) == TRUE)
        {
             if(prov_ex_req == TRUE)
             {
              RetrieveTLVSWDLDGroupInfoEx(&raw_config_doc[conf_doc_index], match_model_index, (PRIV_PROV_SW_DLD_STREAM_INFO*)prov_sw_dld_stream_info);
             }
             else
             {
                RetrieveTLVSWDLDGroupInfo(&raw_config_doc[conf_doc_index], match_model_index,
                      (IPADDRESS_AND_PORT *)(&((PROVISION_INFORMATION*)prov_sw_dld_stream_info)->ip_info_list.addr_list[0]));
                (((PROVISION_INFORMATION*)prov_sw_dld_stream_info))->ip_info_list.size++;
                (((IP_MULTICAST_GROUP_INFO *)prov_sw_dld_stream_info))->index++;
             }
            break;
        }
        conf_doc_index = (conf_doc_index + raw_config_doc[conf_doc_index+1] + CONFIG_DOC_TAG_FIELD_SIZE + CONFIG_DOC_LENGTH_FIELD_SIZE);
    }

    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveConfigDocOperatorID
 *  Description   : This function would retrieve the operator id
 *                  from the configuration document
 *
 *  Parameters    : UBYTE *raw_config_doc
 *                :     - Input: The configuration document binary
 *                : USHORT config_doc_size
 *                     - Input: The size of the config document binary passed
 *                : UBYTE tag
 *                     - Input: The TAG value representing the software download group
 *                              information in the configuration document
 *                : BOOLEAN prov_ex_req
 *                :     - Input: Conveys if extended provision information is required.
 *                               Modules inside CORE would require extended provision
 *                               info and hence would set this parameter to TRUE
 *                  void *prov_info_operator_id
 *                       - Input/Output: On success the operator id would be copied to
 *                         this memory passed.
 *  Changes       : prov_info_operator_id
 *                       On success the operator id would be copied to this parameter
 *
 *  Returns       : STATUS
 *
 *****************************************************************************************/
static STATUS RetrieveConfigDocOperatorID(UBYTE *raw_config_doc, USHORT config_doc_size,UBYTE tag,
                                          BOOLEAN prov_ex_req, void *prov_info_operator_id)
{
    ULONG conf_doc_index = 0;
    STATUS status = NOT_OK;

    if((conf_doc_index = GetNextMatchingTLV(&raw_config_doc[0], conf_doc_index,
                                            config_doc_size, tag) ) != CONFIG_DOC_INVALID_INDEX)
    {
        RetrieveTLVOperatorID(&raw_config_doc[conf_doc_index],
                              (PRIV_PROV_OPERATOR_ID *)prov_info_operator_id);
        status = OK;
    }
    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveConfigDocSIRegionID
 *  Description   : This function would retrieve the SI region id
 *                  from the configuration document
 *
 *  Parameters    : UBYTE *raw_config_doc
 *                :     - Input: The configuration document binary
 *                : USHORT config_doc_size
 *                     - Input: The size of the config document binary passed
 *                : UBYTE tag
 *                     - Input: The TAG value representing the SI region id
 *                              information in the configuration document
 *                : BOOLEAN prov_ex_req
 *                :     - Input: Conveys if extended provision information is required.
 *                               Modules inside CORE would require extended provision
 *                               info and hence would set this parameter to TRUE
 *                  void *prov_info_si_region_id
 *                       - Input/Output: On success the SI region id would be copied to
 *                         this memory passed.
 *  Changes       : prov_info_operator_id
 *                       On success the SI region id would be copied to this parameter
 *
 *  Returns       : STATUS
 *
 *****************************************************************************************/
static STATUS RetrieveConfigDocSIRegionID(UBYTE *raw_config_doc, USHORT config_doc_size,
                                          UBYTE tag, BOOLEAN prov_ex_req,
                                          void *prov_info_si_region_id)
{

    ULONG conf_doc_index = 0;
    STATUS status = NOT_OK;

    if((conf_doc_index = GetNextMatchingTLV(&raw_config_doc[0], conf_doc_index,
                                            config_doc_size, tag) ) != CONFIG_DOC_INVALID_INDEX)
    {
        RetrieveTLVSIRegionID(&raw_config_doc[conf_doc_index],
                              (PRIV_PROV_SI_REGION_ID*)prov_info_si_region_id);
        status = OK;
    }
    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveConfigDocResourcePKG
 *  Description   : This function would retrieve the resource package information
 *                  from the configuration document
 *
 *  Parameters    : UBYTE *raw_config_doc
 *                :     - Input: The configuration document binary
 *                : USHORT config_doc_size
 *                     - Input: The size of the config document binary passed
 *                : UBYTE tag
 *                     - Input: The TAG value representing the resource package
 *                              information in the configuration document
 *                : BOOLEAN prov_ex_req
 *                :     - Input: Conveys if extended provision information is required.
 *                               Modules inside CORE would require extended provision
 *                               info and hence would set this parameter to TRUE
 *                  void *prov_info_si_region_id
 *                       - Input/Output: On success the resource package information would
 *                                       be copied to this memory passed.
 *  Changes       : prov_info_epg_rsc_pkg
 *                       On success the resource package information would be copied to
 *                       this parameter
 *
 *  Returns       : STATUS
 *
 *****************************************************************************************/

static STATUS RetrieveConfigDocResourcePKG(UBYTE *raw_config_doc, USHORT config_doc_size,
                        UBYTE tag, BOOLEAN prov_ex_req, void *prov_info_epg_rsc_pkg)
{
    ULONG conf_doc_index = 0;
    STATUS status = NOT_OK;

    if((conf_doc_index = GetNextMatchingTLV(&raw_config_doc[0], conf_doc_index,
                                            config_doc_size, tag)) != CONFIG_DOC_INVALID_INDEX)
    {
        RetrieveTLVRsrcPKG(&raw_config_doc[conf_doc_index],
                           (PRIV_PROV_EPG_RSRC_PKG *)prov_info_epg_rsc_pkg);
        status = OK;
    }
    return status;
}
/***************************************************************************************
 *
 *  Function Name : RetrieveConfigDocVersion
 *  Description   : This function would retrieve the config doc version information
 *                  from the configuration document
 *
 *  Parameters    : UBYTE *raw_config_doc
 *                :     - Input: The configuration document binary
 *                : USHORT config_doc_size
 *                     - Input: The size of the config document binary passed
 *                : UBYTE tag
 *                     - Input: The TAG value representing the config doc version
 *                              information in the configuration document
 *                : BOOLEAN prov_ex_req
 *                :     - Input: Conveys if extended provision information is required.
 *                               Modules inside CORE would require extended provision
 *                               info and hence would set this parameter to TRUE
 *                  void *prov_info_si_region_id
 *                       - Input/Output: On success the config doc version information would
 *                                       be copied to this memory passed.
 *  Changes       : prov_info_conf_doc_version
 *                       On success the config doc version information would be copied to
 *                       this parameter
 *
 *  Returns       : STATUS
 *
 *****************************************************************************************/
static STATUS RetrieveConfigDocVersion(UBYTE *raw_config_doc, USHORT config_doc_size,
                                       UBYTE tag, BOOLEAN prov_ex_req,
                                       void *prov_info_conf_doc_version)
{
    ULONG conf_doc_index = 0;
    STATUS status = NOT_OK;

    if(prov_ex_req == TRUE)
    {
        if(((PRIV_PROV_INFO_VERSION *)prov_info_conf_doc_version)->prov_info_src == SRC_CONFIG_DOC)
        {
            if(((PRIV_PROV_INFO_VERSION *)prov_info_conf_doc_version)->prov_info_ver.config_doc.raw_config_doc != NULL)
            {
                raw_config_doc = ((PRIV_PROV_INFO_VERSION *)prov_info_conf_doc_version)->prov_info_ver.config_doc.raw_config_doc;
                config_doc_size = ((PRIV_PROV_INFO_VERSION *)prov_info_conf_doc_version)->prov_info_ver.config_doc.raw_config_doc_len;
            }
        }
    }

    if((conf_doc_index = GetNextMatchingTLV(&raw_config_doc[0], conf_doc_index,
                                            config_doc_size, tag)) != CONFIG_DOC_INVALID_INDEX)
    {
        if(prov_ex_req == TRUE)
        {
            status = RetrieveTLVVersion(&raw_config_doc[conf_doc_index],
                                        (PRIV_PROV_INFO_VERSION *)prov_info_conf_doc_version);
        }
        else
        {
            status = NOT_OK;
        }
    }
    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveTLVServerType
 *  Description   : This function would retrieve the server type from the server info TLV
 *                  passed.
 *
 *  Parameters    : UBYTE *tlv
 *                :     - Input: The server info TLV
 *  Changes       : Nothing
 *
 *  Returns       : UBYTE
 *                     - The server type
 *
 *****************************************************************************************/

static UBYTE RetrieveTLVServerType(UBYTE *tlv)
{
    UBYTE server_type = INVALID_SERVER_TYPE;

    if(tlv[TLV_TAG_FIELD_INDEX] == CONFIG_DOC_SERVER_TAG)
    {
        server_type = tlv[TLV_VALUE_FIELD_INDEX];           /* The first byte of the value field is the server protocol*/
    }

    return server_type;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveTLVCasId
 *  Description   : This function would retrieve the casid from the server info EMM group
 *                  TLV passed.
 *
 *  Parameters    : UBYTE *tlv
 *                :     - Input: The EMM group info TLV
 *  Changes       : Nothing
 *
 *  Returns       : USHORT
 *                     - The casid
 *
 *****************************************************************************************/
static USHORT RetrieveTLVCasId(UBYTE *tlv)
{
    USHORT *cas_id;

    cas_id = (USHORT *)&tlv[TLV_EMM_CASID_INDEX];

    return ntohs(*cas_id);
}
/***************************************************************************************
 *
 *  Function Name : RetrieveTLVSTBIDMatching
 *  Description   : This function would retrieve the entry inside the software download TLV
 *                  pertaining to the the hardware id, model id and manufacturer id passed
 *
 *  Parameters    : UBYTE *tlv
 *                     - Input: The software download TLV
 *                : UBYTE hardware_id
 *                     - Input: Hardware Id
 *                : UBYTE manufacturer_id
 *                     - Input: Manufacturer Id
 *                : UBYTE model_id
 *                      - Input: Model Id
 *                : USHORT *match_model_index
 *                       - Output: The index to the entry pertaining to the hardware id,
 *                                 model id and manufacturer id passed.
 *  Changes       : match_model_index
 *                       On success this paramter would hold the index to the entry pertaining
 *                       to the hardware id, model id and manufacturer id passed.
 *
 *  Returns       : BOOLEAN
 *                      - TRUE if an entry is found
 *
 *****************************************************************************************/
static BOOLEAN RetrieveTLVSTBIDMatching(UBYTE *tlv, UBYTE hardware_id, UBYTE manufacturer_id,
                                                UBYTE model_id, USHORT *match_model_index)
{
    BOOLEAN ret = FALSE;
    UBYTE model_length = 0;
    UBYTE bytes_processed = 0;
    USHORT i = 0;

    if( tlv[TLV_SW_DLD_MANUFACTURERID_INDEX] == manufacturer_id)
    {
        model_length = tlv[TLV_SW_DLD_MODEL_LENGTH_INDEX];

        i = TLV_SW_DLD_MODEL_LENGTH_INDEX;

        while(bytes_processed < model_length)
        {
            if(tlv[i+(++bytes_processed)] == model_id && tlv[i+(++bytes_processed)] == hardware_id)
            {
                ret = TRUE;
                *match_model_index = (i + bytes_processed) - 1;
                break;
            }
            bytes_processed++;
            bytes_processed = bytes_processed +( tlv[i+(bytes_processed)]);
        }
    }

    return ret;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveTLVVersion
 *  Description   : This function would retrieve the version info from the version TLV
 *                  passed.
 *
 *  Parameters    : UBYTE *tlv
 *                     - Input: The version TLV
 *                : PRIV_PROV_INFO_VERSION *prov_info_ver
 *                     - Input/Output: The version information would be coped to this
 *                       memory
 *  Changes       : prov_info_ver
 *                       On success the version information would be coped to this
 *                       memory
 *  Returns       : STATUS
 *
 *****************************************************************************************/
static STATUS RetrieveTLVVersion(UBYTE *tlv, PRIV_PROV_INFO_VERSION *prov_info_ver)
{
    STATUS status = OK;

    if(prov_info_ver->prov_info_src != SRC_CONFIG_DOC)
    {
        status = NOT_OK;
    }
    else
    {
       prov_info_ver->prov_info_ver.config_doc.config_doc_ver = tlv[TLV_VERSION_INDEX];
    }

    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveTLVOperatorID
 *  Description   : This function would retrieve the operator id from the operatorid TLV
 *                  passed.
 *
 *  Parameters    : UBYTE *tlv
 *                     - Input: The operator id TLV
 *                : PRIV_PROV_OPERATOR_ID *operator_id
 *                     - Input/Output: The operator id would be coped to this
 *                       memory
 *  Changes       : operator_id
 *                       On success the operator id would be coped to this
 *                       memory
 *  Returns       : STATUS
 *
 *****************************************************************************************/
static STATUS RetrieveTLVOperatorID(UBYTE *tlv, PRIV_PROV_OPERATOR_ID *operator_id)
{
    STATUS status = OK;

    memcpy(operator_id->operator_id, &tlv[TLV_OPID_INDEX], tlv[TLV_OPID_LENGTH_INDEX]);

    operator_id->id_length = tlv[TLV_OPID_LENGTH_INDEX];

    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveTLVSIRegionID
 *  Description   : This function would retrieve the SI regionid from the SI regionid
 *                  TLV passed.
 *
 *  Parameters    : UBYTE *tlv
 *                     - Input: The SI regionid TLV
 *                : PRIV_PROV_SI_REGION_ID *si_region_id_info
 *                     - Input/Output: The SI region id would be coped to this
 *                       memory
 *  Changes       : si_region_id_info
 *                       On success the SI region id would be coped to this
 *                       memory
 *  Returns       : STATUS
 *
 *****************************************************************************************/
static STATUS RetrieveTLVSIRegionID(UBYTE *tlv, PRIV_PROV_SI_REGION_ID *si_region_id_info)
{
    STATUS status = OK;

    USHORT *si_region_id;

    si_region_id = (USHORT *)&tlv[TLV_SI_REGION_ID_INDEX];

    si_region_id_info->si_region_id = ntohs(*si_region_id);

    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveTLVRsrcPKG
 *  Description   : This function would retrieve the resource package from the resource
 *                  package TLV passed.
 *
 *  Parameters    : UBYTE *tlv
 *                     - Input: The resource package TLV
 *                : PRIV_PROV_EPG_RSRC_PKG *epg_rsrc_pkg
 *                     - Input/Output: The rsource package information would be copied to
                          this memory
 *  Changes       : epg_rsrc_pkg
 *                       On success the resource package information would be coped to this
 *                       memory
 *  Returns       : STATUS
 *
 *****************************************************************************************/
static STATUS RetrieveTLVRsrcPKG(UBYTE *tlv, PRIV_PROV_EPG_RSRC_PKG *epg_rsrc_pkg)
{
    STATUS status = OK;

    memcpy((void*)epg_rsrc_pkg->filename, (void*)&tlv[TLV_RSRC_PKG_FILENAME_INDEX],
                 (tlv[TLV_RSRC_PKG_LENGTH_INDEX]-1)); /*-1 to preclude the version*/

    epg_rsrc_pkg->filename_len = (tlv[TLV_RSRC_PKG_LENGTH_INDEX]-1);

    epg_rsrc_pkg->version = tlv[TLV_RSRC_PKG_VERSION_INDEX];

    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveTLVSWDLDGroupInfoEx
 *  Description   : This function would retrieve the software download group information
 *                  from the software download TLV passed.
 *
 *  Parameters    : UBYTE *tlv
 *                     - Input: The resource package TLV
 *                : USHORT match_model_index
 *                      - The index of the entry containing the sotware download group
 *                        information for a particular box type inside the sofware
 *                        download TLV
 *                : PRIV_PROV_SW_DLD_STREAM_INFO *sw_dld_stream_ex
 *                     - Input/Output: The software download group information would be
 *                        copied to this memory
 *  Changes       : sw_dld_stream_ex
 *                       On success the software download group information would be
 *                        copied to this memory
 *  Returns       : STATUS
 *
 *****************************************************************************************/
static STATUS RetrieveTLVSWDLDGroupInfoEx(UBYTE *tlv, USHORT match_model_index, PRIV_PROV_SW_DLD_STREAM_INFO *sw_dld_stream_ex)
{
    STATUS status = OK;
    ULONG *group_addr;
    USHORT *group_port;

    sw_dld_stream_ex->group_download_timeout = tlv[TLV_SW_DLD_TIMEOUT_INDEX] & 0x3F;

    group_addr = (USHORT *)&tlv[TLV_SW_DLD_GROUP_ADDR_INDEX];

    sw_dld_stream_ex->source_address_included = 0;

    sw_dld_stream_ex->group_ip_address.inet_address_family = IPV4_ADDRESS_TYPE;

    strcpy(sw_dld_stream_ex->group_ip_address.address_type.ip_v4_address.ip_address,
           (char *)inet_ntoa(*group_addr));

    group_port = (USHORT *)&tlv[TLV_SW_DLD_GROUP_PORT_INDEX];

    sw_dld_stream_ex->group_ip_address.port_no = *group_port;

    sw_dld_stream_ex->filename_len = tlv[match_model_index+2] & 0x3F;

    memcpy(&sw_dld_stream_ex->filename, &tlv[match_model_index+3],
           sw_dld_stream_ex->filename_len);

    return status;
}

static STATUS RetrieveTLVSWDLDGroupInfo(UBYTE *tlv, USHORT match_model_index, IPADDRESS_AND_PORT *sw_dld_multicast_ip)
{
    STATUS status = OK;
    ULONG *group_addr;
    USHORT *group_port;


    group_addr = (USHORT *)&tlv[TLV_SW_DLD_GROUP_ADDR_INDEX];

   sw_dld_multicast_ip->ipaddr.type = IPV4_ADDRESS_TYPE;

   sw_dld_multicast_ip->ipaddr.address.IPv4_Address = *group_addr;

    group_port = (USHORT *)&tlv[TLV_SW_DLD_GROUP_PORT_INDEX];

    sw_dld_multicast_ip->port = ntohs(*group_port);

    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveTLVEMMGroupInfoEx
 *  Description   : This function would retrieve the EMM group information from the
 *                  EMM group info TLV passed.
 *
 *  Parameters    : UBYTE *tlv
 *                     - Input: The EMM group info TLV
 *                : IP_ADDRESS_INFO *emm_group_info
 *                     - Input/Output: The EMM group information would be
 *                        copied to this memory
 *  Changes       : emm_group_info
 *                       On success EMM group information would be copied to this memory
 *  Returns       : STATUS
 *
 *****************************************************************************************/

static STATUS RetrieveTLVEMMGroupInfoEx(UBYTE *tlv, IP_ADDRESS_INFO *emm_group_info)
{
    STATUS status = OK;
    ULONG   *group_addr;
    USHORT *port;

    if(tlv && emm_group_info)
    {
        emm_group_info->inet_address_family = IPV4_ADDRESS_TYPE;

        group_addr = (ULONG *)&tlv[TLV_EMM_GROUP_ADDR_INDEX];

        /**group_addr = ntohl(*group_addr);*/

        strcpy(emm_group_info->address_type.ip_v4_address.ip_address, inet_ntoa(*group_addr));

        port = (USHORT *)&tlv[TLV_EMM_GROUP_PORT_INDEX];

        emm_group_info->port_no = ntohs(*port);;
    }
    else
    {
        status =NOT_OK;
    }

    return status;
}

static STATUS RetrieveTLVEMMGroupInfo(UBYTE *tlv,  IPADDRESS_AND_PORT *ip_group_info)
{
    USHORT status = OK;
    ULONG   *group_addr;
    USHORT *port;

    if(tlv && ip_group_info)
    {
        ip_group_info->ipaddr.type = IPV4_ADDRESS_TYPE;

        group_addr = (ULONG *)&tlv[TLV_EMM_GROUP_ADDR_INDEX];

    ip_group_info->ipaddr.address.IPv4_Address = *group_addr;

        port = (USHORT *)&tlv[TLV_EMM_GROUP_PORT_INDEX];

    ip_group_info->port = ntohs(*port);

    }
    else
    {
        status =NOT_OK;
    }

    return status;
}
/***************************************************************************************
 *
 *  Function Name : RetrieveTLVSIGroupInfoEx
 *  Description   : This function would retrieve the extended SI group information from the
 *                  SI group info TLV passed.
 *
 *  Parameters    : UBYTE *tlv
 *                     - Input: The SI group info TLV
 *                : SI_STREAM_INFO *si_stream_info
 *                     - Input/Output: The extended SI group information would be
 *                        copied to this memory
 *  Changes       : si_stream_info
 *                       On success the extended SI group information would be copied
 *                       to this memory
 *  Returns       : STATUS
 *
 *****************************************************************************************/
static STATUS RetrieveTLVSIGroupInfoEx(UBYTE *tlv, SI_STREAM_INFO *si_stream_info)
{
    USHORT status = OK;
    ULONG   *group_addr;
    USHORT *port;
    USHORT *table_pid;

    if(tlv && si_stream_info)
    {
        si_stream_info->si_group_info.inet_address_family = IPV4_ADDRESS_TYPE;

        group_addr = (ULONG *)&tlv[TLV_SI_GROUP_ADDR_INDEX];

        strcpy(si_stream_info->si_group_info.address_type.ip_v4_address.ip_address,
               inet_ntoa(*group_addr));

        port = (USHORT *)&tlv[TLV_SI_GROUP_PORT_INDEX];

        si_stream_info->si_group_info.port_no = ntohs(*port);

        table_pid = (USHORT *)&tlv[TLV_SI_STREAM_TPID_INDEX];

        si_stream_info->table_pid = ntohs(*table_pid);

        si_stream_info->table_id = tlv[TLV_SI_STREAM_TID_INDEX];
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveTLVSIGroupInfo
 *  Description   : This function would retrieve the SI group information from the
 *                  SI group info TLV passed.
 *
 *  Parameters    : UBYTE *tlv
 *                     - Input: The SI group info TLV
 *                : IP_ADDRESS_INFO *si_group_info
 *                     - Input/Output: The SI group information would be
 *                        copied to this memory
 *  Changes       : si_group_info
 *                       On success the SI group information would be copied
 *                       to this memory
 *  Returns       : STATUS
 *
 *****************************************************************************************/
 static STATUS RetrieveTLVSIGroupInfo(UBYTE *tlv,  IPADDRESS_AND_PORT *ip_group_info)
{
    USHORT status = OK;
    ULONG   *group_addr;
    USHORT *port;

    if(tlv && ip_group_info)
    {
        ip_group_info->ipaddr.type = IPV4_ADDRESS_TYPE;

        group_addr = (ULONG *)&tlv[TLV_SI_GROUP_ADDR_INDEX];

        ip_group_info->ipaddr.address.IPv4_Address = *group_addr;

        port = (USHORT *)&tlv[TLV_SI_GROUP_PORT_INDEX];

         ip_group_info->port = ntohs(*port);
    }
    else
    {
        status =NOT_OK;
    }

    return status;
}

/***************************************************************************************
 *
 *  Function Name : RetrieveTLVServerInfo
 *  Description   : This function would retrieve the server information from the
 *                  server TLV passed.
 *
 *  Parameters    : UBYTE *tlv
 *                     - Input: The server info TLV
 *                : PRIV_PROV_SERVER_INFO *server_info
 *                     - Input/Output: The server information would be
 *                        copied to this memory
 *  Changes       : server_info
 *                       On success the server information would be copied
 *                       to this memory
 *  Returns       : STATUS
 *
 *****************************************************************************************/
static STATUS RetrieveTLVServerInfo(UBYTE *tlv, PRIV_PROV_SERVER_INFO *server_info)
{
    UBYTE value_len = 0;
    UBYTE *serv_path = NULL;
    UBYTE bytes_processed = 0;
    STATUS prov_ret_status = NOT_OK;
    UBYTE j = 0;

    serv_path = &tlv[TLV_SERVER_ADDRESS_INDEX];
    value_len = tlv[TLV_LENGTH_FIELD_INDEX]-3;     /*-3 so that we get the length of the address field alone*/

    server_info->timeout = tlv[TLV_SERVER_TIMEOUT_INDEX];
    server_info->retries = tlv[TLV_SERVER_RETRIES_INDEX];

    /* Protocol is empty */
    if((bytes_processed < value_len) && (serv_path[bytes_processed] == '/'))
    {
        server_info->protocol[0] = '\0';
        CFGDOC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RetrieveTLVServerInfo",
                "protocol str empty"));

    }
    /* protocol name is present, copy it */
    else
    {
        j = 0;
        while((bytes_processed < value_len) && (serv_path[bytes_processed] != ':'))
        {
            server_info->protocol[j++] = serv_path[bytes_processed++];
        }

        /* add string terminating character */
        server_info->protocol[j] = '\0';
        bytes_processed++;
    }


    /* Check if server name is present */
    if((bytes_processed < value_len) && (serv_path[bytes_processed] == '/'))
    {
        /* Skip the leading "//" string */
        bytes_processed = bytes_processed + 2;

        /* Initialise the loop variable to 0 */
        j = 0;
        while((bytes_processed < value_len) && (serv_path[bytes_processed] != '/')
               && (serv_path[bytes_processed] != ':'))
        {
            server_info->server[j++] = serv_path[bytes_processed++];
        }

        /* add string terminating character */
        server_info->server[j] = '\0';
    }
    else
    {
        server_info->server[0] = '\0';
        CFGDOC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RetrieveTLVServerInfo",
                "server str empty"));
    }

    /* Check if port number is present */
    if( (bytes_processed < value_len) && (serv_path[bytes_processed] == ':'))
    {
        /* Skip the leading ':' character */
        bytes_processed++;

        /* Initialise the loop variable to 0 */
        j = 0;

        while((bytes_processed < value_len) && (serv_path[bytes_processed] != '/'))
        {
            server_info->port[j++] = serv_path[bytes_processed++];
        }

        /* add string terminating character */
        server_info->port[j] = '\0';
    }
    else
    {
        server_info->port[0] = '\0';
        CFGDOC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RetrieveTLVServerInfo",
                "port str empty"));

    }


    /* Check if parameter str is present */
    if((bytes_processed < value_len) && (serv_path[bytes_processed] == '/'))
    {

        /* Initialise the loop variable to 0 */
        j = 0;

        while(bytes_processed < value_len)
        {
            server_info->parameter[j++] = serv_path[bytes_processed++];
        }

        /* add string terminating character */
        server_info->parameter[j] = '\0';
    }
    else
    {
        server_info->parameter[0] = '\0';
        CFGDOC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RetrieveTLVServerInfo",
                "parameter str empty"));
    }

    if(('\0' != server_info->protocol[0])
        || ('\0' != server_info->server[0])
        || ('\0' != server_info->port[0])
        || ('\0' != server_info->parameter[0])
    )
    {
        prov_ret_status = OK;
    }

    return prov_ret_status;
}

/*******************************************************************************
 *
 *  Function Name : GetNextMatchingTLV
 *  Description   : This function would retrieves the first TLV matching the TAG passed
 *                  from the configuration document
 *
 *  Parameters    : UBYTE *raw_config_doc
 *                :     - Input: The configuration document binary
 *                : USHORT config_doc_size
 *                     - Input: The size of the config document binary passed
 *                : UBYTE tag
 *                     - Input: The TAG value identifies the server information in
 *                              the configuration document
 *                : ULONG conf_doc_index
 *                      - Input: The offset inside the config doc to start searching
 *
 *  Changes       : Nothing
 *
 *  Returns       : ULONG
 *                      - The offset of the TLV matching the TAG passed
 *
 ******************************************************************************/

static ULONG GetNextMatchingTLV(UBYTE *raw_config_doc, ULONG conf_doc_index,
                                USHORT config_doc_size, UBYTE tag)
{
    ULONG cfg_doc_index = CONFIG_DOC_INVALID_INDEX;

    while(conf_doc_index < config_doc_size)
    {
        if(raw_config_doc[conf_doc_index] == tag)
        {
            cfg_doc_index = conf_doc_index;
            break;
        }
        else
        {
            conf_doc_index = conf_doc_index + raw_config_doc[conf_doc_index + 1]
                             + CONFIG_DOC_TAG_FIELD_SIZE + CONFIG_DOC_LENGTH_FIELD_SIZE;
        }
    }

    return (cfg_doc_index);
}
#endif /*ENABLE_CONFIG_DOC_SUPPORT*/

