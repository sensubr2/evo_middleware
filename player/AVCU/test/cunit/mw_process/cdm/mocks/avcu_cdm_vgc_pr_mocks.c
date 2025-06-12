/*
Copyright (c) CISCO 2016

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdarg.h>
#include <pthread.h>
#include <sys/wait.h>

#include <CUnit.h>
#include <Automated.h>

#include "diag.h"
#include "diag_log.h"
#include "avcu_cdm_api.h"
#include "memman_api.h"
#include "avcu_cdm_common.h"
#include "avcu_test_common.h"
#include "avcu_test_common_cdm.h"
#include "avcu_cdm_mem.h"
#include "avcu_cdm_vgc_pr_mocks.h"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID

/* AVCU CDM segment ID for DIAG */
#define AVCU_CDM_DIAG_SEG_ID    AVCU_TEST_LoggingId

void* AVCU_CDM_Mock_Oem_MemAlloc(size_t size)
{
    void *temp = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_Oem_MemAlloc");

    temp = AVCU_CDM_MEM_malloc(size);
    if(temp == NULL)
    {
       AVCU_CDM_DIAG_LOG_ERROR(("Allocation failed"));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);

    return temp;
}

void AVCU_CDM_Mock_Oem_MemFree(void *ptr)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_Oem_MemFree");

    (void) AVCU_CDM_MEM_free(ptr);

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
}

