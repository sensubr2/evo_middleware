/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  SHIM
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_version.c
*  Author              :  
*  Originated          :  
*
*  Description         :  Shim initialisation 
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:           $$Date:   Sep  2 2008 14:00:00  $
*
******************************************************************************/
/*CQ=>ULive00659744 - Support for reading STB id values from Version information - v1.20 */
/*CQ=>ULive00691864 - Variable size array : Runtime definition of array size is not allowed - v1.62 */
/*CQ=>ULive00857488 - Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive00883524 - SHIM Enhancements to display Customer serial number - Usage in HDIGetSTBProperty - v1.86 */
/*CQ=>ULive00884629 - Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/*CQ=>ULive01114970 - Support for new STB property to be provided (STB_PROPERTY_NDS_PERSONALISATION_DATA) - v2.31 */
/*CQ=>ULive01266658 - STB Property - CWE fix for SCTV - v2.72 */
/*CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82 */
/*CQ=>ULive01945399 - Add the new STB property defines for the model id 2 (BSL2_MODEL_TYPE) in shim Version PropertyMap table */
/*CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_503*/

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdbool.h>
#include <errno.h>
#include <stdlib.h>  

/* CDI Headers */
#include <common.h>
#include <versioninformation.h>
#include "vi_properties.h"

/* HDI Headers */
#include "type.h"
#include "hditype.h"
#include "hdisys.h"
#include "ucos.h"


//#include "swconfig.h"
#include "swconfig.h"
#include "drvinit.h"
#include "shim_init.h"
#include "shim_debug.h"

/******************/
/*  LOCAL MACROS  */
/******************/
#define MAX_DRIVER_INFO_LENGTH   (255)
#define ARRAY_MAX(__x__)    (sizeof(__x__) / sizeof(__x__[0]))

/**********************/
/*  GLOBAL VARIABLES  */
/**********************/
static int f_driverVersion = 0;
unsigned char versionBuf[MAX_DRIVER_INFO_LENGTH];

#define MAX_PROPERTY_NAME_SIZE 32
/* Presently the number of properties supported in HDI Spec is 13. Hence the Max Properties
is chosen 14 (i.e 1 more than the max number). MAX_PROPERTIES needs to be changed whenever
a new property is added to the below VIProperty Array. */

typedef struct
{
   char PropertyName[MAX_PROPERTY_NAME_SIZE];
   unsigned long  PropertyId;
}PropertyMapping;

PropertyMapping VIPropertyMap[]={   
    {"STBM_NAME",STB_PROPERTY_MANUFACTURER_NAME},
    {"STBM_ID",STB_PROPERTY_MANUFACTURER_ID},
    {"MODEL_NAME",STB_PROPERTY_MODEL_NAME},
    {"MODEL_TYPE",STB_PROPERTY_MODEL_TYPE},
    {"MODEL_VER",STB_PROPERTY_MODEL_VER},
    {"HW_TYPE",STB_PROPERTY_HW_TYPE},
    {"STB_ID",STB_PROPERTY_STB_ID},
    {"FOS_PROF",STB_PROPERTY_FUSION_OS_PROFILE},
    {"FOS_PROF_VER",STB_PROPERTY_FUSION_OS_PROFILE_VER},
    {"FOS_SW_VER",STB_PROPERTY_FUSION_OS_SW_VER},
    {"COUNTRY",STB_PROPERTY_COUNTRY},
    {"RTE_SW_VER", STB_PROPERTY_RTE_SW_VER},
    {"OPERATOR_SN", STB_PROPERTY_OPERATOR_SN},
    {"PERSONALISATION_DATA", STB_PROPERTY_NDS_PERSONALISATION_DATA},
    {"BSL2_MODEL_TYPE", STB_PROPERTY_BSL2_MODEL_TYPE},
    {"BSL2_SW_VER", STB_PROPERTY_BSL2_SW_VER},  
    {"BSL2_CONFIG_MODEL_TYPE",STB_PROPERTY_BSL2_CONFIG_MODEL_TYPE},
    {"BSL2_CONFIG_SW_VER", STB_PROPERTY_BSL2_CONFIG_SW_VER},
    {"BSL3_MODEL_TYPE", STB_PROPERTY_BSL3_MODEL_TYPE},
    {"BSL3_SW_VER", STB_PROPERTY_BSL3_SW_VER},
    {"SECONDARY_RTE_MODEL_TYPE", STB_PROPERTY_SECONDARY_RTE_MODEL_TYPE},
    {"SECONDARY_RTE_SW_VER", STB_PROPERTY_SECONDARY_RTE_SW_VER}
};

