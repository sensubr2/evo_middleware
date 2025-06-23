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

#ifndef RNC_ASN1_PLUGIN_H_
#define RNC_ASN1_PLUGIN_H_

#include "rnc_msg.h"
#include "rnc_utils.h"
#include "TmsMessage.h"

/** @cond PRIVATE_API */

#define ASN1_PROTOCOL (0)
#define XML1_PROTOCOL (0xA5)

#define ILLEGAL_MESSAGE_ID        (0xFFFFFFFF)

typedef enum RNC_ASN1_OBJ_PR_TAG
{
    E_RNC_ASN1_OBJ_TYPE_UNDEF = 0,
    E_RNC_ASN1_OBJ_TYPE_TmsMessage_t,
    E_RNC_ASN1_OBJ_TYPE_Message_t,
    E_RNC_ASN1_OBJ_TYPE_LAST
}RNC_ASN1_OBJ_TYPE;
/** @brief RNC_ASN1_PLUGIN object struct. */
typedef struct RNC_ASN1_PLUGIN_TAG
{
    RNC_ASN1_OBJ_TYPE type;
    union msg
    {
        Message_t        *message;
        TmsMessage_t    *tms_message;
    } choice;
}RNC_ASN1_PLUGIN;

typedef struct RNC_ASN1_ENC_PLUGIN_TAG
{
    RNC_ASN1_OBJ_TYPE   type;
    char                *buffer;
    uint32_t            size;
    uint32_t            encodedSize;
}RNC_ASN1_ENC_PLUGIN;

typedef enum RNC_ASN1_PLUGIN_MSG_TYPE_TAG 
{ 
    E_RNC_ASN1_PLUGIN_MSG_TYPE_UNDEF =  0, /*!< @brief undef message type*/
    E_RNC_ASN1_PLUGIN_MSG_TYPE_CLEAR, /*!< @brief a clear message type */
    E_RNC_ASN1_PLUGIN_MSG_TYPE_SIGNED, /*!< @brief a signed message type */
    E_RNC_ASN1_PLUGIN_MSG_TYPE_LAST /*!< @brief last message type type*/
} RNC_ASN1_PLUGIN_MSG_TYPE;

/*===========================================================================*/
/**  @brief Constructor of the RNC_ASN1_PLUGIN object.
  *
  *  @param[in] this - The object context.
  *  @param[in] type - type of object conteined in the msg
  *  @param[in] msg - buffer reference that contain the message .
  *  @param[in] msg_size - The size of the message.
  *
  *  @retval    #RNC_STATUS_OK If successful 
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_Construct(RNC_ASN1_PLUGIN *this, RNC_ASN1_OBJ_TYPE type, const uint8_t *msg, uint32_t msg_size);

/*===========================================================================*/
/**  @brief Destruct the RNC_ASN1_PLUGIN object.
  *
  *  @param[in] this - The object context.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_Destruct(RNC_ASN1_PLUGIN *this);

/*===========================================================================*/
/**  @Get the message type.
  *
  *  @param[in] this - The object context.
  *  @param[out] type - The type of the message.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_GetMessageType(const RNC_ASN1_PLUGIN *this, RNC_ASN1_PLUGIN_MSG_TYPE *type);

/*===========================================================================*/
/**  @brief Get the clear message message id.
  *
  *  @param[in] this - The object context.
  *  @param[out] message_id - The message id.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetMessageId(const RNC_ASN1_PLUGIN *this,uint32_t *message_id);

/*===========================================================================*/
/**  @brief Get the clear message body.
  *
  *  @param[in] this - The object context.
  *  @param[out] body_size - The message body size.
  *  @param[out] body - The message body.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetMessageBody(const RNC_ASN1_PLUGIN *this, uint8_t **body, int *body_size);

/*===========================================================================*/
/**  @Get the clear message function id.
  *
  *  @param[in] this - The object context.
  *  @param[out] function_id - The function id.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetFunctionId(const RNC_ASN1_PLUGIN *this,uint32_t *function_id);

/*===========================================================================*/
/**  @Get the clear message STB id.
  *
  *  @param[in] this - The object context.
  *  @param[out] device_id - The function id.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetSTBId(const RNC_ASN1_PLUGIN *this,uint32_t *device_id);

/*===========================================================================*/
/**  @brief Get the clear message profile id.
  *
  *  @param[in] this - The object context.
  *  @param[out] profile_id - The profile id.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetProfileId(const RNC_ASN1_PLUGIN *this,uint16_t *profile_id);

/*===========================================================================*/
/**  @Get the clear message token.
  *
  *  @param[in] this - The object context.
  *  @param[out] token - The message token.
  *  @param[out] token_size - The message token size.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful = token exist.
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error or message not need any ack.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetToken(const RNC_ASN1_PLUGIN *this, uint8_t **token, int *token_size);

/*===========================================================================*/
/**  @Get the signed message body.
  *
  *  @param[in] this - The object context.
  *  @param[out] body_size - The message body size.
  *  @param[out] body - The message body.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_SgnMsgGetMessageBody(const RNC_ASN1_PLUGIN *this, int *body_size, uint8_t **body);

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
RNC_MSG_STAT RNC_ASN1_PLUGIN_SgnMsgGetSigningInfo(const RNC_ASN1_PLUGIN *this, SchemaId_t *schema, long *padding_length);

/*===========================================================================*/
/**  @Get the initiation time.
  *
  *  @param[in] this - The object context.
  *  @param[out] timedate - The initiation time.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetInitiationTime(const RNC_ASN1_PLUGIN *this, SYSTEMTIME_TIMEDATE *timedate, uint16_t *millisecond );

/*===========================================================================*/
/**  @Get the expiration time.
  *
  *  @param[in] this - The object context.
  *  @param[out] timedate - The expiration time.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetExpirationTime(const RNC_ASN1_PLUGIN *this, SYSTEMTIME_TIMEDATE *timedate);

void RNC_ASN1_PLUGIN_Dump(RNC_ASN1_PLUGIN *this);

/*===========================================================================*/
/*                                                                           */
/*===========================================================================*/
int RNC_ASN1_CreateASN1(uint32_t destinationID, TMS_MSG_TARGET_ID function_id, int payload_size, uint8_t *payload, uint8_t **asn1payload);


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

#endif /*RNC_ASN1_PLUGIN_H_*/