DRM_RESULT AVCU_CDM_Mock_DRM_DWordSub(DRM_DWORD f_dwMinuend,
                                      DRM_DWORD f_dwSubtrahend,
                                      DRM_DWORD *f_pdwResult)
{
    *f_pdwResult =  f_dwMinuend - f_dwSubtrahend;

    return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_DRM_DWordMult(DRM_DWORD f_dwMultiplicand,
                                       DRM_DWORD f_dwMultiplier,
                                       DRM_DWORD *f_pdwResult)
{
    *f_pdwResult = f_dwMultiplicand * f_dwMultiplier;

    return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_DRM_DWordAdd(DRM_DWORD f_dwAugend,
                                      DRM_DWORD f_dwAddend,
                                      DRM_DWORD *f_pdwResult)
{
    *f_pdwResult = f_dwAugend + f_dwAddend;

    return DRM_SUCCESS;
}

DRM_LONG AVCU_CDM_Mock_DRMCRT_memcmp(const DRM_VOID   *src1,
                                     const DRM_VOID   *src2,
                                     DRM_SIZE_T  count )
{
   DRM_LONG ret = 0U;

   ret = memcmp(src1, src2, count);

   return ret;
}

DRM_VOID AVCU_CDM_Mock_DRMCRT_memset(DRM_VOID   *dst,
                                     DRM_DWORD   b,
                                     DRM_SIZE_T  count )
{
    memset(dst, b, count);
}

DRM_VOID AVCU_CDM_Mock_DRMCRT_memcpy(DRM_VOID   *dst,
                                     const DRM_VOID   *src,
                                     DRM_SIZE_T  count )
{
    memcpy(dst, src, count);
}

DRM_SIZE_T AVCU_CDM_Mock_DRMCRT_strlen(DRM_CHAR *sz)
{
   DRM_SIZE_T len = 0U;

   len = strlen(sz);

   return len;
}

DRM_RESULT AVCU_CDM_Mock_Oem_Aes_SetKey(const DRM_BYTE f_rgbKey[DRM_AES_KEYSIZE_128],
                                        DRM_AES_KEY  *f_pAesKey )
{
   return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_Oem_Aes_CtrProcessData(const DRM_AES_KEY *f_pKey,
                                                DRM_BYTE *f_pbData,
                                                DRM_DWORD f_cbData,
                                                DRM_AES_COUNTER_MODE_CONTEXT *f_pCtrContext )
{
   return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_Oem_Random_GetBytes(DRM_VOID *f_pOEMContext,
                                             DRM_BYTE *f_pbData,
                                             DRM_DWORD f_cbData )
{
   return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_Drm_Initialize(DRM_APP_CONTEXT *f_poAppContext,
                                        DRM_VOID        *f_pOEMContext,
                                        DRM_BYTE        *f_pbOpaqueBuffer,
                                        DRM_DWORD       f_cbOpaqueBuffer,
                                        const DRM_CONST_STRING *f_pdstrDeviceStoreName )
{
   return DRM_SUCCESS;
}

DRM_VOID AVCU_CDM_Mock_Drm_Uninitialize(DRM_APP_CONTEXT *f_poAppContext)
{

}

DRM_RESULT AVCU_CDM_Mock_DRM_XML_GetSubNodeByPathA(const DRM_CHAR              *f_pszBase,
                                                   const DRM_SUBSTRING         *f_pdasstrXML,
                                                   const DRM_ANSI_CONST_STRING *f_pdastrNodePath,
                                                   const DRM_ANSI_CONST_STRING *f_pdastrAttrName,
                                                   const DRM_ANSI_CONST_STRING *f_pdastrAttrValue,
                                                   DRM_SUBSTRING         *f_pdasstrXMLNodeOut,
                                                   DRM_SUBSTRING         *f_pdasstrXMLDataOut,
                                                   DRM_CHAR               f_chSeparator )
{
   return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_DRM_B64_DecodeA(const DRM_CHAR *f_pszBase,
                                         const DRM_SUBSTRING  *f_pdasstrSource,
                                         DRM_DWORD      *pcbDestination,
                                         DRM_BYTE *pbDestination,
                                         DRM_DWORD       dwFlags)
{
   return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_DRM_B64_EncodeA(const DRM_BYTE  *pvBuffer,    /* input buffer */
                                         DRM_DWORD  cbBuffer,    /* input len */
                                         DRM_CHAR  *pszEncoded,  /* output char */
                                         DRM_DWORD *pcchEncoded, /* output ch len */
                                         DRM_DWORD  dwFlags )
{
   return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_DRM_B64_EncodeW(const DRM_BYTE  *f_pbSource,    /* input buffer */
                                         DRM_DWORD  f_cbSource,    /* input len */
                                         DRM_WCHAR *f_pwszEncoded, /* output WCHAR */
                                         DRM_DWORD *f_pcchEncoded, /* output ch len */
                                         DRM_DWORD  f_dwFlags )
{
   return DRM_SUCCESS;
}

DRM_BOOL AVCU_CDM_Mock_DRM_REVOCATION_IsRevocationSupported(DRM_VOID)
{
   return true;
}

DRM_RESULT AVCU_CDM_Mock_Drm_Revocation_SetBuffer(DRM_APP_CONTEXT *f_poAppContext,
                                                  DRM_BYTE        *f_pbRevocationBuffer,
                                                  DRM_DWORD        f_cbRevocationBuffer )
{
   return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_Drm_Reader_InitDecrypt(DRM_DECRYPT_CONTEXT *f_pDecryptContext,
                                                const DRM_BYTE      *f_pbLast15,
                                                DRM_DWORD           f_cbData )
{
   return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_Drm_Reader_Decrypt(DRM_DECRYPT_CONTEXT          *f_pDecryptContext,
                                            DRM_AES_COUNTER_MODE_CONTEXT *f_pCtrContext,
                                            DRM_BYTE                     *f_pbData,
                                            DRM_DWORD                     f_cbData )
{
   return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_Drm_Reader_Commit(DRM_APP_CONTEXT      *f_poAppContext,
                                           DRMPFNPOLICYCALLBACK  f_pfnPolicyCallback,
                                           const DRM_VOID       *f_pvCallbackData )
{
   return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_Drm_Reader_Bind(DRM_APP_CONTEXT        *f_poAppContext,
                                         const DRM_CONST_STRING *f_rgpdstrRights[],
                                         DRM_DWORD               f_cRights,
                                         DRMPFNPOLICYCALLBACK    f_pfnPolicyCallback,
                                         const DRM_VOID         *f_pv,
                                         DRM_DECRYPT_CONTEXT    *f_pcontextDCRY )
{
   return DRM_SUCCESS;
}

DRM_VOID AVCU_CDM_Mock_Drm_Reader_Close(DRM_DECRYPT_CONTEXT *f_pcontextDCRY )
{


}

DRM_RESULT AVCU_CDM_Mock_Drm_Content_SetProperty(DRM_APP_CONTEXT          *f_poAppContext,
                                                 DRM_CONTENT_SET_PROPERTY  f_eProperty,
                                                 const DRM_BYTE           *f_pbPropertyData,
                                                 DRM_DWORD                 f_cbPropertyData )
{
   return DRM_SUCCESS;
}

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
                                                          DRM_DWORD        *f_pcbChallenge )
{
   return DRM_SUCCESS;
}

DRM_RESULT AVCU_CDM_Mock_Drm_LicenseAcq_ProcessResponse(DRM_APP_CONTEXT                *f_poAppContext,
                                                        DRM_PROCESS_LIC_RESPONSE_FLAG   f_dwFlags,
                                                        pfnLicenseResponseCallback      f_pfnCallback,
                                                        DRM_VOID                       *f_pvCallbackContext,
                                                        DRM_BYTE                       *f_pbResponse,
                                                        DRM_DWORD                       f_cbResponse,
                                                        DRM_LICENSE_RESPONSE           *f_poLicenseResponse )
{
   return DRM_SUCCESS;
}


