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

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "ustring.h"

#include "system_common.h"

#include "CUnit.h"
#include "TestDB.h"
#include "cds_containers.h"
#include "cds_dispatcher.h"
#include "ums_common_priv.h"
#include "ums_test.h"
#include "ums.h"
#include "ums_bit_array.h"
#include "ums_cds.h"
#include "ums_dxml.h"
#include "ums_mem.h"

#include "profile_cfg.h"
#include "ixml.h"
#include "ssm_upnp_mock.h"


#define UPNP_SOAP_E_ACTION_SUCCESS          0
#define UPNP_SOAP_E_ACTION_FAILED           501

static uint32_t f_num_free_priv_calls = 0u;
static void *f_priv = NULL;

/* contains the expected container id string to be passed into
 * get_ext_cont_update_id callback */
static char *f_exp_cont_id_str = NULL;

/* set to true if get_ext_cont_update_id is called */
static bool f_get_ext_cont_update_id_called = false;

/* set to true if get_ext_cont_upd_id_str is called */
static bool f_get_ext_cont_upd_id_str_called = false;

/* update id to be returned by get_ext_cont_update_id */
static uint32_t f_get_ext_cont_update_id = 0u;

/* update id string to be returned by get_ext_cont_upd_id_str */
static char *f_upd_id_str = NULL;

static void free_priv(void *priv)
{
    f_priv = priv;
    f_num_free_priv_calls++;
}

static int32_t dummy_get_ext_cont_upd_id(const UMS_String container_id_str,
                                         uint32_t *update_id)
{
    UNUSED(container_id_str);
    UNUSED(update_id);
    return UPNP_SOAP_E_ACTION_SUCCESS;
}

static void dummy_get_ext_cont_upd_id_str(char **update_str, size_t *str_len)
{
    UNUSED(update_str);
    UNUSED(str_len);
}

static int32_t get_ext_cont_update_id(const UMS_String container_id_str,
                                      uint32_t *update_id)
{
    f_get_ext_cont_update_id_called = true;

    if (container_id_str == NULL)
    {
        CU_FAIL("External container id string is NULL");
    }
    else
    {
        CU_ASSERT(strcmp((char *)container_id_str, f_exp_cont_id_str) ==  0);
    }

    *update_id = f_get_ext_cont_update_id;

    return UPNP_SOAP_E_ACTION_SUCCESS;
}

static void get_ext_cont_upd_id_str(char **update_str, size_t *str_len)
{
    f_get_ext_cont_upd_id_str_called = true;

    if (update_str == NULL)
    {
        CU_FAIL("update_str is NULL");
    }
    else if (str_len == NULL)
    {
        CU_FAIL("str_len is NULL");
    }
    else
    {
        *update_str = f_upd_id_str;
        *str_len = strlen(f_upd_id_str);
    }
}

static int start_UMS_cont(void)
{

    int retval = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        mock_ssm_upnp_init();

        if (UMS_Init(NULL) == UMS_STATUS_OK)
        {
            if (UMS_CDS_Init(NULL) == UMS_CDS_STATUS_OK)
            {
                if (UMS_CDSS_CONT_Term() == UMS_STATUS_OK)
                {
                    retval = 0;
                }
                else
                {
                    (void)UMS_CDS_Term();
                    (void)UMS_Term();
                }
            }
            else
            {
                (void)UMS_Term();
            }
        }

        if (retval == 1)
        {
            mock_ssm_upnp_term();
        }
    }

    return retval;
}

static int stop_UMS_cont(void)
{
    int retval = 0;

    /* tests will init and term Container so need to do another init as
     * UMS will do a prop term. */
    if (UMS_CDSS_CONT_Init(free_priv,
                           dummy_get_ext_cont_upd_id,
                           dummy_get_ext_cont_upd_id_str) != UMS_STATUS_OK)
    {
        retval = 1;
    }

    if (UMS_CDS_Term() != UMS_CDS_STATUS_OK)
    {
        retval = 1;
    }

    if (UMS_Term() != UMS_STATUS_OK)
    {
        retval = 1;
    }

    mock_ssm_upnp_term();

    return retval;
}

