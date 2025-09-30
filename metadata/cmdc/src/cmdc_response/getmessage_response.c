/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include <string.h> 
#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "cmdc_request.h"
#include "cmdc_response.h"
#include "parser_api.h"

static SYSTEM_STATUS decode_message_object (void* lMessageObj, const Cmdc_Request_Params_t *requestParams, CMDC_API_Get_Message_Response_t* get_message_response);
static SYSTEM_STATUS decode_classificationId_object ( void* classificationIdArr, const Cmdc_Request_Params_t *requestParams, CMDC_API_ClassificationId_Messages_Pair_t * keyedMessages);
static SYSTEM_STATUS decode_Promoation_Message_object ( void* PromotionMessageObj, const Cmdc_Request_Params_t *requestParams, CMDC_API_Message_t * PromotionMessage);
static SYSTEM_STATUS decode_Banner_Promotion_object( void* BannerPromotionObj, const Cmdc_Request_Params_t *requestParams, CMDC_API_Banner_Message_t * bannerMessage);
static SYSTEM_STATUS decode_Textual_Promotion_object( void* TextualPromotionObj, const Cmdc_Request_Params_t *requestParams, CMDC_API_Text_Message_t * textMessage);
static SYSTEM_STATUS decode_Message_Id ( const uint8_t *lStr, const Cmdc_Request_Params_t *requestParams, CMDC_API_Message_Id_t *MessageId);
static SYSTEM_STATUS decode_Promotion_Msg_fields ( void* PromotionObj, uint8_t *fieldStr, SYSTEMSTRING_Handle * SysStrHndl, const Cmdc_Request_Params_t *requestParams );

extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;
extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;


