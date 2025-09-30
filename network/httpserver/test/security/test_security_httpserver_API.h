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

#ifndef TEST_SECURITY_HTTPSERVER_API_H_
#define TEST_SECURITY_HTTPSERVER_API_H_

/* Functions declaration : API Test Suite ---------------------------------*/
void HTTPSERVER_API_Test_Security_Big_Url(void);

void HTTPSERVER_API_Test_Security_Tricky_Url(void);

void HTTPSERVER_API_Test_Security_Very_Long_Header(void);

void HTTPSERVER_API_Test_Security_All_Official_Headers(void);

void HTTPSERVER_API_Test_Security_Very_Large_Post_Payload(void);

void HTTPSERVER_API_Test_Security_Slow_Post_Payload(void);

void HTTPSERVER_API_Test_Security_Other_Method_Request(void);
/* ------------------------------------------------------------------------*/


#endif /* TEST_SECURITY_HTTPSERVER_API_H_ */
