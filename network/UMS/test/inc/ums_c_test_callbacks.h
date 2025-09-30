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
 * File :        ums_c_test_callbacks.h
 *
 * This file provides the interfaces to get the test call back functions used
 * in Test harness
 */

#ifndef UMS_C_TEST_CALLBACKS_H_INCLUDED
#define UMS_C_TEST_CALLBACKS_H_INCLUDED

#include <stdint.h>
#include <stdbool.h>

#include "systemutil_xml.h"

#include "ums_cds.h"
#include "ums_cds_callbacks.h"
#include "ums_scp_tree.h"
#include "ixml.h"

#define MAX_PROP_NAME_LEN (32u)
#define MAX_ATTR_NAME_LEN (32u)


struct th_st_var_cb_list
{
    UMS_CDS_GetStVar get_cb;
    UMS_CDS_FreeStVar free_cb;
    UMS_CDS_StVarUpdate update_cb;
};

struct th_write_prop
{
    char *property;
    char *value;
};

/** Contains details of whether browse/search start/end callbacks have been called */
struct th_browse_search_cb_status
{
    bool start_browse_cb_called;
    bool end_browse_cb_called;
    bool start_search_cb_called;
    bool end_search_cb_called;
};

typedef void (*Test_Search_filter_Cb)(const UMS_String search_criteria);

typedef void (*Test_Sort_criteria_Cb)(const struct UMS_CDS_SortCriteria *criteria);


/** Gets the list of container callback functions to be used to register with
 *  UMS. The test harness would be calling this whenever the UMS initial
 *  configuration is setup. This is to facilitate overriding of the callbacks
 *  if necessary through a set() method
 *
 * @param[out] callbacks - pointer to a structure to hold the list of callbacks
 */

void TH_GetContainerCallbacks(struct UMS_CDS_ContainerCbs *callbacks);

/** Gets the list of item callback functions to be used by the Test Harness
 *
 *
 * @param[out] callbacks - pointer to a structure to hold the list of callbacks
 */
void TH_GetItemCallbacks(struct UMS_CDS_ItemCbs *callbacks);

/** Gets the list of property callback functions to be used by Test Harness
 *
 *
 * @param[out] callbacks - pointer to a structure to hold the list of callbacks
 */
void TH_GetPropertyCbs(struct UMS_CDS_PropertyCbs *prop_cb);

/** Gets the list of container state variable function to be used by Test Harness
 *
 *
 * @param[in] callbacks - pointer to a structure to hold the list of callbacks
 */

void TH_GetStVariableCbs(struct th_st_var_cb_list *cb_list);

/** Gets the vendor action callback function to be used by Test Harness
 *
 *
 * @param[in] callbacks - pointer to hold the callback function
 */

void TH_GetVendorActionCb(UMS_CDS_VendorAction *action_cb);

/** Initialises the test database
 *
 *
 * @param[in] test_database_file - name of the test database XML file
 * @return 0 : If successful in preparing UMS mock client database.
 * @return 1 : If failed to prepare UMS mock client database.
 */
int TH_PrepareUmsCDSDb(const char *test_database_file);

/** Cleans up the test database
 *
 * @return 0 : If successful in cleaning up UMS mock client database.
 * @return 1 : If failed to clean up UMS mock client database.
 */
int TH_CleanupUmsCDSDb(void);

/** Sets the test case id that is currently being executed.
 *
 *
 * @param[in] testcase_id - test case id
 */
void TH_Set_TestCase_id(uint32_t testcase_id);

/** Gets the sort criteria corresponding to the priv passed.
 *  priv is the priv specified in the UMS_CDS_RegisterContainer call.
 *  This function can be used by the test case to validate the sort criteria
 *  passed by UMS to the client . The UMS mock client assumes that only one
 *  sort criteria will be used per container at any point of time.
 *
 * @param[in] priv : will be the container name.
 */
struct UMS_CDS_SortCriteria *TH_GetSortCriteria(void * priv);

/** Sets the search filter callback function with the UMS mock client.
 *  This callback function will be set by the Testcase if it wants to validate
 *  the search criteria parse tree.
 *  If it is set then UMS mock client will call this when the
 *  UMS_SCP_CdsGetObjectFilter callback is called by UMS else it will ignore
 *  the parse tree.
 *
 * @param[in] cb - callback to be set
 */
void TH_SetSearchFilterCb(Test_Search_filter_Cb cb);

/** Sets the sort criteria callback function with the UMS mock client.
 *  This callback function will be set by the Testcase if it wants to validate
 *  the sort criteria
 *  If it is set then UMS mock client will call this when the
 *  UMS_CDS_SortCriteriaToSortOrder callback is called by UMS
 *
 * @param[in] cb - callback to be set
 */
void TH_SetSortCriteriaCb(Test_Sort_criteria_Cb cb);

/** Sets the custom CDS filter processing callback function with the UMS mock client.
 *  This callback function will be set by the testcase if it wants to validate
 *  the processing of the CDS filter by the UMS client. In the mock this defaults
 *  to NULL i.e. no custom processing.
 *
 * @param[in] cb - callback to be set
 */
