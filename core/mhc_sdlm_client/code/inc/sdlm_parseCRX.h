/*******************************************************************************
*  Copyright (c) NDS Limited 2009-2011
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name        :MHC SDLM Client
*  Task/Module Name    :MHC SDLM Parse CRX Module
*  File Name           :sdlm_parseCRX.h
*  Author              :Chinnodu Doureddi
*  Originated          :07/11/2017
*
*  Description         :This file has functions to parse .crx files and store
*  those values into the structure for application/package signing validation
*
******************************************************************************/

#ifndef SDLM_PARSECRX_H_
#define SDLM_PARSECRX_H_

/*CRX header length*/
#define CRX_HEADER_LENGTH 16

/*Certificate header length*/
#define CERTIFICATE_HEADER_LENGTH 8

/*Number of bytes for KB*/
#define KB 1024

/*Read block data from file and same block size is used to each chunk memory allocation for verifier calls*/
#define BLOCK_SIZE 512*KB

/*!
 *  @brief          This Macro is used to calculate the length by reading bytes have hexa-decimal values
 *
 *  \param[in]      firstByte - first byte data
 *  \param[in]      secondByte - second byte data
 *  \param[in]      thirdByte - third byte data
 *  \param[in]      fourthByte - fourth byte data
 */

#define calcLength(firstByte,secondByte,thirdByte,fourthByte)  ( ((firstByte + (secondByte << 8)) + (thirdByte << 16) ) + (fourthByte << 24) )

/*!
 *  \brief enum for crx package type either in 'Third Party' or 'Cisco hosted' packages
 *  Third Party package type => crx package contains the certificate, certificate signature,
 *  signature of application/zip and application/zip data, certificate signature is used to validate
 *  the third party certificate
 *  Cisco hosted package type => crx package contains the signature of the application/zi
 *   and application/zip data.
 *  In both the types application/zip signature is used to verify the authentication
 *  for application/zip data
 */
typedef enum CRX_PACKAGE_TYPE {
    PACKAGE_TYPE_NONE = 0,
    PACKAGE_TYPE_THIRD_PARTY,   // package type for third party application
    PACKAGE_TYPE_CISCO_HOSTED   // package type for cisco hosted application
}CRX_TYPE;

/*!
 *  \brief structure contains certificate data for Third party applications
 */
typedef struct CERTIFICATE_STRUCTURE_TAG {
    uint32_t cumulativePubKeyLen;     /*The length of certificate and signature of the certificate in bytes*/
    uint32_t certLen;     /*The length of the certificate in bytes*/
    uint32_t certSignLen;     /*The length of the certificate signature in bytes*/
    uint8_t *cumulativePubKeyData;     /*The content of certificate, signature of the certificate*/
    uint8_t *certData;     /*The content of certificate*/
    uint8_t *certSignData;     /*The content of certificate signature*/
}CERTIFICATE_STRUCTURE;

/*!
 *  \brief structure of CRX for verifying application signing
 */
typedef struct CRX_STRUCTURE_TAG {
    CRX_TYPE packageType;
    CERTIFICATE_STRUCTURE certificateStruct;    /*This is applicable for 3rd party applications*/
    uint32_t chromeMagicNumber;     /*chrome magic number*/
    uint32_t appDataStartPos;     /*The content of application start position*/
    uint32_t publicKeyLen;     /*The length of the public key in bytes*/
    uint32_t appSignLen;     /*The length of the application signature in bytes*/
    uint8_t *appDataLen;     /*The length of the application data*/
    uint8_t *appSign;     /*The content of application signature*/
    uint8_t *publicKey;     /*The contents of the author's RSA public key, formatted as an X509*/
}CRX_STRUCTURE;



/*****************************************************************************
 *  Function Name : fetchData
 ****************************************************************************/
 /*!
 *  @brief          This function fetch the block data
 *
 *  \param[in]      seekPos - seek position
 *  \param[in]      length - length to be read
 *  \param[in]      inputFd - input file descriptor
 *  \param[in]      allocate_memory - decide to allocate memory or not allocate memory for data
 *  \param[out]     data - length to be read
 *
 *****************************************************************************/
SDLM_API_STATUS fetchData(int seek_pos, uint32_t length, int input_fd, bool allocate_memory, uint8_t **data);

/*****************************************************************************
 *  Function Name : parseCRX
 ****************************************************************************/
 /*!
 *  @brief          This function is used to validate and parse the crx
 *
 *  \param[in]      filePath - file path
 *  @return         SDLM_API_STATUS
 *
 *****************************************************************************/
SDLM_API_STATUS parseCRX(const char *file_path);

/****************************************************************************/
 /*!
 *  @brief          This function is used to fill specific data for cisco hosted packages
 *
 *  \param[in]      buffer - buffer
 *  \param[in]      inputFd - file descriptor
 *  \param[in]      fileLenght - lenth of the file
 *  @return         SDLM_API_STATUS
 *
 *****************************************************************************/
SDLM_API_STATUS parseDataForCiscoHostedPackage(const char *buffer, int input_fd, uint32_t file_length);

/****************************************************************************/
 /*!
 *  @brief          This function is used to fill specific data for Third party packages
 *
 *  \param[in]      buffer - buffer
 *  \param[in]      inputFd - file descriptor
 *  \param[in]      fileLenght - lenth of the file
 *  @return         SDLM_API_STATUS
 *
 *****************************************************************************/
SDLM_API_STATUS parseDataForThirdPartyPackage(const char *buffer, int input_fd, uint32_t file_length);

/*****************************************************************************
 *  Function Name : parseCertificate
 ****************************************************************************/
 /*!
 *  @brief          This function is used to parse the certificate
 *  @return         SDLM_API_STATUS
 *
 *****************************************************************************/
SDLM_API_STATUS parseCertificate(void);

/*****************************************************************************
 *  Function Name : clearCRXStructure
 ****************************************************************************/
 /*!
 *  @brief          This function is used to clear the CRX structure data
 *
 *****************************************************************************/
void clearCRXStructure(void);


#endif /* SDLM_PARSECRX_H_ */