static void test_container_init(void)
{
    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_container_add(void)
{
    struct cdss_container cont;
    uint32_t container_number;
    uint32_t reg_cont_id;

    cont.cont_id_str = NULL;
    cont.parent_id = UMS_CDS_INVALID_CONTAINER_ID;
    cont.priv = (void*)0xDEADBEEF;
    cont.bound_item_type = 0u;
    cont.restricted = false;
    cont.searchable = false;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(
            &cont,
            UMS_CDS_ROOT_CONTAINER_ID,
            &container_number)));
    CU_ASSERT_EQUAL(container_number, 0u);

    /* verify the container is registered */
    reg_cont_id = UMS_CDSS_CONT_GetRegisteredId(U("0"));
    CU_ASSERT_EQUAL(reg_cont_id, 0u);

    f_priv = NULL;
    f_num_free_priv_calls = 0u;

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));

    /* check the free priv callback ocurred */
    CU_ASSERT_EQUAL(f_priv, (void*)0xDEADBEEF);
    CU_ASSERT_EQUAL(f_num_free_priv_calls, 1u);
}

static void test_container_in_use(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont2 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont3 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true, false};

    uint32_t cont_num_1;
    uint32_t cont_num_2;
    uint32_t cont_num_3;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    /* root container add should succeed */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_addContainer(&cont1,
                                       UMS_CDS_ROOT_CONTAINER_ID,
                                       &cont_num_1)));

    /* adding container with ID 1 should succeed */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_addContainer(&cont2,
                                       1u,
                                       &cont_num_2)));
    CU_ASSERT(cont_num_2 == 1u);

    /* adding another container with ID 1 should succeed but return a different
     * ID */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_addContainer(&cont3,
                                       1u,
                                       &cont_num_3)));
    CU_ASSERT(cont_num_3 != 1u);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));

}
static void test_container_fixed_id(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont2 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true, false};

    uint32_t cont_num_1;
    uint32_t cont_num_2;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    /* root container add should succeed */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_addContainer(&cont1,
                                       UMS_CDS_ROOT_CONTAINER_ID,
                                       &cont_num_1)));

    /* adding container with ID 1 should succeed */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_addContainer(&cont2,
                                       1u,
                                       &cont_num_2)));
    CU_ASSERT(cont_num_2 == 1u);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_dynamic_static_cont_id(void)
{
    uint32_t cont_num_1;
    uint32_t cont_num_2;
    uint32_t cont_num_3;
    uint32_t cont_num_4;
    uint32_t cont_num_5;

    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont2 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, false, false};
    struct cdss_container cont3 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont4 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont5 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true, false};

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &cont_num_1)));
    CU_ASSERT_EQUAL(cont_num_1, UMS_CDS_ROOT_CONTAINER_ID);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont2,
                               1u,
                               &cont_num_2)));
    CU_ASSERT_EQUAL(cont_num_2, 1u);

    /* First two containers added were statically assigned container ids.
       The next three are dynamically assigned so we need to check that ids 0
       and 1 are not dynamically assigned. */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont3,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_3)));
    CU_ASSERT_EQUAL(cont_num_3, 2u);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont4,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_4)));
    CU_ASSERT_EQUAL(cont_num_4, 3u);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont5,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_5)));
    CU_ASSERT_EQUAL(cont_num_5, 4u);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_add_remove_many_containers(void)
{
    uint32_t cont_num;
    int32_t cont_id;
    struct cdss_container root_cont = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                       UMS_CDS_INVALID_ITEM_TYPE, true, false};
    struct cdss_container cont = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                  UMS_CDS_INVALID_ITEM_TYPE, true, false};
    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    /* Add root container */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&root_cont,
                                                             UMS_CDS_ROOT_CONTAINER_ID,
                                                             &cont_num)));
    /* Add 99 containers */
    for ( cont_id = 1; cont_id < 100; cont_id++)
    {
        cont.parent_id = cont_id - 1u;

        CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont,
                                                                 (uint32_t)cont_id,
                                                                 &cont_num)));
        CU_ASSERT_EQUAL(cont_num, cont_id);
    }

    /* now remove them one by one apart from root */
    for ( cont_id = 99u; cont_id > 0; cont_id--)
    {
        CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_removeContainer(
                                                (uint32_t)cont_id)));
    }

    /* now add them again but this time terminate the module to check that they
     * are all freed. Also we'll check that our free priv function is called. */
    for ( cont_id = 1; cont_id < 100; cont_id++)
    {
        cont.parent_id = cont_id - 1u;

        CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont,
                                                                 (uint32_t)cont_id,
                                                                 &cont_num)));
        CU_ASSERT_EQUAL(cont_num, cont_id);
    }

    f_num_free_priv_calls = 0u;

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));

    CU_ASSERT_EQUAL(f_num_free_priv_calls, 100u);
}

