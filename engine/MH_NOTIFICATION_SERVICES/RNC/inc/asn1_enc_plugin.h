/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef RNC_ASN1_ENC_PLUGIN_H_
#define RNC_ASN1_ENC_PLUGIN_H_

/** @brief RNC_ASN1_PLUGIN object struct. */
typedef struct RNC_ASN1_ENC_PLUGIN_TAG
{
    uint32_t            type;
    char                *buffer;
    uint32_t            size;
    uint32_t            encodedSize;
}RNC_ASN1_ENC_PLUGIN;

/*===========================================================================*/
/**  @Form TMS message and Encode into ASN1 protocl with Given buffer
  *
  *  @param[in] this - The object context.
  *  @param[out] schema - The schema id.
  *  @param[out] padding_length - The padding length.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_Encode( RNC_ASN1_ENC_PLUGIN *this,
        uint16_t functionID, unsigned long messageID, uint8_t *msg, uint32_t msg_size );

/*===========================================================================*/
/**  @Get the signed message body.
  *
  *  @param[in] this - The object context.
  *  @param[out] schema - The schema id.
  *  @param[out] padding_length - The padding length.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
void RNC_ASN1_PLUGIN_Encode_Free(RNC_ASN1_ENC_PLUGIN *this);

#endif /*RNC_ASN1_ENC_PLUGIN_H_*/


