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
 *
 * File :        cds_ssm.h
 */

#ifndef CDS_SSM_H_
#define CDS_SSM_H_

#include <stdint.h>
#include <stddef.h>

#include "system_common.h"
#include "systemutil_xml.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_SSM CDS server SSM wrapper
 * @ingroup UMS_CDS_SERVER
 *
 * The modules in this section wrap common SSM functions to add the MediaServer
 * device, register the CDS service and register callbacks for the supported CDS
 * actions. It it not a generic wrapper and registers CDS action callbacks.
 */

/** @addtogroup UMS_CDS_SSM
 * @{
 */

/** Initialises the SSM UPnP interface and registers a CDS device and service with SSM.
 *
 *  If proprietary CDS actions have been defined then \p serv_desc_filename
 *  must define the filename of the CDS service description XML file that
 *  contains the standard actions/state variables as well as the proprietary
 *  ones.
 *
 *  If no proprietary CDS actions/state variables have been defined then
 *  \p serv_desc_filename should be set to NULL to indicate that the default
 *  file should be used.
 *
 * @param[in] serv_desc_filename - CDS Service Description XML filename
 * @retval #UMS_STATUS_OK
 * @retval #UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CDSS_SSM_Init(const char *serv_desc_filename);

/** Uninitialises the SSM UPnP interface. Opposite of UMS_CDSS_SSM_Init().
 *
 * @retval #UMS_STATUS_OK
 * @retval #UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CDSS_SSM_Term(void);

/** Start SSM CDS server advertisement.
 *
 * @retval #UMS_STATUS_OK
 * @retval #UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CDSS_SSM_Start(void);

/** Stop SSM CDS server advertisement. Opposite of UMS_CDSS_SSM_Term().
 *
 * @retval #UMS_STATUS_OK
 * @retval #UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CDSS_SSM_Stop(void);


/** Send action result to an asynchronous request.
 *
 * @param[in] action_name - name of the action
 * @param[in] action_request - original iXML request node.
 * @param[out] action_result - outgoing iXML result node.
 * @param[out] error_code - UPNP error code.
 * @param[out] error_text - error text.
 * @param[in] cookie - request identifying cookie.
 *
 * @retval #UMS_STATUS_OK
 * @retval #UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CDSS_SSM_SendResponse(const char *action_name,
                                        SYSTEMUTIL_XML_Node_t action_request,
                                        SYSTEMUTIL_XML_Node_t action_result,
                                        int32_t error_code,
                                        const char *error_text,
                                        void *cookie);

/** Send action result to an asynchronous request.
 *
 * @param[in] num_variables - number of variables to set
 * @param[in] p_names - list of pointers to name strings.
 * @param[in] p_values - list of pointers to value strings.
 *
 * @retval #UMS_STATUS_OK
 * @retval #UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CDSS_SSM_SetStateVars(size_t num_variables,
                                        const char **p_names,
                                        const char **p_values);

/** Register an asynchronous action.
 *
 * Used to register a vendor (proprietary) action.
 *
 * @param[in] action_name - name of the proprietary action
 * @pre This can only be called before UMS_CDSS_SSM_Start() is called.
 */
SYSTEM_STATUS UMS_CDSS_SSM_RegAsyncVendorAction(const char *action_name);

/** @} */

/** @endcond */
#endif /* CDS_SSM_H_ */
