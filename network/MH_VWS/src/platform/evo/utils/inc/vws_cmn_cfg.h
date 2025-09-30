/*
 * Copyright (c) NDS Limited 2012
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
 * File :        vwss_cmn_cfg.h
 * Description : VWSS configuration wrappers.
 */

#ifndef VWSS_CMN_CFG_H_INCLUDED
#define VWSS_CMN_CFG_H_INCLUDED

#include <stddef.h>
#include "system_common.h"
#include "vwss_common.h"
#include "vwss_private.h"

/** @cond PRIVATE_API */

/** @defgroup VWSS_CMN_CFG Generic configuration file wrapper
 * @ingroup VWSS_COMMON
 *
 * This module encapsulates the reading of configuration file
 * parameters.
 *
 * This is used by both client and server.
 */

/** @addtogroup VWSS_CMN_CFG
 * @{
 */

/** Maximum string length supported by config file reader */
#define VWSS_CFG_MAX_STRING_LEN 64

/* Internal error reporting */

/** Configuration file could not be opened */
#define VWSS_STATUS_CFG_FILE_NOT_FOUND                   \
    VWSS_STATUS((uint32_t)VWSS_STATUS_CFG | (uint32_t)1u, SEVERITY_SEVERE)

/** A particular setting could not be found */
#define VWSS_STATUS_CFG_SETTING_NOT_FOUND                \
    VWSS_STATUS((uint32_t)VWSS_STATUS_CFG | (uint32_t)2u, SEVERITY_SEVERE)

/** The configuration file could not be closed */
#define VWSS_STATUS_CFG_FILE_NOT_CLOSED                  \
    VWSS_STATUS((uint32_t)VWSS_STATUS_CFG | (uint32_t)3u, SEVERITY_SEVERE)

/** Whether an element is a boolean, integer or a string.
 *
 * All integers are unsigned 32 bit.
 *
 * Strings are a maximum of #VWSS_CFG_MAX_STRING_LEN bytes.
 */
enum el_type
{
    EL_TYPE_UNDEF,

    EL_TYPE_BOOL, /**< Element is a boolean */
    EL_TYPE_INTEGER, /**< Element is unsigned 32 bit integer */
    EL_TYPE_STRING, /**< Element is a string */

    EL_TYPE_LAST_VALUE
};

/** Encapsulates info on each configuration setting for VWSS.
 */
struct cfg_element
{
    char *section_name; /**< Section to find setting */
    char *setting_name; /**< Name of the setting
                         * @note A Process specific setting will be used if a
                         * setting with the same name but with a _<Process Name>
                         * suffix is found.
                         */
    enum el_type type; /**< Value type stored in the setting */
    void *value; /**< Where to store the value */
};

/** Read settings from configuration file.
 *
 * @param[in] filename configuration to read
 *
 * @param[in] elements the settings in the configuration file to
 * read. This also specifies the location to write the values to.
 *
 * @param[in] n_elements the number of elements that are specified.
 *
 * @return #VWSS_STATUS_CFG_FILE_NOT_FOUND
 *
 * @return #VWSS_STATUS_CFG_SETTING_NOT_FOUND
 *
 * @return #VWSS_STATUS_CFG_FILE_NOT_CLOSED
 */
SYSTEM_STATUS VWSS_CMN_ReadConfiguration(const char *filename,
                                        const struct cfg_element *elements,
                                        size_t n_elements);

/** @} */

/** @endcond */

#endif /* VWSS_CMN_CFG_H_INCLUDED */
