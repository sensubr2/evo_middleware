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

#ifndef UMS_INIT_HELPER_H
#define UMS_INIT_HELPER_H

#include <stddef.h>

#include "system_common.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_INIT_HELPERS Initialisation Helpers
 * @ingroup UMS_COMMON
 *
 * This module encapsulates the common paradigm of initialising and
 * terminating modules.
 *
 * All the initialise and terminate routines are expected to have the
 * standard Fusion prototype:
@code
SYSTEM_STATUS (fn)(void); @endcode
 *
 * On return, the SYSTEM_STATUS_IS_OK macro is used to check whether a
 * failure has occurred. If this happens during initialisation, all
 * previously initialised modules will be terminated. If this happens
 * during termination, the remaining termination routines will be
 * called.
 *
 * Modules are terminated in reverse order to initialisation. This
 * ensures that implicit dependencies between modules do not cause
 * issues on shutdown.
 */

/** @addtogroup UMS_INIT_HELPERS
 * @{
 */

/** Function prototype for initialisation functions */
typedef SYSTEM_STATUS (*ums_init_fn)(void);

/** Function prototype for termination functions */
typedef SYSTEM_STATUS (*ums_term_fn)(void);

/** Structure identifying a component, its initialisation and
 * termination routines */
struct ums_submodule {
    const char *name; /**< Component description */
    ums_init_fn init; /**< Initialisation function */
    ums_term_fn term; /**< Termination function */
};

/** Initialise the submodules identified by the caller.
 *
 * If any initialisation call fails, all modules are terminated. This
 * ensures the system is always in a known state.
 *
 * @param[in] modules - Array of modules to initialise
 *
 * @param[in] n_modules - Number of modules in array
 *
 * @retval #UMS_STATUS_OK - All submodules successfully initialised.
 *
 * @retval #UMS_STATUS_FAILED - One submodule failed to initialise,
 * and everything has been reverted.
 */
SYSTEM_STATUS UMS_IH_Init(const struct ums_submodule *modules,
                          size_t n_modules);

/** Terminate the submodules identified by the caller.
 *
 * Modules are terminated in reverse order to initialisation. This
 * ensures that implicit dependencies between modules do not cause
 * issues on shutdown.
 *
 * @param[in] modules - Array of modules to terminate
 *
 * @param[in] n_modules - Number of modules in array
 *
 * @retval #UMS_STATUS_OK - All submodules successfully terminated.
 *
 * @retval #UMS_STATUS_FAILED - At least one submodule failed to
 * terminate cleanly.
 */
SYSTEM_STATUS UMS_IH_Term(const struct ums_submodule *modules,
                          size_t n_modules);

/** @} */

/** @endcond PRIVATE_API */

#endif /* UMS_INIT_HELPER_H */

