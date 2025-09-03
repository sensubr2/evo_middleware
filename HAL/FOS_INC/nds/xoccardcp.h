/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 3
*/

/*
FOS header file for the cablecard content protection helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XOCCARDCP_H__
#define __NDS_OSI_XOCCARDCP_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>

/* Definitions and types. */
/* Error definitions. */
#define XOCCARDCP_ERROR_OK                           (0)
#define XOCCARDCP_ERROR_NOT_OPENED                   (-1)
#define XOCCARDCP_ERROR_NOT_SUPPORTED                (-2)
#define XOCCARDCP_ERROR_CERTIFICATE_NOT_AVAILABLE    (-3)
#define XOCCARDCP_ERROR_CERTIFICATE_NOT_VALID        (-4)
#define XOCCARDCP_ERROR_CCI_AUTH_ERROR               (-5)
#define XOCCARDCP_ERROR_NO_DATA                      (-6)
#define XOCCARDCP_ERROR_DEVICE_ERROR                 (-7)
#define XOCCARDCP_ERROR_NO_MEM                       (-8)
#define XOCCARDCP_ERROR_UNSPECIFIED                  (-9)

/* Length definitions. */
#define XOCCARDCP_LEN_AUTH_KEY                    (20U)
#define XOCCARDCP_LEN_DEVICE_CERTIFICATE          (2048U)
#define XOCCARDCP_LEN_MANUFACTURER_CERTIFICATE    (2048U)
#define XOCCARDCP_LEN_DH_PUBLIC_KEY               (128U)
#define XOCCARDCP_LEN_DH_SIGNATURE                (128U)
#define XOCCARDCP_LEN_HOST_ID                     (5U)
#define XOCCARDCP_LEN_CARD_ID                     (8U)
#define XOCCARDCP_LEN_NONCE                       (8U)
#define XOCCARDCP_LEN_CP_KEY                      (7U)
#define XOCCARDCP_LEN_CCI_AUTH                    (20U)
#define XOCCARDCP_LEN_CCI_ACK                     (20U)

int32_t xoccardcp_initialise(const int priority);

void xoccardcp_terminate(void);

/* XoccardcpRecoverablePrivateDataBlob structure */
typedef struct XoccardcpRecoverablePrivateDataBlob_cdi
{
    uint32_t  dataBlobSize;
    uint8_t   *pDataBlob;
} XoccardcpRecoverablePrivateDataBlob;

typedef uint8_t XoccardcpCardId[XOCCARDCP_LEN_CARD_ID];

/* XoccardcpCertificateData structure */
typedef struct XoccardcpCertificateData_cdi
{
    uint8_t  deviceCertificate[XOCCARDCP_LEN_DEVICE_CERTIFICATE];
    uint8_t  manufacturerCertificate[XOCCARDCP_LEN_MANUFACTURER_CERTIFICATE];
    uint8_t  dhPublickey[XOCCARDCP_LEN_DH_PUBLIC_KEY];
    uint8_t  dhSignature[XOCCARDCP_LEN_DH_SIGNATURE];
} XoccardcpCertificateData;

typedef int32_t (*xoccardcp_store_private_blob_callback_fp)(uint32_t slot,
                                                            XoccardcpRecoverablePrivateDataBlob *const pBlob);

/* XoccardcpOpenInfo structure */
typedef struct XoccardcpOpenInfo_cdi
{
    uint32_t                                  cpResourceId;
    XoccardcpRecoverablePrivateDataBlob       *pRetrievedPrivateBlob;
    xoccardcp_store_private_blob_callback_fp  storePrivateBlobCallback;
} XoccardcpOpenInfo;

int32_t xoccardcp_open(uint32_t slot,
                       XoccardcpOpenInfo *pInfo);

int32_t xoccardcp_close(uint32_t slot);

/* Request Identifier definitions. */
#define XOCCARDCP_GET_CAPS_HIGHEST_CP_RESOURCE_ID_SUPPORTED    (0U)
#define XOCCARDCP_GET_HOST_AUTH_KEY                            (1U)
#define XOCCARDCP_GET_HOST_CERTIFICATES_DATA                   (2U)
#define XOCCARDCP_GET_HOST_ID                                  (3U)
#define XOCCARDCP_GET_CARD_ID                                  (4U)

