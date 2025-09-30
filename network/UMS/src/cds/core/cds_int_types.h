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

#ifndef CDS_INT_TYPES_H_
#define CDS_INT_TYPES_H_

#include <stdint.h>

#include "ums_common.h"
#include "ums_cds.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_INTERNAL_TYPES CDS object type definitions
 * @ingroup UMS_CDSS_DISPATCHER
 */

/** @addtogroup UMS_CDS_INTERNAL_TYPES
 * @{
 */

/** Type of browse being performed. */
enum browse_type
{
    BROWSE_UNDEF = 0,
    BROWSE_METADATA,
    BROWSE_DC,

    BROWSE_LASTVALUE
};

/** Type of object being referenced. */
enum object_type
{
    CDS_OBJECT_UNDEF = 0,
    CDS_CONTAINER,
    CDS_ITEM,

    CDS_OBJECT_LASTVALUE
};

/** Structure representing CDS object, either container or item.
 *  \p container_id will be UMS_CDS_INVALID_CONTAINER_ID if it is an external
 *  container and \p container_id_str will hold the external container id string. */
struct cds_object
{
    enum object_type type;

    union
    {
        struct
        {
            uint32_t container_id;
            UMS_String container_id_str;
        } cont;
        struct
        {
            UMS_String container_id_str;
            uint32_t container_id;
            uint32_t type_handle;
            const UMS_String id;
        } item;
    } obj;
};

/** Structure to store SSM action request details where responses may be
 * delayed while waiting for external confirmation.
 * \sa UMS_CDS_ACTION_HandleDestroyObjRequest
 */
struct ssm_req_info
{
    char action_name[UMS_CDS_MAX_ACTION_NAME_BUFSIZE];
    SYSTEMUTIL_XML_Node_t action_request;
    SYSTEMUTIL_XML_Node_t action_response;
    void *cookie;
};

/** @} */

/** @endcond */

#endif /* CDS_INT_TYPES_H_ */
