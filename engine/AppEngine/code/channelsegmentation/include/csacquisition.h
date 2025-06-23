/******************************************************************************
*           Copyright (c) 2019       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Channel Segmentation    main                        *
*  File Name           :  acaquisition.h                                      *
*  Author              :  Revathi                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  acquisition of profile and campaign files           *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
* 
*                                                                             *
******************************************************************************/
#ifndef _ACQUISITION_H_
#define _ACQUISITION_H_

#ifdef _DEBUG
#define CS_DBUG_PRINT
#define CS_DBUG_PRINT_TIMESTAMP
#endif

#define CAMPAIGN_BINARY_FILE "campaign-binary.dat"
#define PROFILE_BINARY_FILE "profile-binary.dat"

typedef enum _CS_PROFILE_ATTRIBUTE
{
    CS_PROFILE_ATTRIBUTE_NONE = 0x00,
    CS_PROFILE_ATTRIBUTE_PROFILE_ID = 0x01,
    CS_PROFILE_ATTRIBUTE_BOUQUET_ID = 0x02,
    CS_PROFILE_ATTRIBUTE_ZIP_CODE = 0x03,
    CS_PROFILE_ATTRIBUTE_BITNUMBEROR = 0x04,
    CS_PROFILE_ATTRIBUTE_BITNUMBERAND = 0x08,
    CS_PROFILE_ATTRIBUTE_CASERVICE_ID = 0x0C,
    CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE = 0x0D,
    CS_PROFILE_ATTRIBUTE_OTHER = 0x0E, /* boxType | dunning | deactivated | PVR */
    CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND = 0x0F,
    CS_PROFILE_ATTRIBUTE_MAX = 0x10
}CS_PROFILE_ATTRIBUTE;

typedef enum _CS_MHC_CLIENT
{
    CS_MHC_CLIENT_PROFILE,
    CS_MHC_CLIENT_CAMPAIGN
} CS_MHC_CLIENT;

typedef struct _AQUISITION_MODULE
{
    ULONG module_handle;
    ULONG module_size;
    UBYTE version;
    UBYTE module_name[CS_MAX_FILE_NAME_SIZE];
    UBYTE module_data[CS_MAX_FILE_NAME_SIZE]; 
}AQUISITION_MODULE;

typedef struct _AQUISITION_INFO
{
    AQUISITION_MODULE current_module;
}AQUISITION_INFO;

/**********************************************************************/
/* Function: CSACQUISITION_AcquisitionStart                           */
/*                                                                    */
/* Description:function to acquire the channel segment binary files   */
/*                                                                    */
/* Parameters: void                                                   */
/* Return    :void                                                    */
/**********************************************************************/
void CSACQUISITION_AcquisitionStart(void);

#endif /*_ACQUISITION_H_*/
