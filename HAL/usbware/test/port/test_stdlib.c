/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include "test_port.h"
#include <test.h>

static char s1[1024], s2[1024], str[1024];
static char dest[1024 + 6];

/* os_memcmp */
DEC_TEST(port_stdlib_memcmp)
{
    int32_t num, res;
    int_t rc;

    READ_PARAM_STR_OPTIONAL("s1",	s1, sizeof(s1) - 1, "test");
    READ_PARAM_STR_OPTIONAL("s2",	s2, sizeof(s2) - 1, "test");
    READ_PARAM_INT_OPTIONAL("num", 	num, 4);
    READ_PARAM_INT_OPTIONAL("res",	res, 0);

    rc = os_memcmp(s1, s2, (uint32_t)num);

    if (rc == 0 && res != 0)
	return UWE_TEST_FAILED;

    if (rc > 0 && res <= 0)
	return UWE_TEST_FAILED;

    if (rc < 0 && res >= 0)
	return UWE_TEST_FAILED;
    	    
    return UWE_OK;
}

DEC_TEST(port_stdlib_memcmp_identical)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_MEMCMP, 
	"s1 = 123456789 s2 = 123456712 num = 7 res = 0 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_memcmp_bigger)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_MEMCMP, 
	"s1 = 999999999 s2 = 123456789 num = 9 res = 1 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_memcmp_smaller)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_MEMCMP, 
	"s1 = 123456789 s2 = 999999999 num = 9 res = -1 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_memcmp_zero)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_MEMCMP, 
	"s1 = 123456789 s2 = 987654321 num = 0 res = 0 ");
    return UWE_OK;
}

/* os_memcpy */
DEC_TEST(port_stdlib_memcpy)
{
    int32_t num;
    int_t rc;

    READ_PARAM_STR_OPTIONAL("str",	str, 	sizeof(num) - 1, "123");
    READ_PARAM_INT_OPTIONAL("num",	num, 	3);

    dest[num + 0] = 0x4a;
    dest[num + 1] = 0x3b;

    os_memcpy(dest, str, (uint32_t)num);

    /* Check copy was ok */
    rc = os_memcmp(dest, str, (uint32_t)num);
    if (rc)
	return UWE_TEST_FAILED;

    /* Check that not too much was copied */
    if (dest[num + 0] != 0x4a ||
	dest[num + 1] != 0x3b)
    {
	return UWE_TEST_FAILED;
    }

    return UWE_OK;
}

DEC_TEST(port_stdlib_memcpy_zero)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_MEMCPY, 
	"str = 123 num = 0 ");
    return UWE_OK;
}

/* os_memset */
DEC_TEST(port_stdlib_memset)
{
    char ch[2];
    int32_t i;
    int32_t num;

    READ_PARAM_STR_OPTIONAL("c",	ch, 	1,	"x");
    READ_PARAM_INT_OPTIONAL("num",	num, 	100);

    dest[num + 0] = 0x4a;
    dest[num + 1] = 0x3b;
    
    os_memset(dest, ch[0], (uint32_t)num);

    /* Check that the set worked */
    for (i = 0; i < num; i++)
    {
	if (dest[i] != ch[0])
	    return UWE_TEST_FAILED;
    }
    
    /* Check that not too much was set */
    if (dest[num + 0] != 0x4a ||
	dest[num + 1] != 0x3b)
    {
	return UWE_TEST_FAILED;
    }

    return UWE_OK;
}

/* os_strcmp */
DEC_TEST(port_stdlib_strcmp)
{
    int32_t res;
    int_t rc;

    READ_PARAM_STR_OPTIONAL("s1",	s1, sizeof(s1) - 1, "test");
    READ_PARAM_STR_OPTIONAL("s2",	s2, sizeof(s2) - 1, "test");
    READ_PARAM_INT_OPTIONAL("res",	res, 0);

    rc = os_strcmp(s1, s2);

    if (rc == 0 && res != 0)
	return UWE_TEST_FAILED;

    if (rc > 0 && res <= 0)
	return UWE_TEST_FAILED;

    if (rc < 0 && res >= 0)
	return UWE_TEST_FAILED;
    	    
    return UWE_OK;
}

