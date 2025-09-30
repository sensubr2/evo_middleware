/*****************************************************************************
*  Copyright (c) 2013  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Generic verifier Interface
*  Task/Module Name    :     CA Cryptography
*  File Name                  :    cacrypto.h
*  Author                      :    Sandesh Shivalingaiah
*  Originated                 :
*
*  Description                :    This file contains the CASM configuration functions 
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:    $
*
******************************************************************************/
#ifndef CACRYPTO_INCLUDED
#define CACRYPTO_INCLUDED

/*Function Prototypes*/
/*******************************************************************************
 *
 *  Function Name : CA_PerformVerifierOperation
 *  Description      : Performs CA encryption or decryption of data.
 *
 *  Parameters     : [IN]: operation_type 
 *                        [IN]: key_data 
 *                        [IN]: input_data
 *                        [IN]: input_data_size
 *                        [OUT]: output_data 
 *                        [OUT]: output_data_size
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS CA_PerformVerifierOperation(VERIFIER_OPERATION_TYPE operation_type,
                                        VERIFIER_OPERATION_CRYPTO_KEY_DATA *key_data,
                                        UBYTE *input_data, 
                                        ULONG input_data_size, 
                                        UBYTE *output_data, 
                                        ULONG *output_data_size);

/*********************************************************************
 * Function: CA_PerformCryptoOnAppKey
 *
 * Description: Function that supports CASM_CRYPTO_OPERATION_KEY_TYPE_CLEAR which 
 *                  takes seed and key pair for performing Encrypt/Decrypt operation 
 *                  For CASM_CRYPTO_OPERATION_KEY_TYPE_CLEAR , this function performs 3 step operation
 *                  Step 1: Hash_calc on App Seed, generates a output pre_key
 *                  Step 2: Encrypt the App Key , take crypto key as pre_key and generates output enc_key
 *                  Step 3: Encrypt the input_data , taking crypto key as enc_key and generates output encrypted data
 *                  Note: This Api also supports CASM_CRYPTO_OPERATION_TYPE_MINI_ENCRYPT/DECRYPT
 *                  for handling Mini verifier bug.
 *                  The other key type support can be extended in the same API in future.
 * Parameters:
 * CASM_CRYPTO_OPERATION_TYPE - CA Operation required CASM_CRYPTO_OPERATION_TYPE
                                                    ENCRYPT/DECRYPT/MINI_ENCRYPT/MINI_DECRYPT  
 * CASM_CRYPTO_APPKEY_KEY_DATA - App key information, Seed_length,Seed_data ,key_length,Key_data
 * input_data                        -  Input to be encrypted/decrypted
 * input_data_size                  - Size of input data
 * output_data                      - Output data
 * output_data_size               - Size of output (bytes)
 *
 * Returns:
 *   OK                  - on successful completion
 *   NOT_OK   - if one of the parameters was incorrect.
*********************************************************************/

STATUS CA_PerformCryptoOnAppKey(const CASM_CRYPTO_APPKEY_CONTROL_INFO *ctrl_msg,CASM_CRYPTO_DATA_INFO *data_buffer);


#endif /*CACRYPTO_INCLUDED*/

