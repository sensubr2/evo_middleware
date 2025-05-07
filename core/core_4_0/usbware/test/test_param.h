/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _TEST_UTIL_H_
#define _TEST_UTIL_H_

#include <jos.h>

#define MAX_LINE_SIZE 512

result_t param_get_val(char *params, char *name, char *ret, int32_t max_chars);
result_t param_get_int(char *str, int32_t *val);

#define _READ_PARAM_STR(key, var, max_chars, is_optional, def) \
    do { \
        if (param_get_val(params, key, var, max_chars)) \
        { \
            if (is_optional) \
            { \
                os_strncpy(var, def, max_chars); \
                var[max_chars] = 0; \
                break; \
            } \
            else \
            { \
                DBG_W(DTESTS, ("TEST: \"%s\" (string) doesn't exist in " \
                    "parameter list %s\n", key, params)); \
                return UWE_INVAL; \
            } \
        } \
        DBG_V(DTESTS, ("TEST: %s (string) = %s\n", key, var)); \
    } while (0);

#define _READ_PARAM_INT(key, var, is_optional, def) \
    do { \
        char value[11]; \
        if (param_get_val(params, key, value, 10)) \
        { \
            if (is_optional) \
            { \
                var = def; \
                break; \
            } \
            else \
            { \
                DBG_E(DTESTS, ("TEST: \"%s\" (hex) doesn't exist in " \
                    "parameter list\n", key)); \
                return UWE_INVAL; \
            } \
        }  \
        if (param_get_int(value, &var)) \
        { \
            DBG_E(DTESTS, ("TEST: Wrong parameter format for %s [%s]\n", \
                key, value)); \
            return UWE_INVAL; \
        } \
        DBG_V(DTESTS, ("TEST: %s (hex) = 0x%lx\n", key, var)); \
    } while (0)

#define OPTIONAL_PARAM           1
#define NOT_OPTIONAL_PARAM 	0

#define READ_PARAM_INT(key, res) \
    _READ_PARAM_INT(key, res, NOT_OPTIONAL_PARAM, 0)

#define READ_PARAM_STR(key, res, max_chars) \
    _READ_PARAM_STR(key, res, max_chars, NOT_OPTIONAL_PARAM, NULL)

#define READ_PARAM_INT_OPTIONAL(key, res, def) \
    _READ_PARAM_INT(key, res, OPTIONAL_PARAM, def)

#define READ_PARAM_STR_OPTIONAL(key, res, max_chars, def) \
    _READ_PARAM_STR(key, res, max_chars, OPTIONAL_PARAM, def)

#define DEC_TEST(func) result_t func(char *params)

#define RUN_TRY(func) \
    do { \
        result_t internal_test_rc; \
        internal_test_rc = func; \
        if (internal_test_rc) return internal_test_rc; \
    } while (0)


#define TEST_TRY_PARAM(test, param) \
	TEST_TRY_PARAM_EX(test, param, params)

#define TEST_TRY_PARAM_ONLY(test, param) \
	TEST_TRY_PARAM_EX(test, param, NULL)

#define TEST_TRY(test) TEST_TRY_PARAM((test), NULL)

#define TEST_TRY_PARAM_EX(test, param, extra) \
    do { \
        char *tmp = param; \
        if (extra && j_strlen((extra))) \
        { \
            char *_str; \
	    _str = jmalloc(MAX_LINE_SIZE, 0); \
            if (!_str) \
	    { \
		DBG_E(DTESTS, ("TEST: insufficient memory for params\n")); \
		return UWE_NOMEM; \
	    } \
	    _str[MAX_LINE_SIZE - 1] = 'x'; \
            j_snprintf(_str, MAX_LINE_SIZE - 1, "%s %s", \
			    ((tmp) ? (tmp) : ""), (extra)); \
	    KASSERT(_str[MAX_LINE_SIZE - 1] == 'x', \
		("TEST: Parameter string overflow\n")); \
            RUN_TRY(test_run((test), (_str))); \
	    jfree(_str); \
        } \
        else \
        RUN_TRY(test_run((test), (tmp))); \
    } while (0)

typedef result_t (*test_function_t)(char *params);

typedef struct {
    uint32_t id;
    char *name;
    test_function_t func;
} test_book_t;

#endif

