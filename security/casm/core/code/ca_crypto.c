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
*  Project Name             :   Generic CA Interface
*  Task/Module Name     :   CA Cryptography
*  File Name                  :   ca_crypto.c
*  Author                      :   Sandesh Shivalingaiah
*  Originated                 :
*
*  Description                :  Implementation for CA Cryptography
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:    $$Author:     $$Date:     $
*
******************************************************************************/

/*
*******************************************************************************
                    INCLUDES
*******************************************************************************
*/
/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apicagen.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "n3t008.h"
#include "system_common.h"
#include "xt_t048.h"
#include "ca_core.h"

/* Intramodule includes */
#include "ca_crypto.h"

/*
********************************************************************************
                    MACROS 
********************************************************************************
*/
/* Verifier takes input data as multiplier of 16 bytes */
#define VERIFIER_INPUT_DATA_UNIT_SIZE               (16)

/* Descriptor lengths(Fixed fields only) - Refer file n3t008.h for descriptor details*/
#define SIZE_OF_CRYPTO_OPERATION_DESCRIPTOR         (3)
#define SIZE_OF_CRYPTO_OPERATION_CONTROL_DESCRIPTOR (3)
#define SIZE_OF_CRYPTO_KEY_DESCRIPTOR               (4)
#define SIZE_OF_DATA_TO_PROCESS_DESCRIPTOR          (5)

/* Length of the fixed fields, that are after the descriptor_length field - Refer file n3t008.h */
#define FIXED_LENGTH_OF_CRYPTO_OPERATION_DESCRIPTOR (1)
#define FIXED_LENGTH_OF_CRYPTO_OPERATION_CONTROL_DESCRIPTOR (1)
#define FIXED_LENGTH_OF_CRYPTO_KEY_DESCRIPTOR       (2)
#define DATA_TO_PROCESS_008_DESCRIPTOR_LENGTH  (4)

#define CA_SIZE_ALIGNMENT 16

/*
********************************************************************************
                    FUNCTION DECLARATIONS
********************************************************************************
*/
static void CACRYPTO_GetGroupDescLenForVerifierOperation(VERIFIER_OPERATION_TYPE operation_type,UBYTE key_length,
                                                                        ULONG input_data_size,
                                                                        ULONG *groupDescLen); 
                                                                    
static STATUS CACRYPTO_BuildGroupDescForVerifierOperation(VERIFIER_OPERATION_TYPE operation_type,
                                                                    VERIFIER_OPERATION_CRYPTO_KEY_DATA *key_data,
                                                                    UBYTE *input_data, 
                                                                    ULONG input_data_size, 
                                                                    ULONG groupDescLen, 
                                                                    UBYTE *ptr_groupDesc);

static STATUS CACRYPTO_BuildCryptoOperationDesc(VERIFIER_OPERATION_TYPE operation_type,
                                                            UBYTE *ptr_groupDesc,
                                                            ULONG *bytes_added); 

static STATUS CACRYPTO_BuildCryptoOperationControlDesc(VERIFIER_OPERATION_TYPE operation_type,
                                                            UBYTE *ptr_groupDesc,
                                                            ULONG *bytes_added);

                                                    
static STATUS CACRYPTO_BuildCryptoKeyDesc(VERIFIER_OPERATION_CRYPTO_KEY_DATA *key_data,
                                                        UBYTE *ptr_groupDesc,
                                                        ULONG *bytes_added);

static void CACRYPTO_BuildDataToProcessDesc(UBYTE *input_data, 
                                                        ULONG input_data_size,
                                                        UBYTE *ptr_groupDesc,
                                                        ULONG *bytes_added); 

