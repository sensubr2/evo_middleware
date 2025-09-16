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
 * @brief System Object - Network Status Info
 *
 *
*/

#ifndef SYSTEMOBJECT_NSI_H_
#define SYSTEMOBJECT_NSI_H_

/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/

#define SYSTEMOBJECT_NSI_STATUS_TYPE_RUNNING    (0x01U)  /*!< @brief Packets can be read from the network source */
#define SYSTEMOBJECT_NSI_STATUS_TYPE_TIMED_OUT  (0x02U)  /*!< @brief Packets have not been read from the network srouce for some time */

/** @} */

#endif

