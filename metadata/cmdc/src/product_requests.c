/*
   Copyright (c) NDS Limited 2006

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
#include <string.h>

#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "memman_api.h"
#include "http_api.h"
#include "cmdc_request.h"

#define CMDC_MAX_SYSLOC_STRING_SIZE         128U

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;

SYSTEM_STATUS Cmdc_FormUrlForProductDetailRequest(const CMDC_API_Product_Detail_Request_t *request, uint8_t *url)
{
  SYSTEM_STATUS           lStatus = CMDC_API_STATUS_FAILED;
  uint32_t                lCount = 0U;
  uint8_t                 lAppendString[CMDC_CONST_256_BYTES] = "";
  SYSTEMLANG_ISO639_CODE  lSysLangCode;

  CMDC_FN_ENTRY("Cmdc_FormUrlForProductDetailRequest");

  /* Initialize url to empty string */
  strcpy((char *)url, "");

  do
  {
      /*check clientId if it exists */
      if((request->profileId == SYSTEMSTRING_NULL_HANDLE) ||
         (request->productIdList == NULL))
      {
          CMDC_LOG_ERROR(("Profile Id or product id is invalid"));
          lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
          break;
      }

      if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_CONST_256_BYTES) != CMDC_API_STATUS_OK)
      {
          CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
          break;
      }

      CMDC_URL_Strcat((char *)url, "/client/");
      CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

      CMDC_URL_Strcat((char *)url, "/product/");

      if(Cmdc_AppendSysLocStringToUrl(request->productIdList[0], SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,
                                      (const uint8_t *)"", url) != CMDC_API_STATUS_OK)
      {
          CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
          break;
      }

      for(lCount = 1U; lCount < request->num_of_products; lCount++)
      {
          if(Cmdc_AppendSysLocStringToUrl(request->productIdList[lCount], SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,
                                          (const uint8_t *)",", url) != CMDC_API_STATUS_OK)
          {
              CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));

          }
      }

      CMDC_URL_Strcat((char *)url, "?");

      if(request->lang != SYSTEMLANG_NONE)
      {
          if(SYSTEMLANG_GetIso639Code(request->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
          {
              CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
          }
          else
          {
              sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
              CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
          }
      }

      lStatus = CMDC_API_STATUS_OK;
  }while(0);

  CMDC_FN_EXIT(lStatus);
  return lStatus;
}


SYSTEM_STATUS Cmdc_FormUrlForPurchaseProductRequest(const CMDC_API_Purchase_Product_Request_t *request, uint8_t* url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t         lAppendString[CMDC_CONST_128_BYTES] = "";

    CMDC_FN_ENTRY("Cmdc_FormUrlForPurchaseProductRequest");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    /*check clientId if it exists */
    do
    {
        if((request->profileId         == SYSTEMSTRING_NULL_HANDLE) ||
           (request->productProposalId == SYSTEMLOCATOR_NULL_HANDLE))
        {
            CMDC_LOG_ERROR(("Profile Id or product id is invalid"));
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_CONST_128_BYTES) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
            break;
        }

        CMDC_URL_Strcat((char *)url, "/client/");
        CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

        CMDC_URL_Strcat((char *)url, "/product");
        /*append product id*/
        if(Cmdc_AppendSysLocStringToUrl(request->productProposalId, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,
                                        (const uint8_t *)"/", url)
                                        != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
            break;
        }
        CMDC_URL_Strcat((char *)url, "/purchased");

        if(request->price != CMDC_API_PRICE_NOT_SET)
        {
            CMDC_URL_Strcat((char *)url, "?");

            sprintf((char *)lAppendString, "%lld", request->price);
            CMDC_URL_Strcat((char *)url, "price=");
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            if(Cmdc_AppendSysLocStringToUrl(request->productProposalId, SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID,
                                                (const uint8_t *)"&proposalId=", url)
                                                != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
            }
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_GetUrlForContentProductListReq(const CMDC_API_Content_Product_List_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_FAILED;
    uint8_t                 lAppendString[CMDC_CONST_256_BYTES] = "";
    uint32_t                lCmdcCridImiLoop_Status = 0U;
    uint32_t                lCounter = 0U;
    SYSTEMLANG_ISO639_CODE  lSysLangCode;


    CMDC_FN_ENTRY("Cmdc_GetUrlForContentProductListReq");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    if((request->num_of_contents == 0U) || (request->profileId == SYSTEMSTRING_NULL_HANDLE))
    {
        CMDC_LOG_ERROR(("ContentInstanceIdList and profile id should be present"));
    }
    else
    {
        /*set  client ID */
        CMDC_URL_Strcat((char *)url, "/client/");
        if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_CONST_256_BYTES) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
        }
        CMDC_URL_Strcat((char *)url, (char *)lAppendString);

        /* Get contentIdList */
        CMDC_URL_Strcat((char *)url, "/content/");
        for (lCounter = 0U; lCounter < request->num_of_contents; lCounter++)
        {
            if(Cmdc_AppendSysLocStringToUrl(request->contentInstanceIdList[lCounter],
                                            SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                            (uint8_t *)"",
                                            url) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
            }
            else
            {
                lCmdcCridImiLoop_Status++;
            }

            (void)Cmdc_AppendSysLocStringToUrl(request->contentInstanceIdList[lCounter],
                                               SYSTEMLOCATOR_PROPID_S_IMI_URI,
                                               (uint8_t *)"~",
                                               url);

            /* Add "comma" after each contentId except for the last one */
            if (lCounter != (request->num_of_contents - 1U))
            {
                CMDC_URL_Strcat((char *)url, ",");
            }

        }
        if(lCmdcCridImiLoop_Status <=  0U)
        {
            CMDC_LOG_ERROR(("CRID and IMI array is zero"));
        }
        else
        {
            CMDC_URL_Strcat((char *)url, "/product?");

            if(request->lang != SYSTEMLANG_NONE)
            {
                if(SYSTEMLANG_GetIso639Code(request->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
                }
                else
                {
                    sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
                    CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                }
            }

            /* Get Product retrieval type if present*/
            if (request->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT)
            {
                CMDC_URL_Strcat((char *)url, "&product=default");
                /* Default product Classification ID */
                (void)Cmdc_AppendSysLocStringToUrl(request->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                   (const uint8_t *)"~", url);
            }
            else if (request->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL)
            {
                CMDC_URL_Strcat((char *)url, "&product=all");
            }
            else
            {
            /* To keep Misra happy */
            }
        }
        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