extern ULONG PutValueIntoBigEndien(UBYTE *buffer, int length, ULONG value);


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
                                        ULONG *output_data_size)
{
    STATUS status               = NOT_OK;
    ULONG groupDescLen          = 0;
    HANDLE mem_tag_groupDesc    = NULL;
    UBYTE *ptr_groupDesc        = NULL;
    NDS_STATUS ver_status       = NOT_OK;
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_PerformVerifierOperation",
            "input_data_size=%d *output_data_size=%d", input_data_size, *output_data_size));
    do
    {
        /* validate input params */
        if((NULL == input_data) || (NULL == output_data) || (NULL==key_data))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_PerformVerifierOperation",
                   "Invalid inputs input_data NULL=%s output_data NULL=%s key_data NULL=%s !!!",
                   ((NULL==input_data)?"TRUE":"FALSE"), ((NULL==output_data)?"TRUE":"FALSE"),
                   ((NULL==key_data)?"TRUE":"FALSE")));
            break;                   
        }
        
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_PerformVerifierOperation",
                "key_data->key_type=%d key_data->key_length=%d", key_data->key_type, key_data->key_length));
                
        if(NULL == key_data->key_data)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_PerformVerifierOperation",
                   "Invalid input key_data->key_data is NULL!!!"));               
            break;                   
        }
        if(0 != (input_data_size % VERIFIER_INPUT_DATA_UNIT_SIZE))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_PerformVerifierOperation",
                    "Verifier input data size=%d NOT multiplier of %d!!!", 
                    input_data_size, VERIFIER_INPUT_DATA_UNIT_SIZE));
            break;                    
        }
        /* Get length of the group of descriptors - CRYPTO_OPERATION_DESCRIPTOR ,
                                                                       CRYPTO_OPERATION_CONTROL_DESCRIPTOR,
                                                                       CRYPTO_KEY_DESCRIPTOR , 
                                                                       DATA_TO_PROCESS_DESCRIPTOR */
        CACRYPTO_GetGroupDescLenForVerifierOperation(operation_type,key_data->key_length, 
                                                        input_data_size, 
                                                        &groupDescLen);
        
        mem_tag_groupDesc = CORE_MAlloc(groupDescLen);
        if(NULL == mem_tag_groupDesc)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_PerformVerifierOperation",
                   "CORE_MAlloc failed!!!"));        
            break;
        }
        ptr_groupDesc = (UBYTE*)CORE_MLock((const HANDLE)mem_tag_groupDesc);
        if(NULL != ptr_groupDesc)
        {
            /* Build the group descriptor */
            if(OK == CACRYPTO_BuildGroupDescForVerifierOperation(operation_type,    
                                                    key_data,
                                                    input_data,
                                                    input_data_size,
                                                    groupDescLen, 
                                                    ptr_groupDesc))
            {
                /* Call verifier interface to perform the necessary operation */
                ver_status = X_PerformVerifierOperation((NDS_ULONG)VOP_PERFORM_CRYPTO_ACTION,
                                                   (NDS_UBYTE*)ptr_groupDesc, 
                                                   (NDS_ULONG)groupDescLen,
                                                   (NDS_UBYTE*)output_data, 
                                                   (NDS_ULONG*)output_data_size);
                if (OK == ver_status)
                {
                    status = OK;
                }
                else
                {                    
                    CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_PerformVerifierOperation",
                           "X_PerformVerifierOperation failed ver_status=%d!!!", ver_status));
                }
            }
            else
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_PerformVerifierOperation",
                       "CACRYPTO_BuildGroupDescForVerifierOperation failed!!!"));
            }
            CORE_MUnlock((const HANDLE)mem_tag_groupDesc);
            ptr_groupDesc = NULL;
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_PerformVerifierOperation",
                   "CORE_MLock failed!!!")); 
        } 
        CORE_MFree((const HANDLE)mem_tag_groupDesc);
        mem_tag_groupDesc = NULL; 
    }while(0);
    
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_PerformVerifierOperation",
            "status = %d", status));
    return status;
}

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
STATUS CA_PerformCryptoOnAppKey(const CASM_CRYPTO_APPKEY_CONTROL_INFO *ctrl_msg,CASM_CRYPTO_DATA_INFO *data_buffer)
{
    GCA_STATUS status = NOT_OK;
    UBYTE unused=0;
    ULONG out_hash_size = 0;
    ULONG out_enc_size = 0;
    UBYTE pre_key[16];
    UBYTE enc_key[16];
    VERIFIER_OPERATION_TYPE operation_type;
    VERIFIER_OPERATION_CRYPTO_KEY_DATA      hash_crypto_data;
    VERIFIER_OPERATION_CRYPTO_KEY_DATA      prekey_crypto_data;
    VERIFIER_OPERATION_CRYPTO_KEY_DATA      enckey_crypto_data;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"-> APICasmPerformCryptoOnAppKey",
                                            "ctrl_msg = %p data_buffer = %p", ctrl_msg, data_buffer));
    if((NULL != ctrl_msg) && (NULL != data_buffer))
    {
        /*For CASM_CRYPTO_OPERATION_KEY_TYPE_CLEAR : Three step operation is required and 
                      Seed_data , Key_data are mandatory */
        if(ctrl_msg->key_data->key_type == CASM_CRYPTO_OPERATION_KEY_TYPE_CLEAR)
        {
            /*Step 1:  Produce PreKey  */
            /*For VERIFIER_OPERATION_TYPE_HASH_CALC Key is not used */
            hash_crypto_data.key_type = unused;
            hash_crypto_data.key_length = unused;
            hash_crypto_data.key_data = (UBYTE *)&unused;
            out_hash_size = ctrl_msg->key_data->key_set.key_seed_data_set.seed_length;
            status = CA_PerformVerifierOperation(VERIFIER_OPERATION_TYPE_HASH_CALC,
                                            &hash_crypto_data,
                                            ctrl_msg->key_data->key_set.key_seed_data_set.seed_data,
                                            ctrl_msg->key_data->key_set.key_seed_data_set.seed_length,
                                            pre_key,
                                            &out_hash_size);
            
            /*Step 2:  Produce EncKey */
            prekey_crypto_data.key_type = VERIFIER_OPERATION_CRYPTO_KEY_TYPE_CLEAR;
            prekey_crypto_data.key_length = out_hash_size;
            prekey_crypto_data.key_data = (UBYTE *)pre_key;
            out_enc_size = ctrl_msg->key_data->key_set.key_seed_data_set.key_length;
            status = CA_PerformVerifierOperation(VERIFIER_OPERATION_TYPE_MINI_ENCRYPT,
                                            &prekey_crypto_data,
                                            ctrl_msg->key_data->key_set.key_seed_data_set.key_data,
                                            ctrl_msg->key_data->key_set.key_seed_data_set.key_length,
                                            enc_key,
                                            &out_enc_size);

            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"-> APICasmPerformCryptoOnAppKey",
                                                    "operation_type = %u ", ctrl_msg->operation_type));
            switch(ctrl_msg->operation_type)
            {
                case CASM_CRYPTO_OPERATION_TYPE_ENCRYPT :
                                operation_type = VERIFIER_OPERATION_TYPE_ENCRYPT;
                                break;
                case CASM_CRYPTO_OPERATION_TYPE_DECRYPT :
                                operation_type = VERIFIER_OPERATION_TYPE_DECRYPT;
                                break;
                case CASM_CRYPTO_OPERATION_TYPE_MINI_ENCRYPT :
                                operation_type = VERIFIER_OPERATION_TYPE_MINI_ENCRYPT;
                                break;
                case CASM_CRYPTO_OPERATION_TYPE_MINI_DECRYPT :
                                operation_type = VERIFIER_OPERATION_TYPE_MINI_DECRYPT;
                                break;
                default:
                       status = GCA_INVALID_PARAMETERS;
                       CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"<- APICasmPerformCryptoOnAppKey",
                                                "status = %d", status));
            }

           /* Step 3: Encrypt/decrypt actual password data*/
            if((NULL != data_buffer->input_data) && (0 != data_buffer->input_data) && (NULL != data_buffer->output_data) && (NULL != data_buffer->output_data_size)
                    && (!(data_buffer->input_data_size % CA_SIZE_ALIGNMENT)))
            {
                enckey_crypto_data.key_type = VERIFIER_OPERATION_CRYPTO_KEY_TYPE_CLEAR;
                enckey_crypto_data.key_length = out_enc_size;
                enckey_crypto_data.key_data = (UBYTE *)enc_key;
                status = CA_PerformVerifierOperation(operation_type,
                                                &enckey_crypto_data,
                                                data_buffer->input_data,
                                                data_buffer->input_data_size,
                                                data_buffer->output_data,
                                                data_buffer->output_data_size);
            }
            else
            {
                status = NOT_OK;
            }
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"<- APICasmPerformCryptoOnAppKey",
                                                "status = %d", status));
        }
        else
        {
            /*This API can be enhanced for other Key Types . Currently not supported */
        }
    }
    return status;
}