static void test_removeContainers(void)
{
    uint32_t container_number;

    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont2 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, false, false};
    struct cdss_container cont3 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true, false};
    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    /* add 2 containers */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &container_number)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont2,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &container_number)));

    /* remove one */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_removeContainer(
                               container_number)));

    /* add a third */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont3,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &container_number)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_testUpdateContainerIDs(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    uint32_t cont_num_1;
    uint32_t cont_UID_1;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &cont_num_1)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_incrementUID(
                                        cont_num_1,
                                        &cont_UID_1)));

    CU_ASSERT(cont_UID_1 == 1u);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_incrementUID(
                                        cont_num_1,
                                        &cont_UID_1)));
    CU_ASSERT(cont_UID_1 == 2u);

    /* check that you can pass NULL in */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_incrementUID(
                                        cont_num_1,
                                        NULL)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_getContainerUIDString(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont2 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true};
    struct cdss_container cont3 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, false};
    uint32_t cont_num_1;
    uint32_t cont_num_2;
    uint32_t cont_num_3;

    uint32_t cont_UID_1;
    uint32_t cont_UID_3;

    char *buffer_1;
    char buffer_2[256];

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &cont_num_1)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont2,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_2)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont3,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_3)));


    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_incrementUID(
                                        cont_num_1,
                                        &cont_UID_1)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_incrementUID(
                                        cont_num_3,
                                        &cont_UID_3)));

    CU_ASSERT(cont_UID_1 == 1u);
    CU_ASSERT(cont_UID_3 == 1u);

    UMS_CDSS_CONT_UpdateEventedCUID(cont_num_1, cont_UID_1);
    UMS_CDSS_CONT_UpdateEventedCUID(cont_num_3, cont_UID_3);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_getUIDString(&buffer_1)));

    (void)snprintf(buffer_2, sizeof(buffer_2),
                             "%u,%u,%u,%u",
                             cont_num_1, cont_UID_1,
                             cont_num_3, cont_UID_3);

    CU_ASSERT(strcmp(buffer_1, buffer_2) == 0);

    UMS_SV_free(buffer_1);

    /* Now get string again. This should be NULL as we haven't had anymore updates */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_getUIDString(&buffer_1)));

    CU_ASSERT(buffer_1 == NULL);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_getContainerDetails(void)
{

    uint32_t priv_1 = 1u;
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, &priv_1,
                                   0u, true, false};
    const struct cdss_container *cont_details;
    uint32_t cont_num_1;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &cont_num_1)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_getDetails(
                                        cont_num_1,
                                        &cont_details)));
    CU_ASSERT(cont_details->priv == &priv_1);
    CU_ASSERT(cont_details->restricted == cont1.restricted);
    CU_ASSERT(cont_details->searchable == cont1.searchable);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_getContainerUID(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};

    uint32_t cont_num_1;
    uint32_t cont_UID_1;
    uint32_t updated_cont_UID_1;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &cont_num_1)));

    CU_ASSERT_EQUAL(UMS_CDSS_CONT_getUID(cont_num_1, NULL, &cont_UID_1),
                    UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT(cont_UID_1 == 0u);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_incrementUID(cont_num_1,
                                       &updated_cont_UID_1)));

    CU_ASSERT_EQUAL(UMS_CDSS_CONT_getUID(cont_num_1, NULL, &cont_UID_1),
                    UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT(cont_UID_1 == updated_cont_UID_1);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_find_container_children(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont2 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, false, false};
    struct cdss_container cont3 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, false, false};
    uint32_t cont_num_1;
    uint32_t cont_num_2;
    uint32_t cont_num_3;

    uint32_t *child_list = NULL;
    uint32_t children_found;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &cont_num_1)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont2,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_2)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont3,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_3)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_findChildren(UMS_CDS_ROOT_CONTAINER_ID,
                                       &child_list,
                                       &children_found)));

    CU_ASSERT(child_list != NULL);

    if (child_list != NULL)
    {
        CU_ASSERT(children_found == 2u);
        CU_ASSERT(child_list[0] == cont_num_2);
        CU_ASSERT(child_list[1] == cont_num_3);
        (void)UMS_SV_free(child_list);
    }

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_find_container_children_remove(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont2 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, false, false};
    struct cdss_container cont3 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, false, false};
    uint32_t cont_num_1;
    uint32_t cont_num_2;
    uint32_t cont_num_3;

    uint32_t *child_list = NULL;
    uint32_t children_found;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &cont_num_1)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont2,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_2)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont3,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_3)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_findChildren(UMS_CDS_ROOT_CONTAINER_ID,
                                       &child_list,
                                       &children_found)));

    CU_ASSERT(child_list != NULL);

    if (child_list != NULL)
    {
        CU_ASSERT(children_found == 2u);
        CU_ASSERT(child_list[0] == cont_num_2);
        CU_ASSERT(child_list[1] == cont_num_3);
        (void)UMS_SV_free(child_list);
    }

    /* now remove child container */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_removeContainer(cont_num_2)));

    /* check we have 1 child */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_findChildren(UMS_CDS_ROOT_CONTAINER_ID,
                                       &child_list,
                                       &children_found)));

    CU_ASSERT(child_list != NULL);

    if (child_list != NULL)
    {
        CU_ASSERT(children_found == 1u);
        CU_ASSERT(child_list[0] == cont_num_3);
        (void)UMS_SV_free(child_list);
    }

    /* now remove final child container */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_removeContainer(cont_num_3)));

    /* check we have 1 child */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_findChildren(UMS_CDS_ROOT_CONTAINER_ID,
                                       &child_list,
                                       &children_found)));
    CU_ASSERT(child_list == NULL);
    CU_ASSERT(children_found == 0u);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_get_update_id_ext_cont(void)
{
    uint32_t container_UID = 0u;
    int32_t upnp_err;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           get_ext_cont_update_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    f_get_ext_cont_update_id_called = false;
    f_exp_cont_id_str = "\\Home\\Albums";
    f_get_ext_cont_update_id = 6u;

    upnp_err = UMS_CDSS_CONT_getUID(UMS_CDS_INVALID_CONTAINER_ID,
                                    U("\\Home\\Albums"),
                                    &container_UID);
    CU_ASSERT_EQUAL(upnp_err, UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(f_get_ext_cont_update_id_called, true);
    CU_ASSERT_EQUAL(container_UID, 6u);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_get_ext_cont_upd_id_str(void)
{
    SYSTEM_STATUS status;
    char *upd_id_str = NULL;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           get_ext_cont_upd_id_str)));

    f_get_ext_cont_upd_id_str_called = false;
    f_upd_id_str = "\\Home\\Photos,23";

    status = UMS_CDSS_CONT_getUIDString(&upd_id_str);
    CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
    CU_ASSERT_EQUAL(f_get_ext_cont_upd_id_str_called, true);
    CU_ASSERT_EQUAL(upd_id_str, f_upd_id_str);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void test_find_no_container_children(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont2 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont3 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true, false};
    uint32_t cont_num_1;
    uint32_t cont_num_2;
    uint32_t cont_num_3;

    uint32_t *child_list;
    uint32_t children_found;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &cont_num_1)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont2,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_2)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont3,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_3)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_findChildren(cont_num_2,
                                       &child_list,
                                       &children_found)));

    CU_ASSERT(child_list == NULL);
    CU_ASSERT(children_found == 0u);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}


