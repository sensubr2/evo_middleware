/*
   Copyright (c) Cisco 2016

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef _AVCU_CDM_VGC_PR_MOCKS_H_
#define _AVCU_CDM_VGC_PR_MOCKS_H_

typedef uint32_t DRM_WORD;
typedef bool     DRM_BOOL;
typedef uint8_t  DRM_BYTE;
typedef uint32_t DRM_DWORD;
typedef long     DRM_LONG;
typedef long     DRM_RESULT;
typedef char     DRM_CHAR;
typedef wchar_t  DRM_WCHAR;
typedef void     DRM_VOID;
typedef size_t   DRM_SIZE_T;

#define SIZEOF(x)              (sizeof(x))
#define DRM_SUCCESS            ((DRM_RESULT)0x00000000L)
#define DRM_AES_ROUNDS_128     10
#define DRM_AES_KEYSIZE_128    16   /* Size ( in bytes ) of a 128 bit key */
#define DRM_AESTable           DRM_AESTable_128
#define DRM_AES_TABLESIZE      SIZEOF( DRM_AESTable )
#define DRM_AES_KEYSTRUCTSIZE  SIZEOF( INTERNAL_DRM_AES_KEY )
#define DRM_APP_CONTEXT_BUFFER_SIZE SIZEOF( DRM_APP_CONTEXT_INTERNAL )

typedef enum _DRM_CONTENT_SET_PROPERTY
{
    DRM_CSP_HEADER_NOT_SET          = 0,
    DRM_CSP_V1_HEADER               = 1,
    DRM_CSP_V2_HEADER               = 2,
    DRM_CSP_KID                     = 3,
    DRM_CSP_V2_4_HEADER             = 5,
    DRM_CSP_V4_HEADER               = 6,
    DRM_CSP_AUTODETECT_HEADER       = 7,
    DRM_CSP_PLAYREADY_OBJ           = 8,
    DRM_CSP_V4_1_HEADER             = 9,
    DRM_CSP_PLAYREADY_OBJ_WITH_KID  = 10,
    DRM_CSP_HEADER_COMPONENTS       = 11,
} DRM_CONTENT_SET_PROPERTY;

typedef struct __tagDRM_APP_CONTEXT_INTERNAL
{

} DRM_APP_CONTEXT_INTERNAL;

typedef struct
{
    /* This data is Opaque.  Do not set any value in it. */
    DRM_BYTE rgbOpaqueBuffer[DRM_APP_CONTEXT_BUFFER_SIZE];
} DRM_APP_CONTEXT;


/*
* AES Key Table structures
*/
typedef struct
{
    DRM_DWORD   keytabenc[DRM_AES_ROUNDS_128+1U][4U];
    DRM_DWORD   keytabdec[DRM_AES_ROUNDS_128+1U][4U];
} DRM_AESTable_128;

/*
** Internal AES secret key
*/
typedef struct
{
    DRM_AESTable   AESTable;
    DRM_BYTE   rgbKey[DRM_AES_KEYSIZE_128];
} INTERNAL_DRM_AES_KEY;

/*
** AES secret key
**
** The actual contents of the structure are opaque.
**
** The opaque data is represented as a byte array below.
** Do not access the array directly.
*/
typedef struct __tagDRM_AES_KEY
{
    DRM_BYTE rgbOpaque[DRM_AES_KEYSTRUCTSIZE];
} DRM_AES_KEY;

typedef struct _DRM_UINT64
{
    unsigned long val[2U];
} DRM_UINT64;

typedef struct
{
    DRM_UINT64  qwInitializationVector;
    DRM_UINT64  qwBlockOffset;
    DRM_BYTE    bByteOffset;  /* Byte offset within the current block */
} DRM_AES_COUNTER_MODE_CONTEXT;

typedef struct tagDRM_CONST_STRING
{
    const DRM_WCHAR *pwszString;
    DRM_DWORD        cchString;
} DRM_CONST_STRING;

typedef struct tagDRM_ANSI_CONST_STRING
{
    const DRM_CHAR *pszString;
    DRM_DWORD       cchString;
} DRM_ANSI_CONST_STRING;

typedef struct __tagSubString
{
    DRM_DWORD m_ich;
    DRM_DWORD m_cch;
} DRM_SUBSTRING;

typedef struct __tagDRM_CIPHER_CONTEXT
{

} DRM_CIPHER_CONTEXT;