/*******************************************************************************
 *
 *  Function Name : CACRYPTO_GetGroupDescLenForVerifierOperation.
 *  Description      : Fetches length of the group of descriptors(CRYPTO_OPERATION_DESCRIPTOR ,
 *                                                                                  CRYPTO_KEY_DESCRIPTOR , 
 *                                                                                  DATA_TO_PROCESS_DESCRIPTOR).
 *
 *  Parameters     : [IN]: key_length.
 *                        [IN]: input_data_size.
 *                        [OUT]: groupDescLen.
 *  Changes         : none.
 *  Returns          : none.
 *
 ******************************************************************************/
static void CACRYPTO_GetGroupDescLenForVerifierOperation(VERIFIER_OPERATION_TYPE operation_type,UBYTE key_length,
                                                                    ULONG input_data_size,
                                                                    ULONG *groupDescLen)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CACRYPTO_GetGroupDescLenForVerifierOperation","Entry"));

    switch(operation_type)
    {
        case VERIFIER_OPERATION_TYPE_ENCRYPT:
        case VERIFIER_OPERATION_TYPE_DECRYPT:
        {
            *groupDescLen = SIZE_OF_CRYPTO_OPERATION_DESCRIPTOR;

            *groupDescLen += SIZE_OF_CRYPTO_KEY_DESCRIPTOR;
            *groupDescLen += key_length; /* variable len */

            *groupDescLen += SIZE_OF_DATA_TO_PROCESS_DESCRIPTOR;
            *groupDescLen += input_data_size; /* variable len */
            break;
        }

        case VERIFIER_OPERATION_TYPE_MINI_ENCRYPT:
        case VERIFIER_OPERATION_TYPE_MINI_DECRYPT:
        {
            *groupDescLen = SIZE_OF_CRYPTO_OPERATION_DESCRIPTOR;

            *groupDescLen += SIZE_OF_CRYPTO_KEY_DESCRIPTOR;
            *groupDescLen += key_length; /* variable len */

            *groupDescLen += SIZE_OF_CRYPTO_OPERATION_CONTROL_DESCRIPTOR;

            *groupDescLen += SIZE_OF_DATA_TO_PROCESS_DESCRIPTOR;
            *groupDescLen += input_data_size; /* variable len */
            break;
        }

        case VERIFIER_OPERATION_TYPE_HASH_CALC:
        {
            *groupDescLen = SIZE_OF_CRYPTO_OPERATION_DESCRIPTOR;

            *groupDescLen += SIZE_OF_DATA_TO_PROCESS_DESCRIPTOR;
            *groupDescLen += input_data_size; /* variable len */
            break;
        }

        default:
        {
            /*Do nothing*/
            break;
        }

    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CACRYPTO_GetGroupDescLenForVerifierOperation",
            "groupDescLen=%d", *groupDescLen));    
}


