/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/**
 * @brief System Object - Service Component Info
 *
 *
*/

#ifndef SYSTEMOBJECT_SCI_H_
#define SYSTEMOBJECT_SCI_H_

/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/

#define SYSTEMOBJECT_SCI_PCRTPID_INVALID            (0xFFFFFFFFU) /**< Invalid TPID */

/** @} */ /* SYSTEMOBJECT_SCI_PCRTPID */


/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/

#define SYSTEMOBJECT_SCI_SERVICE_STATUS_NO_PROGRAM_ASSOCIATIONS         (0x00000001U)
#define SYSTEMOBJECT_SCI_SERVICE_STATUS_NO_SERVICE_PROGRAM_ASSOCIATION  (0x00000002U)
#define SYSTEMOBJECT_SCI_SERVICE_STATUS_NO_SERVICE_MAP                  (0x00000003U)
#define SYSTEMOBJECT_SCI_SERVICE_STATUS_SERVICE_COMPONENTS_AVAILABLE    (0x00000004U)
#define SYSTEMOBJECT_SCI_SERVICE_STATUS_INVALID_TS                      (0x00000005U)
#define SYSTEMOBJECT_SCI_SERVICE_STATUS_BLACKOUT                        (0x00000006U)

/** @} */ /* SYSTEMOBJECT_SCI_SS */


/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/

#define SYSTEMOBJECT_SCI_STREAMING_POLICY_UNDEF       (0x00000000U)   /**< SCI Streaming Policy - Undefined */

/** @} */ /* SYSTEMOBJECT_SCI_STREAMING_POLICY */

#endif

