/*
   Copyright (c) NDS Limited 2011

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
#include <diag_log.h>

#include "cmdc_api_pb.h"
#include "cmdc_response.h"
#include "cmdc_internal.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_response_pb_helpers.h"
#include "cmdc_struct_pb_common_response.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "parser_api.h"
#include "cmdc_stringtoval.h"

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;

static SYSTEMLOCATOR_Handle f_contentIdHandle;
static SYSTEMLOCATOR_Handle f_materialContentIdHandle;
static CMDC_Request_Data_Instance *f_current_req_info = NULL;   /* handle to the current request whose resp is being parsed */

/*
static uint8_t *f_pProductID;
*/

/* this check needs to be removed after CMCF fix*/
#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
#define CMDC_MAX_SYSLOCS 5U
#else
#define CMDC_MAX_SYSLOCS 4U
#endif

#define CMDC_RSP_PB_STR_DVB     ("dvb://")
#define CMDC_RSP_PB_STR_PGM     ("programid://")
#define CMDC_RSP_PB_STR_CRD     ("crid://")


#define CMDC_RSP_PB_STR_CMP(IP_STR, TO_CMP_STR)      ( !(strncmp( (char *)(IP_STR), (TO_CMP_STR), strlen(TO_CMP_STR)) ) )

#define CMDC_RSP_PB_GET_ID_FROM_PGM(IP_STR, ID)     ( sscanf((char *)(IP_STR), "programid://%u", &(ID)) )


/* Sysloc table */
CMDC_SysLoc_Create_Props cmdcSysLocCreateProps[CMDC_MAX_SYSLOCS] =
{
    {
        CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER,
        SYSTEMLOCATOR_PROTOCOL_TVA,
        SYSTEMLOCATOR_TYPE_VOD_ASSET,
        SYSTEMLOCATOR_PROPID_S_CRID_URI
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_PARENT_CLASSIFICATION_ID,
        SYSTEMLOCATOR_PROTOCOL_TVA,
        SYSTEMLOCATOR_TYPE_VOD_ASSET,
        SYSTEMLOCATOR_PROPID_S_CRID_URI
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID,
        SYSTEMLOCATOR_PROTOCOL_TVA,
        SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION,
        SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID
    },
    {
        CMDC_API_PROPERTY_GROUP_REFERENCE_SYSLOC_GROUP_ID,
        SYSTEMLOCATOR_PROTOCOL_TVA,
        SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION,
        SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID
    }
#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) /* this check needs to be removed after CMCF fix*/
        ,
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_RECORDING_ID,
        SYSTEMLOCATOR_PROTOCOL_PPS,
        SYSTEMLOCATOR_TYPE_CATALOGUE_ITEM,
        SYSTEMLOCATOR_PROPID_S_RECORDING_ID
    }
#endif
};



static SYSTEM_STATUS Cmdc_GetSysLocProps(uint32_t cmdcPropertyID, CMDC_SysLoc_Create_Props **syslocProps);

static SYSTEM_STATUS Cmdc_GetSyslocProtocolAndType(const CMDC_ParamBag_Parameter_t *pParam,
                                                   SYSTEMLOCATOR_Protocol *pLocatorProtocol,
                                                   SYSTEMLOCATOR_Type *pLocatorType);

static SYSTEM_STATUS Cmdc_CreateSysLocAndSetProp(uint8_t *pPropStr,
                                                 uint32_t uPropInt,
                                                 SYSTEMLOCATOR_Handle *pSyslocHandle,
                                                 SYSTEMLOCATOR_Protocol syslocProtocolType,
                                                 SYSTEMLOCATOR_Type syslocType,
                                                 SYSTEMLOCATOR_Propid syslocProp);



#ifndef EVOLUTION_CMCF_MUTEX_INIT_USED

static uint32_t getSource(const void *object);
static uint32_t getContentType(const void *object);

static uint32_t getMaterialClassificationType(const void *object);

static SYSTEMLOCATOR_Type Cmdc_GetLocTypeForContentProgram(const void *parentNode);

static SYSTEMLOCATOR_Type Cmdc_GetLocTypeForContentTVA(const void *parentNode);


static SYSTEM_STATUS Cmdc_CreateContentId(const void *parentNode,
                                          uint8_t *propStr,
                                          SYSTEMLOCATOR_Handle *syslocHandle,
                                          SYSTEMLOCATOR_Type locatorType);

static SYSTEM_STATUS Cmdc_CreateContentInstanceId(const void *parentNode,
                                                  uint8_t *propStr,
                                                  SYSTEMLOCATOR_Handle *syslocHandle);

static SYSTEM_STATUS Cmdc_CreateClassificationId(uint8_t *propStr, SYSTEMLOCATOR_Handle *syslocHandle);

static SYSTEM_STATUS Cmdc_CreateMaterialContentId(const void *parentNode,
                                                  const uint8_t *propStr,
                                                  SYSTEMLOCATOR_Handle *syslocHandle);

static SYSTEM_STATUS Cmdc_CreateMaterialContentInstanceId(const void *parentNode,
                                                          const uint8_t *propStr,
                                                          SYSTEMLOCATOR_Handle *syslocHandle);

static SYSTEM_STATUS Cmdc_CreateDynamicKeySysLoc(const void *parentNode,
                                                 uint8_t *propStr,
                                                 SYSTEMLOCATOR_Handle *syslocHandle);
#else

static SYSTEM_STATUS Cmdc_CreateContentId_InstId_Evo(uint8_t *pPropStr,
                                                     SYSTEMLOCATOR_Propid syslocProp,
                                                     SYSTEMLOCATOR_Handle *pSyslocHandleOut);

static SYSTEM_STATUS Cmdc_CreateDynamicKeySysLoc(const void *parentNode,
                                                 uint8_t *propStr,
                                                 SYSTEMLOCATOR_Handle *syslocHandle);

