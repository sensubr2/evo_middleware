/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    API Phase 2.5
*  Task/Module Name    :    API
*  File Name           :    apitype.h
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.11  $$Author:   prakashk  $$Date:   Jan 25 2007 11:14:06  $
*
******************************************************************************/

#ifndef X509_H
#define X509_H

#ifdef FEATURE_APPLICATION_SIGNING
typedef struct _X509
{
	ULONG cert_len;    		/* Certificate length */
	ULONG pub_key_len;  	/* RSA public key length  */
	ULONG sig_len;			/* Length of the signature */
	UBYTE * public_key; 	/* public key */
	UBYTE * signature_bytes;/* ptr to signature  */

} X509;

typedef struct _len_info
{
  	ULONG tbs_cert_len;
  	ULONG tbs_cert_header_len;
  	ULONG cert_header_len;
}LEN_INFO;


/****************************************************************************
 *
 *  Function Name : X509_GetX509
 *  Description   : This routine parses the ASN.1 DER encoded data into an X509 struct,
 *					which consists of the certificate public key and the certificate
 *					signature
 *  Arguments     : UBYTE *buf - buffer containing ASN.1 DER encoded certificate bytes.
 *  Modifies      : Nothing.
 *  Returns       : OK
 *					ERROR
 *
 ******************************************************************************/


STATUS X509_GetX509(UBYTE * buf, X509 *x509,LEN_INFO *tbs_len_info);

#endif /*FEATURE_APPLICATION_SIGNING*/

#endif /* X509_H */
