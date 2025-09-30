/*****************************************************************************
*  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            : Procesess
*  Task/Module Name        : rf4ceapp process
*  File Name               : uapi_wrapper.c
*  Author                  : Vasundhara Kamat
*  Originated              : 08/8/2017
*  Description             : UAPI wrapper function defination
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Vasundhara Kamat    $$Date:   Aug 8 2017 12:03:00  $
*
******************************************************************************/

/* General includes */
#include "string.h"
#include "stdio.h"
#include "uapi.h"
#include "uapi_wrapper.h"
#include "rf4ceapp_common.h"
#include "SWupgrade_common.h"

#define INTELFORMAT_MAX_LINE                  50
#define INTELFORMAT_MAX_DATA_LINE             40
#define INTELHEX_RECORDTYPE_BYTE_INDEX        8
#define INTELHEX_RECORDTYPE_BYTE_INDEX_NULL   8
#define INTELHEX_RECORDTYPE_DATA              '0'
#define IPC_ETH_OTA_FILEPATH_LEN              512
#define MAJOR_VERSION                         4
#define MINOR_VERSION                         5
#define SWRELEASE_NUM(x,y)                    x + (y<<8)
#define HEXFILESIZE(a,b,c,d)                  a + (b<<8) + (c<<16) + (d<<24)
#define FILE_CRC                              13
#define FILE_TYPE(x,y)                        x + (y<<8)

static uapi_status_t getLineDataFromFile(UINT8 *filePath, INT8 *data)
{
    FILE *fp = NULL;
    INT8 *ptr;
    int32_t i = 0;
    uapi_status_t status = UAPI_FAILURE;
    INT8 line[INTELFORMAT_MAX_LINE];
    INT8 fileData[INTELFORMAT_MAX_LINE];
    uint32_t numOfBytes=0;
    UINT32 address = 0;
    UINT32 type = 0;
    RF4CEAPP_PROC_DBG(("getLineDataFromFile filepath[%s]", filePath));

    fp = fopen(filePath, "rb");

    if (fp == NULL)
    {
        status = UAPI_FAILURE;
    }
    else
    {
        fgets(line, INTELFORMAT_MAX_LINE, fp);
        if (line[INTELHEX_RECORDTYPE_BYTE_INDEX] != INTELHEX_RECORDTYPE_DATA)
        {
            //it is not a data record, skip it to read the next line for the 18-byte header
            fgets(line, INTELFORMAT_MAX_LINE, fp);
        }
        if (line[0] == ':')
        {
            status = UAPI_SUCCESS;
            sscanf(line, ":%2x%4x%2x%s", (unsigned int*)&numOfBytes, &address, &type, fileData);
        }
        //close the file handle
        fclose (fp);

        ptr = fileData;
        memset (data, 0, INTELFORMAT_MAX_DATA_LINE);
        for (i = 0; i < numOfBytes; i++)
        {
            sscanf(ptr, "%2x", (UINT32 *) &data[i]);
            ptr+=2;
        }
    }
    RF4CEAPP_PROC_DBG(("getLineDataFromFile status[%d]", status));

    return status;
}

static void parseAndFillOTAParams(UINT8* fileName, uint32_t upgradeMode, INT8 *lineData, UAPI_OTAUpdateParams_t *outOTAParam)
{
    outOTAParam->flags = lineData[0];

    outOTAParam->type = lineData[1];

    outOTAParam->majorVersionNum = lineData[MAJOR_VERSION];
    outOTAParam->minorVersionNum = lineData[MINOR_VERSION];
    outOTAParam->swReleaseNum = SWRELEASE_NUM(lineData[6],lineData[7]);
    outOTAParam->hexFileSz = HEXFILESIZE(lineData[8],lineData[9],lineData[10],lineData[11]);
    outOTAParam->CRC = lineData[FILE_CRC];
    outOTAParam->hwRev = 0;

    strncpy((char*)outOTAParam->productName, "YES4KGWY", UAPI_PRODUCT_NAME_SIZE);
    strncpy((char*)outOTAParam->hexFileName, (const char*)fileName, IPC_ETH_OTA_FILEPATH_LEN-1);

    RF4CEAPP_PROC_DBG(("parseAndFillOTAParams flags[0x%x] fileType[0x%x] majorVersionNum[0x%X] minorVersionNum[%d] swReleaseNum[%d]", outOTAParam->flags, outOTAParam->type, outOTAParam->majorVersionNum, outOTAParam->minorVersionNum, outOTAParam->swReleaseNum));

}

/*******************************************************************************
 *  Function Name : UapiInit
 *  Description   : Initialises the UAPI
 *  Parameters    : [IN] None
 *                  [OUT] None
 *  Returns       : NONE
 ******************************************************************************/
void Uapi_Wrapper_Init()
{
    uapi_status_t status;
    RF4CEAPP_PROC_DBG(("Uapi_Wrapper_Init: Entry !!"));
    UAPI_Init();
    status = UAPI_GetInfo(0, 0);
    status = UAPI_GetInfo(0, 0);
    RF4CEAPP_PROC_DBG(("Uapi_Wrapper_Init: Exit !!"));
}

void Uapi_Wrapper_DeMultiplexer(UAPIDataPkt *msgData)
{
    RF4CEAPP_PROC_DBG(("Uapi_Wrapper_DeMultiplexer: Entry !!"));
    UAPI_DeMultiplexer(msgData);
    RF4CEAPP_PROC_DBG(("Uapi_Wrapper_DeMultiplexer: Exit !!"));
}

uapi_status_t Uapi_Wrapper_GetOTAParamsFromFile(UINT8 *filePath, uint32_t upgradeMode, UAPI_OTAUpdateParams_t *otaParams)
{
    uapi_status_t status = UAPI_FAILURE;
    INT8 lineData[INTELFORMAT_MAX_DATA_LINE];

    RF4CEAPP_PROC_DBG(("Uapi_Wrapper_GetOTAParamsFromFile: Entry !!"));
    RF4CEAPP_PROC_DBG(("Uapi_Wrapper_GetOTAParamsFromFile  filepath[%s] UpgradeMode[%d]", filePath, upgradeMode));

    if ((filePath != NULL) && (otaParams != NULL))
    {
        status = getLineDataFromFile(filePath, lineData);

        if(status == UAPI_SUCCESS)
        {
            parseAndFillOTAParams(filePath, upgradeMode, lineData, otaParams);
        }
    }

    RF4CEAPP_PROC_DBG(("Uapi_Wrapper_GetOTAParamsFromFile status[0x%d]", status));
    RF4CEAPP_PROC_DBG(("Uapi_Wrapper_GetOTAParamsFromFile: Exit !!"));

    return status;
}

uapi_status_t Uapi_Wrapper_GetVersion (uint32_t *libraryVersion)
{
    uapi_status_t status = UAPI_FAILURE;

    RF4CEAPP_PROC_DBG(("Uapi_Wrapper_GetVersion: Entry !!"));

    if(libraryVersion != NULL)
    {
        status = UAPI_GetVersion (libraryVersion);
    }
    RF4CEAPP_PROC_DBG(("Uapi_Wrapper_GetVersion status[0x%d]", status));
    RF4CEAPP_PROC_DBG(("Uapi_Wrapper_GetVersion: Exit !!"));

    return status;
}