void TH_SetUpdateCdsFilterCb(UMS_CDS_UpdateCDSFilter cb);

/** Gets the container-id corresponding to the container name
 *
 * @param[in] cont_name - container name
 * @param[out] cont_id - container id
 *
 * @returns : true - If successfully found the cont id corresponding to the name
 * @returns : false - If failed to find the cont id corresponding to the name
 */
bool TH_GetContainerid(const char *cont_name, uint32_t *cont_id);

/** Allows the test case to set the CDS id params which will be used in
 * test_handle_cds_id callback to validate the params returned by UMS.
 *
 * @param[in] obj_id - obj_id of the item
 * @param[in] item_type - expected item type.
 * @param[in] payload - payload contained in the call UMS_CDS_DispatchToCdsIdHandler
 * @param[in] priv - priv data passed in UMS_CDS_RegisterContainer
 */
void TH_SetHandleCdsIdParams(const UMS_String obj_id,
                             uint32_t item_type,
                             void *payload,
                             void *priv);

/** Sets the expected value of the update commit callback. The UMS mock client
 *  will check this value against that passed via the update commit callback.
 *
 * @param[in] result - expected value of the update commit callback.
 */
void TH_SetUpdateCommitResult(bool result);

/** Sets an array for the expected values for the write property callback.
 *
 * @param[in] num_writes - number of entries in \p writes array.
 * @param[in] writes - array of expected properties, values for write callback.
 *
 * @note After running a test which validates writes, this should be called
 * again with \p num_writes set to 0 to disable checking.
 *
 * Copies of the supplied strings are not taken, so they need to remain valid
 * for the duration of the test.
 */
void TH_SetWriteProperties(uint32_t num_writes, const struct th_write_prop *writes);

/** Sets an array for the expected deleted properties for the delete property callback.
 *
 * @param[in] num_deletes - number of entries in \p delete_props array.
 * @param[in] delete_props - array of expected property strings for delete callback.
 *
 * @note After running a test which validates deletes, this should be called
 * again with \p num_deletes set to 0 to disable checking.
 *
 * Copies of the supplied strings are not taken, so they need to remain valid
 * for the duration of the test.
 */
void TH_SetDeleteProperties(uint32_t num_deletes, const char * const delete_props[]);

/** Allows the test case to set the cont_id and state variable priv
 * used in test_update_st_var to validate the params returned by UMS.
 *
 * @param[in] cont_id - container id.
 * @param[in] priv - priv data passed in UMS_CDS_RegisterStVar
 */
void TH_SetStVarValues(uint32_t cont_id, void *st_var_priv);

/** Allows the test case to get the current state variable value of the vendor
 *  specific state variable.
 *
 *  @return : char * - The state variable string
 */
char *TH_GetStVarValue(void);

/** Returns details of whether browse/search start/end callbacks were invoked.
 *
 *  @return Pointer to structure containing details of whether browse/search
 *  start/end callbacks were invoked.
 */
const struct th_browse_search_cb_status *TH_GetBrowseSearchCbStatus(void);

/** Clears the status of the browse/search start/end callbacks. */
void TH_ClearBrowseSearchCbStatus(void);

/** Allows the test case to set the Vendor action params which will be used in
 * test_vendor_ac_cb callback to validate the params returned by UMS.
 *
 * @param[in] action_request - the action request node.
 *
 */
void TH_SetVendorActionParams(SYSTEMUTIL_XML_Node_t action_request);

/** Creates a list from a node list. Currently only used for the update data tests.
 *
 * @param[in] node_list - node list to create UMS list from.
 * @param[in] cont_name - name of container associated with list.
 * @return UMS list.
 */
UMS_CDS_LIST_HANDLE TH_CreateList(IXML_NodeList *node_list,
                                  const char *cont_name);

/** Allows a test case to set the parameters to be returned by the UMS_CDS_GetUpdatedExtConts()
 *  callback.
 *
 *  @param[in] ext_cont_updates - array of external container updates.
 *  @param[in] number_of_updates - number of elements (updates) in \p ext_cont_updates.
 *  @param[in] ext_cont_updates_cb_status - status to be returned by UMS_CDS_GetUpdatedExtConts()
 */
void TH_SetExtContUpdateParams(const struct UMS_CDS_ExtContainerUpdate *ext_cont_updates,
                               uint32_t ext_cont_num_updates,
                               SYSTEM_STATUS ext_cont_updates_cb_status);

/** Sets the expected values for the secure key buffer and its length for the
 *  DestroyObject and UpdateObject callback.
 *
 *  @param[in] exp_secure_key_buffer - buffer containing expected binary secure key
 *                                     or NULL.
 *  @param[in] exp_secure_key_buffer_len - expected size of buffer containing
 *                                         binary secure key.
 */
void TH_SetDestroyUpdateObjExpSecureKey(const uint8_t *secure_key_buffer,
                                        uint32_t secure_key_buffer_len);

#endif /* UMS_C_TEST_CALLBACKS_H_INCLUDED */
