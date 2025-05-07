/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHC SDLM Client
*  Task/Module Name    :MHC SDLM Parse CRX Module
*  File Name           :sdlm_parseCRX.c
*  Author              :Chinnodu Doureddi
*  Originated          :07/11/2017
*
*  Description         :This file has functions to parse .crx files and store
*  those values into the structure for application/package signing validation
*
******************************************************************************/

/* Ansi Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <stdbool.h>

#include "apisdlm.h"
#include "sdlm_log.h"
#include "sdlm_parseCRX.h"

/* Structure to hold the information for parsed CRX package */
CRX_STRUCTURE sdlm_mhc_crx = {0};
#ifdef _DEBUG
static void displayDataInHex(uint8_t *data, uint32_t length);

static void displayDataInHex(uint8_t *data, uint32_t length)
{
    int array_index;
    SDLM_DECLARE_FUNCTION("displayDataInHex");

    for(array_index=0; array_index<length; array_index++)
    {
        SDLM_LOG_INFO(("%x", data[array_index]));
    }
}
#endif

/*
 * 2 flow’s to be used for CMAF packages signing.

 * Flow 1 : Signing of CMAF packages which contains CISCO specific middleware components, Ex# Cobalt, Blink Browser etc.
 * 1. CISCO specific CMAF packages will be signed using iSET tool and signature will be embedded in the CRX header along with CMAF package.
 * 2. In public key section of crx header, we will put some special token to indicate that it’s not an actual public key and it will signal the verifier to use hardcoded public key to verify the signature of package.
 * 3. No need of  X509 certificate and certificate signature check for CISCO specific CMAF packages
 * 4. Verifier will have hardcoded public keys , hence API VGC_AI_CheckApplicationSignature needs to be enhanced to handle the same.


 * Flow 2: Signing of CMAF packages which contains 3rd party applications.
 * 1. CISCO SSL server will be used to generate the  X509 certificate which will contains the public keys
 * 2. Certificate will be signed using iSet and verifier will verify the signature of certificate on STB by using public key available with verifier
 * 3. Applications will be signed by CISCO SSL server, not by iSet ?? Need to check based on AI’s.
 */
SDLM_API_STATUS parseCRX(const char *file_path)
{
    int input_fd = -1;
    char buffer[CRX_HEADER_LENGTH] = {0};
    uint32_t appsignStartPos = 0, length = 0;
    SDLM_API_STATUS status = SDLM_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("parseCRX");

    if (!file_path) {
        SDLM_LOG_INFO(("file path empty"));
        return SDLM_API_STATUS_NOT_OK;
    }
    input_fd = open(file_path, O_RDONLY);
    do
    {
        if (input_fd < 0) {
            SDLM_LOG_ERROR(("Unable to open file: [%s] ", strerror(errno)));
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }
        length = lseek(input_fd, 0, SEEK_END);
        if (length < CRX_HEADER_LENGTH) {
            SDLM_LOG_INFO(("Invalid crx size"));
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }
        SDLM_LOG_INFO(("length of the file: %d", length));
        lseek(input_fd, 0, SEEK_SET);
        read(input_fd, buffer, CRX_HEADER_LENGTH);
        // Buffer 0, 1, 2, 3 contains the chrome magic number => 32 bits
        // Buffer 4, 5, 6, 7 contains the version => 32 bits
        sdlm_mhc_crx.packageType = calcLength(buffer[4], buffer[5], buffer[6], buffer[7]);
        SDLM_LOG_INFO(("crx version: %d", sdlm_mhc_crx.packageType));
        // Buffer 12, 13, 14, 15 contains the length of the application signature => 32 bits
        sdlm_mhc_crx.appSignLen = calcLength(buffer[12], buffer[13], buffer[14], buffer[15]);
        SDLM_LOG_INFO(("length of zipSign: %d", sdlm_mhc_crx.appSignLen));
        if (sdlm_mhc_crx.packageType == PACKAGE_TYPE_THIRD_PARTY) {
            if (parseDataForThirdPartyPackage(buffer, input_fd, length) != SDLM_API_STATUS_OK)
            {
                status = SDLM_API_STATUS_NOT_OK;
                break;
            }
            appsignStartPos = CRX_HEADER_LENGTH + sdlm_mhc_crx.certificateStruct.cumulativePubKeyLen;
        } else if (sdlm_mhc_crx.packageType == PACKAGE_TYPE_CISCO_HOSTED) { //version 2 format
            if (parseDataForCiscoHostedPackage(buffer, input_fd, length) != SDLM_API_STATUS_OK)
            {
                status = SDLM_API_STATUS_NOT_OK;
                break;
            }
            appsignStartPos = CRX_HEADER_LENGTH + sdlm_mhc_crx.publicKeyLen;
        } else {
            SDLM_LOG_INFO(("unknown package type: %d", sdlm_mhc_crx.packageType));
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }
        //get app/zip signature
        if ( (fetchData(appsignStartPos, sdlm_mhc_crx.appSignLen, input_fd, true, &sdlm_mhc_crx.appSign)) != SDLM_API_STATUS_OK){
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }
        SDLM_LOG_INFO(("app signature data"));
#ifdef _DEBUG
        displayDataInHex(sdlm_mhc_crx.appSign, sdlm_mhc_crx.appSignLen);
#endif
        sdlm_mhc_crx.appDataLen = length - sdlm_mhc_crx.appDataStartPos;
        SDLM_LOG_INFO(("length of app data: %d", sdlm_mhc_crx.appDataLen));
        SDLM_LOG_INFO(("app Data start position: %d", sdlm_mhc_crx.appDataStartPos));
    } while(0);
    if(input_fd >= 0) {
        close(input_fd);
    }
    return status;
}