/*******************************************************************************
 *
 *  Function Name : CACRYPTO_BuildGroupDescForVerifierOperation.
 *  Description      : Builds the group descriptor(CRYPTO_OPERATION_DESCRIPTOR ,
 *                                                             CRYPTO_KEY_DESCRIPTOR , 
 *                                                             DATA_TO_PROCESS_DESCRIPTOR).
 *
 *  Parameters     : [IN]: operation_type.
 *                        [IN]: key_data.
 *                        [IN]: input_data.
 *                        [IN]: input_data_size.
 *                        [IN]: groupDescLen.
 *                        [OUT]: ptr_groupDesc.
 *  Changes         : none.
 *  Returns          : STATUS.
 *
 ******************************************************************************/
static STATUS CACRYPTO_BuildGroupDescForVerifierOperation(VERIFIER_OPERATION_TYPE operation_type,
                                                                VERIFIER_OPERATION_CRYPTO_KEY_DATA *key_data,
                                                                UBYTE *input_data, 
                                                                ULONG input_data_size, 
                                                                ULONG groupDescLen, 
                                                                UBYTE *ptr_groupDesc)
{
    STATUS status       = OK;
    ULONG bytes_added   = 0;
    
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CACRYPTO_BuildGroupDescForVerifierOperation",
            "Addr(ptr_groupDesc)=%p", ptr_groupDesc));
    switch(operation_type)
    {
        case VERIFIER_OPERATION_TYPE_ENCRYPT:
        case VERIFIER_OPERATION_TYPE_DECRYPT:
        {
            do
            {
                /* 1. Build the CRYPTO_OPERATION_DESCRIPTOR */
                status = CACRYPTO_BuildCryptoOperationDesc(operation_type, ptr_groupDesc, &bytes_added);
                if(OK != status)
                {
                    CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CACRYPTO_BuildGroupDescForVerifierOperation",
                           "CACRYPTO_BuildCryptoOperationDesc failed!!!"));        
                    break;
                }
                /* 2. Build the CRYPTO_KEY_DESCRIPTOR */
                 status = CACRYPTO_BuildCryptoKeyDesc(key_data, ptr_groupDesc+bytes_added, &bytes_added);
                 if(OK != status)
                 {
                     CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CACRYPTO_BuildGroupDescForVerifierOperation",
                            "CACRYPTO_BuildCryptoKeyDesc failed!!!"));        
                     break;
                 }
                /* 3. Build the DATA_TO_DESCRIPTOR */
                CACRYPTO_BuildDataToProcessDesc(input_data, input_data_size, ptr_groupDesc+bytes_added, &bytes_added);
            }while(0);
            break;
        }

        case VERIFIER_OPERATION_TYPE_MINI_ENCRYPT:
        case VERIFIER_OPERATION_TYPE_MINI_DECRYPT:
        {
            do
            {
                /* 1. Build the CRYPTO_OPERATION_DESCRIPTOR */
                status = CACRYPTO_BuildCryptoOperationDesc(operation_type, ptr_groupDesc, &bytes_added);
                if(OK != status)
                {
                    CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CACRYPTO_BuildGroupDescForVerifierOperation",
                           "CACRYPTO_BuildCryptoOperationDesc failed!!!"));        
                    break;
                }
                /* 2. Build the CRYPTO_KEY_DESCRIPTOR */
                 status = CACRYPTO_BuildCryptoKeyDesc(key_data, ptr_groupDesc+bytes_added, &bytes_added);
                 if(OK != status)
                 {
                     CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CACRYPTO_BuildGroupDescForVerifierOperation",
                            "CACRYPTO_BuildCryptoKeyDesc failed!!!"));        
                     break;
                 }
                 /* 3. Build the CRYPTO_OPERATION_CONTROL_DESCRIPTOR */
                 status = CACRYPTO_BuildCryptoOperationControlDesc(operation_type, ptr_groupDesc+bytes_added, &bytes_added);
                 if(OK != status)
                 {
                     CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CACRYPTO_BuildGroupDescForVerifierOperation",
                            "CACRYPTO_BuildCryptoOperationControlDesc failed!!!"));        
                     break;
                 }
                /* 4. Build the DATA_TO_DESCRIPTOR */
                CACRYPTO_BuildDataToProcessDesc(input_data, input_data_size, ptr_groupDesc+bytes_added, &bytes_added);
            }while(0);
            break;
        }

        case VERIFIER_OPERATION_TYPE_HASH_CALC:
        {
            do
            {
                /* 1. Build the CRYPTO_OPERATION_DESCRIPTOR */
                status = CACRYPTO_BuildCryptoOperationDesc(operation_type, ptr_groupDesc, &bytes_added);
                if(OK != status)
                {
                    CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CACRYPTO_BuildGroupDescForVerifierOperation",
                           "CACRYPTO_BuildCryptoOperationDesc failed!!!"));        
                    break;
                }
                /* 2. Build the DATA_TO_DESCRIPTOR */
                CACRYPTO_BuildDataToProcessDesc(input_data, input_data_size, ptr_groupDesc+bytes_added, &bytes_added);
            }while(0);
            break;
        }

        default:
        {
            /*Do nothing*/
            break;
        }
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CACRYPTO_BuildGroupDescForVerifierOperation",
            "bytes_added = %d, status = %d", bytes_added, status));
    return status;    
}