HDI_STATUS HDIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length);
HDI_STATUS H2C_SetupVersionInfo(void);
extern HDI_STATUS CORESetDriverInfo (const USHORT num_args, const UBYTE *version_str, ...);
HDI_STATUS SHIMCloseVersionInfoDevice(void);



/**************************/
/*  FUNCTION DEFINITIONS  */
/**************************/
/****************************************************************************/
/*  FUNCTION    :   HDIGetSTBProperty()                                        */
/*  DESCRIPTION :   This function enables CORE to get the properties from the Version    */
/*                                information device.                                                                       */
/*  INPUTS      :      property : Property interested in (has to be one of the enum values)*/
/*                                max_length : length of the buffer passed.                                      */
/*                                data : buffer to which the value of the property has to be copied     */
/*                                actual_length : length copied to the buffer                                     */
/*  VALID RANGE :   property (has to be a valid enum)                                  */
/*  OUTPUTS     :   data,   actual_length                                       */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                               */
/*                      NOT_OK                                              */
/*                      PARAMETER_ERROR                                     */
/*                      HARDWARE_RESTRICTION                                                     */
/*                                      FEATURE_NOT_SUPPORTED                                                    */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core                                                           */
/****************************************************************************/
HDI_STATUS HDIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length)
{
#ifndef VERSION_INFO_SUPPORTED
    SYS_DBG(ALL_FEATURES,SYS_ERR,"Error: Version information device is not supported."); 
    return FEATURE_NOT_SUPPORTED;
#else

    char propertyName[MAX_PROPERTY_NAME_SIZE]="";
    VIPropertySize PropertySize;
    VIProperty       Property;
    char *tempBuf = NULL;
    int rv,i;
    bool bValidProperty = FALSE;

    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Property : %lu max_length :%lu  ",property,max_length); 
    
    if(f_driverVersion <= 0)
    {
        SYS_DBG(ALL_FEATURES,SYS_ERR,"Error: Version information device is not opened"); 
         return FEATURE_NOT_SUPPORTED;
    }

    for (i=0;i<ARRAY_MAX(VIPropertyMap);i++)
    {
         if (VIPropertyMap[i].PropertyId == property)
         {
            strncpy(propertyName,VIPropertyMap[i].PropertyName, MAX_PROPERTY_NAME_SIZE - 1);
            bValidProperty = TRUE;
            /*SYS_DBG(ALL_FEATURES,SYS_MSG,"propertyName = %s , bValidProperty = %u ",propertyName, bValidProperty);*/
            break;
         }
    }

    if (bValidProperty == FALSE)
    {
        SYS_DBG(ALL_FEATURES,SYS_ERR,"Request to get the property %d, which is not supported.",property);
        return HARDWARE_RESTRICTION;
    }
    
    SYS_DBG(ALL_FEATURES,SYS_MSG,"Request to get the property %s ",propertyName);

    strncpy(PropertySize.propertyName,propertyName,MAX_PROPERTY_NAME_SIZE);
    rv = SYSTEM_IOCTL(f_driverVersion,VI_GET_PROPERTY_SIZE,&PropertySize);
    if (rv == -1)
    {
          SYS_DBG(ALL_FEATURES,SYS_ERR,"VI_GET_PROPERTY_SIZE for %s failed. errno = %d ",propertyName,errno);
          return HARDWARE_RESTRICTION;
    }

    SYS_DBG(ALL_FEATURES,SYS_MSG,"VI_GET_PROPERTY_SIZE for %s returned size as %d ",propertyName,PropertySize.size);  
    
    if (PropertySize.size > 0)
    {
         if (PropertySize.size > max_length)
         {
              SYS_DBG(ALL_FEATURES,SYS_ERR,"Length of the buffer supplied(%d) is not sufficient to store the property value.",max_length);
              return PARAMETER_ERROR;
         }
        tempBuf = (char *)malloc(sizeof(char) * (PropertySize.size));
         if (NULL == tempBuf)
         {
             SYS_DBG(ALL_FEATURES,SYS_ERR,"Malloc failed");
             return NOT_OK;
         }       
        memset(tempBuf, 0, PropertySize.size);
         strncpy(Property.propertyName,propertyName,MAX_PROPERTY_NAME_SIZE);
         Property.length = PropertySize.size;
         Property.value = tempBuf;         
         rv = SYSTEM_IOCTL(f_driverVersion,VI_GET_PROPERTY,&Property);
         if (rv == -1)
         {
              SYS_DBG(ALL_FEATURES,SYS_ERR,"VI_GET_PROPERTY for %s failed. errno = %d ",propertyName,errno);                              
              free(tempBuf);
              return NOT_OK;
         }

         memcpy(data,tempBuf,PropertySize.size);
         *actual_length = PropertySize.size;
         SYS_DBG(ALL_FEATURES,SYS_MSG,"VI_GET_PROPERTY for %s returned %s. ",propertyName,Property.value);  
         free(tempBuf);
         SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Return SUccess");
         return OK;                        
    }
    else
    {
          SYS_DBG(ALL_FEATURES,SYS_MSG,"Property %s is not implemented by the version information driver ",propertyName);
          return HARDWARE_RESTRICTION;
    }
    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Return NOT_OK");
     return NOT_OK;    
#endif
}

