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
 * @brief System Object - Subtitle Info
 *
 *
*/

#ifndef SYSTEMOBJECT_STI_H_
#define SYSTEMOBJECT_STI_H_

/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/

#define SYSTEMOBJECT_STI_SUBTITLE_TYPE_STANDARD                    (0x0000010U)    /*!< @brief Subtitle type is Standard */ 

#define SYSTEMOBJECT_STI_SUBTITLE_TYPE_STANDARD_4_TO_3             (0x0000011U)    /*!< @brief Subtitle type for display on 4:3 aspect ratio display  */ 
#define SYSTEMOBJECT_STI_SUBTITLE_TYPE_STANDARD_16_TO_9            (0x0000012U)    /*!< @brief Subtitle type for display on 16:9 aspect ratio monitor */ 
#define SYSTEMOBJECT_STI_SUBTITLE_TYPE_STANDARD_2_21_TO_1          (0x0000013U)    /*!< @brief Subtitle type for display on 2.21:1 aspect ratio monitor */ 

#define SYSTEMOBJECT_STI_SUBTITLE_TYPE_HARD_OF_HEARING             (0x0000020U)    /*!< @brief Subtitle type is Hard of Hearing */

#define SYSTEMOBJECT_STI_SUBTITLE_TYPE_HARD_OF_HEARING_4_TO_3      (0x0000021U)    /*!< @brief Subtitle type is Hard of Hearing for display on 4:3 aspect ratio monitor */
#define SYSTEMOBJECT_STI_SUBTITLE_TYPE_HARD_OF_HEARING_16_TO_9     (0x0000022U)    /*!< @brief Subtitle type is Hard of Hearing for display on 16:9 aspect ratio monitor */
#define SYSTEMOBJECT_STI_SUBTITLE_TYPE_HARD_OF_HEARING_2_21_TO_1   (0x0000023U)    /*!< @brief Subtitle type is Hard of Hearing for display on 2.21:1 aspect ratio monitor */

#define  SYSTEMOBJECT_STI_SUBTITLE_TYPE_STANDARD_HD                (0x0000014U)    /*!< @brief Subtitle type for display on HD monitor */
#define  SYSTEMOBJECT_STI_SUBTITLE_TYPE_HARD_OF_HEARING_HD         (0x0000024U)    /*!< @brief Subtitle type is Hard of Hearing for display on HD monitor */

/** @} */ /* SYSTEMOBJECT_STI_STATUS */


#endif

