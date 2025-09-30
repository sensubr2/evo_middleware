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
 * File :        compare_utils.h
 * Description :
 */

#ifndef COMPARE_UTILS_H_
#define COMPARE_UTILS_H_

#include <stdbool.h>
#include "ixml.h"
#include "xmldiff.h"

/** Compare nodes, outputting both trees to files if the comparison
 * fails.
 *
 * The filename is based on the test suite and comparison name.
 *
 * @param[in] suite - Name of the test suite.
 *
 * @param[in] comparison_name - specific identifier to generate
 * filename.
 *
 * @param[in] actual - XML result from the test
 *
 * @param[in] expected - expected XML
 *
 * @return 0 for a match, non-zero for a mismatch.
 */
int compareNodes_debug(const char *suite,
                       const char *comparison_name,
                       IXML_Node *actual,
                       IXML_Node *expected);


#endif /* COMPARE_UTILS_H_ */