HDI_STATUS H2C_SetupVersionInfo(void){
    HDI_STATUS  retval          = OK;
    int         rv;
    int         VersionLength   = 0;

    SYS_DBG(ALL_FEATURES,SYS_NTRY, "");
    
    f_driverVersion = open(VERSION_INFO_DEVICE, O_RDONLY);
    if(f_driverVersion <= 0){
        SYS_DBG(ALL_FEATURES,SYS_ERR, "Version information string open FAILED!!!, errno = %d\n", errno);
        retval |= NOT_OK;
    }
    else{
        /**Do the rest when the open is SUCCESSfull*/
        rv = lseek(f_driverVersion, 0, SEEK_END);
        if(rv < 0){
            SYS_DBG(ALL_FEATURES,SYS_ERR, "Lseek SEEK_END, of the version information device FAILED!!, errno = %d\n",
                errno);
            retval |= NOT_OK;
        }
        else{
            VersionLength = rv;
        }

        rv = lseek(f_driverVersion, 0, SEEK_SET);
        if(rv < 0){
            SYS_DBG(ALL_FEATURES,SYS_ERR, "Lseek of the version information device FAILED!!, errno = %d\n", 
                errno);
            retval |= NOT_OK;
        }

      if(strlen((char *)versionBuf) <=0)
      {
        rv = read(f_driverVersion, versionBuf, VersionLength);
        if(rv <= 0){
            SYS_DBG(ALL_FEATURES,SYS_ERR, "Reading the version information device returned error, errno = %d\n", 
                errno);
            retval |= NOT_OK;
            }
        }
        SYS_DBG(ALL_FEATURES,SYS_MSG, "Version information is %s\n", versionBuf);
        rv = CORESetDriverInfo(1, versionBuf);
        if(rv != OK){
            SYS_DBG(ALL_FEATURES,SYS_ERR, "CORESetDriverInfo FAILED!!, retval - %d\n", rv);
            retval |= NOT_OK;
        }
    }

    SYS_DBG(ALL_FEATURES,SYS_XIT, "retval = %d\n", retval);
   return retval;
}

/******************************************************************************
 * Function:      SHIMCloseVersionInfoDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the VersionInfo device.
 ******************************************************************************/

HDI_STATUS SHIMCloseVersionInfoDevice(void)
{
   
    HDI_STATUS usRetVal=OK;

    usRetVal = close(f_driverVersion);
    if(usRetVal != 0)
    {
        SYS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close VersionInfo Device ");
        usRetVal = NOT_OK;
        
    }
    else
    {
        f_driverVersion = -1;
        SYS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED VersionInfo Device Successfully");    
    }

    return usRetVal;
}




