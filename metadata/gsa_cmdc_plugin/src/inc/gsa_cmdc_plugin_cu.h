/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA CMDC Plugin
*  Task/Module Name    : Content Utility Related Plugin prototypes
*  File Name           : gsa_cmdc_plugin_cu.h
*  Author              : Dilip Kumar
*  Originated          : 22/08/2012
*
*  Description         :
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _GSA_CMDC_PLUGIN_CU_H_
#define _GSA_CMDC_PLUGIN_CU_H_

#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
/*****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetCMDCContentIdStr
*
******************************************************************************/
/*!
*  \brief           This function will get content id string from CMDC Content
*                   id sys locator.
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*
*  \return          Valid string reference - if success
*                   NULL - if failure.
******************************************************************************/
uint8_t *GSA_CMDC_Plugin_GetCMDCContentIdStr(CMDC_API_Object_Handle content_handle);

/*****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetCMDCContentInstanceIdStr
*
******************************************************************************/
/*!
*  \brief           This function will get content instance id string from CMDC
*                   Content instance id sys locator.
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*
*  \return          Valid string reference - if success
*                   NULL - if failure.
******************************************************************************/
uint8_t *GSA_CMDC_Plugin_GetCMDCContentInstanceIdStr(CMDC_API_Object_Handle content_handle);

/*****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateContentIdentifier
*
******************************************************************************/
/*!
*  \brief           This function will create Content identifier for CMDC
*                   contents based on GSA result element type.
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*  \param[out]      search_elem - Reference of search result element.
*
*  \return          None
******************************************************************************/
void GSA_CMDC_Plugin_CreateContentIdentifier(CMDC_API_Object_Handle content_handle,
                                             GSA_RESULT_ELEM *search_elem);

/*****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCUContentIdentifierFilters
*
******************************************************************************/
/*!
*  \brief           This function will set list of content identifiers to CMDC.
*
*  \param[in]       p_gsa_content_identifier - Reference to the list of content identifiers.
*  \param[in]       p_operation_criteria - Criteria for performing operation.
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - if invalid param or memory allocation failure
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetCUContentIdentifierFilters(GSA_CONTENT_IDENTIFIER_LIST *p_gsa_content_identifier,
                                                                         GSA_CMDC_PLUGIN_OPERATION_CRITERIA *p_operation_criteria);

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCUContentGroupIDFilter
*
******************************************************************************/
/*!
*  \brief           This function will set content group id filter to CMDC after
*                   extracting content id from content identifier.
*
*  \param[in]       bag_str_param - Reference to GSA parambag parameter.
*  \param[in/out]   operation_criteria - Reference to operation criteria.
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - if failure.
*                   GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM - if invalid params are
*                                                          provided
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetCUContentGroupIDFilter(GSA_PARAMETER_BAG_PARAMETER *bag_str_param,
                                                                     GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria);

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateParentGroupContentIdentifier
*
******************************************************************************/
/*!
*  \brief           This function will get content's parent group content id
*                   in content-utility content-identifier format.
*
*  \param[in]       content_handle - Handle of CMDC Content object
*                   out_str - content-identifer (responbility of caller to free it)
*                   out_str_len - length of the content-identifier
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_FAILED - if failure.
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_CreateParentGroupContentIdentifier(CMDC_API_Object_Handle content_handle,
                                                                              uint8_t **out_str,
                                                                              uint32_t *out_str_len);

#endif /* EVOLUTION_GSA_CMDC_PLUGIN_CONFIG */

#endif /* _GSA_CMDC_PLUGIN_CU_H_ */

