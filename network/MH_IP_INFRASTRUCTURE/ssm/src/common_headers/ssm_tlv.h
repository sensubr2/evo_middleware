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

    Description:
    This module provides all the functions necessary for handling
    the type, length, value (TLV) data format in the SSM.


    Change History
    
    Date        Author      Description
    12/03/06    A. Bolt     Initial File
    29/03/06    N.Garbett   Added SSM_TLV_ExtractData

*************************************************************************/

#ifndef SSM_TLV_H
#define SSM_TLV_H

#include <stdint.h>

/** @defgroup SSM_TLV SSM TLV Management
  * @ingroup SSM_PrivateDefinitions
  * This module contains definitions and interfaces private to the SSM message component
  */

/** @addtogroup SSM_TLV
  * The following component interface belongs to group SSM_GROUP and is private to the SSM code
  *  @{
  */

/** @brief structure used to hold the SSM Client search criteria records 
*/
typedef struct ssm_tlv
{
    SSM_TLV_MESSAGE_TYPE type;     /**< TLV type */
    uint16_t             length;   /**< TLV length */
    uint8_t *            dataPtr;  /**< Pointer to TLV data */
} SSM_TLV_STRUCT;

/** @brief Adds TLV structure in a block of data
    @param[in] tlv TLV
    @param[in] data Block of data to place TLV in
    @return uint8_t New pointer location in data block

    Adds a TLV into the data block and returns the new pointer
*/
uint8_t * SSM_TLV_Encode(const SSM_TLV_STRUCT * tlv, uint8_t * data);

/** @brief Decodes a TLV from a block of data (BUT NO memcpy done)
    @param[in] data Block of data to place TLV in
    @param[in,out] tlv TLV
    @return uint8_t New pointer location in data block
*/
uint8_t * SSM_TLV_Decode(uint8_t * data, SSM_TLV_STRUCT * tlv);


/** @brief Extracts data from a TLV into the supplied output buffer
    @param[in] tlv points at a TLV returned from a TLV_Decode function 
    @param[out] outBufferPtr pointer to output buffer where message will be decoded
    @return SSM_STATUS_OK or SSM_STATUS_TLV_DECODE_ERROR
*/
SYSTEM_STATUS SSM_TLV_ExtractData(const SSM_TLV_STRUCT * tlv, uint8_t * outBufferPtr);

/** @} 
  * End of SSM group belonging
  */

#endif /* SSM_TLV_H */
