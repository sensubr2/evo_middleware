/*
 * Copyright (c) Cisco Systems, Inc. 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        vws_cmn_cfg.h
 * Description : VWS configuration wrappers.
 */

#ifndef VWS_CMN_CFG_H_INCLUDED
#define VWS_CMN_CFG_H_INCLUDED

/** @cond PRIVATE_API */

/** @defgroup VWS_CMN_CFG Generic configuration file wrapper
 * @ingroup VWS_COMMON
 *
 * This module encapsulates the reading of configuration file
 * parameters.
 *
 * This is used by both client and server.
 */

/** @addtogroup VWS_CMN_CFG
 * @{
 */

/** Maximum string length supported by config file reader */
#define VWS_CFG_MAX_STRING_LEN 128

/** Whether an element is a boolean, integer or a string.
 *
 * All integers are unsigned 32 bit.
 *
 * Strings are a maximum of #VWS_CFG_MAX_STRING_LEN bytes.
 */
enum vws_cfg_el_type
{
    VWS_CFG_EL_TYPE_UNDEF,

    VWS_CFG_EL_TYPE_BOOL, /**< Element is a boolean */
    VWS_CFG_EL_TYPE_INTEGER, /**< Element is unsigned 32 bit integer */
    VWS_CFG_EL_TYPE_STRING, /**< Element is a string */

    VWS_CFG_EL_TYPE_LAST_VALUE
};

/** Encapsulates info on each configuration setting for VWS.
 */
struct vws_cfg_element
{
    char *section_name; /**< Section to find setting */
    char *setting_name; /**< Name of the setting
                         * @note A Process specific setting will be used if a
                         * setting with the same name but with a _<Process Name>
                         * suffix is found.
                         */
    enum vws_cfg_el_type type; /**< Value type stored in the setting */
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
 * @return #VWS_STATUS_CFG_FILE_NOT_FOUND
 *
 * @return #VWS_STATUS_CFG_SETTING_NOT_FOUND
 *
 * @return #VWS_STATUS_CFG_FILE_NOT_CLOSED
 */
int VWS_CMN_ReadConfiguration(const char *filename,
                              const struct vws_cfg_element *elements,
                              size_t n_elements);

/** @} */

/** @endcond */

#endif /* VWS_CMN_CFG_H_INCLUDED */