SDLM_API_STATUS parseDataForCiscoHostedPackage(const char *buffer, int input_fd, uint32_t file_length)
{
    SDLM_API_STATUS status = SDLM_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("parseDataForCiscoHostedPackage");
    do
    {
        if (buffer == NULL){
            status = SDLM_API_STATUS_NOT_OK;
            SDLM_LOG_ERROR(("empty buffer"));
            break;
        }
        // Buffer 8, 9, 10, 11 contains the length of the public key length => 32 bits
        sdlm_mhc_crx.publicKeyLen = calcLength(buffer[8], buffer[9], buffer[10], buffer[11]);
        SDLM_LOG_INFO(("length of PubKeyLen: %d", sdlm_mhc_crx.publicKeyLen));
        if ((sdlm_mhc_crx.publicKeyLen + sdlm_mhc_crx.appSignLen) > file_length) {
            SDLM_LOG_INFO(("Invalid crx format"));
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }
        //get public key data
        if ( (fetchData(CRX_HEADER_LENGTH, sdlm_mhc_crx.publicKeyLen, input_fd, true, &sdlm_mhc_crx.publicKey)) != SDLM_API_STATUS_OK) {
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }
#ifdef _DEBUG
        displayDataInHex(sdlm_mhc_crx.publicKey, sdlm_mhc_crx.publicKeyLen);
#endif
        SDLM_LOG_INFO(("public key: %s", sdlm_mhc_crx.publicKey));
        sdlm_mhc_crx.appDataStartPos = CRX_HEADER_LENGTH + sdlm_mhc_crx.publicKeyLen + sdlm_mhc_crx.appSignLen;
    } while(0);

    return status;
}