DEC_TEST(port_stdlib_strcmp_identical)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRCMP, 
	"s1 = 123456 s2 = 123456  res = 0 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strcmp_bigger)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRCMP, 
	"s1 = 123456789 s2 = 123456  res = 1 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strcmp_smaller)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRCMP, 
	"s1 = 123456 s2 = 123456789  res = -1 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strcmp_bigger_same)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRCMP, 
	"s1 = 99999 s2 = 12345  res = 1 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strcmp_smaller_same)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRCMP, 
	"s1 = 12345 s2 = 99999  res = -1 ");
    return UWE_OK;
}

/* os_strncmp */
DEC_TEST(port_stdlib_strncmp)
{
    int32_t res, num;
    int_t rc;

    READ_PARAM_STR_OPTIONAL("s1",	s1, sizeof(s1) - 1, "test");
    READ_PARAM_STR_OPTIONAL("s2",	s2, sizeof(s2) - 1, "test");
    READ_PARAM_INT_OPTIONAL("num", 	num, 4);
    READ_PARAM_INT_OPTIONAL("res",	res, 0);

    rc = os_strncmp(s1, s2, (uint32_t)num);
	    
    if (rc == 0 && res != 0)
	return UWE_TEST_FAILED;

    if (rc > 0 && res <= 0)
	return UWE_TEST_FAILED;

    if (rc < 0 && res >= 0)
	return UWE_TEST_FAILED;
    	    
    return UWE_OK;
}

DEC_TEST(port_stdlib_strncmp_identical)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRNCMP, 
	"s1 = 123456789 s2 = 123456789 num = 9 res = 0 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strncmp_large_size)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRNCMP, 
	"s1 = 123456789 s2 = 123456789 num = 17 res = 0 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strncmp_same_sub)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRNCMP, 
	"s1 = 123456789 s2 = 1234567890 num = 9 res = 0 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strncmp_bigger)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRNCMP, 
	"s1 = 9999 s2 = 119999 num = 4 res = 1 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strncmp_smaller)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRNCMP, 
	"s1 = 123456789 s2 = 999999999 num = 8 res = -1 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strncmp_emtpy_non_empty)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRNCMP, 
	"s1 = [] s2 = 123456789 num = 2 res = -1 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strncmp_emtpy_non_empty_second)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRNCMP, 
	"s1 = 123456789 s2 = [] num = 2 res = 1 ");
    return UWE_OK;
}
DEC_TEST(port_stdlib_strncmp_emtpy)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRNCMP, 
	"s1 = [] s2 = [] num = 2 res = 0 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strncmp_zero_size)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRNCMP, 
	"s1 = 987654321 s2 = 123456789 num = 0 res = 0 ");
    return UWE_OK;
}

/* os_strlen */
DEC_TEST(port_stdlib_strlen)
{
    int32_t len;

    READ_PARAM_STR_OPTIONAL("str",	str, sizeof(str) - 1, "test");
    READ_PARAM_INT_OPTIONAL("len", 	len, 4);

    if (os_strlen(str) != (uint32_t)len)
	return UWE_TEST_FAILED;
    
    return UWE_OK;
}

DEC_TEST(port_stdlib_strlen_empty)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRLEN, 
	"str = [] len = 0 ");
    return UWE_OK;
}

/* os_strcpy */
DEC_TEST(port_stdlib_strcpy)
{
    int32_t num;

    READ_PARAM_STR_OPTIONAL("str", str, sizeof(str) - 1, "my string");

    num = os_strlen(str);

    dest[num + 0] = 0x2d;
    dest[num + 1] = 0x4a;
    dest[num + 2] = 0x3b;
    
    os_strcpy(dest, str);

    /* Test that string was NULL terminated */
    if (dest[num] != 0)
	return UWE_TEST_FAILED;

    /* Check that the copy worked */
    if (os_strcmp(dest, str) != 0)
	return UWE_TEST_FAILED;
   
    /* Check that not too much was copied */
    if (dest[num + 1] != 0x4a ||
	dest[num + 2] != 0x3b)
    {
	return UWE_TEST_FAILED;
    }

    return UWE_OK;
}