/*****************
 * Failure tests *
 *****************/
static void fail_container_init(void)
{
    DBG_START_TEST();

    CU_ASSERT(!SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(NULL, NULL, NULL)));
}

static void fail_container_add_non_root_first(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    uint32_t cont_num_1;

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    /* container add should fail */
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_addContainer(&cont1,
                                       1u,
                                       &cont_num_1)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void fail_container_add_two_root_containers(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, false, false};
    struct cdss_container cont2 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, false};

    uint32_t cont_num_1;
    uint32_t cont_num_2;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    /* root container add should succeed */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_addContainer(&cont1,
                                       UMS_CDS_ROOT_CONTAINER_ID,
                                       &cont_num_1)));
    /* root container add should fail */
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_addContainer(&cont2,
                                       UMS_CDS_ROOT_CONTAINER_ID,
                                       &cont_num_2)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void fail_container_add_unknown_parent_id(void)
{
    struct cdss_container cont1 = {NULL, 100u, NULL, 0u, true, false};

    uint32_t cont_num_1;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    /* container add should fail */
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_addContainer(&cont1,
                                       UMS_CDS_ROOT_CONTAINER_ID,
                                       &cont_num_1)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void fail_container_add_fixed_non_root_first(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true, false};
    uint32_t cont_num_1;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    /* container add should fail */
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_addContainer(&cont1,
                                       1u,
                                       &cont_num_1)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}


