/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#define MOCK_PASS_THROUGH       0xFFFFFFFF
#define MOCK_ALWAYS_FAIL        0x123FFF00U


void SO_MOCK_SYSTEMLOCATOR_SetCallToFail(uint32_t call_to_fail);
void SO_MOCK_MEMMAN_SetCallToFail(uint32_t call_to_fail);
void SO_MOCK_SYSTEMCONFIG_SetCallToFail(uint32_t call_to_fail);
void SO_MOCK_SYSTEMSTRING_SetCallToFail(uint32_t call_to_fail);
void SO_MOCK_DIAG_SetCallToFail(uint32_t call_to_fail);
void SO_MOCK_pthread_SetCallToFail(uint32_t call_to_fail);

uint32_t SO_SYSTEMSTRING_Init(void);
uint32_t SO_SYSTEMLOCATOR_Term                 (void);

uint32_t SO_SYSTEMSTRING_Term (void);
uint32_t SO_DIAG_LOG_Init                 (void);
uint32_t SO_DIAG_LOG_Term             (void);

void SO_MOCK_SYSTEMUTIL_SetCallToFail(uint32_t call_to_fail);



