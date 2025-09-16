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
 * @brief System Object - Speed Position Info
 *
 *
*/

#ifndef SYSTEMOBJECT_SPI_H_
#define SYSTEMOBJECT_SPI_H_

/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/
#define SYSTEMOBJECT_SPI_REF_POINT_START   (0x01U)  /**< position is in offset from start of file */
#define SYSTEMOBJECT_SPI_REF_POINT_CURRENT (0x02U)  /**< position is in offset from current position in file  */
#define SYSTEMOBJECT_SPI_REF_POINT_END     (0x03U)  /**< position is in offset from end of file */

/** @} */

/**
 @addtogroup SYSTEMOBJECT_IF
 @{
*/
#define SYSTEMOBJECT_SPI_RESPONSE_TYPE_UPDATE  (0x01U)  /**< MSM reports speed or position status as a result of a call to UpdateSelectionObject */
#define SYSTEMOBJECT_SPI_RESPONSE_TYPE_QUERY   (0x02U)  /**< MSM reports speed or position status as a result of a call to QueryStatusObject */

/** @} */

#endif

