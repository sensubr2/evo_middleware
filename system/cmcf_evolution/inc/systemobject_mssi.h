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
 * @brief System Object - Media Streaming Status Info
 *
 *
*/

#ifndef SYSTEMOBJECT_MSSI_H_
#define SYSTEMOBJECT_MSSI_H_

/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/
#define SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED    (0x00000001U)   /**< Streaming has stopped */
#define SYSTEMOBJECT_MSSI_TYPE_STREAMING_FREEZED    (0x00000002U)   /**< Streaming has frozen */

/** @cond SHOW_DEPRECATED */
/**
 * @brief References 

 *   SYSTEMOBJECT_MSSI_TYPE_STREAMING_RESUMED 

 *   property and value
 * @deprecated 
 */
#define SYSTEMOBJECT_MSSI_TYPE_STREAMING_RESUMED    (0x00000003U)   /**< Streaming has been resumed */
/** @endcond */

/** @} */ /* SYSTEMOBJECT_MSSI_STATUS */

#endif

