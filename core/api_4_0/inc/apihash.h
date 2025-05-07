/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    system
*  File Name           :    apihash.h
*  Author              :    vinita kumari
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   vinita kumari  $$Date:   Aug 07 2020 $
*
******************************************************************************/


#ifndef HASH_API_HEADER_INC
#define HASH_API_HEADER_INC


#define HASHIG_STATUS_OK                     (0)
#define HASHIG_STATUS_NOT_OK                 (1)
#define HASHIG_INVALID_PARAM                 (2)

/**
* @param[in] ca_stb_identity_ex    This structure contain STB ID and its length
* @param[in] duration              This variable contain duration In second ,This is the duration which client want to staggered the
                                   HTTP request to cloud.
* @param[out]rand                  This is final rand value in millisecond, which client will use to start the Timer to make
                                   HTTP Request

* @retval  status                  HASHIG_INVALID_PARAM  :: If any of the params value are not in range or NULL
                                   HASHIG_STATUS_NOT_OK  : IF any of the SHA256 or memcpy API fails
                                   HASHIG_STATUS_OK


*@brief
*This function use SHA-256 Algorithum and generate 32Byte Message Digest using STB ID as input. Copying 32 byte message
* to 4 Byte varaible "hash" and same will be MOD with the duration passed and result will be returned.
*/


STATUS APIGetRandTimeBasedOnSTBIDsha256HashKey(CA_STB_IDENTITY_EX *ca_stb_identity_ex,uint32_t  duration,uint32_t *rand);


#endif


