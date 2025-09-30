/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Device information module                           *
*  File Name           :  xtvdevicevalidation.h                               *
*  Author              :  Kunal Kishor                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module interacts with Core and XTV device      *
*                         information                                         *
*                      :                                                      *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING

#ifndef _XTVDEVICE_VALIDATION_H_
#define _XTVDEVICE_VALIDATION_H_

typedef enum _DEVICE_VALIDATION_STATUS
{
    VALIDATION_NOT_STARTED = 0,
    VALIDATION_STARTED     = 1,
    VALIDATION_FAILED      = 2,
    VALIDATION_PASSED      = 3,
    FURTHER_VALIDATION_REQUIRED = 4,
}DEVICE_VALIDATION_STATUS;

typedef enum _DEVICE_VALIDATION_ERROR_MASK
{
    DVEC_NONE                            = 0x00000000,
    DVEC_NOT_IN_XTVFS_FORMAT_MASK        = 0x00000001,
    DVEC_XTV_BIT_IS_NOT_SET_MASK         = 0x00000002,
    DVEC_INVALID_SIZE_MASK               = 0x00000004,
    DVEC_INVALID_BUS_SPEED_MASK          = 0x00000008,
    DVEC_DISK_EXPANSION_BIT_NOT_SET_MASK = 0x00000010,
    DVEC_WHITELIST_FAILURE_MASK          = 0x00000020
}DEVICE_VALIDATION_ERROR_MASK;

/* Macro value should be the maximum number of entries in the _DEVICE_VALIDATION_ERROR_MASK structure */
#define MAX_STORAGE_DEVICE_ERROR       (6)

typedef void (*DeviceValidationHandler) (_in_ ULONG device_handle, _in_ ENG_DEVICE_TYPE device_type) ;
typedef void (*StorageDeviceValidationHandler)(_in_ ULONG device_handle,_in_ ENG_VALIDATION_REPORT *validation_report) ;
/****************************************************************************/
/* Function:     ENGAPIXtvDeviceValidationRegisterValidationHandler         */
/*                                                                          */
/* Description:  Function to register device validation handler             */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ notification function pointer                          */
/****************************************************************************/
void ENGAPIXtvDeviceValidationRegisterValidationHandler(_in_ DeviceValidationHandler handler);

/****************************************************************************/
/* Function:     ENGAPIXtvDeviceValidationRegisterDeviceValidationHandler   */
/*                                                                          */
/* Description:  Function to register device validation handler per device  */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ notification function pointer                          */
/****************************************************************************/
void ENGAPIXtvDeviceValidationRegisterDeviceValidationHandler(_in_ StorageDeviceValidationHandler handler);

/****************************************************************************/
/*  Function    :   ENGAPIXtvDeviceValidationGetWhiteList                   */
/*                                                                          */
/*  Description : Method to Get the list of whitelisted devices             */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ENG_DEVICE_FILTER device_filter                            */
/*          _out_ DEVICE_INFORMATION *device_info                           */
/*                                                                          */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/
STATUS ENGAPIXtvDeviceValidationGetWhiteList(_in_ ENG_DEVICE_FILTER device_filter,
    _out_ DEVICE_INFORMATION *device_info);

/*****************************************************************************/
/*  Function    :  NGAPIDeviceValidationGetValidationReportFromDeviceHandle  */
/*                                                                           */
/*  Description : Method to Get the Validation report for the device         */
/*                  corresponding to the device_handle                       */
/*                                                                           */
/*  Parameters  :                                                            */
/*          _in_ device_handle handle for the device                         */
/*          _out_ PL_ENGINE_VALIDATION_REPORT validation report              */
/*                                                                           */
/*                                                                           */
/*  Returns     :   OK on success, Other STATUS value if an error occurred.  */
/*****************************************************************************/
STATUS ENGAPIXtvDeviceValidationGetValidationReportFromDeviceHandle(_in_ ULONG device_handle,
    _out_ PL_ENGINE_VALIDATION_REPORT *report);

