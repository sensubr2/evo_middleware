/******************************************************************************
*
*  DVERKCM.H
*  ---------
*  This file defines the Verifier API used for Signature Application
*  as described in API Document N3-T075, "Signature Application API".
*
*******************************************************************************/
#ifndef H_DVERKCM
#define H_DVERKCM

#include "ndstypes.h"

#define PUBLIC_KEY_FORMAT_VERSION	    0x10

enum
{
	KCM_OK,					   /* Action succeeded                                  */
	KCM_INVALID_APP_SIGNATURE, /* Action failed - invalid signature                 */
	KCM_INVALID_PARAMETER     /* Public key does not have the correct format version
	                              or incorrect modulus length (> 128 or <64)        */
};

typedef enum
{
  SHA_0,
  SHA_1
}ALGORITHM_ID;

#define MAX_MODULUS_LENGTH              128
#define MIN_MODULUS_LENGTH			    64

#define MD5HASHLENGTH				    16
#define SHAHASHLENGTH				    20

/******************************************************************************
* Function: CheckAppSignature
*
* Purpose:  Used by application to check signing of some data.
*
* Input:    *data                    - Pointer to the data itself. Hash file should be Little Endian.
*            data_len                - Length of the data.
*           *signature               - Signature on data, supplied by the application.
*            signature_len           - Length of the signature.
*           *public_key              - Public Key
*
* Note:
*    The application MUST provide the Public Key in the following format:
*    Byte  1                                           The format version. identifies the beginning of NDS/KCM public key
*    Bytes 2 - 3                                       Modulus  length
*    Bytes 4 - 5                                       Exponent length
*    Bytes 6 - (Modulus leNgth + 6)                    Modulus, MUST be in the Little Endian format!!
*    Bytes (Modulus leNgth + 6) - (End of Public Key)  Modulus, MUST be in the Little Endian format!!
*
* Output:   N/A
*
* Returns:  KCM_OK                    = 0,
*           KCM_INVALID_APP_SIGNATURE = 1,
*           KCM_INVALID_PARAMETER     = 2
*******************************************************************************/
NDS_STATUS CheckAppSignature( NDS_BYTE *data, NDS_ULONG data_len, NDS_BYTE *signature,
                              NDS_ULONG signature_len, NDS_BYTE *public_key );

/******************************************************************************
* Function: CalculateSHAHash
*
* Purpose:  Produce SHA hash value of a given data
*
* Input:    *data                    - Data itself
*            data_len                - Length of the data
*           *result                  - SHA hash result buffer
*                                      (length of the buffer should be at least 20 bytes!!)
*            algorithm_type          - Type of the SHA hashing algorithm
*
* Output:   *result                  - SHA hash result buffer
*
* Returns:  KCM_OK                 = 0
*
*******************************************************************************/
NDS_STATUS CalculateSHAHash ( NDS_BYTE *data, NDS_ULONG data_len, NDS_BYTE *result, ALGORITHM_ID algorithm_type);

/******************************************************************************
* Function: CalculateMd5Hash
*
* Purpose:  Produces MD5 hash value of given data.
*
* Input:    *data                    - Data itself
*            data_len                - Length of the data
*           *result                  - SHA hash result buffer
*                                      (length of the buffer should be at least 16 bytes!!)
*
* Output:   *result                  - SHA hash result buffer
*
* Returns:  KCM_OK                 = 0
*
*******************************************************************************/
NDS_STATUS CalculateMd5Hash ( NDS_BYTE *data, NDS_ULONG data_len, NDS_BYTE *result);


/******************************************************************************
* Function: CheckAppSignatureHashed
*
* Returns:  KCM_OK                    = 0,
*           KCM_INVALID_APP_SIGNATURE = 1,
*           KCM_INVALID_PARAMETER     = 2
*******************************************************************************/
NDS_STATUS CheckAppSignatureHashed (NDS_BYTE reason, NDS_BYTE *hash_res, NDS_BYTE *security_field);
#endif
