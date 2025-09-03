/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <jos.h>
#include "test.h"
#include "test_param.h"
#include "test_book.h"

/* The main default test suite */
DEC_TEST(test_suite)
{
#ifdef CONFIG_TEST_PORT
    TEST_TRY(TEST_PORT_SUITE);
#endif

#ifdef CONFIG_TEST_HCI
    TEST_TRY(TEST_HCI_SUITE);
#endif

#ifdef CONFIG_TEST_CORE
    TEST_TRY(TEST_CORE_SUITE);
#endif

#ifdef CONFIG_TEST_MASS
    TEST_TRY(TEST_JMS_SUITE);
#endif

#ifdef CONFIG_TEST_UTIL
    TEST_TRY(TEST_UTIL_SUITE);
#endif

#ifdef CONFIG_HID_TEST
    TEST_TRY(TEST_HID_SUITE);
#endif

#ifdef CONFIG_TEST_POWER
    TEST_TRY(TEST_POWER_SUITE);
#endif
    
    return UWE_OK;
}

result_t test_init(void)
{
    result_t rc = UWE_OK;
    char s1[20];
    char s2[] = {"123456789"};

    DBG_I(DTESTS, ("TEST: Initializing tests and checking basics\n"));

    /* Test: os_strcmp */
    if (os_strcmp("123456789", "123456789") ||
        !os_strcmp("123456789", "1234567890") ||
        !os_strcmp("", "12345678") ||
        os_strcmp("", ""))
    {
        DBG_E(DTESTS, ("TEST: Basic test for os_strcmp failed !\n"));
        rc = UWE_TEST_FAILED;
        goto Exit;
    }

    /* Test: os_strncpy */
    if (os_strncpy(s2, "98765432109876543210", 3) != s2 ||
        os_strcmp(s2, "987456789") || 
        os_strncpy(s1, s2, 14) != s1 || 
        os_strcmp(s1, "987456789"))
    {
        DBG_E(DTESTS, ("TEST: Basic test for os_strncpy failed !\n"));
        rc = UWE_TEST_FAILED;
        goto Exit;
    }

    /* Check that the testing engine is working */
    rc = test_run(TEST_TEST_SUITE, NULL);
    if (rc)
        goto Exit;

#ifdef CONFIG_TEST_MASS
    rc = init_disk_handlers();
    if (rc) 
        goto Exit;
#endif

Exit:
    return rc;
}

void test_uninit()
{
#ifdef CONFIG_TEST_MASS
    uninit_disk_handler();
#endif
}

char *test_find_name(uint32_t id)
{
    int32_t i = 0;

    for (i = 0; i < sizeof(test_book) / sizeof(test_book_t); i++)
    {
        DBG_X(DTESTS, ("TEST: Find Name %ld : %08ld = %08ld ? \n", 
            i, test_book[i].id, id));

        if (id == test_book[i].id)
            return test_book[i].name;
    }
    return "Unknown";
}

test_function_t test_find(uint32_t id)
{
    int32_t i = 0;

    for (i = 0; i < sizeof(test_book) / sizeof(test_book_t); i++)
    {
        DBG_X(DTESTS, ("TEST: Find %ld : %08ld = %08ld ? \n", 
            i, test_book[i].id, id));

        if (id == test_book[i].id)
            return test_book[i].func;
    }
    return NULL;
}

result_t test_run(uint32_t id, char *params)
{
    result_t rc = UWE_OK;
    test_function_t func;
#ifdef DEBUG
    char *name;
#endif

    func = test_find(id);
    if (!func)
    {
        DBG_E(DTESTS, ("TEST: Requested test not found %ld\n", id));
        return UWE_NOENT;
    }

#ifdef DEBUG
    name = test_find_name(id);
#endif

    DBG_I(DTESTS, ("TEST: Start %08ld \"%s\" %s\n", id, name,
        params ? "params:" : "no params"));

    if (params)
        DBG_I(DTESTS, ("TEST: - [%s]\n",  params));

    rc = func(params);

    if (rc)
        DBG_E(DTESTS, ("TEST: Failed %08ld \"%s\" result: %d\n", id, name, rc));
    else
        DBG_I(DTESTS, ("TEST: Finish %08ld \"%s\" result: %d\n", id, name, rc));

    return rc;
}