SYSTEM_STATUS decode_Get_Message_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse)
{
    SYSTEM_STATUS                                       lStatus                                     = CMDC_API_STATUS_OK;
    CMDC_API_Get_Message_Response_t         *get_message_response   = NULL;
    void                                                            *lMessageObj                        = NULL;
        
    CMDC_FN_ENTRY("decode_Get_Message_Response");

    cmdcResponse->responseType  = CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE;

    get_message_response = &cmdcResponse->response_tag.get_message_response;

    lMessageObj = extractObject(object, "messages");

    if ( decode_message_object(lMessageObj, requestParams, get_message_response) != CMDC_API_STATUS_OK )
    {
        CMDC_LOG_ERROR(("decode_message_object failed" ));
        lStatus = CMDC_API_STATUS_FAILED;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*messages:[] - filling CMDC_API_ClassificationId_Messages_Pair_t*/

static SYSTEM_STATUS decode_message_object (void* lMessageObj, const Cmdc_Request_Params_t *requestParams, CMDC_API_Get_Message_Response_t* get_message_response)
{
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_OK;
    uint32_t lCount = 0U;
    void* classificationIdArr = NULL;

    CMDC_FN_ENTRY("decode_message_object");

    if (lMessageObj)
    {   
        /*keyed_messages*/
        
        get_message_response->num_of_keyed_messages = GetNumberofChildNodes(lMessageObj);
        get_message_response->keyedMessages = (CMDC_API_ClassificationId_Messages_Pair_t *)CMDC_MALLOC(
                                                                            (uint32_t)(get_message_response->num_of_keyed_messages * sizeof(CMDC_API_ClassificationId_Messages_Pair_t)));
                                                                            
        if (get_message_response->keyedMessages == NULL)                                                                            
        {       
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else 
        {
            for(lCount = 0U; lCount < get_message_response->num_of_keyed_messages; lCount++)
            {
                classificationIdArr = GetChildNodeAtIndex(lMessageObj, lCount);             

                if ( decode_classificationId_object (classificationIdArr, requestParams, &get_message_response->keyedMessages[lCount]) != CMDC_API_STATUS_OK )
                {
                    CMDC_LOG_ERROR(("decode_classificationId_object failed" ));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }            
                                                                            
    }
    else
    {
        CMDC_LOG_ERROR(("Messages are not available"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }   

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*classification:[] - filling CMDC_API_Message_t*/

static SYSTEM_STATUS decode_classificationId_object ( void* classificationIdArr, const Cmdc_Request_Params_t *requestParams, CMDC_API_ClassificationId_Messages_Pair_t * keyedMessages)
{
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_OK;
    uint8_t* lStr = NULL;
    uint32_t lCount = 0U;
    void* PromotionMessageObj = NULL;
    
    CMDC_FN_ENTRY("decode_classificationId_object");

    if (classificationIdArr)
    {   
        /*messages*/        
        keyedMessages->num_of_messages  = GetArraySize(classificationIdArr);

        lStr = GetObjectKey(classificationIdArr);

        if (!lStr)
        {
            CMDC_LOG_ERROR(("Geting KEY is  failed"));
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &keyedMessages->classificationId) != SYSTEMLOCATOR_STATUS_OK)
            {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
            }
            else if (SYSTEMLOCATOR_SetStringProperty(keyedMessages->classificationId, SYSTEMLOCATOR_PROPID_S_CRID_URI, lStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                keyedMessages->messages = (CMDC_API_Message_t *)CMDC_MALLOC(
                                        (uint32_t)(keyedMessages->num_of_messages * sizeof(CMDC_API_Message_t)));

                if (keyedMessages->messages == NULL)                                                                            
                {       
                    CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
                else 
                {
                    for(lCount = 0U; lCount < keyedMessages->num_of_messages; lCount++)
                    {
                        PromotionMessageObj = GetArrayItem(classificationIdArr, lCount);            
                        if ( decode_Promoation_Message_object (PromotionMessageObj, requestParams, &keyedMessages->messages[lCount]) != CMDC_API_STATUS_OK )
                        {
                            CMDC_LOG_ERROR(("decode_Promoation_Message_object failed"));
                            lStatus = CMDC_API_STATUS_FAILED;
                        }
                    }
                }            
            }
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Key-Value pair is not available"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }   

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*textualPromotion / bannerPromotion : Object*/

static SYSTEM_STATUS decode_Promoation_Message_object ( void* PromotionMessageObj, const Cmdc_Request_Params_t *requestParams, CMDC_API_Message_t * PromotionMessage)
{
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_OK;
    uint8_t *lStr = NULL;

    CMDC_FN_ENTRY("decode_Promoation_Message_object");

    if (PromotionMessageObj)
    {
        lStr = extractString(PromotionMessageObj, "uri");
        if(lStr)
        {
            CMDC_LOG_INFO(("Banner_Promotion object"));         
            PromotionMessage->messageType = CMDC_API_MESSAGE_TYPE_BANNER;

            if ( decode_Banner_Promotion_object (PromotionMessageObj, requestParams, &PromotionMessage->message_tag.bannerMessage) != CMDC_API_STATUS_OK )
            {
                CMDC_LOG_ERROR(("decode_Banner_Promotion_object failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("Textual_Promotion object"));
            PromotionMessage->messageType = CMDC_API_MESSAGE_TYPE_TEXT;

            if ( decode_Textual_Promotion_object (PromotionMessageObj, requestParams, &PromotionMessage->message_tag.textMessage) != CMDC_API_STATUS_OK )
            {
                CMDC_LOG_ERROR(("decode_Textual_Promotion_object failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Promotion Message is not available"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    
    CMDC_FN_EXIT(lStatus);
    return lStatus; 
}


/* bannerPromotion : Object*/

static SYSTEM_STATUS decode_Banner_Promotion_object( void* BannerPromotionObj, const Cmdc_Request_Params_t *requestParams, CMDC_API_Banner_Message_t * bannerMessage)
{
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_OK;
    uint8_t *lStr = NULL;

    CMDC_FN_ENTRY("decode_Banner_Promotion_object");

    lStr = extractString(BannerPromotionObj, "id");
    
    if ( decode_Message_Id ( lStr, requestParams, &bannerMessage->bannerMessageId) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("decode_Message_Id failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else if(decode_Promotion_Msg_fields(BannerPromotionObj, (uint8_t *)"uri", &bannerMessage->bannerUri, requestParams) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Getting uri failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else if(decode_Promotion_Msg_fields(BannerPromotionObj, (uint8_t *)"linkType", &bannerMessage->bannerLinkType, requestParams) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Getting linkType failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else if(decode_Promotion_Msg_fields(BannerPromotionObj, (uint8_t *)"link", &bannerMessage->bannerLink, requestParams) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Getting link failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else if(decode_Promotion_Msg_fields(BannerPromotionObj, (uint8_t *)"offer", &bannerMessage->offer, requestParams) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Getting offer failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        CMDC_LOG_INFO(("Sucessfully parsed Banner Promotion"));
        lStatus = CMDC_API_STATUS_OK;
    }
    
    CMDC_FN_EXIT(lStatus);
    return lStatus; 
}

/*textualPromotion: Object*/

static SYSTEM_STATUS decode_Textual_Promotion_object( void* TextualPromotionObj, const Cmdc_Request_Params_t *requestParams, CMDC_API_Text_Message_t * textMessage)
{
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_OK;
    uint8_t *lStr = NULL;

    CMDC_FN_ENTRY("decode_Textual_Promotion_object");
    
    lStr = extractString(TextualPromotionObj, "id");
    if (decode_Message_Id ( lStr, requestParams, &textMessage->textMessageId) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("decode_Message_Id failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else if(decode_Promotion_Msg_fields(TextualPromotionObj, (uint8_t *)"text", &textMessage->promoText, requestParams) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("decode_Promotion_Msg_fields - text failed" ));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else if(decode_Promotion_Msg_fields(TextualPromotionObj, (uint8_t *)"offer", &textMessage->offer, requestParams) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("decode_Promotion_Msg_fields - offer failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }   
    else
    {
        CMDC_LOG_INFO(("Sucessfully parsed Textual Promotion"));
        lStatus = CMDC_API_STATUS_OK;
    }
    
    CMDC_FN_EXIT(lStatus);
    return lStatus; 
}

/*promotion id => offerid,communicationid : string*/

static SYSTEM_STATUS decode_Message_Id ( const uint8_t *lStr, const Cmdc_Request_Params_t *requestParams, CMDC_API_Message_Id_t *MessageId)
{   
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_OK;
    uint8_t *lCommaPos = (uint8_t *)strchr((const char *)lStr, (int) '~');
    uint8_t *lOfferIdStr = NULL;
    uint8_t *lCommunicationIdStr = NULL;
    uint32_t lLength = strlen((const char *)lStr);
    uint32_t lOfferIdLength = 0U;
    uint32_t lCommunicationIdLength = 0U;

    CMDC_FN_ENTRY("decode_Message_Id");

    CMDC_LOG_INFO(("lStr %s", lStr));

    if ( lCommaPos != NULL)
    {
        *lCommaPos = 0U;
        lOfferIdLength = (uint32_t)strlen((const char *)lStr);
        *lCommaPos = 126U; /* 126U = '~' symbol*/

        lCommunicationIdLength = ((lLength - lOfferIdLength) - 1U);

        lOfferIdStr = (uint8_t *)CMDC_MALLOC(   lOfferIdLength + 1U);
        if(!lOfferIdStr)
        {       
                CMDC_LOG_ERROR(("CMDC_MALLOC failed" ));
                lStatus = CMDC_API_STATUS_FAILED;
                return lStatus;
        }
        
        lCommunicationIdStr = (uint8_t *)CMDC_MALLOC(lCommunicationIdLength + 1U);
        if(!lCommunicationIdStr)
        {       
                CMDC_LOG_ERROR(("CMDC_MALLOC failed" ));
                lStatus = CMDC_API_STATUS_FAILED;
                CMDC_FREE(lOfferIdStr);
                return lStatus;
        }

        strncpy((char *)lOfferIdStr, (const char *)lStr, (size_t)lOfferIdLength );
        lOfferIdStr[lOfferIdLength] = (uint8_t)'\0';

        strcpy((char *)lCommunicationIdStr, (const char *)(lStr+lOfferIdLength+1));

        CMDC_LOG_INFO(("lOfferIdStr %s", lOfferIdStr));

        if ( SYSTEMSTRING_Create( (const uint8_t*)lOfferIdStr, 
                                    (uint8_t)strlen((const char *)lOfferIdStr), 
                                    SYSTEMSTRING_ENCODING_UTF8, 
                                    requestParams->lang, 
                                    true, 
                                    &MessageId->offerId) != SYSTEMSTRING_STATUS_OK )
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_Create failed for offerid"));
            lStatus = CMDC_API_STATUS_FAILED;
            CMDC_FREE(lOfferIdStr);
            CMDC_FREE(lCommunicationIdStr);
            return lStatus;
        }

        CMDC_LOG_INFO(("lCommunicationIdStr %s", lCommunicationIdStr));

        if ( SYSTEMSTRING_Create( (const uint8_t*) lCommunicationIdStr, 
                                    (uint8_t)strlen((const char *)lCommunicationIdStr), 
                                    SYSTEMSTRING_ENCODING_UTF8, 
                                    requestParams->lang, 
                                    true, 
                                    &MessageId->communicationId) != SYSTEMSTRING_STATUS_OK )
        {       
            CMDC_LOG_ERROR(("SYSTEMSTRING_Create failed for CommunicationId"));
            lStatus = CMDC_API_STATUS_FAILED;
            CMDC_FREE(lOfferIdStr);
            CMDC_FREE(lCommunicationIdStr);
            return lStatus;
        }

        CMDC_FREE(lOfferIdStr);
        CMDC_FREE(lCommunicationIdStr);
    }
    else
    {
        CMDC_LOG_ERROR(("cannot findout the offerid & CommunicationId"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus; 
}

/*fields : string*/

static SYSTEM_STATUS decode_Promotion_Msg_fields ( void* PromotionObj, uint8_t *fieldStr, SYSTEMSTRING_Handle * SysStrHndl, const Cmdc_Request_Params_t *requestParams )
{
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_OK;
    uint8_t *lStr = NULL;

    CMDC_FN_ENTRY("decode_Promotion_Msg_fields");
    
    if (fieldStr)
    {
        lStr = extractString(PromotionObj, (char*)fieldStr);
        
        if ( SYSTEMSTRING_Create( (const uint8_t*)lStr, (uint8_t)strlen((const char *)lStr), SYSTEMSTRING_ENCODING_UTF8, requestParams->lang, 
                                    true, SysStrHndl) != SYSTEMSTRING_STATUS_OK )
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_Create failed for CommunicationId"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Field string is NULL"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    
    CMDC_FN_EXIT(lStatus);
    return lStatus; 
}

