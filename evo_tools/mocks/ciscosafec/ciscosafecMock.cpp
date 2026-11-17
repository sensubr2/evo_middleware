/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * ciscosafecMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 08-01-2026
 *
 * @brief This file contains the Mock Class for GTest L1/unit test cases
    for ciscosafec SafeC library APIs. It uses Unique class object to handle C to CPP call transition.
 */

#include "ciscosafecMock.h"
#include <string.h>

extern "C"
{

int memset_s(void *dest, size_t dmax, int c, size_t n)
{
    return GetInstance<ciscosafecMock>().memset_s(dest, dmax, c, n);
}

int memcpy_s(void *dest, size_t dmax, const void *src, size_t slen)
{
    return GetInstance<ciscosafecMock>().memcpy_s(dest, dmax, src, slen);
}

int memmove_s(void *dest, size_t dmax, const void *src, size_t n)
{
    return GetInstance<ciscosafecMock>().memmove_s(dest, dmax, src, n);
}

/* Memory operations */
int smemzero_s(void *s, size_t smax, size_t n)
{
    return GetInstance<ciscosafecMock>().smemzero_s(s, smax, n);
}

int memzero_s(void *dest, size_t dmax)
{
    return GetInstance<ciscosafecMock>().memzero_s(dest, dmax);
}

int memcmp_s(const void *s1, size_t s1max, const void *s2, size_t n, int *diff)
{
    return GetInstance<ciscosafecMock>().memcmp_s(s1, s1max, s2, n, diff);
}

/* String copy operations */
int strcpy_s(char *dest, size_t dmax, const char *src)
{
    return GetInstance<ciscosafecMock>().strcpy_s(dest, dmax, src);
}

int strncpy_s(char *dest, size_t dmax, const char *src, size_t n)
{
    return GetInstance<ciscosafecMock>().strncpy_s(dest, dmax, src, n);
}

int strcat_s(char *dest, size_t dmax, const char *src)
{
    return GetInstance<ciscosafecMock>().strcat_s(dest, dmax, src);
}

int strncat_s(char *dest, size_t dmax, const char *src, size_t slen)
{
    return GetInstance<ciscosafecMock>().strncat_s(dest, dmax, src, slen);
}

/* String comparison operations */
int strcmp_s(const char *s1, size_t s1max, const char *s2, int *indicator)
{
    return GetInstance<ciscosafecMock>().strcmp_s(s1, s1max, s2, indicator);
}

int strncmp_s(const char *s1, size_t s1max, const char *s2, size_t n, int *indicator)
{
    return GetInstance<ciscosafecMock>().strncmp_s(s1, s1max, s2, n, indicator);
}

/* String search operations */
int strstr_s(char *s1, size_t s1max, const char *s2, size_t s2max, char **substring)
{
    return GetInstance<ciscosafecMock>().strstr_s(s1, s1max, s2, s2max, substring);
}

size_t strnlen_s(const char *s, size_t maxsize)
{
    return GetInstance<ciscosafecMock>().strnlen_s(s, maxsize);
}

/* String tokenization */
char *strtok_s(char *s1, size_t *s1max, const char *s2, char **ptr)
{
    return GetInstance<ciscosafecMock>().strtok_s(s1, s1max, s2, ptr);
}

} /* extern "C" */
