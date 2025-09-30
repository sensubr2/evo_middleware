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

#endif /*CACRYPTO_INCLUDED*/