typedef uint32_t XoccardcpHighestSupportedResourceId;

typedef uint8_t XoccardcpAuthKeyData[XOCCARDCP_LEN_AUTH_KEY];

typedef uint8_t XoccardcpHostId[XOCCARDCP_LEN_HOST_ID];

/* XoccardcpGetInfo structure */
typedef struct XoccardcpGetInfo_cdi
{
    uint32_t  slot;
    uint32_t  name;
    union
    {
        XoccardcpHighestSupportedResourceId  supportedResourceId;
        XoccardcpAuthKeyData                 hostAuthKeyData;
        XoccardcpCertificateData             hostCertificateData;
        XoccardcpHostId                      hostId;
        XoccardcpCardId                      cardId;
    } uOut;
} XoccardcpGetInfo;

int32_t xoccardcp_get(XoccardcpGetInfo *pInfo);

/* Request Identifier definitions. */
#define XOCCARDCP_GENERATE_AUTH_KEY             (0U)
#define XOCCARDCP_GENERATE_CP_KEYS              (1U)
#define XOCCARDCP_GENERATE_CCI_ACK              (2U)
#define XOCCARDCP_GENERATE_HOST_CP_KEY_NONCE    (3U)
#define XOCCARDCP_GENERATE_HOST_CCI_NONCE       (4U)

/* XoccardcpGenerateAuthKeyRequestParams structure */
typedef struct XoccardcpGenerateAuthKeyRequestParams_cdi
{
    uint8_t  cardDhPublicKey[XOCCARDCP_LEN_DH_PUBLIC_KEY];
} XoccardcpGenerateAuthKeyRequestParams;

/* XoccardcpGenerateCpKeysRequestParams structure */
typedef struct XoccardcpGenerateCpKeysRequestParams_cdi
{
    XoccardcpCardId  cardId;
    uint8_t          cardCpKeyNonce[XOCCARDCP_LEN_NONCE];
} XoccardcpGenerateCpKeysRequestParams;

/* XoccardcpGenerateCciAckRequestParams structure */
typedef struct XoccardcpGenerateCciAckRequestParams_cdi
{
    uint8_t   cardCciNonce[XOCCARDCP_LEN_NONCE];
    uint8_t   cardCciData;
    uint16_t  programNumber;
    uint8_t   cardCciAuth[XOCCARDCP_LEN_CCI_AUTH];
    uint8_t   ltsid;
    uint16_t  ecmPid;
} XoccardcpGenerateCciAckRequestParams;

/* XoccardcpCPKeys structure */
typedef struct XoccardcpCPKeys_cdi
{
    uint8_t  keyA[XOCCARDCP_LEN_CP_KEY];
    uint8_t  keyB[XOCCARDCP_LEN_CP_KEY];
} XoccardcpCPKeys;

typedef uint8_t XoccardcpCciAck[XOCCARDCP_LEN_CCI_ACK];

typedef uint8_t XoccardcpHostNonce[XOCCARDCP_LEN_NONCE];

/* XoccardcpGenerateInfo structure */
typedef struct XoccardcpGenerateInfo_cdi
{
    uint32_t  slot;
    uint32_t  name;
    union
    {
        XoccardcpGenerateAuthKeyRequestParams  generateAuthKeyData;
        XoccardcpGenerateCpKeysRequestParams   generateCpKeysReqParams;
        XoccardcpGenerateCciAckRequestParams   generateCciAckReqParams;
        void                                   *pInput;
    } uIn;
    union
    {
        XoccardcpCPKeys     cpKeys;
        XoccardcpCciAck     cciAck;
        XoccardcpHostNonce  hostNonce;
        void                *pOutput;
    } uOut;
} XoccardcpGenerateInfo;

int32_t xoccardcp_generate(XoccardcpGenerateInfo *pInfo);

int32_t xoccardcp_verify_card_certificates(uint32_t slot,
                                           XoccardcpCertificateData *pCardCertificates);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XOCCARDCP_H__ */
/* End of File. */
