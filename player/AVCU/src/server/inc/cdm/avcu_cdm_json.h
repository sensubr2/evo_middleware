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

#ifndef AVCU_CDM_JSON_H_
#define AVCU_CDM_JSON_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <nds/xstd.h>
#include <stdint.h>
#include <systemutil_json.h>
#include "avcu_cdm_server.h"
#include "avcu_cdm_keytable.h"

SYSTEM_STATUS AVCU_CDM_JSON_Init(void);

SYSTEM_STATUS AVCU_CDM_JSON_Term(void);

/*
InitData Format in JSON (Encoded in UTF8)

{
  "kids":
    [
     "LwVHf8JLtPrv2GUXFW2v_A",
     "0DdtU9od-Bh5L3xbv0Xf_A"
    ],
}

License Request Format

{
  "kids":
    [
     "LwVHf8JLtPrv2GUXFW2v_A",
     "0DdtU9od-Bh5L3xbv0Xf_A"
    ],
  "type":"temporary"
}

License Response Format
{
  "keys":
    [{
      "kty":"oct",
      "k":"tQ0bJVWb6b0KPL6KtZIy_A",
      "kid":"LwVHf8JLtPrv2GUXFW2v_A"
    }],
  'type':"temporary"
}

*/

/**
 * @brief Return the created JSON request, the memory is allocated by the call
 * and ownership of the string is transfered to the caller
 *
 * @param[in] KeyTablelist - Key mapping table.
 * @param[in] pLicenseRequest - License Request Struct.
 * @param[in] request -  Actual JSON request to be returned.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
 */
SYSTEM_STATUS AVCU_CDM_JSON_CreateLicenseRequest( SYSTEMUTIL_DLIST_List_t KeyTablelist, AVCU_CDM_LICENSE_REQUEST* pLicenseRequest, ACVU_CDM_RAW_DATA* request );
/**
 * @brief The memory allocated for the AVCU_CDM_INIT_DATA KIDs will either be freed after storing if reallocated
 * in Key mapping table or at the end when the key mapping table is destroyed.
 *
 * @param[in] pInitData - Initialization Data.
 * @param[in] pLicenseRequest - License Request Struct.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
 */
SYSTEM_STATUS AVCU_CDM_JSON_ParseInitData( ACVU_CDM_RAW_DATA *pInitData, AVCU_CDM_LICENSE_REQUEST* pLicenseRequest );
/**
 * @brief Parse the initdata in cenc format.
 *
 * @param[in] pInitData - Initialization Data.
 * @param[in] pLicenseRequest - License Request Struct.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
 */
SYSTEM_STATUS AVCU_CDM_ParseInitData( ACVU_CDM_RAW_DATA *pInitData, AVCU_CDM_LICENSE_REQUEST* pLicenseRequest );

/**
 * @brief Free License Request Object
 *
 * @param[in] pLicenseRequest - License Request Object
 *
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
*/
SYSTEM_STATUS AVCU_CDM_JSON_DestroyLicenseRequest(AVCU_CDM_LICENSE_REQUEST *pLicenseRequest);

/**
 * @brief Parse the License Response (JSON Format) and copy it into AVCU_CDM_LICENSE_RESPONSE
 *
 * @param[in] pLicenseResponseRaw - License Response (JSON Format).
 * @param[in] pLicenseResponse - License Response Struct.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
 */
SYSTEM_STATUS AVCU_CDM_JSON_ParseLicenseResponse( ACVU_CDM_RAW_DATA *pLicenseResponseRaw, AVCU_CDM_LICENSE_RESPONSE* pLicenseResponse );

/**
 * @brief Free License Response Object
 *
 * @param[in] pLicenseResonse - License Response Object
 *
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
*/
SYSTEM_STATUS AVCU_CDM_JSON_DestroyLicenseResponse(AVCU_CDM_LICENSE_RESPONSE *pLicenseResonse);

/* The byte array allocated will be deleted once comparison is done by the caller
 * @param[in] pInBuf - Input base64 buffer.
 * @param[in] pOutBuf - Output byte Array buffer.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
*/
SYSTEM_STATUS AVCU_CDM_GetByteArrayFromBase64(const char *pInBuf, ACVU_CDM_RAW_DATA *pOutBuf);

/* Free the byte array buffer allocated
 * @param[in] pByteArray - Input byte array buffer.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
 */
SYSTEM_STATUS AVCU_CDM_FreeByteArray(uint8_t *pByteArray);

SYSTEM_STATUS AVCU_CDM_GetAlignedSizeForBase64(uint8_t *pBase64, uint32_t *pUnalignedSize, uint32_t *pAlignedSize);

/* Memory allocated for padding will be freed once comparison is done */
SYSTEM_STATUS AVCU_CDM_AllocPadding(uint8_t *pOrigStr, uint32_t origLen, uint32_t padLen, uint8_t **pPaddedStr);

SYSTEM_STATUS AVCU_CDM_FreePadding(uint8_t *pPadding);

#ifdef __cplusplus
}
#endif

#endif /*AVCU_CDM_JSON_H_*/
