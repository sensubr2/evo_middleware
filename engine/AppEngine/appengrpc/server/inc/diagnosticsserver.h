/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  Diagnostics Stub
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  I/f between the client(EPG/ITV/BROWSER/NF)
*                         and server for storage.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _DIAGNOSTICS_SERVER_H_
#define _DIAGNOSTICS_SERVER_H_

/******************************************************************************
Function    :   ENGAPIDiagnosticsGetSTBProperty_Stub

Description :   Get STB Property

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetSTBProperty_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPIDiagnosticsGetSoftwareDiagnostics_Stub

Description :   Get software diagnostics

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetSoftwareDiagnostics_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPIDiagnosticsGetDriverDiagnostics_Stub

Description :   Get driver diagnostics

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetDriverDiagnostics_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPIDiagnosticsGetCADiagnostics_Stub

Description :   Get CA diagnostics

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetCADiagnostics_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetCaStbId_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/

SYSTEM_STATUS ENGAPIDiagnosticsGetCaStbId_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetHardwareDiagnostics_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/

SYSTEM_STATUS ENGAPIDiagnosticsGetHardwareDiagnostics_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetOriginalReleaseNumber_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/

SYSTEM_STATUS ENGAPIDiagnosticsGetOriginalReleaseNumber_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg);

/******************************************************************************
Function    :   ENGAPIDiagnosticsGetCaChipId_Stub

Description :   Get CA diagnostics

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetCaChipId_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPICreateAutoHwTestFileAndReboot_Stub
 *  Description : Write 01 to AUTO_HW_TEST.bin in /mnt/flash and Reboot(Sky Mexico) Stub
 *
 *  Parameters  : None
 *  Returns     : Nothing
 ******************************************************************************/

void  ENGAPICreateAutoHwTestFileAndReboot_Stub(void);

/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetTuningStatus_Stub
 *  Description : Refer ENGAPIDiagnosticsGetTuningStatus
 *
 *  Parameters  :Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetTuningStatus_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetFrontEndSignalInfo_Stub
 *  Description : Get frontend signal info
 *
 *  Parameters  :Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetFrontEndSignalInfo_Stub(uint32_t msg_id,
                                                              uint8_t *pl,
                                                              uint32_t pl_sz,
                                                              IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetTableVersion_Stub
 *  Description : Refer ENGAPIDiagnosticsGetTableVersion
 *
 *  Parameters  :Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetTableVersion_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics_Stub
 *  Description : Refer ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics
 *
 *  Parameters  :Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);

/******************************************************************************
Function    :   ENGAPIDiagnosticsGetEDIDDiagnostics_Stub

Description :   Get EDID diagnostics

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetEDIDDiagnostics_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetNetflixDiagnostics_Stub
 *  Description : Refer ENGAPIDiagnosticsGetNetflixDiagnostics
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
#ifdef FEATURE_NETFLIX_APP
SYSTEM_STATUS ENGAPIDiagnosticsGetNetflixDiagnostics_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);
#endif /* FEATURE_NETFLIX_APP */

#ifdef FEATURE_DRM_SUPPORT
/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetDRMActivationStatus_Stub
 *  Description : Refer ENGAPIDiagnosticsGetDRMActivationStatus
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetDRMActivationStatus_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetDRMReceptionData_Stub
 *  Description : Refer ENGAPIDiagnosticsGetDRMReceptionData
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetDRMReceptionData_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetDRMDeviceID_Stub
 *  Description : Refer ENGAPIDiagnosticsGetDRMDeviceID
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetDRMDeviceID_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetDRMDomainId_Stub
 *  Description : Refer ENGAPIDiagnosticsGetDomainId
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsGetDRMDomainId_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);

#endif /* FEATURE_DRM_SUPPORT */

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
/******************************************************************************
 *  Function    : ENGAPIDiagnosticsSetPreIntOTTAppCount_Stub
 *
 *  Description : Refer ENGAPIDiagnosticsSetPreIntOTTAppCount
 *
 *  Parameters  :
 *
 *  Returns     : STATUS - OK if successful,  Other STATUS value if an sending failed
 *****************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsSetPreIntOTTAppCount_Stub(uint32_t msg_id,
                                                         uint8_t *pl,
                                                         uint32_t pl_sz,
                                                         IPCUtil_Message *msg);

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsSetPreIntOTTAppInfo_Stub
 *
 *  Description : Refer ENGAPIDiagnosticsSetPreIntOTTAppInfo
 *
 *  Parameters  :
 *
 *  Returns     : STATUS - OK if successful,  Other STATUS value if an sending failed
 *****************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsSetPreIntOTTAppInfo_Stub(uint32_t msg_id,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIDiagnosticsCheckOTTBundleCompatibility_Stub
 *  Description : Refer ENGAPIDiagnosticsCheckOTTBundleCompatibility_Stub
 *
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIDiagnosticsCheckOTTBundleCompatibility_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */


#endif /* _DIAGNOSTICS_SERVER_H_ */

