/* ****** The CA module Third Party Security Interface ****** */
#ifndef H_DVERKCM
#define H_DVERKCM

#ifndef H_NDSTYPES
#define H_NDSTYPES
typedef unsigned char               NDS_BYTE;
typedef unsigned short                  NDS_STATUS;
typedef unsigned short                  NDS_USHORT;
typedef unsigned long               NDS_ULONG;
typedef unsigned char               NDS_BOOLEAN;
#endif


#define PUBLIC_KEY_FORMAT_VERSION	0x10

#define MAX_MODULUS_LENGTH				128
#define MIN_MODULUS_LENGTH				64

#define MD5HASHLENGTH					16

NDS_STATUS CheckAppSignature(NDS_BYTE *data, NDS_ULONG data_len,
                                 NDS_BYTE *signature, NDS_ULONG signature_len,
                                 NDS_BYTE *public_key);

NDS_STATUS CalculateMd5Hash (NDS_BYTE *data, NDS_ULONG data_len, NDS_BYTE *result);

enum {
	KCM_OK,
	KCM_INVALID_APP_SIGNATURE,
	KCM_INVALID_PARAMETER
};

#endif
