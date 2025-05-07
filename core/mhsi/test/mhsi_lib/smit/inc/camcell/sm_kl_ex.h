/*******************************************************************************
* Copyright (C), 2003-2013, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    sm_kl_ex.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2013-12-09
* Description:  SM1670 KL module driver APIs header file.
* History:
*               Jollen Wang   2013-12-09  v1.0 created
*******************************************************************************/

#ifndef __SM_KL_EX_H
#define __SM_KL_EX_H

#ifdef  __cplusplus
extern "C" {
#endif

typedef int klHandle_t;

#define MAX_CW_CNT              32
#define MAX_KL_REQUEST_CNT      8

#define INVALID_KL_HANDLE       (klHandle_t)(0)

enum klScene {
    KL1_TO_ADES_SKEY,       /*for ADES encrypt/decrypt, KL1 result to ADES_B key register*/
    KL2_TO_ADES_SKEY,       /*for ADES encrypt/decrypt, KL2 result to ADES_B key register*/

    KL1_TO_TSP1_LSD_CW,     /*for common descramble scene*/
    KL1_TO_TSP1_ESA_CW,     /*for common descramble scene*/

    KL1_TO_TSP2_LSD_CW,     /*for PVR record descrambler CW*/
    KL1_TO_TSP2_ESA_CW,     /*for PVR record descrambler CW*/
    KL2_TO_TSP2_CCK,        /*for PVR record rescrambler CCK*/

    KL2_TO_TSP1_LSD_CW,     /*for PVR playback CW*/
    KL2_TO_TSP1_ESA_CW,     /*for PVR playback CW*/
};

enum klAlgorithm {
    KL_ALG_AES,
    KL_ALG_TDES,
};

/*
* Root key index guidance:
*   byte3: Indicate DOB operation, if byte3=0xFF,means DOB is needed;
*   byte2: reserved;
*   byte1: EK0 index, if byte1=0xFF,means no need to transfer EK0;
*   byte0: SK0 index, if byte0=0xFF,means no need to transfer SK0
*/
#define DOB_ROOT_KEY_PRESET    0xFFFFFFFF    //从解模糊化结果寄存器选择预置的ROOT KEY
#define PLAIN_ROOT_KEY_PRESET  0x00FFFFFF    //从明文ROOT KEY寄存器选择预置的ROOT KEY

enum klVMXRootKey {
    VMX_SSUK_2_CACHE = 0,           /*verimatrix SSUK for cache decryption*/
    VMX_SSUK_2_ADES_B_KEY,          /*verimatrix SSUK for ADES_B decryption*/
    VMX_RTK0_2_KL1,                 /*verimatrix root key 0*/
    VMX_RTK1_2_KL1,                 /*verimatrix root key 1*/
    VMX_RTK2_2_KL1,                 /*verimatrix root key 2*/
    VMX_RTK3_2_KL1,                 /*verimatrix root key 3*/
    VMX_ADES_C_OUT_2_ADES_A_KEY,    /*ADES_C result to ADES_A key register, for verimatrix*/
};

unsigned long SM_KLRequest(enum klScene i_scene, unsigned long i_layerCnt, 
                           enum klAlgorithm i_algorithm, klHandle_t *o_kl);
unsigned long SM_KLRootKeySet(klHandle_t i_kl, unsigned long i_rootKey);
unsigned long SM_KLEkeySet(klHandle_t i_kl, unsigned long i_level, unsigned char *i_ekey);
unsigned long SM_KLECWSet(klHandle_t i_kl, unsigned char i_cwIndex, unsigned char i_isOdd, 
                          unsigned char *i_cw, unsigned long i_cwLen);
unsigned long SM_KLRelease(klHandle_t i_kl);

#ifdef  __cplusplus
}
#endif

#endif // __SM_KL_EX_H
