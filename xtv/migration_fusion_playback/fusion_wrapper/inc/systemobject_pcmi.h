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
 * @brief System Object - PCM Info
 *
 *
*/

#ifndef SYSTEMOBJECT_PCMI_H_
#define SYSTEMOBJECT_PCMI_H_

/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/
/** @cond SHOW_DEPRECATED */
/**
 * @brief References
 *	 SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE
 *	 SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_SIZE
 *	 SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_FORMAT
 *	 property and values
 * @deprecated
 */

#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_8         (0x00000001U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_11_025    (0x00000002U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_12        (0x00000004U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_16        (0x00000008U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_22_05     (0x00000010U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_24        (0x00000020U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_32        (0x00000040U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_44_1      (0x00000080U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_48        (0x00000100U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_64        (0x00000200U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_88_2      (0x00000400U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_RATE_96        (0x00000800U)

#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_SIZE_16        (0x00000001U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_SIZE_18        (0x00000002U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_SIZE_20        (0x00000004U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_SAMPLE_SIZE_24        (0x00000008U)

#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_FORMAT_BE             (0x00000001U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_FORMAT_LE             (0x00000002U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_FORMAT_SIGNED         (0x00000004U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_FORMAT_UNSIGNED       (0x00000008U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_FORMAT_STEREO         (0x00000010U)
#define SYSTEMOBJECT_PCMI_PCM_PLAYER_PCM_FORMAT_MONO           (0x00000020U)

/** @endcond */

/** @} */ /* SYSTEMOBJECT_PCMI_STATUS */


#endif

