#ifndef _CMDC_RESPONSE_PB_HELPER_H_
#define _CMDC_RESPONSE_PB_HELPER_H_

#define CMDC_MAX_MAPPINGS        30
#define CMDC_MAX_RESPONSE_VALUES 10

typedef struct
{
    uint32_t propertyID;                                 /*property Id*/
    uint8_t  *valueArr[CMDC_MAX_RESPONSE_VALUES];        /*all possible string values for the property*/
}CMDC_ResponeMgr_String_Enum_Mapping_t;

typedef struct
{
    uint32_t               cmdcPropertyId;
    SYSTEMLOCATOR_Protocol protocol;
    SYSTEMLOCATOR_Type     type;
    SYSTEMLOCATOR_Propid   syslocpropId;
}CMDC_SysLoc_Create_Props;


SYSTEM_STATUS Cmdc_CreateSystemLocHandle(const void *parentNode, uint32_t cmdcPropertyID, uint8_t *propStr, SYSTEMLOCATOR_Handle *syslocHandle);
/*!
 * @brief Configures the boolean configuration property,
 *        which indicates whether VOD items needs to be treated as PDL items.
 *        This is TEMPORARY solution for SKIT-PDL we are giving for SKIT as HE send PDL items as VOD items.
 *
 *
 */

SYSTEM_STATUS CMDC_Configure_IsVodPdlConversionNeeded(void);

void Cmdc_ResetAllLocators(void);


/*!
 * @brief When parsing the response and converting strings to locators
 *        , sometimes we will need to get information related to the
 *        request . To achieve this, this function is called at the
 *        start of the parsing to set the request handle which can then
 *        be referred to later.
 *
 */

void Cmdc_RespPbHelper_SetReqInfo(CMDC_Request_Data_Instance *pRequestInfo);


#endif
