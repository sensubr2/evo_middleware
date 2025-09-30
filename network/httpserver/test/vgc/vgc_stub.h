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

/* Description : Additional VGC_RP defitions for HTTP tests */


#include <vgc_rp.h>

#define VGC_RP_APPLICATION_ID_FAILS                                     0x00000001
#define VGC_RP_ENTER_BILATERAL_AUTHENTICATION_FAILS     0x00000002
#define VGC_RP_EXIT_BILATERAL_AUTHENTICATION_FAILS      0x00000004
#define VGC_RP_DESTROY_OBJECT_FAILS                                     0x00000008
#define VGC_RP_CREATE_OBJECT_FAILS                                      0x00000010
#define VGC_RP_BIREQUEST_CHALLENGE_FAILS                            0x00000020
#define VGC_RP_BIPROCESS_RESPONSE_TO_CHALLENGE_FAILS    0X00000040
#define VGC_RP_INIT_FAILS                                                       0x00000080
#define VGC_RP_CHECK_PACKET_SIGNATURE_FAILS           0x00000100
#define VGC_RP_DECRYPT_PACKET_FAILS                   0x00000200

#define VGC_RP_ENCRYPT_PACKETS_FAILS                      0x00000400
#define VGC_RP_SET_CLIENT_NOTIFY_FAILS                    0x00000800  
#define VGC_RP_NOTIFY_FAILS                               0x00001000
#define VGC_RP_IS_AUTHENTICATION_SCHEME_SUPPORTED_FAILS   0x00004000
#define VGC_RP_SET_AUTHENTICATION_SCHEME_FAILS            0x00008000
#define VGC_RP_ESTABLISH_COMMUNICATION_SESSION_FAILS      0x00010000
#define VGC_RP_GET_COMMUNICATION_SESSION_STATUS_FAILS     0x00040000
#define VGC_RP_GET_COMMUNICATION_SESSION_URL_FAILS        0x00080000
#define VGC_RP_SIGN_PACKETS_FAILS                         0x00100000
#define VGC_RP_GET_ITEMS_FROM_SECURITY_FIELD_FAILS        0x00400000
#define VGC_RP_GET_SECURITY_FIELD_FROM_ITEMS_FAILS        0x00800000

#define URL_HDR         "NDS-URL:"

#define SAC_PORT 16581
#define SAC_PORT_STR "16581"

#define LOCALHOST     "127.0.0.1"
#define REMOTESERVER  "172.21.122.1"

#ifdef HTTP_TESTS_USE_REMOTESERVER
#define SERVER REMOTESERVER
#define AUTH_URL "http://"REMOTESERVER":"SAC_PORT_STR"/"
#else
#define AUTH_URL "http://"LOCALHOST":"SAC_PORT_STR"/"
#endif