static void fail_invalid_container_remove(void)
{
    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    /* container remove should fail */
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_removeContainer(0u)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void fail_remove_with_children(void)
{
    uint32_t container_number;

    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont2 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, false, false};
    struct cdss_container cont3 = {NULL, 1u, NULL,
                                   0u, true, false};
    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &container_number)));
    CU_ASSERT(container_number == 0u);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont2,
                               1u,
                               &container_number)));
    CU_ASSERT(container_number == 1u);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont3,
                               2u,
                               &container_number)));
    CU_ASSERT(container_number == 2u);

    /* try removing container with a child */
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_removeContainer(1u)));

    /* remove child first */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_removeContainer(2u)));

    /* try again, should succeed */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_removeContainer(1u)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void fail_updateContainerIDs_unused_container(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    uint32_t cont_num_1;
    uint32_t cont_UID_1;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &cont_num_1)));

    /* fail to update container 2 */
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_incrementUID(
                                         2u,
                                         &cont_UID_1)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void fail_updateEventedCUID(void)
{
    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    /* Nothing to check as this returns voids except for making sure that we
      don't crash ! */
    UMS_CDSS_CONT_UpdateEventedCUID(0u, 1u);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void fail_get_unused_container_uid(void)
{
    uint32_t cont_UID_1;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT_EQUAL(UMS_CDSS_CONT_getUID(0u, NULL, &cont_UID_1),
                    UPNP_SOAP_E_ACTION_FAILED);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void fail_isRegistered_invalid_container(void)
{
    uint32_t reg_cont_id;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    reg_cont_id = UMS_CDSS_CONT_GetRegisteredId(U("0"));

    CU_ASSERT_EQUAL(reg_cont_id, UMS_CDS_INVALID_CONTAINER_ID);

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void fail_getContDetails_invalid_container(void)
{
    const struct cdss_container *cont_details;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(!SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_getDetails(
                                            0u,
                                            &cont_details)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

static void fail_find_unregistered_container_children(void)
{
    struct cdss_container cont1 = {NULL, UMS_CDS_INVALID_CONTAINER_ID, NULL,
                                   0u, true, false};
    struct cdss_container cont2 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, false, false};
    struct cdss_container cont3 = {NULL, UMS_CDS_ROOT_CONTAINER_ID, NULL,
                                   0u, true, false};
    uint32_t cont_num_1;
    uint32_t cont_num_2;
    uint32_t cont_num_3;

    uint32_t *child_list;
    uint32_t children_found = 0u;

    DBG_START_TEST();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Init(free_priv,
                                                           dummy_get_ext_cont_upd_id,
                                                           dummy_get_ext_cont_upd_id_str)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont1,
                               UMS_CDS_ROOT_CONTAINER_ID,
                               &cont_num_1)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont2,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_2)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_addContainer(&cont3,
                               UMS_CDS_INVALID_CONTAINER_ID,
                               &cont_num_3)));

    /* this should fail, container 4 is unregistered */
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_CONT_findChildren(4u,
                                       &child_list,
                                       &children_found)));

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_CONT_Term()));
}

struct CU_TestInfo container_tests[] =
{

    { "Init containers test",                   test_container_init },
    { "Test container add",                     test_container_add },
    { "Test container in use",                  test_container_in_use },
    { "Test container fixed ID",                test_container_fixed_id},
    { "Test static/dynamic container ID allocation", test_dynamic_static_cont_id },
    { "Test adding/removing many containers",    test_add_remove_many_containers },
    { "Test remove container",                  test_removeContainers },
    { "Test update container IDs",              test_testUpdateContainerIDs },
    { "Test get Container Update ID string",    test_getContainerUIDString },
    { "Test get Container details",             test_getContainerDetails },
    { "Test get Container Update ID",           test_getContainerUID },
    { "Test finding container children",        test_find_container_children },
    { "Test finding no container children",     test_find_no_container_children },
    { "Test finding container children after remove", test_find_container_children_remove },
    { "Test getting update id for external container", test_get_update_id_ext_cont },
    { "Test getting update id string for external container", test_get_ext_cont_upd_id_str },
    { "Fail to Init 0 containers",              fail_container_init },
    { "Fail to add non root container first",    fail_container_add_non_root_first},
    { "Fail to add two root containers",         fail_container_add_two_root_containers},
    { "Fail to add container w/unused parent id", fail_container_add_unknown_parent_id },
    { "Fail to add fixed container w/o root",   fail_container_add_fixed_non_root_first},
    { "Fail to remove invalid container",       fail_invalid_container_remove },
    { "Fail to remove container with children", fail_remove_with_children},
    { "Fail to update unused container",        fail_updateContainerIDs_unused_container },
    { "Fail to update evented CUID unused container", fail_updateEventedCUID },
    { "Fail to get unused Container Update ID", fail_get_unused_container_uid },
    { "Fail to get invalid Container is registered flag", fail_isRegistered_invalid_container },
    { "Fail to get details, invalid Container",    fail_getContDetails_invalid_container },
    { "Fail finding unregistered container children", fail_find_unregistered_container_children },

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo container =
{
    "Container module",
    start_UMS_cont,
    stop_UMS_cont,
    container_tests
};