/****************************************************************************/
/* Function:     XTVDEVICEVALIDATION_HandleWhiteListTrigger                    */
/*                                                                          */
/* Description:  Function to process of opening the white list file         */
/*                                                                          */
/* Parameters:                                                              */
/*          _in_ UBYTE*  url                                                */
/*                                                                          */
/*  Returns     : OK on success, STATUS_CONTINUE on other request,          */
/*                 Other STATUS value if an error occurred                  */
/****************************************************************************/
STATUS XTVDEVICEVALIDATION_HandleWhiteListTrigger(_in_ UBYTE*  url);

/****************************************************************************/
/* Function:     XTVDEVICEVALIDATION_OFSHandler                                */
/*                                                                          */
/* Description:  Function to compare the connected device details with the  */
/*               device details received from the white list file           */
/*                                                                          */
/* Parameters:                                                              */
/*          _in_ void *payload                                              */
/*                                                                          */
/*  Returns     : OK on success, STATUS_CONTINUE on other request,          */
/*                 Other STATUS value if an error occurred                  */
/****************************************************************************/
STATUS XTVDEVICEVALIDATION_OFSHandler(_in_ void *payload);

/****************************************************************************/
/* Function:     XTVDEVICEVALIDATION_HandleDetach                              */
/*                                                                          */
/* Description:  Function to handle device detach notification              */
/* Parameters:                                                              */
/*          _in_ ULONG device_handle                                        */
/*                                                                          */
/*                                                                          */
/****************************************************************************/
void XTVDEVICEVALIDATION_HandleDetach(_in_ ULONG device_handle);

/****************************************************************************/
/* Function:     XTVDEVICEVALIDATION_InitGlobals                               */
/*                                                                          */
/* Description:  Function initialize global variables                       */
/*                                                                          */
/*                                                                          */
/****************************************************************************/
void XTVDEVICEVALIDATION_InitGlobals(void);

/****************************************************************************/
/* Function:     XTVDEVICEVALIDATION_Start                                     */
/*                                                                          */
/* Description:  Function to start the validation for the device with the   */
/*               passed device_handle                                       */
/* Parameters:                                                              */
/*          _in_ ULONG device_handle                                        */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/
STATUS XTVDEVICEVALIDATION_Start(_in_ ULONG device_handle);

#ifdef ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE

/****************************************************************************/
/* Function:     XTVDEVICEVALIDATION_HandleXtvBitChange                     */
/*                                                                          */
/* Description:  Function to update the xtv subscription bit notification   */
/*                 arrival                                                  */
/*                                                                          */
/*                                                                          */
/****************************************************************************/
void XTVDEVICEVALIDATION_HandleXtvBitChange(void);

/****************************************************************************/
/* Function:     XTVDEVICEVALIDATION_IsValidationStarted                    */
/*                                                                          */
/* Description:  Function to tell whether the validation has started for the*/
/*                 device                                                   */
/*                                                                          */
/*                                                                          */
/****************************************************************************/
BOOLEAN XTVDEVICEVALIDATION_IsValidationStarted (_in_ ULONG core_device_handle);

#else /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */
/****************************************************************************/
/* Function:     XTVDEVICEVALIDATION_Handler                                   */
/*                                                                          */
/* Description:  Function to handle device notification                     */
/*                                                                          */
/* Parameters:                                                              */
/*          _in_ ULONG event                                                */
/*          _in_ void *payload                                              */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/
STATUS XTVDEVICEVALIDATION_Handler(_in_ ULONG event, _in_ void *payload);

#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
/****************************************************************************/
/* Function:     XTVDEVICEVALIDATION_HandlePersonalBitUpdate                */
/*                                                                          */
/* Description:  Function to update the validation report when personal     */
/*               bit is updated dynamically                                 */
/*                                                                          */
/*                                                                          */
/*                                                                          */
/*                                                                          */
/****************************************************************************/
void XTVDEVICEVALIDATION_HandlePersonalBitUpdate(void);
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

#endif /* _DEVICE_VALIDATION_H_ */

#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */
