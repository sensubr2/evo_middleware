/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 */

/* Description : VGC stubs for Return Path tests */

#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include <http_api.h>
#include <vgc_stub.h>
#include <systemutil_thread.h>
#include <systemutil_ctx.h>

#if 0
#define TEST_OBJ_HANDLE 0x11223344

#define SIGN_HDR_1      "SIGN-HDR-1: First private HTTP header in a GET request. Server's URL mai be here."
#define SIGN_HDR_2      "SIGN-HDR-2: Next header contains the HTTP default header's signatur."
#define SIGN_HDR_3      "SIGN-HDR-3: ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789abcdefghijklmnopqrstuvwxyz9876543210"
#define SIGN_HDR_4      "SIGN-HDR-4: This is the last private HTTP header in a GET request."

#define CRYPT_HDR_1     "CRYPT-HDR-1: First private HTTP header in a POST request. Server's URL mai be here."
#define CRYPT_HDR_2     "CRYPT-HDR-2: Next header contains some info for the AUTH server."
#define CRYPT_HDR_3     "CRYPT-HDR-3: abcdefghijklmnopqrstuvwxyz9876543210ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
#define CRYPT_HDR_4     "CRYPT-HDR-4: This is the last private HTTP header in a POST request."

#define CHECK_HDR_1     "CHECK-HDR-1: First private HTTP header from server response."
#define CHECK_HDR_2     "CHECK-HDR-2: Second private HTTP header from server."

#define DECRYPT_HDR_1   "DECRYPT-HDR-1: Private HTTP header from server to decrypt."
#define DECRYPT_HDR_2   "DECRYPT-HDR-2: Private HTTP header from server to decrypt."

#define TOKEN                   '|'

#define SIGN_SECURITY_FIELD     "SIGN_SECURITY_FIELD"
#define ENCRYPT_SECURITY_FIELD  "ENCRYPT_SECURITY_FIELD"

#define CHECK_DECRYPT_SECURITY_FIELD  "CHECK_DECRYPT_SECURITY_FIELD"

#define MAX_OBJECT_HANDLE    25U

typedef struct _thr_args
{
        VGC_RP_HANDLE handle;
        VGC_RP_ClientNotify *cb;
}thr_args;

typedef struct _notif_params_t
{
        VGC_RP_HANDLE handle;
        bool shouldnotifnow;
        bool threadshouldexit;
        SYSTEMUTIL_CTX_Context http_Ctx;
        SYSTEMUTIL_THR_Thread_t vgc_thread;
        SYSTEMUTIL_THR_Mutex_t mutex;
}notif_params;

void *vgc_stub_thread(void *args);

extern void *HTTP_Test_Ctx_Malloc(uint32_t size);
extern SYSTEM_STATUS HTTP_Test_Ctx_Free(void *ptr);
extern int HTTP_Test_Ctx_PrintMsg(char *msg);
extern int HTTP_Test_Ctx_PrintErr(char *msg);

static uint8_t *g_sign_sec_fields[4]    = { (uint8_t *)SIGN_HDR_1,
        (uint8_t *)SIGN_HDR_2,
        (uint8_t *)SIGN_HDR_3,
        (uint8_t *)SIGN_HDR_4 };
static uint8_t *g_encrypt_sec_fields[8] = { (uint8_t *)SIGN_HDR_1,
        (uint8_t *)SIGN_HDR_2,
        (uint8_t *)SIGN_HDR_3,
        (uint8_t *)SIGN_HDR_4,
        (uint8_t *)CRYPT_HDR_1,
        (uint8_t *)CRYPT_HDR_2,
        (uint8_t *)CRYPT_HDR_3,
        (uint8_t *)CRYPT_HDR_4 };

static uint32_t gvgchandle = (uint32_t)TEST_OBJ_HANDLE;
static notif_params gnotpar_array[MAX_OBJECT_HANDLE];
static uint32_t application = (uint32_t)0;
#endif

VGC_RP_STATUS  VGC_RP_Init(void)
{
    return VGC_RP_STATUS_OK;
}


VGC_RP_STATUS VGC_RP_Term(void)
{

    return VGC_RP_STATUS_OK;
}


VGC_RP_STATUS VGC_RP_BackChannel_CreateObject (VGC_RP_HANDLE *obj_handle)
{

        return VGC_RP_STATUS_OK;

}


VGC_RP_STATUS VGC_RP_BackChannel_DestroyObject (VGC_RP_HANDLE obj_handle)
{

        return VGC_RP_STATUS_OK;

}

VGC_RP_STATUS VGC_RP_BackChannel_SetClientNotify (VGC_RP_HANDLE obj_handle, VGC_RP_ClientNotify *pNotify)
{


        return VGC_RP_STATUS_OK;

}

#if 0
void *vgc_stub_thread(void *args)
{
    thr_args *p_thr_args = (thr_args *)args;

    int i = 0;

    for(i=0;i < (int)MAX_OBJECT_HANDLE; i++)
    {
        if(p_thr_args->handle == gnotpar_array[i].handle)
        {
            (void)SYSTEMUTIL_THR_MutexLock(&gnotpar_array[i].mutex);
            gnotpar_array[i].threadshouldexit = false;
            (void)SYSTEMUTIL_THR_MutexUnlock(&gnotpar_array[i].mutex);
            break;
        }
    }

    if(i < (int)MAX_OBJECT_HANDLE)
    {
        while(!gnotpar_array[i].threadshouldexit)
        {
            if ((application & (uint32_t) VGC_RP_NOTIFY_FAILS) == (uint32_t) VGC_RP_NOTIFY_FAILS)
            {
                application = (uint32_t)0;
                (void)(p_thr_args->cb(p_thr_args->handle));
            }
            else if(true == gnotpar_array[i].shouldnotifnow)
            {
                (void)(p_thr_args->cb(p_thr_args->handle));
            }
            else
            {
                /* misra */
            }
            (void)sleep(1U);
        }
    }
    (void)HTTP_Test_Ctx_Free(p_thr_args);
    SYSTEMUTIL_THR_Exit(NULL);
    return NULL;
}
#endif

VGC_RP_STATUS VGC_RP_BackChannel_SetApplicationId (VGC_RP_HANDLE obj_handle,
                                                   VGC_RP_APP_ID *application_id)
{
    {return VGC_RP_STATUS_OK;}
}



VGC_RP_STATUS VGC_RP_BackChannel_IsAuthenticationTypeSupported (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_TYPE authentication, uint8_t *is_supported)
{

    return VGC_RP_STATUS_OK;
}



VGC_RP_STATUS VGC_RP_BackChannel_SetAuthenticationType (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_TYPE authentication)
{
    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_BackChannel_IsAuthenticationSchemeSupported (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_SCHEME scheme, uint8_t *is_supported)
{
            return VGC_RP_STATUS_OK;

}

VGC_RP_STATUS VGC_RP_BackChannel_SetAuthenticationScheme (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_SCHEME scheme)
{

    {return VGC_RP_STATUS_OK;}
}

VGC_RP_STATUS VGC_RP_BackChannel_IsSignatureTypeSupported (VGC_RP_HANDLE obj_handle, VGC_RP_SIGNATURE_TYPE signature, uint8_t *is_supported)
{

    return VGC_RP_STATUS_OK;
}


VGC_RP_STATUS VGC_RP_BackChannel_SetSignatureType (VGC_RP_HANDLE obj_handle,
                                                   VGC_RP_SIGNATURE_TYPE signature)
{
    return VGC_RP_STATUS_OK;
}


VGC_RP_STATUS VGC_RP_BackChannel_IsEncryptionTypeSupported (VGC_RP_HANDLE obj_handle,
                                                            VGC_RP_ENCRYPTION_TYPE encryption,
                                                            uint8_t *is_supported)
{

    return VGC_RP_STATUS_OK;
}


VGC_RP_STATUS VGC_RP_BackChannel_SetEncryptionType (VGC_RP_HANDLE obj_handle,
                                                    VGC_RP_ENCRYPTION_TYPE encryption)
{
    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_BackChannel_EstablishCommunicationSession (VGC_RP_HANDLE obj_handle,
                                                                uint8_t *desc_list,
                                                                uint32_t desc_list_size)
{

       return VGC_RP_STATUS_OK;

}

#if 0
VGC_RP_STATUS VGC_RP_BackChannel_GetCommunicationSessionStatus (VGC_RP_HANDLE obj_handle,
                                                                uint32_t *status)
{
    if ((application & (uint32_t) VGC_RP_GET_COMMUNICATION_SESSION_STATUS_FAILS) == (uint32_t) VGC_RP_GET_COMMUNICATION_SESSION_STATUS_FAILS)
    {
        application = (uint32_t)0;
        return VGC_RP_STATUS_FAIL;
    }
    else
    {
        *status = VGC_RP_SESSION_STATUS_OK;
        return VGC_RP_STATUS_OK;
    }
}
#endif

VGC_RP_STATUS VGC_RP_BackChannel_GetPropertyValue (VGC_RP_HANDLE obj_handle, uint32_t property_id, uint32_t *property_value)
{

    {
        return VGC_RP_STATUS_OK;
    }
}


VGC_RP_STATUS VGC_RP_BackChannel_GetCommunicationSessionURL (VGC_RP_HANDLE obj_handle, uint8_t *url_buffer, uint32_t *url_buffer_size)
{
    return VGC_RP_STATUS_OK;


}

VGC_RP_STATUS VGC_RP_BackChannel_NetworkResponseToChallenge (VGC_RP_HANDLE obj_handle,
                                                             uint8_t *challenge,
                                                             uint32_t challenge_size,
                                                             uint8_t *response,
                                                             uint32_t *response_size,
                                                             uint8_t *peer_name)
{
    return VGC_RP_STATUS_OK;
}


VGC_RP_STATUS VGC_RP_BackChannel_EnterBilateralAuthentication(VGC_RP_HANDLE obj_handle)
{

    {return VGC_RP_STATUS_OK;}
}


VGC_RP_STATUS VGC_RP_BackChannel_ExitBilateralAuthentication (VGC_RP_HANDLE obj_handle)
{
    {return VGC_RP_STATUS_OK;}
}


VGC_RP_STATUS VGC_RP_BackChannel_BiRequestChallenge (VGC_RP_HANDLE obj_handle, uint8_t *challenge1)
{



     return VGC_RP_STATUS_OK;

}


VGC_RP_STATUS VGC_RP_BackChannel_BiProcessResponseToChallenge(VGC_RP_HANDLE obj_handle,
                                                              uint8_t *response1,
                                                              uint8_t *challenge2,
                                                              uint8_t *response2)
{

        return VGC_RP_STATUS_OK;

}

VGC_RP_STATUS VGC_RP_BackChannel_SignPackets (VGC_RP_HANDLE   obj_handle,
                                              uint32_t        num_packets,
                                              uint8_t         **packets,
                                              uint32_t        *packet_lengths,
                                              uint8_t         *security_field,
                                              uint32_t        *security_field_size)
{

            return VGC_RP_STATUS_OK;


}

VGC_RP_STATUS VGC_RP_BackChannel_SignPacket (VGC_RP_HANDLE obj_handle,
                                             uint32_t num_packets,
                                             uint8_t **packets,
                                             uint32_t *packet_lengths,
                                             uint8_t *security_field)
{

    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_BackChannel_CheckPacketsSignature (VGC_RP_HANDLE   obj_handle,
                                                        uint32_t         num_packets,
                                                        uint8_t          **packets,
                                                        uint32_t         *packet_lengths,
                                                        uint8_t          *security_field,
                                                        uint32_t         security_field_size)
{
        return VGC_RP_STATUS_OK;

}

VGC_RP_STATUS VGC_RP_BackChannel_CheckPacketSignature (VGC_RP_HANDLE obj_handle,
                                                       uint32_t num_packets,
                                                       uint8_t **packets,
                                                       uint32_t *packet_lengths,
                                                       uint8_t *security_field)
{

        return VGC_RP_STATUS_OK;

}

VGC_RP_STATUS VGC_RP_BackChannel_EncryptPackets(VGC_RP_HANDLE   obj_handle,
                                                uint32_t        num_packets,
                                                uint8_t         **packets,
                                                uint32_t        *packet_lengths,
                                                uint8_t         *security_field,
                                                uint32_t        *security_field_size)
{

     return VGC_RP_STATUS_OK;

}

VGC_RP_STATUS VGC_RP_BackChannel_EncryptPacket (VGC_RP_HANDLE obj_handle,
                                                uint32_t num_packets,
                                                uint8_t **packets,
                                                uint32_t *packet_lengths,
                                                uint8_t *security_field)
{

    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_BackChannel_DecryptPackets(VGC_RP_HANDLE   obj_handle,
                                                uint32_t        num_packets,
                                                uint8_t         **packets,
                                                uint32_t        *packet_lengths,
                                                uint8_t         *security_field,
                                                uint32_t        security_field_size)
{

        return VGC_RP_STATUS_OK;

}

VGC_RP_STATUS VGC_RP_BackChannel_DecryptPacket (VGC_RP_HANDLE obj_handle,
                                                uint32_t num_packets,
                                                uint8_t **packets,
                                                uint32_t *packet_lengths,
                                                uint8_t *security_field)
{

        return VGC_RP_STATUS_OK;

}

VGC_RP_STATUS VGC_RP_BackChannel_GetItemsFromSecurityField( VGC_RP_HANDLE   obj_handle,
                                                            uint8_t         *security_field,
                                                            uint32_t        security_field_size,
                                                            uint32_t        *num_items,
                                                            uint8_t         **items,
                                                            uint32_t        *item_lengths)
{


   return VGC_RP_STATUS_OK;

}

VGC_RP_STATUS VGC_RP_BackChannel_GetSecurityFieldFromItems (VGC_RP_HANDLE   obj_handle,
                                                            uint32_t        num_items,
                                                            uint8_t         **items,
                                                            uint32_t        *item_lengths,
                                                            uint8_t         *security_field,
                                                            uint32_t        *security_field_size)
{

    return VGC_RP_STATUS_OK;

}