result_t request_device_change(char *dev_name, int32_t action, char *params)
{
    result_t rc = UWE_OK;
#if defined(CONFIG_AUTOTEST)
    char relay_host[20];
    char relay_serial[15];
    char device_relay_port[10];
    char cmd[100];
#endif

    DBG_E(DTESTS,("\n\n"));
    DBG_E(DTESTS,("----------------------------------------------\n"));
    DBG_E(DTESTS, ("--- Please %s the %s device ---\n", 
        action == DEVICE_ACTION_CONNECT ? "connect" : 
        (action == DEVICE_ACTION_DISCONNECT ? "dis-connect" : "re-connect"),
        dev_name ? dev_name : "test"));
    DBG_E(DTESTS,("----------------------------------------------\n\n"));

#if defined(CONFIG_AUTOTEST)
    READ_PARAM_STR_OPTIONAL("relay_host", relay_host, sizeof(relay_host) - 1,
        "");
    READ_PARAM_STR_OPTIONAL("relay_serial", relay_serial,
        sizeof(relay_serial) - 1, "");
    READ_PARAM_STR_OPTIONAL("device_relay_port", device_relay_port,
        sizeof(device_relay_port) - 1, "");

    /* Always have to first disconnect the device */
    os_snprintf(cmd, sizeof(cmd), "rt jrelay %s %s off", relay_serial, 
        device_relay_port);
    DBG_I(DTESTS, ("os_jcmd: calling \"%s\"\n", cmd));
    rc = os_jcmd(relay_host, cmd);
    if (!rc && action == DEVICE_ACTION_CONNECT)
    {
        /* Wait few seconds before turning the power on for the device */
        os_delay_ms(10);
        os_snprintf(cmd, sizeof(cmd), "rt jrelay %s %s on", relay_serial, 
            device_relay_port);
        DBG_I(DTESTS, ("os_jcmd: calling \"%s\"\n", cmd));
        rc = os_jcmd(relay_host, cmd);
    }
#endif
    return rc;
}

DEC_TEST(test_test_suite)
{
    TEST_TRY_PARAM(TEST_TEST_SIMPLE, "param = aba");
    TEST_TRY_PARAM(TEST_TEST_PARAMS_NUM, "int = 1553");
    TEST_TRY_PARAM(TEST_TEST_PARAMS_NEG, "int = -899");
    TEST_TRY_PARAM(TEST_TEST_PARAMS_HEX, "hex = 0xaa11bbcd");
    TEST_TRY_PARAM(TEST_TEST_BRAKET, "param = [  ]");
    TEST_TRY_PARAM(TEST_TEST_BRAKET_EMPTY, "param = []");
    TEST_TRY_PARAM(TEST_TEST_BRAKET_COMPLEX,
        "param = [ aa bb [ hah = 3 ] ff ]  ");
    return UWE_OK;
}

DEC_TEST(test_test_simple)
{
    char str[100];

    READ_PARAM_STR_OPTIONAL("param", str, sizeof(str) - 1, "empty");

    return j_strcmp(str, "aba") ? UWE_TEST_FAILED : UWE_OK;
}

DEC_TEST(test_test_params_num)
{
    int32_t num;

    READ_PARAM_INT_OPTIONAL("int", num, 0);

    if (num != 1553)
        return UWE_TEST_FAILED;

    return UWE_OK;
}

DEC_TEST(test_test_params_neg)
{
    int32_t num;

    READ_PARAM_INT_OPTIONAL("int", num, 0);

    if (num != -899)
        return UWE_TEST_FAILED;

    return UWE_OK;
}

DEC_TEST(test_test_params_hex)
{
    int32_t num;

    READ_PARAM_INT_OPTIONAL("hex", num, 0);

    if (num != 0xaa11bbcd)
        return UWE_TEST_FAILED;

    return UWE_OK;
}

DEC_TEST(test_test_braket)
{
    char str[100];

    READ_PARAM_STR_OPTIONAL("param", str, sizeof(str) - 1, "empty");

    return j_strcmp(str, "  ") ? UWE_TEST_FAILED : UWE_OK;
}

DEC_TEST(test_test_braket_empty)
{
    char str[100];

    READ_PARAM_STR_OPTIONAL("param", str, sizeof(str) - 1, "empty");

    return j_strcmp(str, "") ? UWE_TEST_FAILED : UWE_OK;
}

DEC_TEST(test_test_braket_complex)
{
    char str[100];

    READ_PARAM_STR_OPTIONAL("param", str, sizeof(str) - 1, "empty");

    return j_strcmp(str, " aa bb [ hah = 3 ] ff ") ? UWE_TEST_FAILED : UWE_OK;
}