typedef struct
{
    DRM_BYTE rgbBuffer[SIZEOF(DRM_CIPHER_CONTEXT)];
} DRM_DECRYPT_CONTEXT;

typedef enum
{
    DRM_PLAY_OPL_CALLBACK                       = 0x1,  /* DRM_PLAY_OPL_EX2                         */
    DRM_COPY_OPL_CALLBACK                       = 0x2,  /* DRM_COPY_OPL                             */
    DRM_INCLUSION_LIST_CALLBACK                 = 0x3,  /* DRM_INCLUSION_LIST_CALLBACK_STRUCT       */
    DRM_EXTENDED_RESTRICTION_CONDITION_CALLBACK = 0x4,  /* DRM_EXTENDED_RESTRICTION_CALLBACK_STRUCT */
    DRM_EXTENDED_RESTRICTION_ACTION_CALLBACK    = 0x5,  /* DRM_EXTENDED_RESTRICTION_CALLBACK_STRUCT */
    DRM_EXTENDED_RESTRICTION_QUERY_CALLBACK     = 0x6,  /* DRM_EXTENDED_RESTRICTION_CALLBACK_STRUCT */
    DRM_SECURE_STATE_TOKEN_RESOLVE_CALLBACK     = 0x7,  /* DRM_SECURE_STATE_TOKEN_RESOLVE_DATA      */
    DRM_RESTRICTED_SOURCEID_CALLBACK            = 0x8,  /* DRM_RESTRICTED_SOURCEID_CALLBACK_STRUCT  */
} DRM_POLICY_CALLBACK_TYPE;

typedef struct __tagDRM_GUID
{
    DRM_DWORD Data1;
    DRM_WORD  Data2;
    DRM_WORD  Data3;
    DRM_BYTE  Data4 [8U];
} DRM_GUID;

/* Structure that contains the definition of a domain ID. */
typedef struct
{
    /* Service ID. */
    DRM_GUID    m_oServiceID;

    /* Account ID. */
    DRM_GUID    m_oAccountID;

    /* Revision. */
    DRM_DWORD   m_dwRevision;
} DRM_DOMAIN_ID;

/*
* List of license response processing flags
*/
typedef enum _DRM_PROCESS_LIC_RESPONSE_FLAG
{
    DRM_PROCESS_LIC_RESPONSE_NO_FLAGS                  = 0x00000000L,      /* Opt-in response verification (default) */
    DRM_PROCESS_LIC_RESPONSE_SIGNATURE_NOT_REQUIRED    = 0x00000001L,      /* Signature is not required, i.e. Opt-out response verification */
} DRM_PROCESS_LIC_RESPONSE_FLAG;

typedef struct
{

} DRM_LICENSE_RESPONSE;

typedef enum
{
    DRM_STORE_LICENSE_NOTIFY_KID            = 1, /* Callbacks with this reason will have pvData as a DRM_CONST_STRING */
    DRM_STORE_LICENSE_NOTIFY_RESERVED_2     = 2, /* Reserved - Not Supported. */
    DRM_STORE_LICENSE_NOTIFY_RESERVED_3     = 3, /* Reserved - Not Supported. */
    DRM_STORE_LICENSE_NOTIFY_INCLUSION_LIST = 4  /* Callbacks with this reason will have pvData as a DRM_INCLUSION_LIST_CALLBACK_STRUCT, note that dwChain will
                                                          always be 0 as when licenses are stored they are evaluated individually, not in a chain */

} DRM_STORE_LICENSE_CALLBACK_ENUM;

typedef DRM_RESULT (*pfnLicenseResponseCallback)(DRM_VOID                        *pvData,
                                                 DRM_STORE_LICENSE_CALLBACK_ENUM  eReason,
                                                 DRM_VOID                        *pvContext );

typedef DRM_RESULT (*DRMPFNPOLICYCALLBACK)(const DRM_VOID           *f_pvCallbackData,
                                           DRM_POLICY_CALLBACK_TYPE  f_dwCallbackType,
                                           const DRM_VOID           *f_pv );

const DRM_CHAR g_chForwardSlash = '/';
const DRM_CONST_STRING g_dstrWMDRM_RIGHT_PLAYBACK = {(DRM_WCHAR *)"YES", (DRM_DWORD)0x123456U};

