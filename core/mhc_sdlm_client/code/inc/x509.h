/*****************************************************************************
*  Copyright (c) 2017  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Application Signature Verification
*  Task/Module Name    :    MHC_SDLM_CLIENT
*  File Name           :    X509.h
*  Author              :    Shrinivas Kamath
*  Originated          :    iEngine/x509
*
*  Description         :    X509 pubic key extraction from certificate
*
******************************************************************************/

#ifndef X509_H
#define X509_H

typedef struct _X509
{
    uint32_t    cert_len;           /* Certificate length */
    uint32_t    pub_key_len;        /* RSA public key length  */
    uint32_t    sig_len;            /* Length of the signature */
    uint8_t    *public_key;         /* public key */
    uint8_t    *signature_bytes;    /* ptr to signature  */
} X509;

/****************************************************************************
 *
 *  Function Name : X509_GetX509
 *  Description   : This routine parses the ASN.1 DER encoded data into an X509 struct,
 *                  which consists of the certificate public key and the certificate
 *                  signature
 *  Arguments     : UBYTE *buf - buffer containing ASN.1 DER encoded certificate bytes.
 *  Modifies      : Nothing.
 *  Returns       : OK, if public key extraction was successful
 *                  ERROR, in case of failure
 *
 ******************************************************************************/
STATUS X509_GetX509(uint8_t * buf, X509 *x509);

#endif /* X509_H */