DEC_TEST(port_stdlib_strcpy_empty)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRCPY, 
	"str = []");
    return UWE_OK;
}

/* os_strlcpy */
DEC_TEST(port_stdlib_strlcpy)
{
    int32_t num;
    uint32_t ec;  /* Expected bytes to be copied */
    int_t rc;

    READ_PARAM_STR_OPTIONAL("str",	str, 	sizeof(str) - 1, "123456");
    READ_PARAM_INT_OPTIONAL("num",	num, 	6);

    ec = MIN((uint32_t)num, os_strlen(str) + 1);
    
    if (ec)
	dest[ec - 1] = 0x2d;

    dest[ec + 0] = 0x4a;
    dest[ec + 1] = 0x3b;

    os_strlcpy(dest, str, (uint32_t)num);

    /* Check that the string was NULL terminated */
    if (dest[ec - 1] != 0)
	return UWE_TEST_FAILED;

    /* Check copy was ok */
    rc = os_memcmp(dest, str, ec - 1);
    if (rc)
	return UWE_TEST_FAILED;

    /* Check that not too much was copied */
    if (dest[ec + 0] != 0x4a ||
	dest[ec + 1] != 0x3b)
    {
	return UWE_TEST_FAILED;
    }

    return UWE_OK;
}

DEC_TEST(port_stdlib_strlcpy_less)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRLCPY, 
	"str = 123456789 num = 5 ");
    return UWE_OK;
}

DEC_TEST(port_stdlib_strlcpy_more)
{
    TEST_TRY_PARAM(TEST_PORT_STDLIB_STRLCPY, 
	"str = 12345 num = 8 ");
    return UWE_OK;
}

/* os_sprintf */
DEC_TEST(port_stdlib_sprintf)
{
#define TEST_STRING_SPRINTF_1	"1. os_sprintf() Test - no arguments"
    os_sprintf(str, TEST_STRING_SPRINTF_1);

    if (os_strcmp(str, TEST_STRING_SPRINTF_1) != 0)
	return UWE_TEST_FAILED;
    
    return UWE_OK;
}

DEC_TEST(port_stdlib_sprintf_format)
{
#define TEST_STRING_SPRINTF_2	"%d. %s Test - with arguments.\n" \
    "%ld, %lu, 0x%x, %c"
	
#define TEST_STRING_SPRINTF_3	"2. os_sprintf() Test - with arguments.\n" \
	"-40000, 50000, 0xff, c"

    os_sprintf(str, TEST_STRING_SPRINTF_2, 2, "os_sprintf()", -40000, 50000,
	0xff, 'c');

    if (os_strcmp(str, TEST_STRING_SPRINTF_3) != 0)
	return UWE_TEST_FAILED;
    
    return UWE_OK;
}

/* os_snprintf */
DEC_TEST(port_stdlib_snprintf)
{
#define TEST_STRING_SNPRINTF_1	"1. os_snprintf() Test - no arguments"
    
    os_snprintf(str, os_strlen(TEST_STRING_SNPRINTF_1) + 1,
	TEST_STRING_SNPRINTF_1);

    if (os_strcmp(str, TEST_STRING_SNPRINTF_1) != 0)
	return UWE_TEST_FAILED;
    
    return UWE_OK;
}

DEC_TEST(port_stdlib_snprintf_format)
{
#define TEST_STRING_SNPRINTF_2	"%d. %s Test - with arguments.\n" \
    "%ld, %lu, 0x%x, %c"
	
#define TEST_STRING_SNPRINTF_3	"2. os_snprintf() Test - with arguments.\n" \
	"-65999, 89500, 0xcd, z"

    os_snprintf(str, os_strlen(TEST_STRING_SNPRINTF_3) + 1,
	TEST_STRING_SNPRINTF_2,
	2, "os_snprintf()", -65999, 89500, 0xcd, 'z');

    if (os_strcmp(str, TEST_STRING_SNPRINTF_3) != 0)
	return UWE_TEST_FAILED;
    
    return UWE_OK;
}