/*******************************************************************************
 *
 *  Function Name : CACRYPTO_BuildCryptoOperationDesc.
 *  Description      : Builds the CRYPTO_OPERATION_DESCRIPTOR.
 *
 *  Parameters     : [IN]: operation_type.
 *                        [OUT]: ptr_groupDesc.
 *                        [OUT]: bytes_added.
 *  Changes         : none.
 *  Returns          : STATUS.
 *
 ******************************************************************************/
static STATUS CACRYPTO_BuildCryptoOperationDesc(VERIFIER_OPERATION_TYPE operation_type,
                                                    UBYTE *ptr_groupDesc,
                                                    ULONG *bytes_added)
{
    STATUS status   = OK;
    USHORT indx     = 0;
    
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CACRYPTO_BuildCryptoOperationDesc",
            "Addr(ptr_groupDesc) = %p", ptr_groupDesc));
    /* 1. Tag - 1Byte*/
    ptr_groupDesc[indx++] = CRYPTO_OPERATION_008_DESCRIPTOR_TAG;
   
    /* 2. Length - 1Byte*/    
    ptr_groupDesc[indx++] = FIXED_LENGTH_OF_CRYPTO_OPERATION_DESCRIPTOR;
    
    /* 3. Operation type - 1Byte*/
    switch(operation_type)
    {
        case VERIFIER_OPERATION_TYPE_ENCRYPT:
        case VERIFIER_OPERATION_TYPE_MINI_ENCRYPT:
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CACRYPTO_BuildCryptoOperationDesc",
                    "VERIFIER_OPERATION_TYPE_ENCRYPT"));         
            ptr_groupDesc[indx++] = VOP_ENCRYPT;
            break;
        }
        case VERIFIER_OPERATION_TYPE_DECRYPT:
        case VERIFIER_OPERATION_TYPE_MINI_DECRYPT:
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CACRYPTO_BuildCryptoOperationDesc",
                    "VERIFIER_OPERATION_TYPE_DECRYPT"));           
            ptr_groupDesc[indx++] = VOP_DECRYPT;
            break;
        }
        case VERIFIER_OPERATION_TYPE_HASH_CALC:
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CACRYPTO_BuildCryptoOperationDesc",
                    "VERIFIER_OPERATION_TYPE_HASH_CALC"));           
            ptr_groupDesc[indx++] = VOP_HASH_CALC;
            break;
        }
        default:
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CACRYPTO_BuildCryptoOperationDesc",
                    "Invalid operation_type!!!"));
            status = NOT_OK;                                    
            break;
        }
    }  

    /* update bytes added */
    *bytes_added += indx;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CACRYPTO_BuildCryptoOperationDesc", 
            "bytes_added = %d, status = %d", *bytes_added, status));
    return status;    
}