/*This function is not tested fully due to limitation for 3rd party applications*/
SDLM_API_STATUS parseDataForThirdPartyPackage(const char *buffer, int input_fd, uint32_t file_length)
{
    SDLM_API_STATUS status = SDLM_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("parseDataForThirdPartyPackage");
    do
    {
        if (buffer == NULL) {
            status = SDLM_API_STATUS_NOT_OK;
            SDLM_LOG_ERROR(("empty buffer"));
            break;
        }
        // Buffer 8, 9, 10, 11 contains the length of the cumulative public key length(certificate + certificate sign) => 32 bits
        sdlm_mhc_crx.certificateStruct.cumulativePubKeyLen = calcLength(buffer[8], buffer[9], buffer[10], buffer[11]);
        SDLM_LOG_INFO(("length of cumulative PubKeyLen: %d", sdlm_mhc_crx.certificateStruct.cumulativePubKeyLen));
        if ((sdlm_mhc_crx.certificateStruct.cumulativePubKeyLen + sdlm_mhc_crx.appSignLen) > file_length) {
            SDLM_LOG_INFO(("Invalid crx format"));
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }
        //get cumulative public key data
        if( (fetchData(CRX_HEADER_LENGTH, sdlm_mhc_crx.certificateStruct.cumulativePubKeyLen, input_fd, true, &sdlm_mhc_crx.certificateStruct.cumulativePubKeyData)) != SDLM_API_STATUS_OK){
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }
        sdlm_mhc_crx.appDataStartPos = CRX_HEADER_LENGTH + sdlm_mhc_crx.certificateStruct.cumulativePubKeyLen + sdlm_mhc_crx.appSignLen;
    } while(0);

    return status;
}

/*This function is not tested fully due to limitation for 3rd party applications*/
SDLM_API_STATUS parseCertificate()
{
    uint32_t check_data_length = 0, position = 0, arr_index = 0;
    uint8_t *data = NULL;
    SDLM_API_STATUS is_cert_parsed = SDLM_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("parseCertificate");
    do
    {
        if (sdlm_mhc_crx.certificateStruct.cumulativePubKeyData)
        {
            data = sdlm_mhc_crx.certificateStruct.cumulativePubKeyData;
            // Buffer 0, 1, 2, 3 contains the length of the certificate data => 32 bits
            sdlm_mhc_crx.certificateStruct.certLen = calcLength(data[0], data[1], data[2], data[3]);
            SDLM_LOG_INFO(("length of certificate file: %d", sdlm_mhc_crx.certificateStruct.certLen));

            // Buffer 4, 5, 6, 7 contains the length of the certificate signature => 32 bits
            sdlm_mhc_crx.certificateStruct.certSignLen = calcLength(data[4], data[5], data[6], data[7]);
            SDLM_LOG_INFO(("length of certSignLen file: %d", sdlm_mhc_crx.certificateStruct.certSignLen));

            check_data_length = CERTIFICATE_HEADER_LENGTH + sdlm_mhc_crx.certificateStruct.certLen + sdlm_mhc_crx.certificateStruct.certSignLen;
            if (check_data_length == sdlm_mhc_crx.certificateStruct.cumulativePubKeyLen)
            {
                sdlm_mhc_crx.certificateStruct.certData = (uint8_t*)malloc(sizeof(uint8_t)*sdlm_mhc_crx.certificateStruct.certLen);
                if (sdlm_mhc_crx.certificateStruct.certData == NULL){
                    is_cert_parsed = SDLM_API_STATUS_NOT_OK;
                    SDLM_LOG_ERROR(("Unable to allocate memory: [%s] ", strerror(errno)));
                    break;
                }
                //get certificate data
                for  (position = CERTIFICATE_HEADER_LENGTH, arr_index = 0; position < CERTIFICATE_HEADER_LENGTH+sdlm_mhc_crx.certificateStruct.certLen; position++, arr_index++)
                {
                    sdlm_mhc_crx.certificateStruct.certData[arr_index] = data[position];
                }
                SDLM_LOG_INFO(("certificate data: %s", sdlm_mhc_crx.certificateStruct.certData));

                sdlm_mhc_crx.certificateStruct.certSignData = (uint8_t*)malloc(sizeof(uint8_t)*sdlm_mhc_crx.certificateStruct.certSignLen);

                if (sdlm_mhc_crx.certificateStruct.certSignData == NULL){
                    is_cert_parsed = SDLM_API_STATUS_NOT_OK;
                    free(sdlm_mhc_crx.certificateStruct.certData);
                    SDLM_LOG_ERROR(("Unable to allocate memory: [%s] ", strerror(errno)));
                    break;
                }
                SDLM_LOG_INFO(("certsign length: %d", sdlm_mhc_crx.certificateStruct.certSignLen));

                //get certificate signature
                for (position = (sdlm_mhc_crx.certificateStruct.certLen+CERTIFICATE_HEADER_LENGTH), arr_index = 0; position < (sdlm_mhc_crx.certificateStruct.certLen+CERTIFICATE_HEADER_LENGTH+sdlm_mhc_crx.certificateStruct.certSignLen); position++,arr_index++)
                {
                    sdlm_mhc_crx.certificateStruct.certSignData[arr_index] = data[position];
                }
            } else {
                SDLM_LOG_INFO(("invalid certificate data"));
                is_cert_parsed = SDLM_API_STATUS_NOT_OK;
            }
        }
        else
        {
            SDLM_LOG_INFO(("data pointer empty"));
            is_cert_parsed = SDLM_API_STATUS_NOT_OK;
        }
    } while(0);
    return is_cert_parsed;
}

