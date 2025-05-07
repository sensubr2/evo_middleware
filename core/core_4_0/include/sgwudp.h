/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  System
*  File Name           :  Sgwudp.h
*  Author              :  Aravind.ht
*  Originated          :  April 16, 2008.
*
*  Description         :  Header File for the Secure Gateway for UDP. Exposes the
*                         Functions that need to be called to use the Secure Gateway
*                         Client.
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.35  $$Author:             $$Date:                 $
******************************************************************************/

#ifndef _SGWUDP_H
#define _SGWUDP_H

#define SGW_MAX_PACKET_SIZE                 (1466)
#define SGW_SYNTAX_VERSION                  (01)
#define SGW_CLIENT_REQUEST                  (0x00)
#define SGW_SERVER_CHALLENGE                (0x01)
#define SGW_CLIENT_AUTHENTICATED_REQUEST    (0x02)
#define SGW_AUTHENTICATE_TAG                (0x01)
#define SGW_AUTHENTICATION_TAG              (0x02)
#define SGW_AUTHORIZATION_REQUIRED          (401)
#define SGW_PROXY_AUTHENTICATION_REQUIRED   (407)
#define SGW_REALM                           (0x01)
#define SGW_NDS_DEFAULT_ALGORITHM           (0x01)
#define SGW_IS_OPEN                         (0x00)
#define SGW_MAX_NUM_CLIENTS                 (10)
#define SGW_MESSAGE_TAG_SIZE                (10)
#define SGW_USERNAME_SIZE                   (34)
#define SGW_RESPONSE_SIZE                   (16)
#define SGW_MAX_NONCE_SIZE                  (16)
#define SGW_MAX_STRING_SIZE                 (100)

typedef enum _sgw_status
{
    SGW_OK,
    SGW_NOT_OK,
    SGW_PARAM_NOT_OK,
    SGW_RESEND_PACK,
    SGW_LOCKOUT,
    SGW_CARD_STATUS_FAIL,    /* SGW Card Specific Errors: map directly to the ones defined in sgw_api.h*/
    SGW_CARD_IN_PROGRESS,
    SGW_CARD_NOT_ENOUGH_BUFFER_SPACE,
    SGW_CARD_AUTHENTICATION_FAILED,
    SGW_CARD_COMMUNICATION_TIMEOUT,
    SGW_CARD_DATA_INVALID,
    SGW_CARD_NO_FREE_BUFFER,
    SGW_CARD_INVALID_ID,
    SGW_CARD_INVALID_CHALLENGE,
    SGW_CARD_BUFFER_OVERFLOW,
    SGW_CARD_SEND_OVERFLOW,
    SGW_CARD_SEND_FAILURE

}SGW_STATUS;


typedef struct _sgw_authenticate_header
{
    UBYTE   message_tag[SGW_MESSAGE_TAG_SIZE];
    UBYTE   syntax_version;
    UBYTE   message_type;
    UBYTE   header_length[2];
    UBYTE   tag;
    UBYTE   length[2];
    UBYTE   authentication_error_code[2];
    UBYTE   nonce[SGW_MAX_NONCE_SIZE];
    UBYTE   algorithm_type;
    UBYTE   realm;
    UBYTE   lockout_flag;
}SGW_AUTHENTICATE_HEADER;

typedef struct _sgw_authentication_header
{
    UBYTE   message_tag[SGW_MESSAGE_TAG_SIZE];
    UBYTE   syntax_version;
    UBYTE   message_type;
    UBYTE   header_length[2];
    UBYTE   tag;
    UBYTE   length[2];
    UBYTE   nonce[SGW_MAX_NONCE_SIZE];
    UBYTE   algorithm_type;
    UBYTE   realm;
    UBYTE   username_length;
    UBYTE   username[SGW_USERNAME_SIZE];
    UBYTE   response[SGW_RESPONSE_SIZE];
}SGW_AUTHENTICATION_HEADER;


typedef struct _sgw_client
{
    BOOLEAN lock_out;
    BOOLEAN authenticate;
    struct sockaddr_in server;
    SGW_AUTHENTICATION_HEADER authentication_header;
}SGW_CLIENT;


/*Semaphore to make this entire module thread safe */
OS_EVENT *sgw_udp_sem;


/***********************************************************************************/
/*                          Function Prototypes                                    */
/***********************************************************************************/
SGW_STATUS SGWProcessIncomingPacket(UBYTE *sgw_pack,
                                     ULONG sgw_pack_len,
                                     UBYTE **pack,
                                     ULONG *pack_len,
                                     struct sockaddr_in server_addr);

SGW_STATUS SGWProcessOutgoingPacket(UBYTE *sgw_pack,
                                    ULONG sgw_pack_len,
                                    UBYTE **pack,
                                    ULONG *pack_len,
                                    struct sockaddr_in dest_addr);

SGW_STATUS SGWUdpInitialize();

#endif /* _SGWUDP_H */

