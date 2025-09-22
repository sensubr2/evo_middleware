/*  ================================================================================================
    Copyright (c) 1995 - 2011 : NDS Limited

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation is vested in NDS Limited and may not be 
    used except in accordance with the terms of the license that you have entered into with NDS 
    Limited. Use of this material without an express license from NDS Limited shall be an 
    infringement of copyright and any other intellectual property rights that may be incorporated 
    with this material. This software is intended for internal use only and is supplied "AS-IS" with 
    no other warranty expressed or implied.
    ================================================================================================

    Product Name:       Videoguard DRM
    Component Name:     DRM Agent

    @brief              HTTP porting layer

    ============================================================================================= */

#ifndef H_LLT_HTTP_CON
#define H_LLT_HTTP_CON

#define HTTP_MAX_URL_LEN   256
#define HTTP_MAX_TARGET_LEN   1024

#define CONNECTION_NAME "I_con"
#define POST_TRANS "POST"
#define GET_TRANS "GET"
#define HTTP_VER "HTTP/1.1"

#define HTTP_METHOD_POST   1
#define HTTP_METHOD_GET   2

#define HTTP_SEND_TIMEOUT    5 /*in seconds*/ 

#ifdef __cplusplus
extern "C" {
#endif

int LLT_HttpInitialization(void);
int LLT_HttpShutdown(void);

int LLT_HttpOpenConnection( int connection_type, char *host_str, unsigned short port, unsigned char *target, unsigned long *connection_handle );
int LLT_HttpCloseConnection( unsigned long connection_handle );
int LLT_HttpSendData( unsigned long	connection_handle,
                  unsigned long	header_size,
                  unsigned char	*p_header,
                  unsigned long	data_size,
                  unsigned char	*p_data,
                  int            method_type);
int LLT_HttpRecvData( unsigned long connection_handle,
                  unsigned long	*headers_size,
                  unsigned char	**headers,
                  unsigned long	*data_size,
                  unsigned char	**data );
int LLT_HttpCloseSendRequest( unsigned long connection_handle );
void print_String_To_Hex(unsigned char * string ,unsigned long length);

#ifdef HTTP_DEBUG
void LLT_SetDesiredHttpReturnStatus(unsigned long status, int retries_count);
unsigned long LLT_GetDesiredHttpReturnStatus(void);
int LLT_GetInjectionTriesCount(void);
void LLT_DecreaseInjectionTriesCount(void);
void LLT_UnsetHttpreturnStatusTesting(void);
#endif

#ifdef __cplusplus
};
#endif

#endif
