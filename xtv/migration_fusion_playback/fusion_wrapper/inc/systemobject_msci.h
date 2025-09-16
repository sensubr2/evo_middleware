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
 * @brief System Object - Media Stream Components Info
 *
 *
*/

#ifndef SYSTEMOBJECT_MSCI_H_
#define SYSTEMOBJECT_MSCI_H_

#define SYSTEMOBJECT_MSCI_TM_FLAGS_PAUSE                   (0x0001U)          /**< @brief MSCI trick mode pause playback */
#define SYSTEMOBJECT_MSCI_TM_FLAGS_FORWARD_SLOW            (0x0002U)          /**< @brief MSCI trick mode playback at slow motion speeds */
#define SYSTEMOBJECT_MSCI_TM_FLAGS_FORWARD_FAST_2X         (0x0004U)          /**< @brief MSCI trick mode playback at 2x forward speed */
#define SYSTEMOBJECT_MSCI_TM_FLAGS_FORWARD_FAST_UNLIMITED  (0x0100U)          /**< @brief MSCI trick mode playback at fast forward speeds */
#define SYSTEMOBJECT_MSCI_TM_FLAGS_REWIND_FAST_UNLIMITED   (0x8000U)          /**< @brief MSCI trick mode playback at fast rewind speeds */

#endif

