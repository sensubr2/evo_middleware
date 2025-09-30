/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */

#ifndef TEST_DIGEST_HTTPSERVER_API_H_
#define TEST_DIGEST_HTTPSERVER_API_H_

/* Functions declaration : API Test Suite ---------------------------------*/
void HTTPSERVER_API_Test_Digest_Authentication_Sync(void);

void HTTPSERVER_API_Test_Digest_Authentication_Async(void);

void HTTPSERVER_API_Test_Digest_Authentication_Connection_Close(void);

void HTTPSERVER_API_Test_Digest_Authentication_Request_With_Authorization_Header(void);

void HTTPSERVER_API_Test_Digest_Authentication_And_Alias(void);
/* ------------------------------------------------------------------------*/


#endif /* TEST_DIGEST_HTTPSERVER_API_H_ */