void clearCRXStructure()
{
    sdlm_mhc_crx.chromeMagicNumber = 0;
    sdlm_mhc_crx.appSignLen = 0;
    sdlm_mhc_crx.certificateStruct.certLen = 0;
    sdlm_mhc_crx.certificateStruct.certSignLen = 0;
    sdlm_mhc_crx.certificateStruct.cumulativePubKeyLen = 0;
    sdlm_mhc_crx.publicKeyLen = 0;
    sdlm_mhc_crx.packageType = PACKAGE_TYPE_NONE;
    sdlm_mhc_crx.appDataStartPos = 0;
    sdlm_mhc_crx.appDataLen = 0;

    if (sdlm_mhc_crx.certificateStruct.cumulativePubKeyData){
        free(sdlm_mhc_crx.certificateStruct.cumulativePubKeyData);
        sdlm_mhc_crx.certificateStruct.cumulativePubKeyData = NULL;
    }
    if (sdlm_mhc_crx.certificateStruct.certData){
        free(sdlm_mhc_crx.certificateStruct.certData);
        sdlm_mhc_crx.certificateStruct.certData = NULL;
    }
    if (sdlm_mhc_crx.certificateStruct.certSignData){
        free(sdlm_mhc_crx.certificateStruct.certSignData);
        sdlm_mhc_crx.certificateStruct.certSignData = NULL;
    }
    if (sdlm_mhc_crx.appSign){
        free(sdlm_mhc_crx.appSign);
        sdlm_mhc_crx.appSign = NULL;
    }
}

SDLM_API_STATUS fetchData(int seek_pos, uint32_t length, int input_fd, bool memory_allocate, uint8_t **data)
{
    size_t num_read = 0;
    size_t diff = 0;
    off_t chunk = 0;
    uint32_t block_read = BLOCK_SIZE;
    SDLM_API_STATUS fetch_data_staus = SDLM_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("fetchData");
    SDLM_LOG_INFO(("seek position: %d", seek_pos));

    lseek(input_fd, seek_pos, SEEK_SET);
    SDLM_LOG_INFO(("length of data: %d", length));
    if(memory_allocate == true) {
        *data = (uint8_t*)malloc(sizeof(uint8_t) * (length + 1));
    }
    if (*data == NULL){
        SDLM_LOG_ERROR(("Unable to allocate memory: [%s] ", strerror(errno)));
        return SDLM_API_STATUS_NOT_OK;
    }
    memset(*data, 0, length + 1);
    while ( chunk < length )
    {
        diff = length - chunk;
        if (diff < block_read)
        {
            block_read = diff;
        }
        SDLM_LOG_INFO(("the size of chunk read is  %d", block_read));
        // read data as a block:
        num_read = read(input_fd,*data + chunk,block_read);
        if (num_read < 0 )
        {
            SDLM_LOG_INFO(("read count: %d", num_read));
            fetch_data_staus = SDLM_API_STATUS_NOT_OK;
            if(memory_allocate == true) {
                free(*data);
            }
            break;
        }
        chunk = chunk+num_read;
    }
    return fetch_data_staus;
}
