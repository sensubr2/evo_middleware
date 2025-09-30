/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef CDS_PRIV_H
#define CDS_PRIV_H

#include <stdint.h>

#include "systemutil_xml.h"

#include "ums_common.h"
#include "ums_bit_array.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_SSM_ACTIONS CDS server SSM Action functions
 * @ingroup UMS_CDS_SERVER
 *
 * These functions are invoked in the action callbacks registered with SSM. The
 * async action functions post an event to the CDS thread so they are processed in
 * the context of UMS CDS.
 */

/** @addtogroup UMS_CDS_SSM_ACTIONS
 * @{
 */

void UMS_CDSS_Async_Action_Browse(SYSTEMUTIL_XML_Node_t action_request,
                                  SYSTEMUTIL_XML_Node_t action_result,
                                  void *cookie);

void UMS_CDSS_Async_Action_Search(SYSTEMUTIL_XML_Node_t action_request,
                                  SYSTEMUTIL_XML_Node_t action_result,
                                  void *cookie);

void UMS_CDSS_Async_Action_DestroyObject(const char *action_name,
                                         SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         void *cookie);

void UMS_CDSS_Async_Action_UpdateObject(const char *action_name,
                                        SYSTEMUTIL_XML_Node_t action_request,
                                        SYSTEMUTIL_XML_Node_t action_result,
                                        void *cookie);

void UMS_CDSS_Async_Action_GetSysUpdID(SYSTEMUTIL_XML_Node_t action_request,
                                       SYSTEMUTIL_XML_Node_t action_result,
                                       void *cookie);

void UMS_CDSS_Sync_Action_GetSearchCaps(SYSTEMUTIL_XML_Node_t action_request,
                                        SYSTEMUTIL_XML_Node_t action_result,
                                        int32_t *p_error_code,
                                        char **p_error_text);

void UMS_CDSS_Sync_Action_GetSortCaps(SYSTEMUTIL_XML_Node_t action_request,
                                      SYSTEMUTIL_XML_Node_t action_result,
                                      int32_t *p_error_code,
                                      char **p_error_text);

void UMS_CDSS_Sync_Action_GetFeatureList(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         int32_t *p_error_code,
                                         char **p_error_text);

void UMS_CDSS_Async_Action_VendorAction(const char *action_name,
                                        SYSTEMUTIL_XML_Node_t action_request,
                                        SYSTEMUTIL_XML_Node_t action_result,
                                        void *cookie);

void UMS_CDSS_Async_Action_DeleteRes(const char *action_name,
                                     SYSTEMUTIL_XML_Node_t action_request,
                                     SYSTEMUTIL_XML_Node_t action_result,
                                     void *cookie);

void UMS_CDSS_Async_Action_Transform(const char *action_name,
                                     SYSTEMUTIL_XML_Node_t action_request,
                                     SYSTEMUTIL_XML_Node_t action_result,
                                     void *cookie);


/** @} */

/** @endcond */

#endif /* CDS_PRIV_H */
