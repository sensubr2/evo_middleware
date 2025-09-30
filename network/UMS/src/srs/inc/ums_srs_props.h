/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef UMS_SRS_PROPS_H_
#define UMS_SRS_PROPS_H_

#include "system_common.h"

#include "ums_common.h"
#include "ums_srs_property.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_PROPS SRS properties
 * @ingroup UMS_SRS_SERVER
 *
 * This module is responsible for registering the SRS properties.
 */

/** @addtogroup UMS_SRS_PROPS
 * @{
 */

/** Types of properties used by SRS */
enum ums_srs_prop_type
{
    PROP_NO_TYPE,
    PROP_UINT,
    PROP_STRING,
    PROP_STR_LIST,
    PROP_TIME,
    PROP_LOCATOR,
    PROP_DDUR_S
};

/** Initialises SRS properties module.
 *
 * @retval UMS_STATUS_OK - successfully initialised.
 * @retval UMS_STATUS_FAILED - failed to initialise.
 */
SYSTEM_STATUS UMS_SRSS_PROP_Init(void);

/** Get the type of an SRS property.
 *
 * @param[in] prop - SRS property to get type of.
 * @return Type of SRS property.
 */
enum ums_srs_prop_type UMS_SRSS_PROP_GetType(enum ums_srs_property prop);

/** Convert an UMS SRS property ID to the UPnP element and attribute names.
 *
 * A given UMS SRS property always has the same UPnP encoding.
 *
 * The data returned are pointers to (NULL terminated) constant data,
 * and do not need to be freed by the caller.
 *
 * @param[in] prop - the UMS SRS property ID
 *
 * @param[out] upnp_ele - the fully qualified element name. This will return NULL
 * for an unrecognised property.
 * @param[out] upnp_attr - the fully qualified attribute name. This will return
 * NULL for properties that are not represented as an attribute (like srs:title).
 */
void UMS_SRSS_PROP_GetElAttr(enum ums_srs_property prop,
                             const UMS_String *upnp_ele,
                             const UMS_String *upnp_attr);

/** Convert a SRS UPnP property string to the equivalent UMS SRS property ID.
 *
 * @param[in] prop_str - SRS UPnP property string.
 *
 * @return UMS SRS property ID or #UMS_PROP_SRS_UNDEF if unrecognised property.
 */
enum ums_srs_property UMS_SRSS_PROP_GetSrsProp(const UMS_String prop_str);

/** @} */

/** @endcond */

#endif /* UMS_SRS_PROPS_H_ */