/*******************************************************************************
 *
 *  Function Name : CACRYPTO_BuildCryptoOperationControlDesc.
 *  Description      : Builds the CRYPTO_OPERATION_CONTROL_DESCRIPTOR.
 *
 *  Parameters     : [IN]: operation_type.
 *                        [OUT]: ptr_groupDesc.
 *                        [OUT]: bytes_added.
 *  Changes         : none.
 *  Returns          : STATUS.
 *
 ******************************************************************************/
static STATUS CACRYPTO_BuildCryptoOperationControlDesc(VERIFIER_OPERATION_TYPE operation_type,
                                                    UBYTE *ptr_groupDesc,
                                                    ULONG *bytes_added)
{
    STATUS status   = OK;
    USHORT indx     = 0;
    
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CACRYPTO_BuildCryptoOperationControlDesc",
            "Addr(ptr_groupDesc) = %p", ptr_groupDesc));
    /* 1. Tag - 1Byte*/
    ptr_groupDesc[indx++] = CRYPTO_OPERATION_CONTROL_008_DESCRIPTOR_TAG;
   
    /* 2. Length - 1Byte*/    
    ptr_groupDesc[indx++] = FIXED_LENGTH_OF_CRYPTO_OPERATION_CONTROL_DESCRIPTOR;
    
    /* 3. Operation type - 1Byte*/
            ptr_groupDesc[indx++] = VOP_MINI_VER_OPERATION;

    /* update bytes added */
    *bytes_added += indx;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CACRYPTO_BuildCryptoOperationControlDesc", 
            "bytes_added = %d, status = %d", *bytes_added, status));
    return status;    
}


/*******************************************************************************
 *
 *  Function Name : CACRYPTO_BuildCryptoKeyDesc.
 *  Description      : Builds the CRYPTO_KEY_DESCRIPTOR.
 *
 *  Parameters     : [IN]: key_data.
 *                        [OUT]: ptr_groupDesc.
 *                        [OUT]: bytes_added.
 *  Changes         : none.
 *  Returns          : STATUS.
 *
 ******************************************************************************/
