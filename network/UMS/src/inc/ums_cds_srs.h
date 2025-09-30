/*
 * Copyright (c) NDS Limited 2013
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

#ifndef UMS_CDS_SRS_H_
#define UMS_CDS_SRS_H_


#include <stdint.h>

#include "ums_common.h"
#include "ums_cds.h"
#include "ums_bm.h"
#include "ums_cat.h"
#include "ums_fmt.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_SRS_EXPORT CDS functions exported for use by SRS
 * @ingroup UMS_INTERNAL
 *
 * This module contains functions that are called by SRS.
 */

 /** @addtogroup UMS_CDS_SRS_EXPORT
 * @{
 */

/* forward declarations */
struct dxml_doc;
struct bit_array;

/* CDS object ID prefix can be either just prefix or container @ prefix so
 * size this for the second larger format. UMS_FMT_STR_FORMATTED_UINT_STORAGE
 * already includes 1 for null terminator so need to add a further 1 for '@'. */
#define UMS_CDS_OBJ_ID_MAX_PREFIX_LEN ((uint32_t)UMS_FMT_STR_FORMATTED_UINT_STORAGE + \
                                       UMS_CDS_MAX_PREFIX_LEN)

/** Buffer size needed for a CDS object id repesenting a bound item type i.e.
 *  object which has the format prefix : locator id. Add 1 for separator ':' and
 *  1 for NULL terminator. */
#define UMS_BOUND_CDS_OBJ_ID_MAX_BUFSIZE  (UMS_CDS_MAX_PREFIX_LEN + 1u \
                                     + (uint32_t)UMS_PRJ_MAX_LOC_ID_LEN + 1u)

/** The action failed because the specified object id is invalid. */
#define UPNP_SOAP_E_CDS_NO_SUCH_OBJECT      701

/** CDS object id format.
 *
 *  container_id contains memory allocated via UMS_SV_alloc() */
struct cds_obj_id
{
    UMS_String container_id;
    uint8_t prefix[UMS_CDS_MAX_PREFIX_BUFSIZE];
    const UMS_String locator_id;
};

/** Get the CDS Object Id prefix for the specified container.
 *
 *  If the specified container does not contain a single type of item i.e.
 *  it is not a bound container then NULL will be returned.
 *
 * @param[in] container_id - id of container to get prefix for.
 *
 * @return prefix string or NULL if not bound container.
 */
const UMS_String UMS_CDSS_GetContPrefix(uint32_t container_id);

/**
 * This function parses a CDS Object ID which can refer to either an Item or a
 * Container.
 *
 * If it refers to a container then container_id in \p obj_id will be set to the
 * container id, prefix will be an empty string and locator_id will be NULL.
 *
 * A CDS item ID can have one of two formats:
 *
 * \<prefix\>\<separator\>\<locator identifier\> or
 * \<container id\>\<separator\>\\<prefix\>\<separator\>\<locator identifier\>
 * e.g. "REC:123456" or "5:REC:123456"
 *
 * For the first format, container_id in \p obj_id will be set to an empty string.
 *
 * The format of the locator identifier is private to the UMS client.
 *
 * When the caller has finished using \p obj_id, the obj_id->container_id member
 * must be freed using UMS_SV_Free().
 *
 * @param[in] obj_id_str - full object ID string
 * @param[out] obj_id - parsed object identifier
 *
 * @return upnp error code
 */
int32_t UMS_CDSS_ParseObjectID(const UMS_String obj_id_str,
                               struct cds_obj_id *obj_id);

/** This function creates a CDS Object ID from its constituent prefix and locator
 *  parts. CDS item IDs are made up of a prefix and an object identifier.
 * i.e. \<prefix\>\<separator\>\<locator identifier\>
 * e.g. "REC:123456"
 *
 * @param[out] obj_buff - buffer to hold CDS object id.
 * @param[in] obj_buff_len - length of buffer.
 * @param[in] prefix - CDS container prefix.
 * @param[in] locator - item's locator id.
 * @retval #UMS_STATUS_OK - successfully created object id.
 * @retval #UMS_STATUS_FAILED - error or provided buffer too small.
 */
SYSTEM_STATUS UMS_CDSS_CreateObjectId(uint8_t *obj_buff,
                                      size_t obj_buff_len,
                                      const UMS_String prefix,
                                      const UMS_String locator);

/** This returns the equivalent CDS property id for the specified property string.
 *  (Property id returned is the UMS property id.)
 *
 *  @param[in] prop_str - property string to convert.
 *
 *  @return Equivalent UMS property id or UMS_PROP_UNDEFINED_ID if property
 *  conversion failed.
 */
uint32_t UMS_CDSS_GetCDSPropId(const UMS_String prop_str);

/** Returns a bit array of UMS properties defined for the specified container.
 *
 *  @param[in] container_id - container to get properties for.
 *
 *  @return Bit array of UMS properties for container or NULL if there was an error.
 */
struct bit_array *UMS_CDSS_GetContProperties(uint32_t container_id);

/** Iterates through a bit array and constructs a CSV list of the properties
 *  that have bits set on. Properties are in terms of their UMS property id.
 *  The returned buffer is allocated internally and must be freed via a call to
 *  UMS_SV_free(). If there are no bits set on, an empty string is returned
 *  which must still be free'd.
 *
 *  This function is also called by CDS during initialisation.
 *
 *  @param[in] bit_array - Bit Array of properties, bit set according to UMS property id.
 *  @param[in] use_wildcard - if true "*" will be returned if all the bits in the
 *                            bit array are set.
 *  @param[in] add_didl_ns - if true will prepend didl-lite properties with
 *                           didl-lite namespace. e.g. for SRS use.
 *  @return allocated CSV string or NULL if there was an error.
 */
UMS_String UMS_CDSS_PropCSVFromBitArray(const struct bit_array *bit_array,
                                        bool  use_wildcard,
                                        bool add_didl_ns);


/** Formats CDS item metadata for SRS.
 *
 * @param[in] xdoc - document to add the CDS metadata to.
 *
 * @param[in] item_id - CDS object id.
 *
 * @param[in] filter - bitmask of metadata items requested (in terms of CDS bookings
 *                     container properties).
 *
 * @retval UPnP error code. If \p item_id does not exist then #UPNP_SOAP_E_CDS_NO_SUCH_OBJECT
 * will be returned.
 */
int32_t UMS_CDSS_FormatItemMD(struct dxml_doc *xdoc,
                              const UMS_String item_id,
                              struct bit_array *filter);

/** @} */

/** @endcond */

#endif /* UMS_CDS_SRS_H_ */