DEC_TEST(port_stdlib_snprintf_zero)
{
    str[0] = 0x1f;
    
    os_snprintf(str, 0, "os_snprintf() Test - size=0");

    if (str[0] != 0x1f)
	return UWE_TEST_FAILED;
    
    return UWE_OK;
}

DEC_TEST(port_stdlib_snprintf_less)
{
    os_snprintf(str, 6, "123456789");

    if (os_strcmp(str, "12345") != 0)
	return UWE_TEST_FAILED;
    
    return UWE_OK;
}

DEC_TEST(port_stdlib_suite)
{
    TEST_TRY(TEST_PORT_STDLIB_MEMCMP);
    TEST_TRY(TEST_PORT_STDLIB_MEMCMP_IDENTICAL);
    TEST_TRY(TEST_PORT_STDLIB_MEMCMP_BIGGER	);
    TEST_TRY(TEST_PORT_STDLIB_MEMCMP_SMALLER);
    TEST_TRY(TEST_PORT_STDLIB_MEMCMP_ZERO);
    TEST_TRY(TEST_PORT_STDLIB_MEMCPY);
    TEST_TRY(TEST_PORT_STDLIB_MEMCPY_ZERO);
    TEST_TRY(TEST_PORT_STDLIB_MEMSET);
    TEST_TRY(TEST_PORT_STDLIB_STRCMP);	
    TEST_TRY(TEST_PORT_STDLIB_STRCMP_IDENTICAL);
    TEST_TRY(TEST_PORT_STDLIB_STRCMP_BIGGER);
    TEST_TRY(TEST_PORT_STDLIB_STRCMP_SMALLER);
    TEST_TRY(TEST_PORT_STDLIB_STRCMP_BIGGER_SAME);
    TEST_TRY(TEST_PORT_STDLIB_STRCMP_SMALLER_SAME);
    TEST_TRY(TEST_PORT_STDLIB_STRNCMP);
    TEST_TRY(TEST_PORT_STDLIB_STRNCMP_IDENTICAL);
    TEST_TRY(TEST_PORT_STDLIB_STRNCMP_LARGE_SIZE);
    TEST_TRY(TEST_PORT_STDLIB_STRNCMP_EMTPY_NON_EMPTY);
    TEST_TRY(TEST_PORT_STDLIB_STRNCMP_EMTPY_NON_EMPTY_SECOND);
    TEST_TRY(TEST_PORT_STDLIB_STRNCMP_SAME_SUB);
    TEST_TRY(TEST_PORT_STDLIB_STRNCMP_BIGGER);
    TEST_TRY(TEST_PORT_STDLIB_STRNCMP_SMALLER);
    TEST_TRY(TEST_PORT_STDLIB_STRNCMP_EMTPY);
    TEST_TRY(TEST_PORT_STDLIB_STRNCMP_ZERO_SIZE);
    TEST_TRY(TEST_PORT_STDLIB_STRLEN);
    TEST_TRY(TEST_PORT_STDLIB_STRLEN_EMPTY);
    TEST_TRY(TEST_PORT_STDLIB_STRCPY);
    TEST_TRY(TEST_PORT_STDLIB_STRCPY_EMPTY);
    TEST_TRY(TEST_PORT_STDLIB_STRLCPY);
    TEST_TRY(TEST_PORT_STDLIB_STRLCPY_LESS);
    TEST_TRY(TEST_PORT_STDLIB_STRLCPY_MORE);
    TEST_TRY(TEST_PORT_STDLIB_SPRINTF);
    TEST_TRY(TEST_PORT_STDLIB_SPRINTF_FORMAT);
    TEST_TRY(TEST_PORT_STDLIB_SNPRINTF);
    TEST_TRY(TEST_PORT_STDLIB_SNPRINTF_FORMAT);
    TEST_TRY(TEST_PORT_STDLIB_SNPRINTF_ZERO);
    TEST_TRY(TEST_PORT_STDLIB_SNPRINTF_LESS);
    return UWE_OK;
}