static STATUS CACRYPTO_BuildCryptoKeyDesc(VERIFIER_OPERATION_CRYPTO_KEY_DATA *key_data,
                                                UBYTE *ptr_groupDesc,
                                                ULONG *bytes_added)
{
    STATUS status   = OK;
    USHORT indx     = 0;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CACRYPTO_BuildCryptoKeyDesc",
            "Addr(ptr_groupDesc) = %p", ptr_groupDesc));  
    do
    {
        /* 1. Tag - 1Byte*/
        ptr_groupDesc[indx++] = CRYPTO_KEY_008_DESCRIPTOR_TAG;
       
        /* 2. Length - 1Byte*/    
        ptr_groupDesc[indx++] = (FIXED_LENGTH_OF_CRYPTO_KEY_DESCRIPTOR + key_data->key_length);

        /* 3. Key type - 1Byte */
        switch(key_data->key_type)
        {
            case VERIFIER_OPERATION_CRYPTO_KEY_TYPE_INDEX:
            {
                ptr_groupDesc[indx++] = VOP_VERIFIER_KEY_TYPE_INDEX;
                break;              
            }
            case VERIFIER_OPERATION_CRYPTO_KEY_TYPE_SEED:
            {
                ptr_groupDesc[indx++] = VOP_VERIFIER_KEY_TYPE_SEED;
                break;
            }
            case VERIFIER_OPERATION_CRYPTO_KEY_TYPE_CLEAR:
            {
                ptr_groupDesc[indx++] = VOP_VERIFIER_KEY_TYPE_CLEAR;
                break;
            }
            default:
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CACRYPTO_BuildCryptoKeyDesc",
                        "Invalid key_type!!!"));
                status = NOT_OK;                                                        
                break;
            }
        }  
        
        if(OK != status)
        {
            /* break. No point in proceeding further if status is not OK */
            break;
        }
        
        /* 4. Key length - 1Byte */
        ptr_groupDesc[indx++] = key_data->key_length;

        /* 5. Key info - variable */
        memcpy((void*)&ptr_groupDesc[indx], (const void*)key_data->key_data, (size_t)key_data->key_length);
        indx += key_data->key_length;

        /* update bytes added */
        *bytes_added += indx;
    }while(0);
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CACRYPTO_BuildCryptoKeyDesc", 
            "bytes_added = %d, status = %d", *bytes_added, status));
            
    return status;
}


/*******************************************************************************
 *
 *  Function Name : CACRYPTO_BuildDataToProcessDesc.
 *  Description      : Builds the DATA_TO_PROCESS_DESCRIPTOR.
 *
 *  Parameters     : [IN]: input_data.
 *                        [IN]: input_data_size.
 *                        [OUT]: ptr_groupDesc.
 *                        [OUT]: bytes_added.
 *  Changes         : none.
 *  Returns          : none.
 *
 ******************************************************************************/
static void CACRYPTO_BuildDataToProcessDesc(UBYTE *input_data, 
                                                ULONG input_data_size,
                                                UBYTE *ptr_groupDesc,
                                                ULONG *bytes_added)
{
    ULONG indx = 0;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CACRYPTO_BuildDataToProcessDesc",
            "Addr(ptr_groupDesc) = %p", ptr_groupDesc));       
    
    /* 1. Tag - 1Byte*/
    ptr_groupDesc[indx++] = DATA_TO_PROCESS_008_DESCRIPTOR_TAG;
   
    /* 2. Length - 4Bytes*/
    PutValueIntoBigEndien(&ptr_groupDesc[indx], DATA_TO_PROCESS_008_DESCRIPTOR_LENGTH, input_data_size);

    indx += DATA_TO_PROCESS_008_DESCRIPTOR_LENGTH;

    /* 3. Data to process - variable */
    memcpy((void*)&ptr_groupDesc[indx], (const void*)input_data, (size_t)input_data_size);
    indx += input_data_size;

    /* update bytes added */
    *bytes_added += indx; 

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CACRYPTO_BuildDataToProcessDesc", 
            "bytes_added = %d", *bytes_added));
}

