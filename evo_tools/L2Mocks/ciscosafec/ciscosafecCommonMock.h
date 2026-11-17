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
 * ciscosafecCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 08-01-2026
 *
 * @brief This file contains the Mock Class header file for GTest L2 Test cases
    for ciscosafec SafeC library interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef CISCOSAFEC_MOCK_HEADER
#define CISCOSAFEC_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

/* Undefine SafeC macros to avoid expansion in MOCK_METHOD declarations */
#undef memzero_s
#undef memset_s
#undef memcpy_s
#undef memmove_s
#undef memcmp_s
#undef strcpy_s
#undef strncpy_s
#undef strcat_s
#undef strcmp_s
#undef strncmp_s
#undef strstr_s
#undef strnlen_s
#undef strtok_s
#undef smemzero_s

class ciscosafecCommonMock : public EvoModuleMock
{
public:
    virtual ~ciscosafecCommonMock(){}

    /* Mock API for SafeC library functions */
    MOCK_METHOD(int, memset_s, (void *dest, size_t dmax, int c, size_t n), ());
    MOCK_METHOD(int, memcpy_s, (void *dest, size_t dmax, const void *src, size_t slen), ());
    MOCK_METHOD(int, memmove_s, (void *dest, size_t dmax, const void *src, size_t n), ());
    
    /* Memory operations */
    MOCK_METHOD(int, smemzero_s, (void *s, size_t smax, size_t n), ());
    MOCK_METHOD(int, memzero_s, (void *dest, size_t dmax), ());
    MOCK_METHOD(int, memcmp_s, (const void *s1, size_t s1max, const void *s2, size_t n, int *diff), ());
    
    /* String copy operations */
    MOCK_METHOD(int, strcpy_s, (char *dest, size_t dmax, const char *src), ());
    MOCK_METHOD(int, strncpy_s, (char *dest, size_t dmax, const char *src, size_t n), ());
    MOCK_METHOD(int, strcat_s, (char *dest, size_t dmax, const char *src), ());
    
    /* String comparison operations */
    MOCK_METHOD(int, strcmp_s, (const char *s1, size_t s1max, const char *s2, int *indicator), ());
    MOCK_METHOD(int, strncmp_s, (const char *s1, size_t s1max, const char *s2, size_t n, int *indicator), ());
    
    /* String search operations */
    MOCK_METHOD(int, strstr_s, (char *s1, size_t s1max, const char *s2, size_t s2max, char **substring), ());
    MOCK_METHOD(size_t, strnlen_s, (const char *s, size_t maxsize), ());
    
    /* String tokenization */
    MOCK_METHOD(char *, strtok_s, (char *s1, size_t *s1max, const char *s2, char **ptr), ());
};

#endif // CISCOSAFEC_MOCK_HEADER