#endif


void Cmdc_RespPbHelper_SetReqInfo(CMDC_Request_Data_Instance *pRequestInfo)
{
    f_current_req_info = pRequestInfo;
}

void Cmdc_ResetAllLocators(void)
{
    f_contentIdHandle = SYSTEMLOCATOR_NULL_HANDLE;
    f_materialContentIdHandle = SYSTEMLOCATOR_NULL_HANDLE;
}

static SYSTEM_STATUS Cmdc_GetSysLocProps(uint32_t cmdcPropertyID, CMDC_SysLoc_Create_Props **syslocProps)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint32_t      uiIndex;

    CMDC_FN_ENTRY("Cmdc_GetSysLocProps");

    for(uiIndex = 0U; uiIndex < CMDC_MAX_SYSLOCS; uiIndex++)
    {
        if(cmdcSysLocCreateProps[uiIndex].cmdcPropertyId == cmdcPropertyID)
        {
            *syslocProps = &cmdcSysLocCreateProps[uiIndex];
            lStatus = CMDC_API_STATUS_OK;
            break;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


static SYSTEM_STATUS Cmdc_GetSyslocProtocolAndType(const CMDC_ParamBag_Parameter_t *pParam,
                                                   SYSTEMLOCATOR_Protocol *pLocatorProtocol,
                                                   SYSTEMLOCATOR_Type *pLocatorType)
{

    SYSTEM_STATUS lStatus = SYSTEMLOCATOR_STATUS_FAILED;
    SYSTEMLOCATOR_Handle *lInputSyslocHdl = NULL;

    CMDC_FN_ENTRY("Cmdc_GetSyslocProtocolAndType");

    lInputSyslocHdl = ((CMDC_API_Filter_Info_t  *)pParam->data.filterInfo)->value.sysloc_handle;

    lStatus = SYSTEMLOCATOR_GetProtocol(*lInputSyslocHdl, pLocatorProtocol);

    if(SYSTEMLOCATOR_STATUS_OK == lStatus)
    {
        lStatus = SYSTEMLOCATOR_GetType(*lInputSyslocHdl, pLocatorType);
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}



static SYSTEM_STATUS Cmdc_CreateSysLocAndSetProp(uint8_t *pPropStr,
                                                 uint32_t uPropInt,
                                                 SYSTEMLOCATOR_Handle *pSyslocHandle,
                                                 SYSTEMLOCATOR_Protocol syslocProtocolType,
                                                 SYSTEMLOCATOR_Type syslocType,
                                                 SYSTEMLOCATOR_Propid syslocProp)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("Cmdc_CreateSysLocAndSetProp");

    if(SYSTEMLOCATOR_NULL_HANDLE == *pSyslocHandle)
    {
        if( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(syslocProtocolType,
                                                                 syslocType,
                                                                 pSyslocHandle) )
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }

    if( lStatus != CMDC_API_STATUS_FAILED )
    {
        if(NULL != pPropStr)
        {
            if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty(*pSyslocHandle,
                                                                            syslocProp,
                                                                            pPropStr) )
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            if( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(*pSyslocHandle,
                                                                            syslocProp,
                                                                            uPropInt) )
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }

        if( CMDC_API_STATUS_OK != lStatus )
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR Set Property failed"));
            (void)SYSTEMLOCATOR_Delete(*pSyslocHandle);
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;

}


#ifndef EVOLUTION_CMCF_MUTEX_INIT_USED

static uint32_t getSource(const void *object)
{
    uint8_t  *lStr   = NULL;
    uint32_t lSource = 0U;

    CMDC_FN_ENTRY("getSource");

    /* Get "source" */
    lStr = (uint8_t *)extractString(object, "source");
    if (lStr)
    {
        lSource = CMDC_EnumValMappingValue(CMDC_API_PROPERTY_CONTENT_I_SOURCE, lStr);
    }
    else
    {
        CMDC_LOG_INFO(("\"source\" property not present"));
    }

    CMDC_FN_EXIT(0);
    return lSource;
}

static uint32_t getContentType(const void *object)
{
    uint8_t  *lStr   = NULL;
    uint32_t lType = 0U;

    CMDC_FN_ENTRY("getContentType");

    /* Get "source" */
    lStr = (uint8_t *)extractString(object, "type");
    if (lStr)
    {
        lType = CMDC_EnumValMappingValue(CMDC_API_PROPERTY_CONTENT_I_TYPE, lStr);
    }
    else
    {
        CMDC_LOG_INFO(("\"type\" property not present"));
    }

    CMDC_FN_EXIT(0);
    return lType;
}

static uint32_t getMaterialClassificationType(const void *object)
{
    uint8_t  *lStr   = NULL;
    uint32_t lSource = 0U;

    CMDC_FN_ENTRY("getMaterialClassificationType");

    /* Get "classification" */
    lStr = (uint8_t *)extractString(object, "classification");
    if (lStr)
    {
        lSource = CMDC_EnumValMappingValue(CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE, lStr);
    }
    else
    {
        CMDC_LOG_INFO(("\"classification\" property not present"));
    }

    CMDC_FN_EXIT(0);
    return lSource;
}

static SYSTEMLOCATOR_Type Cmdc_GetLocTypeForContentProgram(const void *parentNode)
{

    uint32_t uiSource = getSource(parentNode);
    SYSTEMLOCATOR_Type lLocatorType = SYSTEMLOCATOR_TYPE_INVALID;
    bool lIsVodPdlConversionNeeded = false;

    CMDC_FN_ENTRY("Cmdc_GetLocTypeForContentProgram");

    if((CMDC_API_PB_CONTENT_SOURCE_VOD == uiSource) ||
       (CMDC_API_PB_CONTENT_SOURCE_PVR == uiSource)) /*this is work around need to be removed once pvr functionality is working in HE */
    {
        CMDC_getVodPdlConversionNeeded(&lIsVodPdlConversionNeeded);
        lLocatorType =
        ( (true == lIsVodPdlConversionNeeded) ? ( SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM) : (SYSTEMLOCATOR_TYPE_VOD_ASSET ) );
    }
    else if(CMDC_API_PB_CONTENT_SOURCE_PDL == uiSource )
    {
        lLocatorType = SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM;
    }
    else
    {
        CMDC_LOG_ERROR(("source type not handled, source = %d", uiSource));
    }

    CMDC_FN_EXIT(0);
    return lLocatorType;

}

static SYSTEMLOCATOR_Type Cmdc_GetLocTypeForContentTVA(const void *parentNode)
{

    uint32_t uiSource = getSource(parentNode);
     bool lIsVodPdlConversionNeeded = false;
    SYSTEMLOCATOR_Type lLocatorType = SYSTEMLOCATOR_TYPE_INVALID;

    CMDC_FN_ENTRY("Cmdc_GetLocTypeForContentTVA");

    if(CMDC_API_PB_CONTENT_SOURCE_VOD == uiSource)
    {
        CMDC_getVodPdlConversionNeeded(&lIsVodPdlConversionNeeded);
        lLocatorType = ((true == lIsVodPdlConversionNeeded)? (SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM) : (SYSTEMLOCATOR_TYPE_VOD_ASSET));
    }
    else if(CMDC_API_PB_CONTENT_SOURCE_LTV == uiSource)
    {
        lLocatorType = SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE;
    }
    else if(CMDC_API_PB_CONTENT_SOURCE_WIDGET == uiSource)
    {
        lLocatorType = SYSTEMLOCATOR_TYPE_CONTENT_INSTANCE;
    }
    else
    {
        CMDC_LOG_ERROR(("source type not handled"));
    }

    CMDC_FN_EXIT(0);
    return lLocatorType;

}
/*Helper Function HEADENDSPECIFIC SYSTEMLOCATOR*/
static SYSTEM_STATUS Cmdc_CreateSysLocHdlFromHeadEndSpecificString(const void *parentNode,
                                                                   const uint8_t *propStr,
                                                                   SYSTEMLOCATOR_Handle *syslocHandle,
                                                                   SYSTEMLOCATOR_Type locatorType,
                                                                   SYSTEMLOCATOR_Propid syslocProp)
{
    uint32_t           lContentId;
    SYSTEM_STATUS      lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_CreateSysLocHdlFromHeadEndSpecificString");
    if(1 != CMDC_RSP_PB_GET_ID_FROM_PGM(propStr, lContentId))
    {
        CMDC_LOG_ERROR(("Invalid format string passed for content id"));
    }
    else
    {
        if(SYSTEMLOCATOR_TYPE_INVALID == locatorType)
        {
            locatorType = Cmdc_GetLocTypeForContentProgram(parentNode);
        }

        if(SYSTEMLOCATOR_TYPE_INVALID != locatorType)
        {
            lStatus = Cmdc_CreateSysLocAndSetProp(NULL,
                                                  lContentId,
                                                  syslocHandle,
                                                  SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC,
                                                  locatorType,
                                                  syslocProp);
        }
    }

    CMDC_FN_EXIT(0);
    return lStatus;
}
/*Helper Function TVA SYSTEMLOCATOR*/
static SYSTEM_STATUS Cmdc_CreateSysLocHdlFromTVA(const void *parentNode,
                                                 uint8_t *propStr,
                                                 SYSTEMLOCATOR_Handle *syslocHandle,
                                                 SYSTEMLOCATOR_Type locatorType,
                                                 SYSTEMLOCATOR_Propid syslocProp)
{
    SYSTEM_STATUS      lStatus = CMDC_API_STATUS_FAILED;
    uint32_t           lContentType = CMDC_API_PB_CONTENT_TYPE_UNDEF;

    CMDC_FN_ENTRY("Cmdc_CreateSysLocHdlFromTVA");

    if(SYSTEMLOCATOR_TYPE_INVALID == locatorType)
    {
        locatorType = Cmdc_GetLocTypeForContentTVA(parentNode);
    }

    lContentType = getContentType(parentNode);

    if(SYSTEMLOCATOR_TYPE_INVALID != locatorType)
    {
        lStatus = Cmdc_CreateSysLocAndSetProp(propStr,
                                              0U,
                                              syslocHandle,
                                              SYSTEMLOCATOR_PROTOCOL_TVA,
                                              locatorType,
                                              syslocProp);
    }
    else if(CMDC_API_PB_CONTENT_TYPE_GROUP == lContentType)
    {
        lStatus = Cmdc_CreateSysLocAndSetProp(propStr,
                          0U,
                          syslocHandle,
                          SYSTEMLOCATOR_PROTOCOL_TVA,
                          SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION,
                          SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID);
    }
    else
    {
        CMDC_LOG_ERROR(("locator type and content type are not valid, can't create content id locator"));
    }

    CMDC_FN_EXIT(0);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_CreateContentId(const void *parentNode,
                                          uint8_t *propStr,
                                          SYSTEMLOCATOR_Handle *syslocHandle,
                                          SYSTEMLOCATOR_Type locatorType)
{
    SYSTEM_STATUS      lStatus = CMDC_API_STATUS_FAILED;
    Cmdc_ProtocolSpecificsystemLocator      temp_cmdcSystemLocatorProtocol;

    CMDC_FN_ENTRY("Cmdc_CreateContentId");

    CMDC_getSystemLocatorProtocol(&temp_cmdcSystemLocatorProtocol);

    switch(temp_cmdcSystemLocatorProtocol)
    {
        case CMDC_PROTOCOL_TVA :                         /*1 - TVA*/
            lStatus = Cmdc_CreateSysLocHdlFromTVA(parentNode,
                                                  propStr,
                                                  syslocHandle,
                                                  locatorType,
                                                  SYSTEMLOCATOR_PROPID_S_CRID_URI);
         break;

        case CMDC_PROTOCOL_HEADEND_SPECIFIC :           /*2 - HEADEND */
            lStatus = Cmdc_CreateSysLocHdlFromHeadEndSpecificString(parentNode,
                                                                    propStr,
                                                                    syslocHandle,
                                                                    locatorType,
                                                                    SYSTEMLOCATOR_PROPID_I_CONTENT_ID);
         break;

        case CMDC_PROTOCOL_DVB :                        /*3 - DVB */
            lStatus = Cmdc_CreateSysLocHdlFromDvbQuadrupletString(propStr,
                                                                  syslocHandle);
         break;

        case CMDC_PROTOCOL_CMDC :                        /*5 - CMDC */
            lStatus = Cmdc_CreateSysLocAndSetProp(propStr, 0U, syslocHandle, SYSTEMLOCATOR_PROTOCOL_CMDC,
                                                  SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM, SYSTEMLOCATOR_PROPID_S_CONTENT_ID);
         break;

        default:
            CMDC_LOG_ERROR(("Cmdc_CreateContentId :: ContentID TYPE Not Supported"));
            break;

    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;

}

static SYSTEM_STATUS Cmdc_CreateContentInstanceId(const void *parentNode,
                                                         uint8_t *propStr,
                                                         SYSTEMLOCATOR_Handle *syslocHandle)
{
    SYSTEM_STATUS      lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMLOCATOR_Type lLocatorType = SYSTEMLOCATOR_TYPE_INVALID;
    Cmdc_ProtocolSpecificsystemLocator      temp_cmdcSystemLocatorProtocol;

    CMDC_FN_ENTRY("Cmdc_CreateContentInstanceId");

    CMDC_getSystemLocatorProtocol(&temp_cmdcSystemLocatorProtocol);

    switch(temp_cmdcSystemLocatorProtocol)
    {
        case CMDC_PROTOCOL_TVA:                         /*1 - TVA */
            lStatus = Cmdc_CreateSysLocHdlFromTVA(parentNode,
                                      propStr,
                                      syslocHandle,
                                      lLocatorType,
                                      SYSTEMLOCATOR_PROPID_S_IMI_URI);

            break;

        case CMDC_PROTOCOL_HEADEND_SPECIFIC:           /*2 - HEADEND */
            lStatus = Cmdc_CreateSysLocHdlFromHeadEndSpecificString(parentNode,
                                                                    propStr,
                                                                    syslocHandle,
                                                                    lLocatorType,
                                                                    SYSTEMLOCATOR_PROPID_I_INSTANCE_ID);
            break;

        case CMDC_PROTOCOL_DVB:                        /*3 - DVB */
            lStatus = Cmdc_CreateSysLocHdlFromDvbQuadrupletString(propStr,
                                                                  syslocHandle);
            break;

        case CMDC_PROTOCOL_CMDC:                      /*5 - CMDC */
            lStatus = Cmdc_CreateSysLocAndSetProp(propStr, 0U, syslocHandle, SYSTEMLOCATOR_PROTOCOL_CMDC,
                                                  SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM, SYSTEMLOCATOR_PROPID_S_CONTENT_INSTANCE_ID);
            break;

        default:
            CMDC_LOG_ERROR(("Cmdc_CreateContentInstanceId :: ContentID TYPE Not Supported"));
            break;

    }


    return lStatus;
}

static SYSTEM_STATUS Cmdc_CreateClassificationId(uint8_t *propStr, SYSTEMLOCATOR_Handle *syslocHandle)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint32_t      lClassificationId = 0U;

    CMDC_FN_ENTRY("Cmdc_CreateClassificationId");

    if( CMDC_RSP_PB_STR_CMP(propStr, CMDC_RSP_PB_STR_CRD) )
    {

        lStatus = Cmdc_CreateSysLocAndSetProp(propStr,
                                              0U,
                                              syslocHandle,
                                              SYSTEMLOCATOR_PROTOCOL_TVA,
                                              SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                              SYSTEMLOCATOR_PROPID_S_CRID_URI);


    }
    else
    {
        /*If Classification Id is not crid :) */
        if(1 != sscanf((char *)propStr, "%d", &lClassificationId))
        {
            CMDC_LOG_ERROR(("Invalid format string passed for classification id"));
        }
        else
        {
            lStatus = Cmdc_CreateSysLocAndSetProp(NULL,
                                                  lClassificationId,
                                                  syslocHandle,
                                                  SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC,
                                                  SYSTEMLOCATOR_TYPE_PDL_CLASSIFICATION_ITEM,
                                                  SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID);
        }
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}

static SYSTEM_STATUS Cmdc_CreateMaterialContentId(const void *parentNode,
                                                  const uint8_t *propStr,
                                                  SYSTEMLOCATOR_Handle *syslocHandle)
{
    SYSTEM_STATUS      lStatus = CMDC_API_STATUS_FAILED;
    uint32_t           lClassificationType;
    uint32_t           lContentId;
    Cmdc_ProtocolSpecificsystemLocator      temp_cmdcSystemLocatorProtocol;

    CMDC_FN_ENTRY("Cmdc_CreateMaterialContentId");

    CMDC_getSystemLocatorProtocol(&temp_cmdcSystemLocatorProtocol);

    switch(temp_cmdcSystemLocatorProtocol)
    {


        case CMDC_PROTOCOL_TVA :                         /*1 - TVA */
            lStatus = Cmdc_CreateSysLocAndSetProp((uint8_t *)propStr,
                                  0U,
                                  syslocHandle,
                                  SYSTEMLOCATOR_PROTOCOL_TVA,
                                  SYSTEMLOCATOR_TYPE_CONTENT_INSTANCE,
                                  SYSTEMLOCATOR_PROPID_S_CRID_URI);

            break;

        case CMDC_PROTOCOL_HEADEND_SPECIFIC :           /*2 - HEADEND */

            CMDC_RSP_PB_GET_ID_FROM_PGM(propStr, lContentId);
            lClassificationType = getMaterialClassificationType(parentNode);
            /*contentId format is programid://{programid}*/
            if(CMDC_API_PB_MATERIAL_CLASSIFICATION_TRAILER == lClassificationType )
            {
                    lStatus = Cmdc_CreateSysLocAndSetProp(NULL,
                                                          lContentId,
                                                          syslocHandle,
                                                          SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC,
                                                          SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM,
                                                          SYSTEMLOCATOR_PROPID_I_CONTENT_ID);


            }
            else if(  ( CMDC_API_PB_MATERIAL_CLASSIFICATION_LINKED_PVOD    == lClassificationType )
                    ||( CMDC_API_PB_MATERIAL_CLASSIFICATION_ALTERNATE_PVOD == lClassificationType ) )
            {

                    lStatus = Cmdc_CreateSysLocAndSetProp(NULL,
                                                          lContentId,
                                                          syslocHandle,
                                                          SYSTEMLOCATOR_PROTOCOL_XSI,
                                                          SYSTEMLOCATOR_TYPE_PUSH_VOD_ITEM,
                                                          SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID);

            }
            else
            {
                CMDC_LOG_ERROR(("HEADEND SPECIFIC :: contentID Type Not Supported"));
            }
            break;

        case CMDC_PROTOCOL_CMDC :                        /*5 - CMDC */
            lStatus = Cmdc_CreateSysLocAndSetProp((uint8_t *)propStr, 0U, syslocHandle, SYSTEMLOCATOR_PROTOCOL_CMDC,
                                                  SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM, SYSTEMLOCATOR_PROPID_S_CONTENT_ID);
            break;
        default:
            CMDC_LOG_ERROR(("INVALID g_cmdcSystemLocatorProtocol: contentID Type Not Supported"));
            break;

    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}


static SYSTEM_STATUS Cmdc_CreateMaterialContentInstanceId(const void *parentNode,
                                                          const uint8_t *propStr,
                                                          SYSTEMLOCATOR_Handle *syslocHandle)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    uint32_t      lContentInstanceId = 0U;
    uint32_t      lClassificationType= 0U;

    Cmdc_ProtocolSpecificsystemLocator      temp_cmdcSystemLocatorProtocol;

    CMDC_FN_ENTRY("Cmdc_CreateMaterialContentInstanceId");

    CMDC_getSystemLocatorProtocol(&temp_cmdcSystemLocatorProtocol);

    switch(temp_cmdcSystemLocatorProtocol)
    {

        case CMDC_PROTOCOL_TVA :                         /*1 - TVA */
        lStatus = Cmdc_CreateSysLocAndSetProp((uint8_t *)propStr,
                              0U,
                              syslocHandle,
                              SYSTEMLOCATOR_PROTOCOL_TVA,
                              SYSTEMLOCATOR_TYPE_CONTENT_INSTANCE,
                              SYSTEMLOCATOR_PROPID_S_IMI_URI);
        break;

        case CMDC_PROTOCOL_HEADEND_SPECIFIC :           /*2 - HEADEND */
            lClassificationType = getMaterialClassificationType(parentNode);

            if(  ( CMDC_API_PB_MATERIAL_CLASSIFICATION_LINKED_PVOD    == lClassificationType )
               ||( CMDC_API_PB_MATERIAL_CLASSIFICATION_ALTERNATE_PVOD == lClassificationType ) )
            {
                lStatus = CMDC_API_STATUS_OK;
                CMDC_LOG_ERROR(("Need not to set instance Id for material with calssification type = %d", lClassificationType));
            }
            else if( CMDC_RSP_PB_STR_CMP(propStr, CMDC_RSP_PB_STR_PGM) ) /*If Instance Id format is programid://{programid}*/
            {

                CMDC_RSP_PB_GET_ID_FROM_PGM(propStr, lContentInstanceId);

                lStatus = Cmdc_CreateSysLocAndSetProp(NULL,
                                                      lContentInstanceId,
                                                      syslocHandle,
                                                      SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC,
                                                      SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM,
                                                      SYSTEMLOCATOR_PROPID_I_INSTANCE_ID);

            }
            else
            {
                CMDC_LOG_ERROR(("contentInstanceId Type not supported"));
            }
         break;

        case CMDC_PROTOCOL_CMDC:                      /*5 - CMDC */
            lStatus = Cmdc_CreateSysLocAndSetProp((uint8_t *)propStr, 0U, syslocHandle, SYSTEMLOCATOR_PROTOCOL_CMDC,
                                                  SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM, SYSTEMLOCATOR_PROPID_S_CONTENT_INSTANCE_ID);
            break;

        default:
            CMDC_LOG_ERROR((" INVALID g_cmdcSystemLocatorProtocol contentInstanceId Type Not Supported"));
            break;

    }


    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_CreateSystemLocHandle(const void *parentNode,
                                         uint32_t cmdcPropertyID,
                                         uint8_t *propStr,
                                         SYSTEMLOCATOR_Handle *syslocHandle)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    CMDC_SysLoc_Create_Props *syslocProps = NULL;

    CMDC_FN_ENTRY("Cmdc_CreateSystemLocHandle");

    switch(cmdcPropertyID)
    {
        case CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER:
        case CMDC_API_PROPERTY_CONTENT_MEDIA_SYSLOC_CONTENT_ID:

            if(CMDC_API_STATUS_OK == Cmdc_CreateContentId(parentNode, propStr, &f_contentIdHandle, SYSTEMLOCATOR_TYPE_INVALID ) )
            {
                *syslocHandle = f_contentIdHandle;
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("Cmdc_CreateContentId failed"));
            }
            break;

        case CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER:
        case CMDC_API_PROPERTY_CONTENT_MEDIA_SYSLOC_CONTENT_INSTANCE_ID:

            if(CMDC_API_STATUS_OK == Cmdc_CreateContentInstanceId(parentNode, propStr, &f_contentIdHandle) )
            {
                *syslocHandle = f_contentIdHandle;
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("Cmdc_CreateContentInstanceId failed"));
            }
            break;

        case CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_PARENT_CLASSIFICATION_ID:
        case CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER:

            if( CMDC_API_STATUS_OK == Cmdc_CreateClassificationId(propStr, syslocHandle) )
            {
                lStatus = CMDC_API_STATUS_OK;

            }
            else
            {
                CMDC_LOG_ERROR(("Cmdc_CreateClassificationId failed"));
            }
            break;

        case CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID:

            if( CMDC_API_STATUS_OK == Cmdc_CreateMaterialContentId(parentNode, propStr, &f_materialContentIdHandle) )
            {
                *syslocHandle = f_materialContentIdHandle;
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("Cmdc_CreateMaterialContentId failed"));
            }

            break;

        case CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID:

            if( CMDC_API_STATUS_OK == Cmdc_CreateMaterialContentInstanceId(parentNode, propStr, &f_materialContentIdHandle) )
            {
                *syslocHandle = f_materialContentIdHandle;
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("Cmdc_CreateMaterialContentInstanceId failed"));
            }

            break;

        case CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL:
        case CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL:
        case CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_SYSLOC_CHANNEL:

            lStatus = Cmdc_CreateSysLocHdlFromDvbTripletString(propStr,syslocHandle);

            break;

        case CMDC_API_PROPERTY_RECMND_KEYVAL_SYSLOC_KEY:
        {
            lStatus = Cmdc_CreateDynamicKeySysLoc(parentNode, propStr, syslocHandle);
            break;
        }

        default:
        {
            if(Cmdc_GetSysLocProps(cmdcPropertyID, &syslocProps) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetSysLocProps failed for id = %d", cmdcPropertyID));
                break;
            }
            if(SYSTEMLOCATOR_CreateEmpty(syslocProps->protocol, syslocProps->type, syslocHandle) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            }
            else if(SYSTEMLOCATOR_SetStringProperty(*syslocHandle, syslocProps->syslocpropId, propStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty for SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID failed"));
            }
            else
            {
                lStatus = CMDC_API_STATUS_OK;
            }
            break;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}



/* Check the filters set in the request and based on them, package the
   propStr into appropriate SYSTEMLOCTAOR */

static SYSTEM_STATUS Cmdc_CreateDynamicKeySysLoc(const void *parentNode,
                                                 uint8_t *propStr,
                                                 SYSTEMLOCATOR_Handle *syslocHandle)
{


    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_PARAMBAG_PARAMETER_BAG paramBag;
    CMDC_ParamBag_Parameter_t   *pParam = NULL, *pParamCntId = NULL;
    CMDC_API_Retrieval_Type_t tRetType = CMDC_API_RETRIEVAL_TYPE_UNDEF;

    SYSTEMLOCATOR_Type lpLocatorType = SYSTEMLOCATOR_TYPE_INVALID;
    SYSTEMLOCATOR_Protocol lLocatorProtocol = SYSTEMLOCATOR_PROTOCOL_INVALID;


    CMDC_FN_ENTRY("Cmdc_CreateDynamicKeySysLoc");


    if( NULL != f_current_req_info )
    {

        /* First get the retrieval type and the handle to the list of filters that have been set for this request */
        tRetType = f_current_req_info->req_config_params.reqId;
        paramBag = f_current_req_info->filter_param_handle;

        switch(tRetType)
        {

            case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE :
            {
                /* See if Classificatin ID filter has been set */
                if( CMDC_API_STATUS_OK == CMDC_ParamBag_GetParameter(paramBag,
                                                                    (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID,
                                                                     &pParam) )
                {
                    lStatus = Cmdc_CreateClassificationId(propStr, syslocHandle);
                }
                break;
            }
            case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT:
            {
                /* See if Classification ID Filter has been set */
                if( CMDC_API_STATUS_OK == CMDC_ParamBag_GetParameter( paramBag,
                                                                     (CMDC_PARAMBAG_PARAM_ID) CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID,
                                                                     &pParam) )
                {
                    lStatus = Cmdc_CreateClassificationId(propStr, syslocHandle);
                    break;
                }

                /* If Classification has not been set, then has Content ID been set ? */
                if( CMDC_API_STATUS_OK != CMDC_ParamBag_GetParameter( paramBag,
                                                                      (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_SYSLOC_CONTENT_ID ,
                                                                      &pParamCntId) )
                {
                    break;
                }

                /* Content ID has been set, see if it Is for Channel or Source */
                if( CMDC_API_STATUS_OK == CMDC_ParamBag_GetParameter( paramBag,
                                                                     (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_SYSLOC_CHANNEL,
                                                                     &pParam) )
                {
                    lStatus = Cmdc_CreateSysLocHdlFromDvbTripletString(propStr,syslocHandle);
                    break;
                }

                /* Source and Content ID has been set */
                /* Get the protocol and locator type from the input */
                if( SYSTEMLOCATOR_STATUS_OK != Cmdc_GetSyslocProtocolAndType(pParamCntId, &lLocatorProtocol, &lpLocatorType) )
                {
                    break;
                }

                if( CMDC_API_STATUS_OK != Cmdc_CreateContentId( parentNode,
                                                                propStr,
                                                                syslocHandle,
                                                                lpLocatorType ) )
                {
                    CMDC_LOG_ERROR(("Cmdc_CreateContentId failed"));
                    break;
                }


                lStatus = CMDC_API_STATUS_OK;

                break;

            }
            case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT:
            {

                /* Content ID filter has been set in the input ? */
                if( CMDC_API_STATUS_OK != CMDC_ParamBag_GetParameter( paramBag,
                                                                     (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                                                                     &pParamCntId) )
                {
                    CMDC_LOG_ERROR(("contentId is not set in the request"));
                    break;
                }

                /* Channel or Source ? */
                if( CMDC_API_STATUS_OK == CMDC_ParamBag_GetParameter( paramBag,
                                                                     (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_SYSLOC_CHANNEL,
                                                                      &pParam) )
                {
                    lStatus = Cmdc_CreateSysLocHdlFromDvbTripletString(propStr,syslocHandle);
                    break;
                }

                /* Source and Content ID has been set */
                /* Get the protocol and locator type from the input */
                if( SYSTEMLOCATOR_STATUS_OK != Cmdc_GetSyslocProtocolAndType(pParamCntId, &lLocatorProtocol, &lpLocatorType) )
                {
                    break;
                }

                if( CMDC_API_STATUS_OK != Cmdc_CreateContentId( parentNode,
                                                                propStr,
                                                                syslocHandle,
                                                                lpLocatorType ) )
                {
                    CMDC_LOG_ERROR(("Cmdc_CreateContentId failed"));
                    break;
                }

                lStatus = CMDC_API_STATUS_OK;

                break;

            }
            default:
            {
                break;
            }
        }

    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


#else

static SYSTEM_STATUS Cmdc_CreateDynamicKeySysLoc(const void *parentNode,
                                                           uint8_t *propStr,
                                                           SYSTEMLOCATOR_Handle *syslocHandle)
{

    SYSTEMLOCATOR_Type lpLocatorType;
    CMDC_PARAMBAG_PARAMETER_BAG paramBag;
    SYSTEMLOCATOR_Protocol lLocatorProtocol;
    CMDC_ParamBag_Parameter_t *pParam = NULL, *pParamCntId = NULL;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Retrieval_Type_t tRetType = CMDC_API_RETRIEVAL_TYPE_UNDEF;

    CMDC_FN_ENTRY("Cmdc_CreateDynamicKeySysLoc");

    /* Get the current request info, this would have been set at the begin when we start parsing the response */
    if( NULL != f_current_req_info )
    {

        /* First get the retrieval type  and the handle to the filters that have been set for this request */
        tRetType = f_current_req_info->req_config_params.reqId;
        paramBag = f_current_req_info->filter_param_handle;

        switch(tRetType)
        {

            case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE :
            {
                /* Check if Classification ID filter is the input */
                if( CMDC_API_STATUS_OK == CMDC_ParamBag_GetParameter( paramBag,
                                                                     (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID,
                                                                      &pParam) )
                {
                    lStatus = Cmdc_CreateSysLocAndSetProp( propStr,
                                                           0,
                                                           syslocHandle,
                                                           SYSTEMLOCATOR_PROTOCOL_TVA,
                                                           SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                                           SYSTEMLOCATOR_PROPID_S_CRID_URI);
                }
                break;
            }

            case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT:
            {
                /* Input filter is Classfication ID */
                if( CMDC_API_STATUS_OK == CMDC_ParamBag_GetParameter( paramBag,
                                                                     (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID,
                                                                     &pParam) )
                {

                    lStatus = Cmdc_CreateSysLocAndSetProp( propStr,
                                                           0,
                                                           syslocHandle,
                                                           SYSTEMLOCATOR_PROTOCOL_TVA,
                                                           SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                                           SYSTEMLOCATOR_PROPID_S_CRID_URI);
                    break;

                }

                /* If Content ID is also not set, then we break */
                if( CMDC_API_STATUS_OK != CMDC_ParamBag_GetParameter( paramBag,
                                                                      (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_SYSLOC_CONTENT_ID ,
                                                                      &pParamCntId) )
                {
                    break;
                }

                /* Content ID is set, lets see if its for channel or source */
                if( CMDC_API_STATUS_OK == CMDC_ParamBag_GetParameter( paramBag,
                                                                      (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_SYSLOC_CHANNEL,
                                                                      &pParam) )
                {
                    lStatus = Cmdc_CreateSysLocHdlFromDvbTripletString(propStr,syslocHandle);
                    break;

                }

                /* Source and Content ID is set */
                if( SYSTEMLOCATOR_STATUS_OK == Cmdc_GetSyslocProtocolAndType(pParamCntId, &lLocatorProtocol, &lpLocatorType) )
                {
#ifdef EVOLUTION_DONT_USE_GENERIC_ID_LOCATOR    /* CQ 1296882 */
                    lStatus = Cmdc_CreateContentId_InstId_Evo(propStr, SYSTEMLOCATOR_PROPID_S_CRID_URI, syslocHandle);
#else
                    lStatus = Cmdc_CreateContentId_InstId_Evo(propStr,
                                                              SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                              syslocHandle);
#endif
                    break;

                }

                break;
            }

            case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT:
            {

                /* First see if Content ID Filter has been set */
                if( CMDC_API_STATUS_OK != CMDC_ParamBag_GetParameter( paramBag,
                                                                      (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                                                                      &pParamCntId) )
                {
                    break;
                }

                /* Now see if its for Channel or source */
                if( CMDC_API_STATUS_OK == CMDC_ParamBag_GetParameter( paramBag,
                                                                      (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_SYSLOC_CHANNEL,
                                                                      &pParam) )
                {
                    lStatus = Cmdc_CreateSysLocHdlFromDvbTripletString(propStr,syslocHandle);
                    break;
                }

                /* Source and Content ID is set */
                if( SYSTEMLOCATOR_STATUS_OK == Cmdc_GetSyslocProtocolAndType(pParamCntId, &lLocatorProtocol, &lpLocatorType) )
                {
#ifdef EVOLUTION_DONT_USE_GENERIC_ID_LOCATOR    /* CQ 1296882 */
                    lStatus = Cmdc_CreateContentId_InstId_Evo(propStr, SYSTEMLOCATOR_PROPID_S_CRID_URI, syslocHandle);
#else
                    lStatus = Cmdc_CreateContentId_InstId_Evo(propStr,
                                                              SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                              syslocHandle);
#endif

                    break;
                }

                break;

            }

            default:
            {
                break;
            }
        }

    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}



static SYSTEM_STATUS Cmdc_CreateContentId_InstId_Evo(uint8_t *pPropStr,
                                                     SYSTEMLOCATOR_Propid syslocProp,
                                                     SYSTEMLOCATOR_Handle *pSyslocHandleOut)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_CreateContentId_InstId_Evo");

#ifdef EVOLUTION_DONT_USE_GENERIC_ID_LOCATOR    /* CQ 1296882 */

    if( CMDC_RSP_PB_STR_CMP(pPropStr, CMDC_RSP_PB_STR_DVB))
    {
        lStatus = Cmdc_CreateSysLocHdlFromDvbQuadrupletString(pPropStr, pSyslocHandleOut);
    }
    else    /* We come here only if string is not dvb:// */
    {

        if( CMDC_API_STATUS_OK == Cmdc_CreateSysLocAndSetProp( pPropStr,
                                                               0U,
                                                               pSyslocHandleOut,
                                                               SYSTEMLOCATOR_PROTOCOL_TVA,
                                                               SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                                               syslocProp) )
        {
            lStatus = CMDC_API_STATUS_OK;
        }

    }
#else
/* CQ 1296882 */
    if( CMDC_API_STATUS_OK == Cmdc_CreateSysLocAndSetProp( pPropStr,
                                                           0U,
                                                           pSyslocHandleOut,
                                                           SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                           SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                                           syslocProp) )
    {
        lStatus = CMDC_API_STATUS_OK;
    }

#endif


    CMDC_FN_EXIT(lStatus);
    return lStatus;

}



SYSTEM_STATUS Cmdc_CreateSystemLocHandle(const void *parentNode,
                                         uint32_t cmdcPropertyID,
                                         uint8_t *propStr,
                                         SYSTEMLOCATOR_Handle *syslocHandle)
{

    CMDC_SysLoc_Create_Props *syslocProps;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_CreateSystemLocHandle");

    switch(cmdcPropertyID)
    {
#ifdef EVOLUTION_DONT_USE_GENERIC_ID_LOCATOR    /* CQ 1296882 */
        case CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER:
        case CMDC_API_PROPERTY_CONTENT_MEDIA_SYSLOC_CONTENT_ID:
        {
            lStatus = Cmdc_CreateContentId_InstId_Evo(propStr,
                                                      SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                      syslocHandle);
            break;
        }

        case CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER:
        case CMDC_API_PROPERTY_CONTENT_MEDIA_SYSLOC_CONTENT_INSTANCE_ID:
        {
            lStatus = Cmdc_CreateContentId_InstId_Evo(propStr,
                                                      SYSTEMLOCATOR_PROPID_S_IMI_URI,
                                                      syslocHandle);
            break;
        }
#else   /* CQ 1296882 */

        case CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID:
        case CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID:
        case CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER:
        case CMDC_API_PROPERTY_CONTENT_MEDIA_SYSLOC_CONTENT_ID:
        case CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER:
        case CMDC_API_PROPERTY_CONTENT_MEDIA_SYSLOC_CONTENT_INSTANCE_ID:
        case CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID:
        case CMDC_API_PROPERTY_GROUP_REFERENCE_SYSLOC_GROUP_ID:
        {
            lStatus = Cmdc_CreateContentId_InstId_Evo(propStr,
                                                      SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                      syslocHandle);
            break;
        }

#endif

        case CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER:
        case CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_PARENT_CLASSIFICATION_ID:
        case CMDC_API_PROPERTY_NODE_MAPPING_SYSLOC_CLASSIFICATION_ID:
        {
            lStatus = Cmdc_CreateSysLocAndSetProp(propStr,
                                                  0U,
                                                  syslocHandle,
                                                  SYSTEMLOCATOR_PROTOCOL_TVA,
                                                  SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                                  SYSTEMLOCATOR_PROPID_S_CRID_URI);
            break;
        }

#ifdef EVOLUTION_DONT_USE_GENERIC_ID_LOCATOR    /* CQ 1296882 */
        case CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID:
        {
            lStatus = Cmdc_CreateContentId_InstId_Evo(propStr,
                                                      SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                      syslocHandle);
            break;
        }

        case CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID:
        {
            lStatus = Cmdc_CreateContentId_InstId_Evo(propStr,
                                                      SYSTEMLOCATOR_PROPID_S_IMI_URI,
                                                      syslocHandle);
            break;
        }
#endif
        case CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL:
        case CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL:
        case CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_SYSLOC_CHANNEL:
        {
            lStatus = Cmdc_CreateSysLocHdlFromDvbTripletString(propStr,syslocHandle);
            break;
        }

        case CMDC_API_PROPERTY_RECMND_KEYVAL_SYSLOC_KEY:
        {

            lStatus = Cmdc_CreateDynamicKeySysLoc(parentNode, propStr, syslocHandle);
            break;
        }

        default:
        {
            if(Cmdc_GetSysLocProps(cmdcPropertyID, &syslocProps) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetSysLocProps failed for id = %d", cmdcPropertyID));
                break;
            }
            if(SYSTEMLOCATOR_CreateEmpty(syslocProps->protocol, syslocProps->type, syslocHandle) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            }
            else if(SYSTEMLOCATOR_SetStringProperty(*syslocHandle, syslocProps->syslocpropId, propStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty for SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID failed"));
            }
            else
            {
                lStatus = CMDC_API_STATUS_OK;
            }
            break;
        }
    }


    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

#endif




