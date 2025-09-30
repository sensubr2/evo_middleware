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
 * File :        ums_c_mock.h
 * Description : UMS client mock interfaces
 *
 * This file provides the interfaces to prepare and start the UMS mock client
 */

#ifndef UMS_C_MOCK_H_INCLUDED
#define UMS_C_MOCK_H_INCLUDED

#include <stdbool.h>

#include "systemutil_xml.h"
#include "systemutil_xml_private.h"
#include "ixml.h"

/** Prepares the UMS mock client for CDS
 *
 *
 * @param[in] testconfig_fn - Name of the test config XML file
 * @param[in] serv_desc_fn - Name of service description file name
 *
 * @return 0 : If was successful in preparing the UMS mock client
 * @return 1 : If failure to prepare the UMS mock client
 */
int TH_PrepareUmsCDSConfig(const char *testconfig_fn, const char *serv_desc_fn);

/** Does the cleanup of UMS test harness configuration
 *
 *
 */
void TH_CleanupUmsCDSConfig(void);

/** Get the client property ID that was registered with UMS during
 *  the mock initialisation
 *
 * @param[in] property : Property string for which the client prop id is to be retrieved
 *
 * @return client_prop_id - If the client property id was found .
 * @return NULL - If failed to find the client prop id
 */

char *TH_GetRegisteredClientPropId(const char *property);

/** Get the UMS property ID of the client property id that was registered with UMS
 *  during the mock initialisation.
 *
 * @param[in] property : Client property string for which the UMS prop id is to be retrieved.
 *
 * @return Equivalent UMS property id or UMS_CDS_UNDEFINED_PROP_ID if not registered.
 */
uint32_t TH_GetRegUmsPropIdByClientProp(const char *property);

/** Get the UMS property ID of the specified property that was registered with
 *  UMS during the mock initialisation
 *
 * @param[in] qname : fully qualified property name string
 * @param[in] qattr : fully qualified property attribute string. Set to empty
 *                    string i.e. "" if there is no attribute.
 *
 * @return Equivalent UMS property id or UMS_CDS_UNDEFINED_PROP_ID if not registered.
 */
uint32_t TH_GetRegUmsPropIdByPropName(const char *qname, const char *qattr);

/** Get the container priv data that was registered with UMS during
 *  the mock initialisation
 *
 * @param[in] cont_name : container name for which the priv data is requested
 *
 * @return : void * - container priv data
 */
void *TH_GetRegisteredContPriv(const char *cont_name);

/** Get the priv data for the specified external container.
 *
 * @param[in] ext_cont_name : external container name
 *
 * @return : void * - container priv data
 */
void *TH_GetExternalContPriv(const char *ext_cont_name);

/** Get the item type id for the named type that was registered with UMS during
 *  the mock initialisation.
 *
 *  @param[in] item_type_name - name of item type.
 *
 *  @return equivalent type id or #UMS_CDS_INVALID_ITEM_TYPE if item is not
 *  registered.
 */
uint32_t TH_GetRegisteredItemType(const char *item_type_name);

/** Get the container type id for the named type that was registered with UMS during
 *  the mock initialisation.
 *
 *  @param[in] cont_type_name - name of container type.
 *
 *  @return equivalent type id or #UMS_CDS_INVALID_CONT_TYPE if type is not
 *  registered.
 */
uint32_t TH_GetContainerType(const char *cont_type_name);

/** Get the item type of objects in this container.
 *
 * @param[in] item_node - item to get type of.
 * @param[in] cont_name - container name
 * @param[out] item_type - type oj objects in container.
 *
 * @returns : true - Successfully found the item type corresponding to the name.
 * @returns : false - Failed to find the item type corresponding to the name.
 */

bool TH_GetItemType(IXML_Node *item_node, const char *cont_name, uint32_t *item_type);

/** Checks whether the priv data passed is a valid container priv data of any of
 *  the registered containers or is the priv for an external container.
 *
 * @param[in] priv - container priv data
 *
 * @return true - If it is a valid priv data.
 * @return false - If it is not a valid priv data.
 */
bool TH_IsRegisteredContPriv(void *priv);

/** Checks if the specified container is an external container according to the
 *  loaded database file.
 *
 *  @param[in] cont_name - container to check.
 *  @return true - If it is an external container.
 *  @return false - If it is not an external container.
 */
bool TH_IsExternalContainer(const char *cont_name);

/** Checks whether the priv data passed is a valid state variable priv that was
 *  registerd with UMS_CDS_RegisterStVar
 *
 * @param[in] priv - state variable priv data
 *
 * @return true - If it is a valid priv data.
 * @return false - If it is not a valid priv data.
 */
bool TH_IsRegisteredStVarPriv(void *priv);

/** Checks whether the priv data passed is a valid priv data of any of
 *  vendor actions configured by UMS mock client
 *
 * @param[in] priv - vendor action priv data
 *
 * @return true - If it is a valid priv data.
 * @return false - If it is not a valid priv data.
 */
bool TH_IsRegisteredVendorActionPriv(void *priv);

/** Gets the private data for a registered container.
 *
 * @param[in] cont_name - registered container name.
 *
 * @return priv for registered container or NULL if not found or error.
 */
void *TH_GetContPriv(const char *cont_name);

/** Gets and stores the names of the external containers from the supplied
 *  database file.
 *
 *  @param[in] db_doc - test suite database file.
 *
 *  @return true - Successfully configured external containers.
 *  @return false - Failed to configure external containers.
 */
bool TH_ConfigExternalContainers(IXML_Document *db_doc);

#endif /* UMS_C_MOCK_H_INCLUDED */