void* AVCU_CDM_Mock_Oem_MemAlloc(size_t size);

void AVCU_CDM_Mock_Oem_MemFree(void *ptr);

DRM_RESULT AVCU_CDM_Mock_DRM_DWordSub(DRM_DWORD f_dwMinuend,
                                      DRM_DWORD f_dwSubtrahend,
                                      DRM_DWORD *f_pdwResult);

DRM_RESULT AVCU_CDM_Mock_DRM_DWordMult(DRM_DWORD f_dwMultiplicand,
                                       DRM_DWORD f_dwMultiplier,
                                       DRM_DWORD *f_pdwResult);

DRM_RESULT AVCU_CDM_Mock_DRM_DWordAdd(DRM_DWORD f_dwAugend,
                                      DRM_DWORD f_dwAddend,
                                      DRM_DWORD *f_pdwResult);

DRM_LONG AVCU_CDM_Mock_DRMCRT_memcmp(const DRM_VOID   *src1,
                                     const DRM_VOID   *src2,
                                     DRM_SIZE_T  count );

DRM_VOID AVCU_CDM_Mock_DRMCRT_memset(DRM_VOID   *dst,
                                     DRM_DWORD   b,
                                     DRM_SIZE_T  count );

DRM_VOID AVCU_CDM_Mock_DRMCRT_memcpy(DRM_VOID   *dst,
                                     const DRM_VOID   *src,
                                     DRM_SIZE_T  count );

DRM_SIZE_T AVCU_CDM_Mock_DRMCRT_strlen(DRM_CHAR *sz);

DRM_RESULT AVCU_CDM_Mock_Oem_Aes_SetKey(const DRM_BYTE f_rgbKey[DRM_AES_KEYSIZE_128],
                                        DRM_AES_KEY  *f_pAesKey );

DRM_RESULT AVCU_CDM_Mock_Oem_Aes_CtrProcessData(const DRM_AES_KEY *f_pKey,
                                                DRM_BYTE *f_pbData,
                                                DRM_DWORD f_cbData,
                                                DRM_AES_COUNTER_MODE_CONTEXT *f_pCtrContext );

DRM_RESULT AVCU_CDM_Mock_Oem_Random_GetBytes(DRM_VOID *f_pOEMContext,
                                             DRM_BYTE *f_pbData,
                                             DRM_DWORD f_cbData );

DRM_RESULT AVCU_CDM_Mock_Drm_Initialize(DRM_APP_CONTEXT *f_poAppContext,
                                        DRM_VOID        *f_pOEMContext,
                                        DRM_BYTE        *f_pbOpaqueBuffer,
                                        DRM_DWORD       f_cbOpaqueBuffer,
                                        const DRM_CONST_STRING *f_pdstrDeviceStoreName );

DRM_BOOL AVCU_CDM_Mock_DRM_REVOCATION_IsRevocationSupported(DRM_VOID);

DRM_RESULT AVCU_CDM_Mock_Drm_Revocation_SetBuffer(DRM_APP_CONTEXT *f_poAppContext,
                                                  DRM_BYTE        *f_pbRevocationBuffer,
                                                  DRM_DWORD        f_cbRevocationBuffer );

DRM_RESULT AVCU_CDM_Mock_Drm_Reader_InitDecrypt(DRM_DECRYPT_CONTEXT *f_pDecryptContext,
                                                const DRM_BYTE      *f_pbLast15,
                                                DRM_DWORD            f_cbData );

DRM_RESULT AVCU_CDM_Mock_Drm_Reader_Decrypt(DRM_DECRYPT_CONTEXT          *f_pDecryptContext,
                                            DRM_AES_COUNTER_MODE_CONTEXT *f_pCtrContext,
                                            DRM_BYTE                     *f_pbData,
                                            DRM_DWORD                     f_cbData );

DRM_RESULT AVCU_CDM_Mock_Drm_Reader_Commit(DRM_APP_CONTEXT      *f_poAppContext,
                                           DRMPFNPOLICYCALLBACK  f_pfnPolicyCallback,
                                           const DRM_VOID       *f_pvCallbackData );

DRM_RESULT AVCU_CDM_Mock_Drm_Reader_Bind(DRM_APP_CONTEXT        *f_poAppContext,
                                         const DRM_CONST_STRING *f_rgpdstrRights[],
                                         DRM_DWORD               f_cRights,
                                         DRMPFNPOLICYCALLBACK    f_pfnPolicyCallback,
                                         const DRM_VOID         *f_pv,
                                         DRM_DECRYPT_CONTEXT    *f_pcontextDCRY );

