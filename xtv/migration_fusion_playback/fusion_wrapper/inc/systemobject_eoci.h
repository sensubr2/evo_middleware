/*
    Copyright (c) NDS Limited 2005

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
 * @brief System object Edge Of Content Info
 *
 *
*/

#ifndef SYSTEMOBJECT_EOCI_H_
#define SYSTEMOBJECT_EOCI_H_

/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/

#define SYSTEMOBJECT_EOCI_BEGINNING_OF_CONTENT (0x01U)  /**< streaming reached end of content */
#define SYSTEMOBJECT_EOCI_NOT_EDGE_OF_CONTENT  (0x02U)  /**< streaming not in edge of content */
#define SYSTEMOBJECT_EOCI_END_OF_CONTENT       (0x03U)  /**< streaming reached beginning of content */


/** @} */

#endif

