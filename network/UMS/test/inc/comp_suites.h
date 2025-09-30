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

#ifndef COMP_SUITES_H
#define COMP_SUITES_H

#include <stddef.h>
#include "CUnit.h"

/** Retrieve component test suite information
 * 
 * @return pointer to an array of pointers, each to a single suite
 * definition.
 */
const struct CU_SuiteInfo **get_comp_suites(void);

/** Retrieve the number of component test suites defined
 *
 * @return Number of component test suites defined.
 */
size_t get_n_comp_suites(void);

#endif /* COMP_SUITES_H */
