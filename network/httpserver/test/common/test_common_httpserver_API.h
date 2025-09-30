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

#ifndef TEST_COMMON_HTTPSERVER_API_H_
#define TEST_COMMON_HTTPSERVER_API_H_

/* Functions declaration : API Test Suite ---------------------------------*/
void HTTPSERVER_API_Test_Common_Basic_Coverage(void);
void HTTPSERVER_API_Test_Common_Nominal_Scenario(void);
void HTTPSERVER_API_Test_Common_Digest_Authentication(void);
void HTTPSERVER_API_Test_Common_Register_Unregister(void);
void HTTPSERVER_API_Test_Common_Usual_Use_Cases(void);
void HTTPSERVER_API_Test_Common_GetCloseSocket_Scenario(void);
void HTTPSERVER_API_Test_Common_POST_Scenario(void);
void HTTPSERVER_API_Test_GetDocRoot(void);
void HTTPSERVER_API_Test_GetDocRoot_InvalidParam(void);
void HTTPSERVER_API_Test_GetDocRoot_LibNotInitialized(void);

/* ------------------------------------------------------------------------*/


#endif /* TEST_COMMON_HTTPSERVER_API_H_ */