DRM_VOID AVCU_CDM_Mock_Drm_Reader_Close(DRM_DECRYPT_CONTEXT *f_pcontextDCRY );

DRM_RESULT AVCU_CDM_Mock_Drm_Content_SetProperty(DRM_APP_CONTEXT          *f_poAppContext,
                                                 DRM_CONTENT_SET_PROPERTY  f_eProperty,
                                                 const DRM_BYTE           *f_pbPropertyData,
                                                 DRM_DWORD                 f_cbPropertyData );

DRM_RESULT AVCU_CDM_Mock_Drm_LicenseAcq_GenerateChallenge(DRM_APP_CONTEXT  *f_poAppContext,
                                                          const DRM_CONST_STRING *f_rgpdstrRights[],
                                                          DRM_DWORD         f_cRights,
                                                          const DRM_DOMAIN_ID    *f_poDomainID,
                                                          const DRM_CHAR         *f_pchCustomData,
                                                          DRM_DWORD         f_cchCustomData,
                                                          DRM_CHAR         *f_pchSilentURL,
                                                          DRM_DWORD        *f_pcchSilentURL,
                                                          DRM_CHAR         *f_pchNonSilentURL,
                                                          DRM_DWORD        *f_pcchNonSilentURL,
                                                          DRM_BYTE         *f_pbChallenge,
                                                          DRM_DWORD        *f_pcbChallenge );

DRM_RESULT AVCU_CDM_Mock_Drm_LicenseAcq_ProcessResponse(DRM_APP_CONTEXT                *f_poAppContext,
                                                        DRM_PROCESS_LIC_RESPONSE_FLAG   f_dwFlags,
                                                        pfnLicenseResponseCallback      f_pfnCallback,
                                                        DRM_VOID                       *f_pvCallbackContext,
                                                        DRM_BYTE                       *f_pbResponse,
                                                        DRM_DWORD                       f_cbResponse,
                                                        DRM_LICENSE_RESPONSE           *f_poLicenseResponse );

DRM_VOID AVCU_CDM_Mock_Drm_Uninitialize(DRM_APP_CONTEXT *f_poAppContext);

DRM_RESULT AVCU_CDM_Mock_DRM_XML_GetSubNodeByPathA(const DRM_CHAR              *f_pszBase,
                                                   const DRM_SUBSTRING         *f_pdasstrXML,
                                                   const DRM_ANSI_CONST_STRING *f_pdastrNodePath,
                                                   const DRM_ANSI_CONST_STRING *f_pdastrAttrName,
                                                   const DRM_ANSI_CONST_STRING *f_pdastrAttrValue,
                                                   DRM_SUBSTRING         *f_pdasstrXMLNodeOut,
                                                   DRM_SUBSTRING         *f_pdasstrXMLDataOut,
                                                   DRM_CHAR               f_chSeparator );

DRM_RESULT AVCU_CDM_Mock_DRM_B64_DecodeA(const DRM_CHAR *f_pszBase,
                                         const DRM_SUBSTRING  *f_pdasstrSource,
                                         DRM_DWORD      *pcbDestination,
                                         DRM_BYTE *pbDestination,
                                         DRM_DWORD       dwFlags);

DRM_RESULT AVCU_CDM_Mock_DRM_B64_EncodeA(const DRM_BYTE  *pvBuffer,    /* input buffer */
                                         DRM_DWORD  cbBuffer,    /* input len */
                                         DRM_CHAR  *pszEncoded,  /* output char */
                                         DRM_DWORD *pcchEncoded, /* output ch len */
                                         DRM_DWORD  dwFlags );

DRM_RESULT AVCU_CDM_Mock_DRM_B64_EncodeW(const DRM_BYTE  *f_pbSource,    /* input buffer */
                                         DRM_DWORD  f_cbSource,    /* input len */
                                         DRM_WCHAR *f_pwszEncoded, /* output WCHAR */
                                         DRM_DWORD *f_pcchEncoded, /* output ch len */
                                         DRM_DWORD  f_dwFlags );



#endif /* _AVCU_CDM_VGC_PR_MOCKS_H_ */
