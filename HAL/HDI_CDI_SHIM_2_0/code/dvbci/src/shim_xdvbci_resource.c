/*****************************************************************************
*  Copyright (c) 2007  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  DVB-CI implementation
*  File Name           :  xdvbci_resource.c
*  Author              :  Babu Shanmugam
*  Copyright (c) 2007  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  DVB-CI implementation
*  File Name           :  xdvbci_resource.c
*  Author              :  Babu Shanmugam
*  Originated          :  26, Dec, 2007
*
*  Description         :  Function used in the resource layer are defined
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*
ULive00686932:CLONE of 667364: [Old Smit CAm with CI+] STB crashes while accessing CAM Info-v1.33
ULive00686936:NEWCO>SHIM is making CAM route/unroute calls, while start/stop descrambling... -v1.33
ULive00279358:[HumaxHD_M.6.2 Driver] Macroblocks are Seen while Switching between CAM Enabled Service to Home Network Services
CQ=> ULive00694022 : DEMUX_ATTACH_SOURCE fails because of improper length of the source device v1.37
CQ=> ULive00764378:AV does not get decoded for 3rd party services--v1.49
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=>ULive00758287 - Removal of warnings from SHIM2.0 - v1.66 
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.73
CQ=>ULive00860600-AV is not seen for Third Party Scrambled Service after inserting the CAM card-v1.77
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00877694 -Non Irdeto CAM are not displaying MMI messaged v1.83
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00859707- SHIM configuration for number of tuner and IP front ends v1.90
CQ=>ULive01103343 - Klocworks Warnings to be removed v2.23
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01267049 - Klocworks Warning Removal - v2.73
*/

#ifndef CDI_IOCTL_DEFINITIONS
#define CDI_IOCTL_DEFINITIONS "ioctl_magic.h"
#endif

#ifndef CDI_DVBCI_ID
#define CDI_DVBCI_ID (1)
#endif

/*********************/
/*      INCLUDES     */
/*********************/
#include <signal.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <stdbool.h>

#include "type.h"
#include "hditype.h"
#include "hdicicam.h"
#include "ucos.h"
#include "xdvbci.h"
#include "dvbcicontroller.h"
#include "shim_xdvbci_common.h"
#include "shim_xdvbci_resource.h"

#include "shim_debug.h"
#include "shim_proc_hndlr.h"
#include "xtvtypes.h"
#include "hdiipstr.h"
#include "shim_fe_inc.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


 #ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(CI_SHIM)
XDEBUG_DEFINE_FILE("shim_xdvbci_resource.c", CI_SHIM)
static const char *shim_ver = "CI_SHIM 2.0";
SHIM_XDebugLog(ci,CI_SHIM)
#endif


#define DVBCI_MALLOC malloc

/*********************/
/*      DEFINES      */
/*********************/
#define SLOT_LIST_FIND_LAST_MEMBER(result)                          \
    do {                                                            \
        XDVBCI_SLOT_DATA_LIST *temp = gResourceLayer.slotListHead;  \
        while(temp->next != NULL){                                  \
            temp = temp->next;                                      \
        }                                                           \
        result = temp;                                              \
    }while(0);

#define SLOT_LIST_FIND_MEMBER(result, member, value)                \
    do {                                                            \
        XDVBCI_SLOT_DATA_LIST *temp = gResourceLayer.slotListHead;  \
        while((temp != NULL)) {                                     \
            if((temp->slotData).slot_##member  == value) {          \
                result = temp;                                      \
                break;                                              \
            }                                                       \
            temp = temp->next;                                      \
        }                                                           \
    }while(0);

#define SESSION_LIST_FIND_LAST_MEMBER(result, head, type)           \
    do {                                                            \
        type##SESSION_DATA *temp = head;                            \
        while(temp->next != NULL){                                  \
            temp = temp->next;                                      \
        }                                                           \
        result = temp;                                              \
    }while(0);

#define SESSION_LIST_FIND_MEMBER(result, member, value, head, type) \
    do {                                                            \
        type##SESSION_DATA *temp = head;                            \
        while((temp != NULL)) {                                     \
            if(temp->member##_handle  == value) {                   \
                result = temp;                                      \
                break;                                              \
            }                                                       \
            temp = temp->next;                                      \
        }                                                           \
    }while(0);

#define CODE_RESOURCE_ID_TO_BYTES(resourceID, ptr)                  \
    do {                                                            \
        *ptr = (resourceID >> 24) & 0xFF;                           \
        *(ptr+1) = (resourceID >> 16) & 0xFF;                       \
        *(ptr+2) = (resourceID >> 8) & 0xFF;                        \
        *(ptr+3) = (resourceID & 0xFF);                             \
    }while(0);

#define CODE_APDU_TAG_TO_SEND(apduData, tag)                        \
    do {                                                            \
        *apduData = ((tag & 0xFF0000) >> 16);                       \
        *(apduData+1) = ((tag & 0x00FF00) >> 8);                    \
        *(apduData+2) = (tag & 0x0000FF);                           \
    }while(0);


/**********************/
/*  GLOBAL VARIABLES  */
/**********************/
static XDVBCI_RESOURCE_INST     gResourceLayer;
static XDVBCI_HOST_CTRL_DATA    ghostCtrlData;


/**********************/
/*  GLOBAL FUNCTIONS  */
/**********************/
static void xResource_task(void *data);
CI_STATUS   xdvbciResourceActionCallback(XDVBCIEvent eventData);
CI_STATUS   xdvbci_setupDVBCIController(int deviceNo);
void        ActionCloseSlotData(uint32_t slotNumber, int32_t slotHandle);
CI_STATUS   ActionNewSlotData(uint32_t slotNumber, int32_t slotHandle);
void        ActionCloseAllSessions(XDVBCI_SESSION_LIST *sessionListHead);
void        ActionCloseSessionData(int32_t sessionHndle,
                              int32_t slotHandle,
                              XDVBCI_SESSION_LIST *sessionListHead);
CI_STATUS   ActionNewSessionData(int32_t sessionHndle,
                                int32_t slotHandle,
                                XDVBCI_SESSION_LIST *sessionListHead);
CI_STATUS   xdvbciFramePMT_APDU(XDVBCI_SLOT_DATA_LIST *slotDataList,
                               uint8_t ca_cmd_id);
void        ActionPrintSlotContents(XDVBCI_SLOT_DATA_LIST *slotDataList);
void        ActionPrintSessionContents(XDVBCI_SESSION_DATA *sessionData);
void        ActionCloseMMISessionData(int32_t sessionHndle, int32_t slotHandle);
CI_STATUS   ActionNewMMISessionData(int32_t sessionHndle,
                                  int32_t slotHandle);
uint8_t     xcheckIFPidMatches(uint16_t pid, XDVBCI_SLOT_DATA_LIST *slotDataList);
void        xRespIntervalCallback(int data);
CI_STATUS   xdvbciActionDataReceived(XDVBCIEvent eventData);
CI_STATUS   xdvbci_CheckIfDescriptorsMatchIDS(USHORT *pid,
                                UBYTE number_of_pids,
                                USHORT slot_id);
uint8_t     xcheckIFCA_IDMatches(uint16_t ca_id,
                                 XDVBCI_SLOT_DATA_LIST *slotDataList);
int         xdvbciResource_ProcInit(void);
void xResource_proc_read(char *b,unsigned int buffer_size, char *arglist);
/****************************************************************************/
/*  FUNCTION    :   HDICiInit()                                             */
/*  DESCRIPTION :   Initialise the DVBCI stack                              */
/*                                                                          */
/*  INPUTS      :   None                                                    */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                       */
/*                      NOT_OK                                              */
/*                      FEATURE_NOT_SUPPORTED                               */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDICiInit(void) {
#ifndef PLATFORM_STBS_FLIP
    CI_STATUS   ciStatus = CI_STATUS_NOT_OK;
    int32_t     retval = 0;
    DeviceName  deviceName;
    int32_t     slotHandle = 0;
    HDI_STATUS  hdiStatus = NOT_OK;
    uint8_t     uLoop = 0;
    uint8_t     OSErr = 0;
    uint8_t     numTuners = SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS;
    DEVICE_NO   *tunerArray = NULL;
    int32_t     iter;

    if (SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS > 0 )
    {
        tunerArray = (DEVICE_NO*) DVBCI_MALLOC (sizeof(DEVICE_NO) * SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS);        
    }

    if (tunerArray == NULL)
    {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "tunerArray allocation failed OR Tuner not supported- total tuner FEs:%d \n", SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;        
    }
        
    for (iter=0; iter<numTuners; iter++)
    {
        tunerArray[iter] = iter;
    }

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "\n");
    /*Assign defualt values*/
    gResourceLayer.CASupported          = FALSE;
    gResourceLayer.dvbciControllerFD    = 0;
    gResourceLayer.dvbciFeatures        = 0;
    gResourceLayer.MMISupported         = FALSE;
    gResourceLayer.numberSlots          = 0;
    gResourceLayer.numSourceConnections = 0;
    gResourceLayer.opMode               = CAM_DISABLED;
    gResourceLayer.rsrceSem             = NULL;
    gResourceLayer.slotListHead         = NULL;

    /*setup the dvbcicontroller device*/
    ciStatus = xdvbci_setupDVBCIController(0);
    if (ciStatus != CI_STATUS_OK) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_setupDVBCIController return NOT_OK\n");
        //return NOT_OK;
    }

    /*Initialise the library*/
    retval = xdvbci_initialise(XDVBCI_LIB_TASK_PRIORITY);
    if (retval != 0) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_initialise returned -1, errno = %d\n", errno);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
		free(tunerArray);
        return NOT_OK;
    }

    gResourceLayer.rsrceSem = OSSemCreate(1);
    if (gResourceLayer.rsrceSem == NULL) {
        /*semaphore not created*/
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "RESOURCE module Semaphore creation FAILED!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
		free(tunerArray);
        return NOT_OK;
    }

    /*open all the slots*/
    uLoop = 0;
    do {
        char device[NDS_MAX_DEV_LENGTH];

        sprintf(device, "%s%d", "dvbcicontroller", 0); 
        /*device name should be including the null character as per CDI spec--fix:no need to add extra character to device name length since its not a CDI device,
        its a 3rd party dvbci library,this was done to fix NO AV on CAM service issue,Due to invalid device name length xdvbci_open() seems to be  failing and hence descrambling is not done properly and leads to no AV for CAM service */
        deviceName.length = strlen(device);
        deviceName.name	  = device;

        /*We will open the slot number 0 by default*/
        xdvbci_open(deviceName, uLoop, &slotHandle);

        ActionNewSlotData(uLoop, slotHandle);
        uLoop++;
    } while (uLoop < gResourceLayer.numberSlots);

    /*Most probable there will be only one slot,
     *so this loop will run only once
     */
    uLoop = 0;
    while (uLoop < gResourceLayer.numberSlots) {
        hdiStatus = CORECiSlotCapabilites(uLoop, numTuners, tunerArray);
        if (hdiStatus != OK) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiSlotCapabilites returned NOT_OK");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
			free(tunerArray);
            return NOT_OK;
        }
        uLoop++;
    }

    xdvbciResource_ProcInit();
    
    OSErr = OSAddTask (xResource_task,
                       XDVBCI_TASK_PRIORITY,
                       NULL,
                       0);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_task creation FAILED!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
		free(tunerArray);
        return NOT_OK;
    }

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
    return OK;
#else
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* PLATFORM_STBS_FLIP */

}/* end HDICiInit */


/****************************************************************************/
/*  FUNCTION    :   HDICiSetOperatingMode()                                 */
/*  DESCRIPTION :   Set the current operating mode of the CAM               */
/*                                                                          */
/*  INPUTS      :   CI_OPERATING_MODE mode - mode of operation              */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                       */
/*                      NOT_OK                                              */
/*                      PARAMETER_ERROR                                     */
/*                      FEATURE_NOT_SUPPORTED                               */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDICiSetOperatingMode(CI_OPERATING_MODE mode) {
#ifndef PLATFORM_STBS_FLIP
    uint8_t                OSErr = 0;
    XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;
    HDI_STATUS             status = NOT_OK;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "mode = %d\n", mode);
    /*Check whether the parameter passed VALID*/
    if ((mode != CAM_ENABLED) &&
            (mode != CAM_DISABLED)) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid mode passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");        
        return NOT_OK;
    }

    gResourceLayer.opMode = mode;
    OSSemPost(gResourceLayer.rsrceSem);

    /*when cam mode is disabled we should not do anything*/
    if (mode == CAM_DISABLED) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Nothing to be done when mode is CAM_DISABLED\n");
        gResourceLayer.CASupported  = FALSE;
        gResourceLayer.MMISupported = FALSE;
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
        return OK;
    }else {    
        SLOT_LIST_FIND_MEMBER(slotDataList, number, 0);
		if(slotDataList == NULL)
		{
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "SLOT_LIST_FIND_MEMBER returned no slot 'slotDataList' is NULL");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR");
            return PARAMETER_ERROR;		
		}
        if((slotDataList->slotData.list_appli.nb_appli != 0) &&
           (!gResourceLayer.MMISupported)){
            status = CORECiMmiListAppli(&(slotDataList->slotData.list_appli),
                            slotDataList->slotData.slot_number);
            if (status != OK) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiMmiListAppli returned NOT_OK\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
                return CI_STATUS_NOT_OK;
            }
            else
             {
                 CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"CORECiMmiListAppli returned successfully");
                 gResourceLayer.MMISupported = TRUE;
             }
            
        }
       else
        {
            CI_RSRCE(ALL_FEATURES,SHIM_LOG_ERROR," CORECiMmiListAppli not called : slotDataList->slotData.list_appli.nb_appli %d gResourceLayer.MMISupported %d", slotDataList->slotData.list_appli.nb_appli, gResourceLayer.MMISupported);
        }

        if((slotDataList->slotData.numCaSystemIDs != 0) &&
           (!gResourceLayer.CASupported)){
            status = CORECiCaRegister();
            if (status != OK) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiCaRegister returned NOT_OK\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
                return CI_STATUS_NOT_OK;
            } 
            else
             {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"CORECiCaRegister returned successfully");
             }
            status = CORECiCaListCaSystemId(slotDataList->slotData.listCaSystemID, 
                                            slotDataList->slotData.numCaSystemIDs);
            if (status != OK) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiCaListCaSystemId returned NOT_OK\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
                return CI_STATUS_NOT_OK;
            }
            else
             {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"CORECiCaListCaSystemId returned successfully");
                gResourceLayer.CASupported = TRUE;
             }
            
        }
      else
        {
            CI_RSRCE(ALL_FEATURES,SHIM_LOG_ERROR,"CORECiCaRegister and CORECiCaListCaSystemId not called : slotDataList->slotData.numCaSystemIDs %d  gResourceLayer.CASupported %d", slotDataList->slotData.numCaSystemIDs, gResourceLayer.CASupported);
        }

    }

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK\n");
    return OK;
#else
    CI_RSRCE(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* PLATFORM_STBS_FLIP */

}/* end HDICiSetOperatingMode */


/****************************************************************************/
/*  FUNCTION    :   HDICiRouteSlot()                                        */
/*  DESCRIPTION :   Attach the specified tuner device to the slot           */
/*                                                                          */
/*  INPUTS      :   DEVICE_NO deviceNo - device number of the tuner         */
/*                  USHORT slot_id  - ID to which the tuner data is routed  */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                       */
/*                      NOT_OK                                              */
/*                      PARAMETER_ERROR                                     */
/*                      FEATURE_NOT_SUPPORTED                               */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDICiRouteSlot( DEVICE_NO deviceNo, USHORT slot_id) {
#ifndef PLATFORM_STBS_FLIP
    uint8_t             OSErr = 0;
    int                 retval = 0;
    DeviceName          dvbciCtrlName;
    char                devicePath[NDS_MAX_DEV_LENGTH];
    DeviceName          srcDevice;
    int32_t             slotHndle = 0;
    XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "device no = %ld, slot %d\n", 
        deviceNo, slot_id);
    /*Check for valid slot ID*/
    if (slot_id >= gResourceLayer.numberSlots) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    /*Check for valid deviceNo*/
    if (deviceNo >= gResourceLayer.numSourceConnections) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid deviceNo passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    /*if CAM_DISABLED, this function shouldn't be called*/
    if (gResourceLayer.opMode == CAM_DISABLED) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Nothing to be done when mode is CAM_DISABLED\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
        return OK;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

#ifndef SHIM_USBCAM_DEVICE_SUPPORT
    /*Attach the controller to the tuner*/
    sprintf(devicePath, "%s%u", TUNER_DEVICE_NAME, (uint8_t)deviceNo);
    srcDevice.name 	= devicePath;
    srcDevice.length = strlen(devicePath);
     CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"IOCTL: DVBCICONTROLLER_ATTACH_SOURCE device_num =  %d, device_name = %s", deviceNo, srcDevice.name);

    retval = DVBCI_IOCTL(gResourceLayer.dvbciControllerFD,
                   DVBCICONTROLLER_ATTACH_SOURCE, &srcDevice);
    if (retval == -1) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "DVBCICONTROLLER_ATTACH_SOURCE FAILED, errno = %d\n", errno);
        //return CI_STATUS_NOT_OK;
    }
#endif
    SLOT_LIST_FIND_MEMBER(slotDataList, number, slot_id);

	if(slotDataList == NULL)
	{
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "SLOT_LIST_FIND_MEMBER returned no slot 'slotDataList' is NULL");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR");
        OSSemPost(gResourceLayer.rsrceSem);		
        return PARAMETER_ERROR;		
	}
		
    slotHndle = slotDataList->slotData.slot_handle;

    /*Disable the bypass for this slot since the TS has to be routed thru this*/
    sprintf(devicePath, "%s%u", "dvbcicontroller", 0);
    dvbciCtrlName.name   = devicePath;
    dvbciCtrlName.length = strlen(devicePath);
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Calling xdvbci_bypass_controller() XDVBCI_BYPASS_OFF");
    xdvbci_bypass_controller(dvbciCtrlName, XDVBCI_BYPASS_OFF);

    OSSemPost(gResourceLayer.rsrceSem);

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
    return OK;
#else
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* PLATFORM_STBS_FLIP */

}/* end HDICiRouteSlot */


/****************************************************************************/
/*  FUNCTION    :   HDICiUnRouteSlot()                                      */
/*  DESCRIPTION :   Detach the specified tuner device to the slot           */
/*                                                                          */
/*  INPUTS      :   USHORT slot_id  - ID to which the tuner data is routed  */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                       */
/*                      NOT_OK                                              */
/*                      PARAMETER_ERROR                                     */
/*                      FEATURE_NOT_SUPPORTED                               */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDICiUnRouteSlot(USHORT slot_id) {
#ifndef PLATFORM_STBS_FLIP
    char            devicePath[NDS_MAX_DEV_LENGTH];
    DeviceName      dvbciCtrlName;
    int32_t         slotHndle = 0;
    uint8_t         OSErr = 0;
    XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "HDICiUnRouteSlot is called, slot id = %d\n", slot_id);
    
    /*Check for valid slot ID*/
    if (slot_id >= gResourceLayer.numberSlots) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    /*if CAM_DISABLED, this function shouldn't be called*/
    if (gResourceLayer.opMode == CAM_DISABLED) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Nothing to be done when mode is CAM_DISABLED\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
        return OK;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    /*Now attach the TS channel to the tuner device
     *The ts channel should be connected to the tuner
     *to which it was connected to earlier before routing
     */
    SLOT_LIST_FIND_MEMBER(slotDataList, number, slot_id);
	if(slotDataList == NULL)
	{
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "SLOT_LIST_FIND_MEMBER returned no slot 'slotDataList' is NULL");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR");
        OSSemPost(gResourceLayer.rsrceSem);		
        return PARAMETER_ERROR;		
	}
    slotHndle = slotDataList->slotData.slot_handle;

    /*Enable the bypass for this slot since the TS is connected to the tuner*/
    sprintf(devicePath, "%s%u", "dvbcicontroller", 0);
    dvbciCtrlName.name 	= devicePath;
    dvbciCtrlName.length = strlen(devicePath);
    xdvbci_bypass_controller(dvbciCtrlName, XDVBCI_BYPASS_ON);

    OSSemPost(gResourceLayer.rsrceSem);

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
    return OK;
#else
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* PLATFORM_STBS_FLIP */

}/* end HDICiUnRouteSlot */


/****************************************************************************/
/*  FUNCTION    :   HDICiNotifyCamPmt()                                     */
/*  DESCRIPTION :   Notify the drivers of the availability of a new pmt     */
/*                                                                          */
/*  INPUTS      :   USHORT slot_id - to which the commanding have to be done*/
/*                  USHORT pmt_length - length of the pointer pmt           */
/*                  UBYTE *pmt - contains the pmt data                      */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                       */
/*                      NOT_OK                                              */
/*                      PARAMETER_ERROR                                     */
/*                      FEATURE_NOT_SUPPORTED                               */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDICiNotifyCamPmt(UBYTE *pmt, USHORT pmt_length, USHORT slot_id) {
#ifndef PLATFORM_STBS_FLIP
    uint8_t OSErr = 0;
    XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "slot id = %d, pmt_length = %d\n", 
        slot_id, pmt_length);
    
    /*Check for valid slot ID*/
    if (slot_id >= gResourceLayer.numberSlots) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    /*check if the pmt, and the pmt_lenght are valid*/
    if (!pmt || !pmt_length) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "pmt and Pmt_length parameters are NULL\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    /*if CAM_DISABLED, this function shouldn't be called*/
    if (gResourceLayer.opMode == CAM_DISABLED) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Nothing to be done when mode is CAM_DISABLED\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
        return OK;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    /*Updat the pmt in the ca data structure, it will be used in the startdescramble()*/
    SLOT_LIST_FIND_MEMBER(slotDataList, number, slot_id);

	if(slotDataList == NULL)
	{
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "SLOT_LIST_FIND_MEMBER returned no slot 'slotDataList' is NULL");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR");
        OSSemPost(gResourceLayer.rsrceSem);		
        return PARAMETER_ERROR;		
	}
	
    if (slotDataList->slotData.pmtData != NULL) {
        /*This can happen when this function is called
         *before calling the stop_descramble
         */
        free(slotDataList->slotData.pmtData);
    }

    /*We should not believe on using the pointer, since it may be
     *overwritten. Hence mallocing. This will be free in StopDescramble()
     */
    slotDataList->slotData.pmtData = (uint8_t *)DVBCI_MALLOC(pmt_length);
    memcpy(slotDataList->slotData.pmtData, pmt, pmt_length);
    //slotDataList->slotData.pmtData = pmt;
    slotDataList->slotData.pmt_length = pmt_length;

    OSSemPost(gResourceLayer.rsrceSem);

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");    
    return OK;
#else
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* PLATFORM_STBS_FLIP */

}/* end HDICiNotifyCamPmt */


/****************************************************************************/
/*  FUNCTION    :   HDICiStartDescramble()                                  */
/*  DESCRIPTION :   Enable the CAM descrambling                             */
/*                                                                          */
/*  INPUTS      :   USHORT slot_id - to which the commanding have to be done*/
/*                  USHORT number_of_pids - length of the pointer pid       */
/*                  UBYTE *pid - pointer to the list of PIDs                */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                       */
/*                      NOT_OK                                              */
/*                      PARAMETER_ERROR                                     */
/*                      FEATURE_NOT_SUPPORTED                               */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDICiStartDescramble(USHORT *pid,
                                UBYTE number_of_pids,
                                USHORT slot_id) {
#ifndef PLATFORM_STBS_FLIP
    uint8_t OSErr = 0, uLoop = 0;
    XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;
    CI_STATUS status = CI_STATUS_NOT_OK;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "slot id = %d, num pids = %d\n", 
        slot_id, number_of_pids);
    
    /*Check for valid slot ID*/
    if (slot_id >= gResourceLayer.numberSlots) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    if (!pid || !number_of_pids) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "pid and number_of_pids parameters are NULL\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    /*if CAM_DISABLED, this function shouldn't be called*/
    if (gResourceLayer.opMode == CAM_DISABLED) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Nothing to be done when mode is CAM_DISABLED\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
        return OK;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    /*find the slotDataList for the slot_id*/
    SLOT_LIST_FIND_MEMBER(slotDataList, number, slot_id);
	if(slotDataList == NULL)
	{
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "SLOT_LIST_FIND_MEMBER returned no slot 'slotDataList' is NULL");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR");
        OSSemPost(gResourceLayer.rsrceSem);		
        return PARAMETER_ERROR;		
	}
    /*check whether the pmt and pmt_length are valid*/
    if (!slotDataList->slotData.pmtData || !slotDataList->slotData.pmt_length) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "pmt and Pmt_length parameters are NULL\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    /*We will store the PIDS, the corresponding free will be in
     *stop_descramble()
     */
    if (slotDataList->slotData.PIDS != NULL) {
        /*This can happen when this function is called
         *before calling the stop_descramble
         */
        free(slotDataList->slotData.PIDS);
    }

    slotDataList->slotData.PIDS = (uint16_t *)DVBCI_MALLOC(sizeof(uint16_t)*number_of_pids);
    while (uLoop < number_of_pids) {
        slotDataList->slotData.PIDS[uLoop] = pid[uLoop];
        uLoop++;
    }
    slotDataList->slotData.number_of_pids = number_of_pids;
    OSSemPost(gResourceLayer.rsrceSem);
    
    status = xdvbci_CheckIfDescriptorsMatchIDS(pid,number_of_pids,slot_id);
    if(status == CI_STATUS_NOT_OK){
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_CheckIfDescriptorsMatchIDS returned NOT_OK\n");
        DeviceName dvbciCtrlName;
        char       devicePath[NDS_MAX_DEV_LENGTH];
        
        sprintf(devicePath, "%s%u", "dvbcicontroller", 0);
        dvbciCtrlName.name  = devicePath;
        dvbciCtrlName.length = strlen(devicePath);
        xdvbci_bypass_controller(dvbciCtrlName,XDVBCI_BYPASS_ON);

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return OK;
    }
        

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    /*Start the descrambling for the PIDs sent*/
    xdvbciFramePMT_APDU(slotDataList, CA_CMD_ID_OK_DESCRAMBLE);
    /*{
        int i = 0;
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"***********\n\n");
        for(i = 0; i< slotDataList->slotData.pmt_length; i++){
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"0X%02x, ", slotDataList->slotData.pmtData[i]);
        }
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"***********\n\n");
    }*/
    OSSemPost(gResourceLayer.rsrceSem);

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
    return OK;
#else
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* PLATFORM_STBS_FLIP */

}/* end HDICiStartDescramble */


/****************************************************************************/
/*  FUNCTION    :   HDICiStopDescramble()                                   */
/*  DESCRIPTION :   Disable the CAM descrambling                            */
/*                                                                          */
/*  INPUTS      :   USHORT slot_id - to which the commanding have to be done*/
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                       */
/*                      NOT_OK                                              */
/*                      PARAMETER_ERROR                                     */
/*                      FEATURE_NOT_SUPPORTED                               */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDICiStopDescramble(USHORT slot_id) {
#ifndef PLATFORM_STBS_FLIP
    uint8_t OSErr = 0;
    XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;
    
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "slot id = %d\n", 
        slot_id);
    
    /*Check for valid slot ID*/
    if (slot_id >= gResourceLayer.numberSlots) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    /*if CAM_DISABLED, this function shouldn't be called*/
    if (gResourceLayer.opMode == CAM_DISABLED) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Nothing to be done when mode is CAM_DISABLED\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
        return OK;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    /*find the slotDataList for the slot_id*/
    SLOT_LIST_FIND_MEMBER(slotDataList, number, slot_id);
	if(slotDataList == NULL)
	{
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "SLOT_LIST_FIND_MEMBER returned no slot 'slotDataList' is NULL");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR");
        OSSemPost(gResourceLayer.rsrceSem);		
        return PARAMETER_ERROR;		
	}
    /*check whether the pmt and pmt_length are valid*/
    if (!slotDataList->slotData.pmtData || !slotDataList->slotData.pmt_length) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "pmt and Pmt_length parameters are NULL\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    if (!slotDataList->slotData.PIDS || !slotDataList->slotData.number_of_pids) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "pid and number_of_pids parameters are NULL\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    /*Stop descrambling the PIDs which are started by the start_descramble()*/
    xdvbciFramePMT_APDU(slotDataList, CA_CMD_ID_NOT_SELECTED);

    /*free the data structures which are malloc'ed*/
    free(slotDataList->slotData.pmtData);
    free(slotDataList->slotData.PIDS);

    slotDataList->slotData.number_of_pids   = 0;
    slotDataList->slotData.pmt_length       = 0;
    slotDataList->slotData.pmtData          = NULL;
    slotDataList->slotData.PIDS             = NULL;

    OSSemPost(gResourceLayer.rsrceSem);

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
    return OK;
#else
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* PLATFORM_STBS_FLIP */
}/* end HDICiStopDescramble */


/****************************************************************************/
/*  FUNCTION    :   HDICiHcRelease()                                        */
/*  DESCRIPTION :   Notifies the drivers that the middleware needs control  */
/*                                                                          */
/*  INPUTS      :   USHORT slot_id - to which the commanding have to be done*/
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                       */
/*                      NOT_OK                                              */
/*                      PARAMETER_ERROR                                     */
/*                      FEATURE_NOT_SUPPORTED                               */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDICiHcRelease(USHORT slot_id) {
#ifndef PLATFORM_STBS_FLIP
    uint8_t     OSErr = 0;
    uint8_t     apduData[4];
    int         retval = 0;
    HDI_STATUS  status = NOT_OK;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "HDICiHcRelease is called, slot id = %d\n", 
        slot_id);
    
    /*Check for valid slot ID*/
    if (slot_id >= gResourceLayer.numberSlots) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    /*When CORE has called this function there must be
     *sessions created to this slot_id, else return NOT_OK
     */
    if (ghostCtrlData.slot_number != slot_id) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Host control has no session in this slot!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    if (ghostCtrlData.slot_handle == 0) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "The session is not yet created!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    /*Frame the apdu for the ask_release tag*/
    CODE_APDU_TAG_TO_SEND(&apduData[0], Task_release);
    apduData[3] = 0x00;
    /*send the apdu*/
    retval = xdvbci_apdu_send(ghostCtrlData.slot_handle,
                              ghostCtrlData.session_handle,
                              4, apduData);
    if (retval != 0) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send FAILED!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    status = CORECiHcClear(ghostCtrlData.tuneReference, slot_id);
    if (status != 0) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiHcClear FAILED!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    OSSemPost(gResourceLayer.rsrceSem);

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
    return OK;
#else
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* PLATFORM_STBS_FLIP */

}/* end HDICiHcRelease */


/****************************************************************************/
/*  FUNCTION    :   HDICiNotifyMmiClosed()                                  */
/*  DESCRIPTION :   Notifies the drivers to cancel the MMI session          */
/*                                                                          */
/*  INPUTS      :   USHORT slot_id - to which the commanding have to be done*/
/*                  UBYTE mmi_id - the MMI session ID                       */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                       */
/*                      NOT_OK                                              */
/*                      PARAMETER_ERROR                                     */
/*                      FEATURE_NOT_SUPPORTED                               */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDICiNotifyMmiClosed(UBYTE mmi_id, USHORT slot_id) {
#ifndef PLATFORM_STBS_FLIP
    XDVBCI_MMI_SESSION_DATA *mmiSessionData = NULL;
    XDVBCI_SLOT_DATA_LIST   *slotDataList = NULL;
    uint8_t                 apduData[5];
    uint8_t                 OSErr = 0;
    int                     retval = 0;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "mmi id = %d, slot id = %d\n", 
        mmi_id, slot_id);
    
    /*Check for valid slot ID*/
    if (slot_id >= gResourceLayer.numberSlots) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    SLOT_LIST_FIND_MEMBER(slotDataList, number, slot_id);

    if (slotDataList == NULL) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    /*get the list with mmi_id passed*/
    SESSION_LIST_FIND_MEMBER(mmiSessionData, mmiId, mmi_id,
                             slotDataList->slotData.mmiSessionListHead,
                             XDVBCI_MMI_);

    if (mmiSessionData == NULL) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid mmi_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR\n");
        return PARAMETER_ERROR;
    }

    /*Frame the apdu with the close mmi tag*/
    CODE_APDU_TAG_TO_SEND(&apduData[0], Tclose_mmi);

    /*We know the length would be 1 becuase we are closing
     *the session immediately
     */
    code_length_field(1, &apduData[3]);

    apduData[4] = CLOSE_MMI_CMD_ID_IMMEDIATE;

    /*send the apdu*/
    retval = xdvbci_apdu_send(mmiSessionData->slot_handle,
                              mmiSessionData->session_handle,
                              5, apduData);
    if (retval != 0) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send FAILED!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    /*close the session with the mmi_id*/
    ActionCloseMMISessionData(mmiSessionData->session_handle,
                              mmiSessionData->slot_handle);
    OSSemPost(gResourceLayer.rsrceSem);

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "Successfully closed the MMI session, returning OK\n");
    return OK;
#else
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* PLATFORM_STBS_FLIP */

}/* end HDICiNotifyMmiClosed */


/****************************************************************************/
/*  FUNCTION    :   HDICiNotifySelect()                                     */
/*  DESCRIPTION :   Notify the CAM of the menu entry ID selected by the user*/
/*                                                                          */
/*  INPUTS      :   USHORT slot_id - to which the commanding have to be done*/
/*                  UBYTE appli_id - the application ID                     */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                       */
/*                      NOT_OK                                              */
/*                      PARAMETER_ERROR                                     */
/*                      FEATURE_NOT_SUPPORTED                               */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDICiNotifySelect(ULONG appli_id, USHORT slot_id) {
#ifndef PLATFORM_STBS_FLIP
    XDVBCI_SLOT_DATA_LIST   *slotDataList = NULL;
    uint8_t                 apduData[4];
    uint8_t                 OSErr = 0;
    int                     retval = 0;
    uint8_t                 uLoop = 0;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "appli_id = %ld, slot id = %d\n", 
        appli_id, slot_id);
    
    /*Check for valid slot ID*/
    if (slot_id >= gResourceLayer.numberSlots) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    SLOT_LIST_FIND_MEMBER(slotDataList, number, slot_id);


    if (slotDataList == NULL) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    if(!slotDataList->slotData.AppInfoSessionListHead){
		OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Enter menu tag cannot sent when a app info session doesnt exist\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    /*Find whether the appli_id passed is valid*/
    while (uLoop < slotDataList->slotData.list_appli.nb_appli) {
        if (slotDataList->slotData.list_appli.appli[uLoop]->appli_id == appli_id)
            break;
        uLoop++;
    }

    if (uLoop >=2) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid appli_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    /*When this function called, we need to inform the CAM applications
     *to create a session to the MMI resource to create the menus
     *THe tag to be sent is Tenter_menu tag, appli_id becomes useless?
     */

    CODE_APDU_TAG_TO_SEND(&apduData[0], Tenter_menu);
    apduData[3] = 0;
    /*send the apdu*/
    retval = xdvbci_apdu_send(slotDataList->slotData.slot_handle,
                              slotDataList->slotData.AppInfoSessionListHead->session_handle,
                              4, apduData);
    if (retval != 0) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send FAILED!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    OSSemPost(gResourceLayer.rsrceSem);

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning OK!!\n");
    return OK;
#else
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* PLATFORM_STBS_FLIP */

}/* end HDICiNotifySelect */


/****************************************************************************/
/*  FUNCTION    :   HDICiNotifyUserResponse()                               */
/*  DESCRIPTION :   Notify the CAM of the option selected by the user       */
/*                                                                          */
/*  INPUTS      :   USHORT slot_id - to which the commanding have to be done*/
/*                  UBYTE mmi_id - the MMI session ID                       */
/*                  CI_MMI_TYPE mmi_type - Type of display                  */
/*                  CI_MMI_RESPONSE *response - pointer to the response data*/
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                      OK - Success.                                       */
/*                      NOT_OK                                              */
/*                      PARAMETER_ERROR                                     */
/*                      FEATURE_NOT_SUPPORTED                               */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDICiNotifyUserResponse(UBYTE mmi_id,
                                   CI_MMI_TYPE mmi_type,
                                   CI_MMI_RESPONSE *response,
                                   USHORT slot_id) {
#ifndef PLATFORM_STBS_FLIP
    XDVBCI_MMI_SESSION_DATA *mmiSessionData = NULL;
    XDVBCI_SLOT_DATA_LIST   *slotDataList = NULL;
    uint8_t                 OSErr = 0;
    int                     retval = 0;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "HDICiNotifyUserResponse is called, mmi_id = %d, slot id = %d\n", 
        mmi_id, slot_id);
    
    /*Check for valid slot ID*/
    if (slot_id >= gResourceLayer.numberSlots) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
        return NOT_OK;
    }

    SLOT_LIST_FIND_MEMBER(slotDataList, number, slot_id);

    if (slotDataList == NULL) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    /*get the list with mmi_id passed*/
    SESSION_LIST_FIND_MEMBER(mmiSessionData, mmiId, mmi_id,
                             slotDataList->slotData.mmiSessionListHead,
                             XDVBCI_MMI_);

    if (mmiSessionData == NULL) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid mmi_id passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR!!\n");
        return PARAMETER_ERROR;
    }

    switch (mmi_type) {
    case CI_MMI_ENQUIRY: {
        /*We have to send the answ tag to the CAM*/
        uint8_t answ_id = 0;
        
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "mmi type is CI_MMI_ENQUIRY\n");
        if (response->answ_enq.answ == 0) {
            uint8_t apduData[5];

            answ_id = ANSW_ID_CANCEL;

            CODE_APDU_TAG_TO_SEND(&apduData[0], Tansw);

            code_length_field(1, &apduData[3]);

            apduData[4] = answ_id;

            retval = xdvbci_apdu_send(mmiSessionData->slot_handle,
                                      mmiSessionData->session_handle,
                                      5, apduData);
            if (retval != 0) {
                OSSemPost(gResourceLayer.rsrceSem);
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send FAILED!!\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
                return NOT_OK;
            }

        } else {
            int respLen = response->answ_enq.response.len;
            /*3 - tag, 3 - max length, 1 - answID*/
            uint8_t apduData[respLen + 1 + 3 + 3];
            int lenLengthField = 0;

            response->answ_enq.response.text[respLen] = '\0';
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "valid answ : response len = %d, resp txt = %s\n",
                respLen, response->answ_enq.response.text);
            
            answ_id = ANSW_ID_ANSWER;

            CODE_APDU_TAG_TO_SEND(&apduData[0], Tansw);

            lenLengthField = code_length_field((respLen + 1), &apduData[3]);
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "lengthField = %d\n", lenLengthField);

            apduData[3 + lenLengthField] = answ_id;

            memcpy((void *)&apduData[4 + lenLengthField],
                   response->answ_enq.response.text, respLen);

            retval = xdvbci_apdu_send(mmiSessionData->slot_handle,
                                      mmiSessionData->session_handle,
                                      (respLen + 1 + lenLengthField + 3), apduData);
            if (retval != 0) {
                OSSemPost(gResourceLayer.rsrceSem);
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send FAILED!!\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
                return NOT_OK;
            }
        }
        break;
    }/*end case CI_MMI_ENQUIRY:*/
    case CI_MMI_LIST:
    case CI_MMI_MENU: {
        /*For both of them we need to send the Tmenu_answ tag only*/
        uint8_t apduData[5];

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "mmi type is CI_MMI_ LIST/MENU\n");

        CODE_APDU_TAG_TO_SEND(&apduData[0], Tmenu_answ);

        code_length_field(1, &apduData[3]);

        apduData[4] = (uint8_t)response->choice;
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "choice number is = %d\n", response->choice);

        retval = xdvbci_apdu_send(mmiSessionData->slot_handle,
                                  mmiSessionData->session_handle,
                                  5, apduData);
        if (retval != 0) {
            OSSemPost(gResourceLayer.rsrceSem);
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send FAILED!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning NOT_OK!!\n");
            return NOT_OK;
        }
        break;
    }
    case CI_MMI_REMOVE: {
        /*Dont know what to do, need to verify*/
        break;
    }
    }

    OSSemPost(gResourceLayer.rsrceSem);
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "End of the function HDICiNotifyUserResponse, returning OK\n");
    return OK;
#else
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* PLATFORM_STBS_FLIP */

}/* end HDICiNotifyUserResponse */



/************************* PRIVATE FUNCTIONS ********************************/
#ifndef PLATFORM_STBS_FLIP

void ActionPrintSlotContents(XDVBCI_SLOT_DATA_LIST *slotDataList) {
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "AppInfoSessionListHead = %p\n",
                         slotDataList->slotData.AppInfoSessionListHead);
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "caSessionListHead = %p\n",
                         slotDataList->slotData.caSessionListHead);
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "dtSessionListHead = %p\n",
                         slotDataList->slotData.dtSessionListHead);
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "mmiSessionListHead = %p\n",
                         slotDataList->slotData.mmiSessionListHead);
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "RsrceManSessionListHead = %p\n",
                         slotDataList->slotData.RsrceManSessionListHead);

}

void ActionPrintSessionContents(XDVBCI_SESSION_DATA *sessionData) {
    XDVBCI_SESSION_DATA *temp = sessionData;
    while (temp != NULL) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "sessionData->next = %p\n", temp->next);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "sessionData->prev = %p\n", temp->prev);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "sessionData->session_handle = %d\n", temp->session_handle);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "sessionData->slot_handle = %d\n", temp->slot_handle);

        temp = temp->next;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "\n ********************** \n");
    }
}

void ActionCloseSlotData(uint32_t slotNumber, int32_t slotHandle) {
    XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;
    XDVBCI_SLOT_DATA_LIST *nextMem, *prevMem;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "slotNumber = %d, slohandle = %d\n",
        slotNumber, slotHandle);
    
    SLOT_LIST_FIND_MEMBER(slotDataList, handle, slotHandle);
    if (slotDataList == NULL) {

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slotHandle passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning \n");
        return;
    }
    prevMem = slotDataList->prev;
    nextMem = slotDataList->next;

    if (prevMem) {
        prevMem->next = nextMem;
    } else {
        /*it means this is the slot list head*/
        gResourceLayer.slotListHead = nextMem;
    }

    if (nextMem)
        nextMem->prev = prevMem;

    free(slotDataList);

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "Successfully returing\n");
}


CI_STATUS ActionNewSlotData(uint32_t slotNumber, int32_t slotHandle) {
    uint8_t OSErr = 0;
    XDVBCI_SLOT_DATA_LIST *lastMember = NULL;
    XDVBCI_SLOT_DATA_LIST *newMember  = NULL;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "slotNumber = %d, slohandle = %d\n",
        slotNumber, slotHandle);

    /*Check whether the slot list head is initialised*/
    if (gResourceLayer.slotListHead == NULL) {
        /*not initialised, init it now!*/
        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);

        gResourceLayer.slotListHead =
            (XDVBCI_SLOT_DATA_LIST *)DVBCI_MALLOC(sizeof(XDVBCI_SLOT_DATA_LIST));
        if (gResourceLayer.slotListHead == NULL) {
            OSSemPost(gResourceLayer.rsrceSem);
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Malloc for list head FAILED\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returing NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        memset((void *)gResourceLayer.slotListHead, 0, (sizeof(XDVBCI_SLOT_DATA_LIST)));
        gResourceLayer.slotListHead->prev = NULL;
        gResourceLayer.slotListHead->next = NULL;
        gResourceLayer.slotListHead->slotData.slot_handle = slotHandle;
        gResourceLayer.slotListHead->slotData.slot_number = slotNumber;

        xdvbci_subscribe_events(slotHandle, XDVBCI_EVENT_MODULE_INSERTED |
                                XDVBCI_EVENT_MODULE_REMOVED  |
                                XDVBCI_EVENT_SESSION_REQUESTED |
                                XDVBCI_EVENT_SESSION_CLOSED    |
                                XDVBCI_EVENT_APDU_RECEIVED);
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "This is the first slot, initialised\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returing OK\n");
        return CI_STATUS_OK;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);

    SLOT_LIST_FIND_LAST_MEMBER(lastMember);

    newMember = (XDVBCI_SLOT_DATA_LIST *)DVBCI_MALLOC(sizeof(XDVBCI_SLOT_DATA_LIST));
    if (newMember == NULL) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Malloc for a new member FAILED\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returing NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    memset((void *)newMember, 0, (sizeof(XDVBCI_SLOT_DATA_LIST)));

    lastMember->next                = newMember;
    newMember->prev                 = lastMember;
    newMember->next                 = NULL;
    newMember->slotData.slot_handle = slotHandle;
    newMember->slotData.slot_number = slotNumber;
    newMember->slotData.PIDS        = NULL;
    newMember->slotData.pmtData     = NULL;
    newMember->slotData.pmt_length  = 0;
    newMember->slotData.number_of_pids = 0;

    xdvbci_subscribe_events(slotHandle, XDVBCI_EVENT_MODULE_INSERTED |
                            XDVBCI_EVENT_MODULE_REMOVED  |
                            XDVBCI_EVENT_SESSION_REQUESTED |
                            XDVBCI_EVENT_SESSION_CLOSED    |
                            XDVBCI_EVENT_APDU_RECEIVED);
    OSSemPost(gResourceLayer.rsrceSem);

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "Everything went fine, returning OK\n");
    return CI_STATUS_OK;

}


void ActionCloseAllSessions(XDVBCI_SESSION_LIST *sessionListHead) {
    XDVBCI_SESSION_LIST tempMem = *sessionListHead;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "sessionListHead = %p\n",
        sessionListHead);

    while (tempMem != NULL) {
        ActionCloseSessionData(tempMem->session_handle,
                               tempMem->slot_handle,
                               sessionListHead);
        tempMem = tempMem->next;
    }

    /*All the other members in the linked list would have been closed by now*/
    /*freeing the header*/

    free(*sessionListHead);

    *sessionListHead = NULL;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "Everything went fine, returning\n");
    return;
}


void ActionCloseSessionData(int32_t sessionHndle,
                            int32_t slotHandle,
                            XDVBCI_SESSION_LIST *sessionListHeadptr) {
    XDVBCI_SESSION_LIST sessionData = NULL;
    XDVBCI_SESSION_LIST prevMem, nextMem;
    XDVBCI_SESSION_LIST sessionListHead = *sessionListHeadptr;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "sessionListHead = %p, sessionHandle = %d, slotHandle = %d\n",
        sessionListHeadptr, sessionHndle, slotHandle);

    SESSION_LIST_FIND_MEMBER(sessionData,
                             session,
                             sessionHndle,
                             sessionListHead,
                             XDVBCI_);

    if (sessionData == NULL)
        return;
    
    prevMem = sessionData->prev;
    nextMem = sessionData->next;

    if (prevMem)
        prevMem->next = nextMem;
    else {
        /*it means this is the session list head*/
        sessionListHead = *sessionListHeadptr = nextMem;
    }

    if (nextMem)
        nextMem->prev = prevMem;

    if ((sessionData == *sessionListHeadptr) &&
            (!sessionData->next))
        *sessionListHeadptr = NULL;

    free(sessionData);
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "Everything went fine, returning\n");    
}


CI_STATUS ActionNewSessionData(int32_t sessionHndle,
                               int32_t slotHandle,
                               XDVBCI_SESSION_LIST *sessionListHeadptr) {
    uint8_t OSErr = 0;
    XDVBCI_SESSION_LIST lastMember, newMember, sessionListHead;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "sessionListHead = %p, sessionHandle = %d, slotHandle = %d\n",
        sessionListHeadptr, sessionHndle, slotHandle);

    sessionListHead = *sessionListHeadptr;
    /*Check if the list head is initialised*/
    if (sessionListHead == NULL) {
        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);

        sessionListHead = (XDVBCI_SESSION_LIST)DVBCI_MALLOC(sizeof(XDVBCI_SESSION_DATA));
        if (sessionListHead == NULL) {
            OSSemPost(gResourceLayer.rsrceSem);
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Malloc for session list head FAILED\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returing NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        sessionListHead->prev   = NULL;
        sessionListHead->next   = NULL;
        sessionListHead->slot_handle    = slotHandle;
        sessionListHead->session_handle = sessionHndle;

        *sessionListHeadptr = sessionListHead;
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "This is the first session, initialised %p\n", sessionListHead);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returing OK\n");
        return CI_STATUS_OK;
    }

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);

    SESSION_LIST_FIND_LAST_MEMBER(lastMember, sessionListHead, XDVBCI_);

    newMember = (XDVBCI_SESSION_LIST)DVBCI_MALLOC(sizeof(XDVBCI_SESSION_DATA));
    if (newMember == NULL) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Malloc for session list head FAILED\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returing NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    lastMember->next = newMember;

    newMember->prev         = lastMember;
    newMember->next         = NULL;
    newMember->slot_handle  = slotHandle;
    newMember->session_handle = sessionHndle;

    OSSemPost(gResourceLayer.rsrceSem);

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "Had allocated a new session, return OK\n");
    return CI_STATUS_OK;
}


void ActionCloseMMISessionData(int32_t sessionHndle,
                               int32_t slotHandle) {
    XDVBCI_MMI_SESSION_DATA *sessionData = NULL;
    XDVBCI_MMI_SESSION_DATA *prevMem, *nextMem;
    XDVBCI_MMI_SESSION_DATA *sessionListHead;
    XDVBCI_SLOT_DATA_LIST   *slotDataList = NULL;
    HDI_STATUS              status = NOT_OK;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "sessionHandle = %d, slotHandle = %d\n",
        sessionHndle, slotHandle);

    SLOT_LIST_FIND_MEMBER(slotDataList, handle, slotHandle);
    if (slotDataList == NULL) {

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slotHandle passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning \n");
        return;
    }
    sessionListHead = slotDataList->slotData.mmiSessionListHead;

    SESSION_LIST_FIND_MEMBER(sessionData,
                             session,
                             sessionHndle,
                             sessionListHead,
                             XDVBCI_MMI_);
    if(!sessionData){
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Session handle was not found in the list \
            , must have been freed already\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "\n");
        return;
    }

    prevMem = sessionData->prev;
    nextMem = sessionData->next;

    if (prevMem)
        prevMem->next = nextMem;
    else {
        /*it means this is the session list head*/
        slotDataList->slotData.mmiSessionListHead = nextMem;
    }

    if (nextMem)
        nextMem->prev = prevMem;

    status = CORECiMmiClose(sessionData->mmiId_handle, slotDataList->slotData.slot_number);
    if (status != OK) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiMmiClose FAILED\n");
        //return;
    }

    free(sessionData);
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning successfully\n");
}


CI_STATUS ActionNewMMISessionData(int32_t sessionHndle,
                                  int32_t slotHandle)

{
    uint8_t OSErr = 0;
    XDVBCI_MMI_SESSION_DATA *lastMember, *newMember;
    XDVBCI_MMI_SESSION_DATA *sessionListHead;
    XDVBCI_SLOT_DATA_LIST   *slotDataList = NULL;
    HDI_STATUS              status = NOT_OK;

    SLOT_LIST_FIND_MEMBER(slotDataList, handle, slotHandle);
    if (slotDataList == NULL) {

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slotHandle passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR \n");
        return PARAMETER_ERROR;
    }
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "sessionHandle = %d, slotHandle = %d\n",
        sessionHndle, slotHandle);

    sessionListHead = slotDataList->slotData.mmiSessionListHead;
    /*Check if the list head is initialised*/
    if (sessionListHead == NULL) {
        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);

        sessionListHead = (XDVBCI_MMI_SESSION_DATA *)DVBCI_MALLOC(sizeof(XDVBCI_MMI_SESSION_DATA));
        if (sessionListHead == NULL) {
            OSSemPost(gResourceLayer.rsrceSem);
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Malloc for session list head FAILED\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        sessionListHead->prev   = NULL;
        sessionListHead->next   = NULL;
        sessionListHead->slot_handle    = slotHandle;
        sessionListHead->session_handle = sessionHndle;
        sessionListHead->mmiId_handle   = slotDataList->slotData.mmiIDCounter;
        OSSemPost(gResourceLayer.rsrceSem);

        status = CORECiMmiOpen(slotDataList->slotData.mmiIDCounter,
                               slotDataList->slotData.slot_number);
        if (status != OK) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiMmiOpen FAILED\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);

        slotDataList->slotData.mmiIDCounter++;

        slotDataList->slotData.mmiSessionListHead = sessionListHead;
        OSSemPost(gResourceLayer.rsrceSem);
        
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "This is the first session, initialised\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
        return CI_STATUS_OK;
    }


    SESSION_LIST_FIND_LAST_MEMBER(lastMember, sessionListHead, XDVBCI_MMI_);

    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    newMember = (XDVBCI_MMI_SESSION_DATA *)DVBCI_MALLOC(sizeof(XDVBCI_MMI_SESSION_DATA));
    if (newMember == NULL) {
        OSSemPost(gResourceLayer.rsrceSem);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Malloc for session list head FAILED\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    lastMember->next = newMember;

    newMember->prev         = lastMember;
    newMember->next         = NULL;
    newMember->slot_handle  = slotHandle;
    newMember->session_handle = sessionHndle;
    newMember->mmiId_handle = slotDataList->slotData.mmiIDCounter;
    OSSemPost(gResourceLayer.rsrceSem);

    status = CORECiMmiOpen(slotDataList->slotData.mmiIDCounter,
                           slotDataList->slotData.slot_number);
    if (status != OK) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiMmiOpen FAILED\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    slotDataList->slotData.mmiIDCounter++;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Had allocated a new session\n");
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
    return CI_STATUS_OK;
}


CI_STATUS xdvbci_setupDVBCIController(int deviceNo) {
    char        deviceName[NDS_MAX_DEV_LENGTH];
    int         retval = 0;
    uint32_t    capsExVersions = 0;
    DVBCIControllerCapsEx   capsEX;
    DVBCIControllerCapsV0   capsV0;
    DVBCIControllerCapsV1   capsV1;
    ConnectionName          connName;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "deviceNo = %d", deviceNo);

    if (gResourceLayer.dvbciControllerFD > 0) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "DVBCI controller already opened\n");
        DVBCI_CLOSE(gResourceLayer.dvbciControllerFD);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    sprintf(deviceName, "%s%u", DVBCI_CONTROLLER_PATH, deviceNo);
    gResourceLayer.dvbciControllerFD = DVBCI_OPEN(deviceName, O_RDWR);
    if (gResourceLayer.dvbciControllerFD <= 0) {
        /*DVBCI open failed*/
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "DVBCI controller open FAILED, errno = %d\n", errno);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    retval = DVBCI_IOCTL(gResourceLayer.dvbciControllerFD,
                   DVBCICONTROLLER_GET_CAPS_EX_VERSIONS, &capsExVersions);
    if (retval == -1) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "DVBCI_GET_CAPS_EX_VERSIONS FAILED, errno = %d\n", errno);
        //close(gResourceLayer.dvbciControllerFD);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    if(capsExVersions & DVBCICONTROLLER_CAP_V0)
    {

        capsEX.capability       = (void *)&capsV0;
        capsEX.capabilitySize   = sizeof(DVBCIControllerCapsV0);
        capsEX.version          = DVBCICONTROLLER_CAP_V0;
        retval = DVBCI_IOCTL(gResourceLayer.dvbciControllerFD,
                       DVBCICONTROLLER_GET_CAPS_EX, &capsEX);
        if (retval == -1) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "DVBCICONTROLLER_GET_CAPS_EX FAILED, errno = %d\n", errno);
            //close(gResourceLayer.dvbciControllerFD);
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }
    }
    else if(capsExVersions & DVBCICONTROLLER_CAP_V1)
    {

        capsEX.capability       = (void *)&capsV1;
        capsEX.capabilitySize   = sizeof(DVBCIControllerCapsV1);
        capsEX.version          = DVBCICONTROLLER_CAP_V1;
        retval = DVBCI_IOCTL(gResourceLayer.dvbciControllerFD,
                       DVBCICONTROLLER_GET_CAPS_EX, &capsEX);
        if (retval == -1) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "DVBCICONTROLLER_GET_CAPS_EX FAILED, errno = %d\n", errno);
            //close(gResourceLayer.dvbciControllerFD);
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }
    }
    else
    {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "DVBCICONTROLLER_CAP_V0/V1 is not Supported\n");
        //close(gResourceLayer.dvbciControllerFD);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    if(capsExVersions & DVBCICONTROLLER_CAP_V0)
    {
        if (capsV0.numSourceConnections == 0) {
            /*the device cannot be attached at all*/
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "DVBCIcontroller numSourceConnections is ZERO, errno = %d\n", errno);
            //close(gResourceLayer.dvbciControllerFD);
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        gResourceLayer.dvbciFeatures = capsV0.features;
        gResourceLayer.numberSlots	 = capsV0.numSlots;
        gResourceLayer.numSourceConnections = capsV0.numSourceConnections;

        //close(gResourceLayer.dvbciControllerFD);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "number of slots = %d, numSrcConnections = %d, connName = %s\n",
                             capsV0.numSlots, capsV0.numSourceConnections, connName.device.name);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "Function completed SUCCESSFULLY\n");
    }
    else if(capsExVersions & DVBCICONTROLLER_CAP_V1)
    {
        if (capsV1.numSourceConnections == 0) {
            /*the device cannot be attached at all*/
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "DVBCIcontroller numSourceConnections is ZERO, errno = %d\n", errno);
            //close(gResourceLayer.dvbciControllerFD);
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        gResourceLayer.dvbciFeatures = capsV1.features;
        gResourceLayer.numberSlots	 = capsV1.numSlots;
        gResourceLayer.numSourceConnections = capsV1.numSourceConnections;

        //close(gResourceLayer.dvbciControllerFD);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "number of slots = %d, numSrcConnections = %d, connName = %s\n",
                             capsV1.numSlots, capsV1.numSourceConnections, connName.device.name);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "Function completed SUCCESSFULLY\n");

    }

    connName.connectionIndex    = 0;
    connName.device.name        = &deviceName[0];
    connName.device.length      = NDS_MAX_DEV_LENGTH;
    retval = DVBCI_IOCTL(gResourceLayer.dvbciControllerFD,
                   DVBCICONTROLLER_GET_SOURCE_CONNECTION_NAME, &connName);
    if (retval == -1) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "DVBCICONTROLLER_GET_SOURCE_CONNECTION_NAME FAILED, errno = %d\n", errno);
        //close(gResourceLayer.dvbciControllerFD);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    retval = DVBCI_IOCTL(gResourceLayer.dvbciControllerFD,
                   DVBCICONTROLLER_ATTACH_SOURCE, &(connName.device));
    if (retval == -1) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "DVBCICONTROLLER_ATTACH_SOURCE FAILED, errno = %d\n", errno);
        //close(gResourceLayer.dvbciControllerFD);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }
#endif
    return CI_STATUS_OK;
}


uint8_t xcheckIFPidMatches(uint16_t pid, XDVBCI_SLOT_DATA_LIST *slotDataList) {
    uint8_t uLoop = 0;

    while (uLoop < slotDataList->slotData.number_of_pids) {
        /*CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "PID. %d 0x%d\n", uLoop + 1, 
            slotDataList->slotData.PIDS[uLoop]);*/
        if (pid == slotDataList->slotData.PIDS[uLoop]) {
            /*equivalent of TRUE*/
            return 1;
        }
        uLoop++;
    }

    /*FALSE*/
    return 0;
}

uint8_t xcheckIFCA_IDMatches(uint16_t ca_id, XDVBCI_SLOT_DATA_LIST *slotDataList) {
    uint8_t uLoop = 0;

    while (uLoop < slotDataList->slotData.numCaSystemIDs) {
        /*CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "ID. %d 0x%04x\n", uLoop + 1, 
            slotDataList->slotData.listCaSystemID[uLoop]);*/
        if ((ca_id & 0xff00) == (slotDataList->slotData.listCaSystemID[uLoop] & 0xff00)) {
            /*equivalent of TRUE*/
            return 1;
        }
        uLoop++;
    }

    /*FALSE*/
    return 0;
}


void xRespIntervalCallback(int data) {
    /*This code needs to be extended for multiple slots
     *We have to give a proper private data to be passed
     *with this function, this data should be the
     *slot handle, from which we can fetch
     *correct slot data list. Now we can assume it for the
     *slot 0
     */

    XDVBCI_SLOT_DATA_LIST   *slotDataList = NULL;
    uint8_t                 apduData[11];
    unsigned long           utc_time = 0;
    int16_t                 local_offset = 0;
    uint8_t                 apduLength = 0;
    int                     retval = 0;
    XDVBCI_SESSION_DATA     *dTSession = NULL;
    HDI_STATUS              status = NOT_OK;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "Timer callback for the date and time request\n");
    
    SLOT_LIST_FIND_MEMBER(slotDataList, number, 0);
    if (slotDataList == NULL) {

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slotHandle passed!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning \n");
        return;
    }
    if (!slotDataList) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "SLOT DATA LIST is NULL!!\n");
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning\n");
        return;
    }

    if ((slotDataList->slotData.responseInterval != 0) &&
            (slotDataList->slotData.dtSessionListHead)) {
        /*This means we have to send the dataTime tag
         *for every responseInterval seconds.
         */
        signal(SIGALRM, xRespIntervalCallback);
        alarm(slotDataList->slotData.responseInterval);
        if(gResourceLayer.opMode == CAM_ENABLED){
            status = CORECiDtTimeRequest(&utc_time, &local_offset);
            if ((status != OK) || !(utc_time)) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiDtTimeRequest returned NOT_OK!!\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning\n");
                return;
            }
        }

        CODE_APDU_TAG_TO_SEND(&apduData[0], Tdate_time);

        /*The utc_time is actually 40 bits but core is giving 32 bits only*/
        apduData[4] = 0x0;

        apduData[5] = ((utc_time & 0xFF000000) >> 24 );
        apduData[6] = ((utc_time & 0x00FF0000) >> 16 );
        apduData[7] = ((utc_time & 0x0000FF00) >> 8 );
        apduData[8] = (utc_time & 0x000000FF);

        if (local_offset) {
            apduData[9]  = ((local_offset & 0xFF00) >> 8 );
            apduData[10] = (local_offset & 0x00FF);

            code_length_field(7, &apduData[3]);

            apduLength   = 11;
        } else {
            code_length_field(5, &apduData[3]);
            apduLength	 = 9;
        }

        /*Now we dont get the proper value from the data paramter,
        so find by the slot_number*/
        SESSION_LIST_FIND_MEMBER(dTSession, slot, slotDataList->slotData.slot_handle,
                                 slotDataList->slotData.dtSessionListHead, XDVBCI_);

        retval = xdvbci_apdu_send(slotDataList->slotData.slot_handle,
                                  dTSession->session_handle,
                                  apduLength, apduData);
        if (retval != 0) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send returned NOT_OK!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning\n");
            return;
        }
    }else {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "I guess, Date and time sessions are closed\n");
    }

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning\n");
}

CI_STATUS xdvbciActionDataReceived(XDVBCIEvent eventData) {
    int32_t     retval = 0;
    int32_t     length = 0, dataSize;
    uint8_t     data[eventData.APDU_data_length] , *tempdata;
    uint32_t    apduTagReceived = 0;
    uint8_t     OSErr = 0;
    XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;
    int act_txt_len=0;
    int length_feild_offset=0;/*to calculate the offset length for the received data*/
#ifdef PRINT_RECEIVED_CAM_DATA    
    int tmp_length;/*variable to print the received data from CAM*/
#endif
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "eventData.length = %d\n", 
        eventData.APDU_data_length);
    
    retval = xdvbci_apdu_receive(eventData.slot_handle,
                                 &(eventData.session_handle),
                                 (eventData.APDU_data_length), /* passing length value instead of address to avoid crash after inserting CAM, need to change function prototype*/
                                  data);
    length = eventData.APDU_data_length;
    if (!length ) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_receive gave length and data as NULL, \
                             length = %d, data = %p\n", length, data);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }
#ifdef PRINT_RECEIVED_CAM_DATA    
    /*printing the data received from CAM*/
    for(tmp_length=0;tmp_length<length,tmp_length++)
     {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"data[%d]=%d",tmp_length,data[tmp_length]);
     }
#endif /*PRINT_RECEIVED_CAM_DATA*/    
    tempdata = data;
    dataSize = length;

    apduTagReceived = (((*tempdata) << 16 ) |
                       ((*(tempdata + 1)) << 8) |
                       (*(tempdata + 2)) );
    tempdata += 3;
    dataSize -= 3;

    switch (apduTagReceived) {
    case Tapplication_info: {
        CI_MSG_INFO_APPLI_CHANGE    list_appli;
        int                         lengthValue = 0;
        HDI_STATUS                  status = NOT_OK;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received application_info object ----\n");
        lengthValue = length_field(tempdata, &length_feild_offset);
        tempdata += length_feild_offset;
        dataSize -= length_feild_offset;

        SLOT_LIST_FIND_MEMBER(slotDataList, handle, eventData.slot_handle);
        if (slotDataList == NULL) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slotHandle passed!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR \n");
            return PARAMETER_ERROR;
        }
        memset(&list_appli, 0, sizeof(CI_MSG_INFO_APPLI_CHANGE));

        list_appli.nb_appli = 1;

        list_appli.appli[0] =
            (CI_APPLI_INFO_PTR)DVBCI_MALLOC(sizeof(CI_APPLI_INFO));

        list_appli.appli[0]->application_type = *tempdata;
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Application type = %s\n",
                             (list_appli.appli[0]->application_type > 1)? "Electronic program Guid":"Conditional Access");
        ++tempdata;
        --(dataSize);
        list_appli.appli[0]->application_manufacturer
        = ((*tempdata << 8)|
           *(tempdata + 1));
        tempdata += 2;
        dataSize -= 2;
        list_appli.appli[0]->manufacturer_code
        = ((*tempdata << 8)|
           *(tempdata + 1));
        tempdata += 2;
        dataSize -= 2;
        list_appli.appli[0]->menu_string_length
        = *tempdata;
        ++tempdata;
        --(dataSize);

        list_appli.appli[0]->slot_id
        = slotDataList->slotData.slot_number;

        /*appli_id needs to be verified, will there be only one application?*/
        list_appli.appli[0]->appli_id
        = list_appli.appli[0]->application_type;

        if (list_appli.appli[0]->menu_string_length) {
            list_appli.appli[0]->menu_string =
                (BYTE *)DVBCI_MALLOC(list_appli.appli[0]->menu_string_length);
            memcpy(list_appli.appli[0]->menu_string,
                   tempdata, list_appli.appli[0]->menu_string_length);
        }

        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);

        slotDataList->slotData.list_appli = list_appli;

        OSSemPost(gResourceLayer.rsrceSem);

        if(gResourceLayer.opMode == CAM_ENABLED){
            status = CORECiMmiListAppli(&list_appli,
                                        slotDataList->slotData.slot_number);
            if (status != OK) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiMmiListAppli returned NOT_OK\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                return CI_STATUS_NOT_OK;
            }
            else
             {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"CORECiCaRegister returned successfully");
                gResourceLayer.MMISupported = TRUE;
             }
            
        }

        break;
    }/*end case Tapplication_info:*/
    case Tca_info: {
        int             lengthValue = 0;
        HDI_STATUS      status = NOT_OK;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received ca_info object ----\n");
        SLOT_LIST_FIND_MEMBER(slotDataList, handle, eventData.slot_handle);
        if (slotDataList == NULL) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slotHandle passed!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR \n");
            return PARAMETER_ERROR;
        }		
       lengthValue = length_field(tempdata, &length_feild_offset);
        tempdata += length_feild_offset;
        dataSize -= length_feild_offset;

        {
            /*Since this is a 16 bit value*/
            uint16_t listCaSystemID[lengthValue/2];
            int uLoop = 0, uLimit = (lengthValue/2) + slotDataList->slotData.numCaSystemIDs;

            OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);

	     uLoop = slotDataList->slotData.numCaSystemIDs;
            while (uLoop < uLimit) {
                listCaSystemID[uLoop - slotDataList->slotData.numCaSystemIDs] = (*tempdata << 8) |
                                        (*(tempdata + 1));
                slotDataList->slotData.listCaSystemID[uLoop] = listCaSystemID[uLoop - slotDataList->slotData.numCaSystemIDs];
		 CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Before sending CoreCICaListIDs - %d. ca_id = %d list_id[0] = %d", 
		  	uLoop, listCaSystemID[uLoop - slotDataList->slotData.numCaSystemIDs], listCaSystemID[0]);
                uLoop++;
	         slotDataList->slotData.numCaSystemIDs++;               
                tempdata += 2;
            }           

            OSSemPost(gResourceLayer.rsrceSem);            
            if(gResourceLayer.opMode == CAM_ENABLED){
                 if(gResourceLayer.CASupported)
                    {
			            status=CORECiCaUnregister();
                        if(status!=OK)
                         {
                           CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR,"CORECiCaUnregister failed with retval=%d",status);
                           gResourceLayer.CASupported=FALSE;
                         }
		            }
                status = CORECiCaRegister();
                if (status != OK) {
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiCaRegister returned NOT_OK\n");
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                    return CI_STATUS_NOT_OK;
                }
                else
                {
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"CORECiCaRegister returned successfully");
                }
               status = CORECiCaListCaSystemId(slotDataList->slotData.listCaSystemID,slotDataList->slotData.numCaSystemIDs);
                if (status != OK) {
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiCaListCaSystemId returned NOT_OK\n");
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                    return CI_STATUS_NOT_OK;
                }
                else
                {
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"CORECiCaListCaSystemId returned successfully");
                    gResourceLayer.CASupported = TRUE;
                }
                
            }
        }

        break;
    }/*end case Tca_info:*/
    case Tca_pmt_reply: {
        int             lengthValue = 0;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received ca_info object ----\n");
        lengthValue = length_field(tempdata, &length_feild_offset);
        tempdata += length_feild_offset;
        dataSize -= length_feild_offset;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "CA program number = %d\n", *tempdata);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "CA enable flag = %d\n", *(tempdata + 3));
        if (*(tempdata + 3)) {
            char enable_flag[50];
            tempdata = tempdata + 3;

            switch (*tempdata & 0x3F) {
            case CA_DESCRAMBLE_POSSIBLE:
                sprintf(enable_flag, "%s", "CA DESCRAMBLE POSSIBLE");
                break;
            case CA_DESCRAMBLE_POSSIBLE_IF_PURCHASE:
                sprintf(enable_flag, "%s", "CA DESCRAMBLE POSSIBLE IF PURCHASE");
                break;
            case CA_DESCRAMBLE_POSSIBLE_IF_TECHNICAL:
                sprintf(enable_flag, "%s", "CA DESCRAMBLE POSSIBLE IF TECHNICAL");
                break;
            case CA_DESCRAMBLE_NOT_POSSIBLE_NO_ENTITLEMENT:
                sprintf(enable_flag, "%s", "CA DESCRAMBLE NOT POSSIBLE NO ENTITLEMENT");
                break;
            case CA_DESCRAMBLE_NOT_POSSIBLE_TECHNICAL:
                sprintf(enable_flag, "%s", "CA DESCRAMBLE NOT POSSIBLE TECHNICAL");
                break;
            }
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "CA message = %s\n", enable_flag);
        }
        break;
    }
    case Tprofile_enq: {
        /*This is a part of the resource manager*/
        /*We are supporting 6 resources
         *24 bytes - 4*6 resource ids;
         *1 - lengthfiled
         *3 - tag value
         */
        uint8_t apduData[28];

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received profile_enq object ----\n");
        CODE_APDU_TAG_TO_SEND(&apduData[0], Tprofile);

        code_length_field(24, &apduData[3]);

        CODE_RESOURCE_ID_TO_BYTES(RESOURCE_IDENTIFIER_RESOURCE_MANAGER, &apduData[4]);
        CODE_RESOURCE_ID_TO_BYTES(RESOURCE_IDENTIFIER_APP_INFO, &apduData[8]);
        CODE_RESOURCE_ID_TO_BYTES(RESOURCE_IDENTIFIER_CA_SUPPORT, &apduData[12]);
        CODE_RESOURCE_ID_TO_BYTES(RESOURCE_IDENTIFIER_HOST_CTRL, &apduData[16]);
        CODE_RESOURCE_ID_TO_BYTES(RESOURCE_IDENTIFIER_DATE_TIME, &apduData[20]);
        CODE_RESOURCE_ID_TO_BYTES(RESOURCE_IDENTIFIER_MMI, &apduData[24]);

        retval = xdvbci_apdu_send(eventData.slot_handle,
                                  eventData.session_handle,
                                  28, apduData);
        if (retval != 0) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send FAILED!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "finished replying Tprofile_enq\n");

        break;
    }/*end case Tprofile_enq:*/
    case Tprofile: {
        uint8_t apduData[4];

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received profile object ----\n");
        CODE_APDU_TAG_TO_SEND(&apduData[0], Tprofile_change);
        apduData[3] = 0x00;

        retval = xdvbci_apdu_send(eventData.slot_handle,
                                  eventData.session_handle,
                                  28, apduData);
        if (retval != 0) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send FAILED!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        break;
    }
    case Ttune: {
        int         lengthValue = 0;
        HDI_STATUS  status = NOT_OK;
        uint16_t    network_id;
        uint16_t    original_network_id;
        uint16_t    transport_stream_id;
        uint16_t    service_id;
        uint16_t    reference;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received tune object ----\n");
        if(gResourceLayer.opMode != CAM_ENABLED){
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Nothing to be done when mode is CAM_DISABLED\n");
            return OK;
        }

        lengthValue = length_field(tempdata, &length_feild_offset);
        if (lengthValue > 128) {
            /*It should not come here, because the data
             *field for this tag wont come here
             */
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Length value is wrong!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        tempdata +=length_feild_offset;
        dataSize -=length_feild_offset;

        network_id          = ((tempdata[0] << 8) | tempdata[1]);
        original_network_id = ((tempdata[2] << 8) | tempdata[3]);
        transport_stream_id = ((tempdata[4] << 8) | tempdata[5]);
        service_id          = ((tempdata[6] << 8) | tempdata[7]);
        ++ghostCtrlData.tuneReference;
        if (ghostCtrlData.tuneReference == 0)
            ghostCtrlData.tuneReference = 256;
        reference           = ghostCtrlData.tuneReference;
        status = CORECiHcTune(network_id,
                              original_network_id,
                              transport_stream_id,
                              service_id,
                              reference,
                              ghostCtrlData.slot_number);
        if (status != OK) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiHcTune returned NOT_OK!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        break;
    }/*end case Ttune:*/
    case Treplace: {
        int         lengthValue = 0;
        HDI_STATUS  status = NOT_OK;
        uint16_t    old_pid;
        uint16_t    new_pid;
        uint16_t    reference;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received replace object ----\n");
        if(gResourceLayer.opMode != CAM_ENABLED){
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Nothing to be done when mode is CAM_DISABLED\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
            return OK;
        }
        
        lengthValue = length_field(tempdata, &length_feild_offset);    
        if (lengthValue > 128) {
            /*It should not come here, because the data
             *field for this tag wont come here
             */
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Length value is wrong!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        tempdata +=length_feild_offset;
        dataSize -=length_feild_offset;

        /*Is not necessary that we have to store this refernce
         *but still we can do it. By doing so we are storing the
         *last replacement refernce
         */
        ghostCtrlData.replaceRef = reference = tempdata[0];
        old_pid     = ((tempdata[1] & 0x1F) << 8 | tempdata[2]);
        new_pid     = ((tempdata[3] & 0x1F) << 8 | tempdata[4]);

        status = CORECiHcReplace(old_pid, new_pid,
                                 reference, ghostCtrlData.slot_number);
        if (status != OK) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiHcReplace returned NOT_OK!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        break;
    }/*end case Treplace:*/
    case Tclear_replace: {
        uint16_t    reference;
        HDI_STATUS  status = NOT_OK;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received clear_replace object ----\n");
        if(gResourceLayer.opMode != CAM_ENABLED){
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Nothing to be done when mode is CAM_DISABLED\n");
            return OK;
        }
        
        /*we know that the length value would be '1',
         *so go to the next cell
         */
        tempdata++;
        dataSize--;

        reference = *tempdata;

        status = CORECiHcClear(reference, ghostCtrlData.slot_number);
        if (status != OK) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiHcClear returned NOT_OK!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        break;
    }/*case Tclear_replace:*/
    case Tdate_time_enq: {
        uint8_t         apduData[11];
        HDI_STATUS      status = NOT_OK;
        unsigned long   utc_time = 0;
        int16_t         local_offset = 0;
        uint8_t         apduLength = 0;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received date_time_enq object ----\n");
        
        /*Length field should be 1*/
        tempdata++;
        dataSize--;

        SLOT_LIST_FIND_MEMBER(slotDataList, handle, eventData.slot_handle);
        if (slotDataList == NULL) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slotHandle passed!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR \n");
            return PARAMETER_ERROR;
        }		
        if (!slotDataList->slotData.dtSessionListHead) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Requesting date and time without a session opend!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
        slotDataList->slotData.responseInterval = *tempdata;
        OSSemPost(gResourceLayer.rsrceSem);
        
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Response interval = %d\n", slotDataList->slotData.responseInterval);
        if (*tempdata != 0) {
            /*This means we have to send the dataTime tag
             *for every responseInterval seconds.
             */
            signal(SIGALRM, xRespIntervalCallback);
            alarm(*tempdata);
        }

        if(gResourceLayer.opMode == CAM_ENABLED){
            status = CORECiDtTimeRequest(&utc_time, &local_offset);
            if ((status != OK) || !(utc_time)) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiDtTimeRequest returned NOT_OK!!\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                return NOT_OK;
            }
        }

        CODE_APDU_TAG_TO_SEND(&apduData[0], Tdate_time);

        /*The utc_time is actually 40 bits but core is giving 32 bits only*/
        apduData[4] = 0x0;

        apduData[5] = ((utc_time & 0xFF000000) >> 24 );
        apduData[6] = ((utc_time & 0x00FF0000) >> 16 );
        apduData[7] = ((utc_time & 0x0000FF00) >> 8 );
        apduData[8] = (utc_time & 0x000000FF);

        if (local_offset) {
            apduData[9]  = ((local_offset & 0xFF00) >> 8 );
            apduData[10] = (local_offset & 0x00FF);
            code_length_field(7, &apduData[3]);

            apduLength   = 11;
        } else {
            code_length_field(5, &apduData[3]);
            apduLength  = 9;
        }

        retval = xdvbci_apdu_send(slotDataList->slotData.slot_handle,
                                  eventData.session_handle,
                                  apduLength, apduData);
        if (retval != 0) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send returned NOT_OK!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }
        break;
    }/*case Tdate_time_enq:*/
    case Tdisplay_control: {
        uint8_t dispCtrl = 0;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received display_control object ----\n");
        /*Length field should be 1*/
        tempdata++;
        dataSize--;

        dispCtrl = *tempdata;
        switch (dispCtrl) {
        case DISP_CTRL_CMD_SET_MMI_MODE: {
            uint8_t mmiMode = 0;
            uint8_t apduData[6];
            uint8_t apduDataLen = 0;

            mmiMode = *(tempdata + 1);

            CODE_APDU_TAG_TO_SEND(&apduData[0], Tdisplay_reply);

            if ((mmiMode != MMI_MODE_HIGH_LEVEL) &&
                    (mmiMode != MMI_MODE_LOW_LEVEL_FULL_SCREEN_GFX) &&
                    (mmiMode != MMI_MODE_LOW_LEVEL_OVERLAY_GFX)) {
                code_length_field(1, &apduData[3]);
                apduData[4] = DISP_REPLY_ID_UNKNOWN_MMI_MODE;
                apduDataLen = 5;
            } else {
                /*Right now we will accept whatever mode the CAM requests*/
                code_length_field(2, &apduData[3]);
                apduData[4] = DISP_REPLY_ID_MMI_MODE_ACK;
                apduData[5] = mmiMode;
                apduDataLen = 6;
            }

            retval = xdvbci_apdu_send(eventData.slot_handle,
                                      eventData.session_handle,
                                      apduDataLen, apduData);
            if (retval != 0) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send returned NOT_OK!!\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                return CI_STATUS_NOT_OK;
            }
            break;
        }
        case DISP_CTRL_CMD_GET_DISP_CHAR_LIST:
        case DISP_CTRL_CMD_GET_INPUT_CHAR_LIST: {
            /*We can assume that we are supporting
             *same char list or both input and display
             */
            uint8_t apduData[6];

            CODE_APDU_TAG_TO_SEND(&apduData[0], Tdisplay_reply);

            /*TODO : send the character code table*/
            break;
        }
        case DISP_CTRL_CMD_GET_OVERLAY_GFX:
        case DISP_CTRL_CMD_GET_FULL_SCREEN_GFX: {
            /*The properties of the overlay graphics and
             *the full screen graphics should be the same
             */
            uint8_t     apduData[16];
            uint8_t     aspectRatio = 0;
            uint16_t    dispMemSize = (720 * 576)/256;
            uint8_t     compBuffSize = (256 / 256); /*Need to verify*/
            uint8_t     objCacheByte = 0; /*This we can ignore, verify!*/
            uint8_t     numPixelDepth = 1; /*32 bpp*/
            uint8_t     displayDepth = 0x03; /*from ETS 300 743, 8 bit/entry*/
            uint8_t     pixelPerByte = 0; /*8-bit deep display*/
            uint8_t     regionOverhead = 0; /*Need to verify*/
            uint16_t    width = 720, height = 576;

            CODE_APDU_TAG_TO_SEND(&apduData[0], Tdisplay_reply);

            code_length_field(1, &apduData[3]);

            if (dispCtrl == DISP_CTRL_CMD_GET_FULL_SCREEN_GFX)
                apduData[4] = DISP_REPLY_ID_LIST_FULL_SCREEN_GFX;
            else
                apduData[4] = DISP_REPLY_ID_LIST_OVERLAY_GFX;

            apduData[5] = ((width & 0xFF00) >> 8);
            apduData[6] = (width & 0xFF); /*What shall we give for HD*/
            apduData[7] = ((height & 0xFF00) >> 8);
            apduData[8] = (height & 0xFF); /*The system should be PAL mostly*/
            apduData[9] = (((aspectRatio & 0x0f) << 4) |
                           (0x3 << 3) | (0x1)); /*We need to code the AR
             *after refering ISO/IEC 13818-2
             *0x3 means the graphics coords matches
             *video coords exactly
             */
            apduData[10] = dispMemSize >> 8;
            apduData[11] = (((dispMemSize & 0xFF) << 4) |
                            (compBuffSize & 0xF0));
            apduData[12] = (((compBuffSize & 0x0F) << 4 ) |
                            (objCacheByte & 0xF0));
            apduData[13] = (((objCacheByte & 0x0F) << 4 ) |
                            (numPixelDepth & 0x0F));
            apduData[14] = (((displayDepth & 0x7) << 5 ) |
                            ((pixelPerByte & 0x7) << 2 ));
            apduData[15] = regionOverhead;

            retval = xdvbci_apdu_send(eventData.slot_handle,
                                      eventData.session_handle,
                                      16, apduData);
            if (retval != 0) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send returned NOT_OK!!\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                return CI_STATUS_NOT_OK;
            }
            break;
        }
        }
        break;
    }/*end case Tdisplay_control:*/
    case Tenq: {
        HDI_STATUS              status = NOT_OK;
        XDVBCI_MMI_SESSION_DATA *mmiSession = NULL;
        CI_MMI_DATA             mmi_data;
        uint32_t                enqLen = 0;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received enq object ----\n");
        if(gResourceLayer.opMode != CAM_ENABLED){
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Nothing to be done when mode is CAM_DISABLED\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
            return OK;
        }

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "0x%2x, 0x%2x, 0x%2x, 0x%2x, 0x%02x, 0x%02x\n", data[0],
            data[1], data[2], data[3], data[4], data[5]);

        enqLen =length_field(tempdata, &length_feild_offset);
        if(!enqLen){
            /*Enq len should not be zero at all*/
            uint8_t apduData[5];

            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Enq length field is zero, lenght before decoding = %d\n", *tempdata);
            CODE_APDU_TAG_TO_SEND(apduData, Tclose_mmi);
            apduData[3] = 0x1;
            apduData[4] = CLOSE_MMI_CMD_ID_IMMEDIATE;
            xdvbci_apdu_send(eventData.slot_handle, 
                            eventData.session_handle, 
                            5,
                            apduData);
            ActionCloseMMISessionData(eventData.session_handle,
                    eventData.slot_handle);
            return CI_STATUS_NOT_OK;
        }
        
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " Data Len = %d, before decoding = %d\n", enqLen, *tempdata);
        
           tempdata+=length_feild_offset;
            dataSize-=length_feild_offset;
        mmi_data.enq.prompt.len = (*(tempdata - 1) - 2);
        
        SLOT_LIST_FIND_MEMBER(slotDataList, handle, eventData.slot_handle);
        if (slotDataList == NULL) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slotHandle passed!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR \n");
            return PARAMETER_ERROR;
        }		
        SESSION_LIST_FIND_MEMBER(mmiSession, session, eventData.session_handle,
                                 slotDataList->slotData.mmiSessionListHead,
                                 XDVBCI_MMI_);
        if(!mmiSession){
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Seems like, request to close the MMI session is sent, but we got this event!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        mmi_data.enq.blind      = (*tempdata & 0x1);
        tempdata++;
        dataSize--;

        mmi_data.enq.len_answ   = (*tempdata);
        tempdata++;
        dataSize--;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Enq prompt Len = %d\n", mmi_data.enq.prompt.len);
        
        memcpy(mmi_data.enq.prompt.text, tempdata, mmi_data.enq.prompt.len);
        mmi_data.enq.prompt.text[mmi_data.enq.prompt.len] = '\0';

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Enquiry text = %s\n", mmi_data.enq.prompt.text);

        status = CORECiMmiCmd(mmiSession->mmiId_handle,
                              CI_MMI_ENQUIRY,
                              &mmi_data,
                              slotDataList->slotData.slot_number);
        if (status != OK) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiMmiCmd returned NOT_OK!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }

        break;
    }/*end case Tenq:*/
    case Tmenu_more:
    case Tmenu_last:
    case Tlist_last:
    case Tlist_more: {
        uint32_t    apduDataLen = 0;
        uint8_t     numberChoices = 0;
        uint8_t     uLoop = 0;
        uint8_t     numTitles = 0;
        CI_MMI_DATA mmiData;
        HDI_STATUS  status = NOT_OK;
        CI_MMI_TYPE mmi_type = 0;
        XDVBCI_MMI_SESSION_DATA *mmiSession = NULL;
        uint32_t    txt_tag = 0;


        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " ---- Received menu or list object ----\n");
        if(gResourceLayer.opMode != CAM_ENABLED){
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Nothing to be done when mode is CAM_DISABLED\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return OK;
        }
        
        SLOT_LIST_FIND_MEMBER(slotDataList, handle, eventData.slot_handle);
        if (slotDataList == NULL) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slotHandle passed!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR \n");
            return PARAMETER_ERROR;
        }		
        SESSION_LIST_FIND_MEMBER(mmiSession, session, eventData.session_handle,
                                 slotDataList->slotData.mmiSessionListHead,
                                 XDVBCI_MMI_);
        if(!mmiSession){
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Seems like, request to close the MMI session is sent, but we got this event!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }
         
       apduDataLen = length_field(tempdata, &length_feild_offset);

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " Data Len = %d, before decoding = %d\n", apduDataLen, *tempdata);

        tempdata += length_feild_offset;
        dataSize -= length_feild_offset;

        numberChoices               = *tempdata;
        ++tempdata;
        --(dataSize);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "menu or list, number of choices = %d\n", numberChoices);
        while (uLoop < 3) {
            uint32_t    textLen = 0;
            char title[CAM_MMI_ROW_MAX_LENGTH];
            /*There will be three text tags for title, subtitle, bottom title
             *but core is not interested in this
             */
             txt_tag = (((*tempdata) << 16 ) |
                       ((*(tempdata + 1)) << 8) |
                       (*(tempdata + 2)) );
            if(txt_tag != Ttext_last){
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR,"Expected text tag, but got some other value, 0x%x\n", txt_tag);
                return CI_STATUS_NOT_OK;
            }

            /*skip the tag*/
            tempdata += 3;
            dataSize -= 3;

            textLen = length_field(tempdata, &length_feild_offset);
            if(textLen > CAM_MMI_ROW_MAX_LENGTH){
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR,"POSSIBLE_BUG: textLen = %d, data = 0x%x 0x%x 0x%x\n",
                     textLen, tempdata[0], tempdata[1], tempdata[2]);
            }

             tempdata += length_feild_offset;
             dataSize -= length_feild_offset;
            if (textLen < 128) {               
                memcpy(title, (tempdata ), textLen);
                title[textLen] = '\0';               
            } else if (textLen < 256) {                
                memcpy(title, (tempdata ), sizeof(title)- 1);
                title[sizeof(title)-1] = '\0';
            } else {                
                memcpy(title, (tempdata ), sizeof(title)-1);
                title[sizeof(title)-1] = '\0';
            }
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Text = %s\n", title);
            
            {
                 act_txt_len = (textLen >= CAM_MMI_ROW_MAX_LENGTH)?
                                    (CAM_MMI_ROW_MAX_LENGTH - 1):
                                    textLen;
                mmiData.menu_list.item[numTitles].len = act_txt_len;
                memcpy(mmiData.menu_list.item[numTitles].text,
                       tempdata, act_txt_len);
                mmiData.menu_list.item[numTitles].text[act_txt_len] = '\0';
                numTitles++;
            }
            
            tempdata += textLen;
            dataSize -= textLen;

            uLoop++;
        }
        mmiData.menu_list.nb_choice = (numberChoices == 0xFF)?0:numberChoices;

        /*----------- Now comes the choices -----------*/
        uLoop = 0;
        while ((uLoop < numberChoices) && (numberChoices != 0xFF)) {
            uint32_t    textLen = 0;
            char        title[CAM_MMI_ROW_MAX_LENGTH];
            txt_tag = (((*tempdata) << 16 ) |
                       ((*(tempdata + 1)) << 8) |
                       (*(tempdata + 2)) );
            if(txt_tag != Ttext_last){
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR,"Expected text tag, but got some other value, 0x%x\n", txt_tag);
                return CI_STATUS_NOT_OK;
            }

            tempdata += 3;
            dataSize -= 3;

            textLen = length_field(tempdata, &length_feild_offset);
            if(textLen > CAM_MMI_ROW_MAX_LENGTH){
                 CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR,"POSSIBLE_BUG: textLen = %d, data = 0x%x 0x%x 0x%x\n",
                     textLen, tempdata[0], tempdata[1], tempdata[2]);
            }
            tempdata += length_feild_offset;
            dataSize -= length_feild_offset;
            if (textLen < 128) {                
                memcpy(title, (tempdata ), textLen);
                title[textLen] = '\0';
            } else if (textLen < 256) {                
                memcpy(title, (tempdata ), sizeof(title)-1);
                title[sizeof(title)-1] = '\0';
            } else {               
                memcpy(title, (tempdata ), sizeof(title)-1);
                title[sizeof(title)-1] = '\0';
            }

            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Choice number %d = %s\n", uLoop+1, title);

            {
                 act_txt_len = (textLen >=CAM_MMI_ROW_MAX_LENGTH)?
                                    (CAM_MMI_ROW_MAX_LENGTH - 1):
                                    textLen;
                mmiData.menu_list.item[uLoop + numTitles].len = act_txt_len;
                memcpy(mmiData.menu_list.item[uLoop + numTitles].text,
                       tempdata, act_txt_len);
                mmiData.menu_list.item[uLoop + numTitles].text[act_txt_len] = '\0';
            }
            tempdata += textLen;
            dataSize -= textLen;

            uLoop++;
        }

        if ((apduTagReceived == Tmenu_last) ||
                (apduTagReceived == Tmenu_more))
            mmi_type = CI_MMI_MENU;

        if ((apduTagReceived == Tlist_last) ||
                (apduTagReceived == Tlist_more))
            mmi_type = CI_MMI_LIST;

        status = CORECiMmiCmd(mmiSession->mmiId_handle,
                              mmi_type,
                              &mmiData,
                              slotDataList->slotData.slot_number);
        if (status != OK) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiMmiCmd returned NOT_OK!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }
    }/*end case list and menu, more and last*/
    }/*end switch*/

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
    return CI_STATUS_OK;
}/*end xdvbciActionDataReceived*/


CI_STATUS xdvbciResourceActionCallback(XDVBCIEvent eventData) {
    CI_STATUS   ciStatus = CI_STATUS_NOT_OK;
    HDI_STATUS  hdiStatus = NOT_OK;
    uint8_t     OSErr = 0;

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "event.length = %d\n", eventData.APDU_data_length);

    if (OSErr != OS_NO_ERR) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
        return NOT_OK;
    }

    if (eventData.event == XDVBCI_EVENT_APDU_RECEIVED) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "got XDVBCI_EVENT_APDU_RECEIVED event\n");

        ciStatus = xdvbciActionDataReceived(eventData);
        if (ciStatus != CI_STATUS_OK) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbciActionDataReceived returned NOT_OK\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }
        
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
        return OK;
    }
    if (eventData.event == XDVBCI_EVENT_MODULE_INSERTED) {
        uint8_t slot_id = 0xff;
        XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "got XDVBCI_EVENT_MODULE_INSERTED event\n");

        /*How do we know the slot number ? */
        SLOT_LIST_FIND_MEMBER(slotDataList, handle, eventData.slot_handle);
        if (slotDataList == NULL) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slotHandle passed!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR \n");
            return PARAMETER_ERROR;
        }
		
        slot_id = slotDataList->slotData.slot_number;

        hdiStatus = CORECiInsertModule(slot_id);
        if (hdiStatus != OK) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiInsertModule returned NOT_OK\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }
        xdvbci_reset_command_interface(slotDataList->slotData.slot_handle);
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "end of XDVBCI_EVENT_MODULE_INSERTED event, returning OK\n");
        return OK;
    }/*end 	if(eventData.event == XDVBCI_EVENT_MODULE_INSERTED)*/
    if (eventData.event == XDVBCI_EVENT_MODULE_REMOVED) {
        XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;
        DeviceName          dvbciCtrlName;
        char                devicePath[NDS_MAX_DEV_LENGTH];

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "got XDVBCI_EVENT_MODULE_REMOVED event\n");
        SLOT_LIST_FIND_MEMBER(slotDataList, handle, eventData.slot_handle);
        if (slotDataList == NULL) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slotHandle passed!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR \n");
            return PARAMETER_ERROR;
        }
        /*Turn on the bypass, always*/
        sprintf(devicePath, "%s%u", "dvbcicontroller", 0);
        dvbciCtrlName.name   = devicePath;
        dvbciCtrlName.length = strlen(devicePath);
        xdvbci_bypass_controller(dvbciCtrlName,XDVBCI_BYPASS_ON);

        hdiStatus = CORECiCaUnregister();
        if (hdiStatus != OK) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiCaUnregister returned NOT_OK\n");
        }

        if (ghostCtrlData.tuneReference) {
            hdiStatus = CORECiHcClear(ghostCtrlData.tuneReference,
                                      ghostCtrlData.slot_number);
            if (hdiStatus != OK) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiHcClear returned NOT_OK\n");
            }
        }

        /*Notify to CORE about the extraction*/
        CORECiExtractModule(slotDataList->slotData.slot_number);

        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);

        memset((void *)&ghostCtrlData, 0, sizeof(XDVBCI_HOST_CTRL_DATA));

        /*we allocate this when we receive the Tapplication_info tag*/
        if (slotDataList->slotData.list_appli.appli[0]) {
            if (slotDataList->slotData.list_appli.appli[0]->menu_string) {
                free(slotDataList->slotData.list_appli.appli[0]->menu_string);
                slotDataList->slotData.list_appli.appli[0]->menu_string = NULL;
            }
            free(slotDataList->slotData.list_appli.appli[0]);
            slotDataList->slotData.list_appli.appli[0] = NULL;
        }

        ActionCloseAllSessions(&slotDataList->slotData.caSessionListHead);
        ActionCloseAllSessions(&slotDataList->slotData.AppInfoSessionListHead);
        ActionCloseAllSessions(&slotDataList->slotData.dtSessionListHead);
        ActionCloseAllSessions(&slotDataList->slotData.RsrceManSessionListHead);

        slotDataList->slotData.caSessionListHead = NULL;
        slotDataList->slotData.AppInfoSessionListHead = NULL;
        slotDataList->slotData.dtSessionListHead = NULL;
        slotDataList->slotData.RsrceManSessionListHead = NULL;

        /** Closing the MMI sessions **/
        XDVBCI_MMI_SESSION_DATA *tempMem = slotDataList->slotData.mmiSessionListHead;

        while (tempMem != NULL) {
            ActionCloseMMISessionData(tempMem->session_handle,
                                      tempMem->slot_handle);
            tempMem = tempMem->next;
        }

        /*freeing the header*/
        if (slotDataList->slotData.mmiSessionListHead) {
            free(slotDataList->slotData.mmiSessionListHead);
            slotDataList->slotData.mmiSessionListHead = NULL;
        }

        slotDataList->slotData.numCaSystemIDs       = 0;
        slotDataList->slotData.list_appli.nb_appli  = 0;
        OSSemPost(gResourceLayer.rsrceSem);

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
        return OK;
    }/*end  if(eventData.event == XDVBCI_EVENT_MODULE_REMOVED)*/
    if (eventData.event == XDVBCI_EVENT_SESSION_REQUESTED) {
        uint32_t    resourceID = 0;
        int         retval = 0;
        XDVBCI_SLOT_DATA_LIST   *slotDataList = NULL;
        XDVBCI_SESSION_LIST     sessionListHead;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "got XDVBCI_EVENT_SESSION_REQUESTED event\n");

        SLOT_LIST_FIND_MEMBER(slotDataList, handle, eventData.slot_handle);

        if (!slotDataList) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "session requested with wrong slot handle\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
            return NOT_OK;
        }

        resourceID = ((eventData.resource_id[0] << 24 ) |
                      (eventData.resource_id[1] << 16 ) |
                      (eventData.resource_id[2] << 8  ) |
                      eventData.resource_id[3]);

        if ((resourceID != RESOURCE_IDENTIFIER_RESOURCE_MANAGER) &&
                (resourceID != RESOURCE_IDENTIFIER_APP_INFO) &&
                (resourceID != RESOURCE_IDENTIFIER_CA_SUPPORT) &&
                (resourceID != RESOURCE_IDENTIFIER_HOST_CTRL) &&
                (resourceID != RESOURCE_IDENTIFIER_DATE_TIME) &&
                (resourceID != RESOURCE_IDENTIFIER_MMI)) {
            /*It had requested for a session which we dont support*/
            retval = xdvbci_session_accept(eventData.slot_handle,
                                           eventData.session_handle,
                                           XDVBCI_SESSION_DENY_NO_EXIST);
            if (retval != 0) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_session_accept returned NOT_OK\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                return NOT_OK;
            }

            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
            return OK;
        }

        /*Check whether there is a session for HC already, if so return BUSY*/
        if (resourceID == RESOURCE_IDENTIFIER_HOST_CTRL) {
            int decision = 0;

            if (ghostCtrlData.slot_handle != 0) {
                /*Means this resource is busy*/
                decision = XDVBCI_SESSION_DENY_BUSY;
            } else {
                OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
                ghostCtrlData.session_handle = eventData.session_handle;
                ghostCtrlData.slot_handle	 = eventData.slot_handle;
                ghostCtrlData.slot_number	 = slotDataList->slotData.slot_number;
                /*there is another reference which is a 8 bit int
                 *to avoid the clash between both the reference number
                 *the reference that we form form 255
                 */
                ghostCtrlData.tuneReference  = 255;
                OSSemPost(gResourceLayer.rsrceSem);

                decision = XDVBCI_SESSION_ACCEPT;
            }

            retval = xdvbci_session_accept(eventData.slot_handle,
                                           eventData.session_handle,
                                           decision);
            if (retval != 0) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_session_accept returned NOT_OK\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                return NOT_OK;
            }

            return OK;
        }

        if (resourceID != RESOURCE_IDENTIFIER_MMI) {
            uint32_t decision = 0;

            /*It could be another resource other than MMI*/
            if (resourceID == RESOURCE_IDENTIFIER_RESOURCE_MANAGER) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session requested for RESOURCE MANAGER\n");
                sessionListHead = slotDataList->slotData.RsrceManSessionListHead;
            }
            if (resourceID == RESOURCE_IDENTIFIER_APP_INFO) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session requested is for APP INFO\n");
                sessionListHead = slotDataList->slotData.AppInfoSessionListHead;
            }
            if (resourceID == RESOURCE_IDENTIFIER_CA_SUPPORT) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session requested is for CA SUPPORT\n");
                sessionListHead = slotDataList->slotData.caSessionListHead;
            }
            if (resourceID == RESOURCE_IDENTIFIER_DATE_TIME) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session requested is for DATE TIME\n");
                sessionListHead = slotDataList->slotData.dtSessionListHead;
            }

            ciStatus = ActionNewSessionData(eventData.session_handle,
                                            eventData.slot_handle,
                                            &sessionListHead);
            if (ciStatus != CI_STATUS_OK)
                decision = XDVBCI_SESSION_DENY_UNAVAILABLE;
            else {
                if ((resourceID == RESOURCE_IDENTIFIER_RESOURCE_MANAGER) &&
                        (!slotDataList->slotData.RsrceManSessionListHead))
                    slotDataList->slotData.RsrceManSessionListHead = sessionListHead;
                if ((resourceID == RESOURCE_IDENTIFIER_APP_INFO) &&
                        (!slotDataList->slotData.AppInfoSessionListHead))
                    slotDataList->slotData.AppInfoSessionListHead = sessionListHead;
                if ((resourceID == RESOURCE_IDENTIFIER_CA_SUPPORT)&&
                        (!slotDataList->slotData.caSessionListHead))
                    slotDataList->slotData.caSessionListHead = sessionListHead;
                if ((resourceID == RESOURCE_IDENTIFIER_DATE_TIME)&&
                        (!slotDataList->slotData.dtSessionListHead))
                    slotDataList->slotData.dtSessionListHead = sessionListHead;

                decision = XDVBCI_SESSION_ACCEPT;
            }

            retval = xdvbci_session_accept(eventData.slot_handle,
                                           eventData.session_handle,
                                           decision);
            if (retval != 0) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_session_accept returned NOT_OK\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                return NOT_OK;
            } else {
                if (resourceID == RESOURCE_IDENTIFIER_RESOURCE_MANAGER) {
                    /*Send a profile changed object as we are not going to query any
                      application for a resource, as we have them all!
                     */
                    uint8_t apduData[4];

                    CODE_APDU_TAG_TO_SEND(&apduData[0], Tprofile_enq);
                    apduData[3] = 0x00;
                    retval = xdvbci_apdu_send(eventData.slot_handle,
                                              eventData.session_handle,
                                              4,
                                              apduData);
                    if (retval != 0) {
                        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send for Tprofile_change FAILED!!, errcode = %d\n"
                                             , errno);
                        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                        return NOT_OK;
                    }
                }
                if (resourceID == RESOURCE_IDENTIFIER_APP_INFO) {
                    /*Send a application info enq object */
                    uint8_t apduData[4];

                    CODE_APDU_TAG_TO_SEND(&apduData[0], Tapplication_info_enq);
                    apduData[3] = 0x00;
                    retval = xdvbci_apdu_send(eventData.slot_handle,
                                              eventData.session_handle, 4, apduData);
                    if (retval != 0) {
                        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send for Tapplication_info_enq FAILED!!, errcode = %d\n"
                                             , errno);
                        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                        return NOT_OK;
                    }
                }
                if ((resourceID == RESOURCE_IDENTIFIER_CA_SUPPORT)) {
                    /*Send the ca_info_enq tag to the CAM*/
                    uint8_t apduData[4];

                    CODE_APDU_TAG_TO_SEND(&apduData[0], Tca_info_enq);
                    apduData[3] = 0x00;
                    retval = xdvbci_apdu_send(eventData.slot_handle,
                                              eventData.session_handle, 4, apduData);
                    if (retval != 0) {
                        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send for Tca_info_enq FAILED!!, errcode = %d\n"
                                             , errno);
                        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                        return NOT_OK;
                    }
                }
            }

            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
            return OK;
        } else {
            int decision = 0;

            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session requested is for MMI MANAGER\n");

            ciStatus = ActionNewMMISessionData(eventData.session_handle,
                                               eventData.slot_handle);
            if (ciStatus != CI_STATUS_OK)
                decision = XDVBCI_SESSION_DENY_UNAVAILABLE;
            else
                decision = XDVBCI_SESSION_ACCEPT;

            retval = xdvbci_session_accept(eventData.slot_handle,
                                           eventData.session_handle,
                                           decision);
            if (retval != 0) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_session_accept returned NOT_OK\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                return NOT_OK;
            }

            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
            return OK;
        }

    }/*end 	if(eventData.event == XDVBCI_EVENT_SESSION_REQUESTED)*/
    if (eventData.event == XDVBCI_EVENT_SESSION_CLOSED) {
        XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;
        XDVBCI_SESSION_DATA *sessionData = NULL;
        XDVBCI_MMI_SESSION_DATA *mmiSessionData = NULL;

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "got XDVBCI_EVENT_SESSION_CLOSED event\n");

        SLOT_LIST_FIND_MEMBER(slotDataList, handle, eventData.slot_handle);

        if (!slotDataList) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Slot data list is NULL!!\n");
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
            return OK;
        }
#if 0
        resourceID = ((eventData.resource_id[0] << 24 ) |
                      (eventData.resource_id[1] << 16 ) |
                      (eventData.resource_id[2] << 8  ) |
                      eventData.resource_id[3]);

        if ((resourceID != RESOURCE_IDENTIFIER_RESOURCE_MANAGER) &&
                (resourceID != RESOURCE_IDENTIFIER_APP_INFO) &&
                (resourceID != RESOURCE_IDENTIFIER_CA_SUPPORT) &&
                (resourceID != RESOURCE_IDENTIFIER_HOST_CTRL) &&
                (resourceID != RESOURCE_IDENTIFIER_DATE_TIME) &&
                (resourceID != RESOURCE_IDENTIFIER_MMI)) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Resource id is not supported\n");
            return CI_STATUS_NOT_OK;
        }

        if (resourceID == RESOURCE_IDENTIFIER_HOST_CTRL) {
            if (ghostCtrlData.tuneReference) {
                hdiStatus = CORECiHcClear(ghostCtrlData.tuneReference,
                                          ghostCtrlData.slot_number);
                if (hdiStatus != OK) {
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiHcClear returned NOT_OK\n");
                    return NOT_OK;
                }
            }
            /*make the contents of the HC structure to 0*/
            OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
            ghostCtrlData.session_handle = 0;
            ghostCtrlData.slot_handle	 = 0;
            ghostCtrlData.slot_number	 = 0;
            ghostCtrlData.tuneReference  = 0;
            ghostCtrlData.replaceRef	 = 0;
            OSSemPost(gResourceLayer.rsrceSem );
        }

        if (resourceID != RESOURCE_IDENTIFIER_MMI) {
            /*It could be another resource other than MMI*/
            if (resourceID == RESOURCE_IDENTIFIER_RESOURCE_MANAGER) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session close came for the RESOURCE MANAGER\n");
                OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr );    
                ActionCloseSessionData(eventData.session_handle,
                                       eventData.slot_handle,
                                       &(slotDataList->slotData.RsrceManSessionListHead));
                OSSemPost(gResourceLayer.rsrceSem );    
            }
            if (resourceID == RESOURCE_IDENTIFIER_APP_INFO) {
                /*we allocate this when we receive the Tapplication_info tag*/
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session close came for the APPLICATION INFO\n");
                OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr );    
                if (slotDataList->slotData.list_appli.appli[0]) {
                    if (slotDataList->slotData.list_appli.appli[0]->menu_string) {
                        free(slotDataList->slotData.list_appli.appli[0]->menu_string);
                        slotDataList->slotData.list_appli.appli[0]->menu_string = NULL;
                    }
                    free(slotDataList->slotData.list_appli.appli[0]);
                    slotDataList->slotData.list_appli.appli[0] = NULL;
                }

                ActionCloseSessionData(eventData.session_handle,
                                       eventData.slot_handle,
                                       &(slotDataList->slotData.AppInfoSessionListHead));
                OSSemPost(gResourceLayer.rsrceSem ); 
            }
            if (resourceID == RESOURCE_IDENTIFIER_CA_SUPPORT) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session close came for the CA SUPPORT\n");                
                OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr );  
                ActionCloseSessionData(eventData.session_handle,
                                       eventData.slot_handle,
                                       &(slotDataList->slotData.caSessionListHead));
                OSSemPost(gResourceLayer.rsrceSem );   
                if(!slotDataList->slotData.caSessionListHead){
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CA sessions doesnt exist\n");
                    CORECiCaUnregister();
                }
            }
            if (resourceID == RESOURCE_IDENTIFIER_DATE_TIME) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session close came for the DATE TIME\n");                
                OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr );  
                ActionCloseSessionData(eventData.session_handle,
                                       eventData.slot_handle,
                                       &(slotDataList->slotData.dtSessionListHead));
                OSSemPost(gResourceLayer.rsrceSem ); 
            }

        } else {
            /*This is the MMI resource*/
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session close came for the MMI MANAGER\n");
            OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr ); 
            ActionCloseMMISessionData(eventData.session_handle,
                                      eventData.slot_handle);
            OSSemPost(gResourceLayer.rsrceSem ); 
        }
#else
    /*The session close doesnt come for with the resource IDS
     *It would come with the session numbers, so we will see each 
     *resource's session list for the session number requested
     */
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "The session numeber obtained is %d\n", 
            eventData.session_handle);

    /*Search the Resource manager resource's session list*/
    SESSION_LIST_FIND_MEMBER(sessionData,session,
                            eventData.session_handle,
                            slotDataList->slotData.RsrceManSessionListHead,
                            XDVBCI_);
    if(sessionData){
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session close came for the RESOURCE MANAGER\n");
        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
        ActionCloseSessionData(eventData.session_handle,
                               eventData.slot_handle,
                               &(slotDataList->slotData.RsrceManSessionListHead));
        OSSemPost(gResourceLayer.rsrceSem );
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
        return CI_STATUS_OK;
    }

    /*Search the Resource app info's session list*/
    SESSION_LIST_FIND_MEMBER(sessionData,session,
                            eventData.session_handle,
                            slotDataList->slotData.AppInfoSessionListHead,
                            XDVBCI_);
    if(sessionData){
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session close came for the APP INFO\n");
        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);        
        ActionCloseSessionData(eventData.session_handle,
                               eventData.slot_handle,
                               &(slotDataList->slotData.AppInfoSessionListHead));
        OSSemPost(gResourceLayer.rsrceSem );
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
        return CI_STATUS_OK;
    }
    
    /*Search the Resource date time's session list*/
    SESSION_LIST_FIND_MEMBER(sessionData,session,
                            eventData.session_handle,
                            slotDataList->slotData.dtSessionListHead,
                            XDVBCI_);
    if(sessionData){
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session close came for the DATE TIME\n");
        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
        ActionCloseSessionData(eventData.session_handle,
                               eventData.slot_handle,
                               &(slotDataList->slotData.dtSessionListHead));    
        OSSemPost(gResourceLayer.rsrceSem );
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
        return CI_STATUS_OK;
    }

    /*Search the Resource CA support's session list*/
    SESSION_LIST_FIND_MEMBER(sessionData,session,
                            eventData.session_handle,
                            slotDataList->slotData.caSessionListHead,
                            XDVBCI_);
    if(sessionData){
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session close came for the CA SUPPORT\n");
        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
        ActionCloseSessionData(eventData.session_handle,
                               eventData.slot_handle,
                               &(slotDataList->slotData.caSessionListHead));
        if(!slotDataList->slotData.caSessionListHead){
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "The last session to CA is deleted\n");
            if(CORECiCaUnregister() != OK){
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiCAUnregister returned NOT_OK\n");
            }
        }
        OSSemPost(gResourceLayer.rsrceSem );
        return CI_STATUS_OK;
    }

    /*Search the MMI manager's session list*/
    SESSION_LIST_FIND_MEMBER(mmiSessionData,session,
                            eventData.session_handle,
                            slotDataList->slotData.mmiSessionListHead,
                            XDVBCI_MMI_);
    if(mmiSessionData){
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session close came for the MMI MANAGER\n");
        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
        ActionCloseMMISessionData(eventData.session_handle,
                                  eventData.slot_handle);
        OSSemPost(gResourceLayer.rsrceSem );
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
        return CI_STATUS_OK;
    }

    /*If it had reached here, it may be for the host control resource*/
    if(ghostCtrlData.session_handle == eventData.session_handle){
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Session close came for the HOST CONTROL\n");
        if (ghostCtrlData.tuneReference) {
            hdiStatus = CORECiHcClear(ghostCtrlData.tuneReference,
                                      ghostCtrlData.slot_number);
            if (hdiStatus != OK) {
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "CORECiHcClear returned NOT_OK\n");
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
                return NOT_OK;
            }
        }
        /*make the contents of the HC structure to 0*/
        OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
        ghostCtrlData.session_handle = 0;
        ghostCtrlData.slot_handle    = 0;
        ghostCtrlData.slot_number    = 0;
        ghostCtrlData.tuneReference  = 0;
        ghostCtrlData.replaceRef     = 0;
        OSSemPost(gResourceLayer.rsrceSem );

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
        return CI_STATUS_OK;
    }

    /*It should not reach here, it means the session number passed is invalid*/
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Session number passed is not found in our lists\n");
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK\n");
    return CI_STATUS_NOT_OK;
    
#endif
    }/*end 	if(eventData.event == XDVBCI_EVENT_SESSION_CLOSED) */

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "returning OK\n");
    return CI_STATUS_OK;
}/*end xdvbciResourceActionCallback*/


CI_STATUS xdvbciFramePMT_APDU(XDVBCI_SLOT_DATA_LIST *slotDataList,
                              uint8_t ca_cmd_id) {
    /*1*/
    uint8_t     xpmtTag[3];
    /*2*/
    uint8_t     xlengthField[3];
    uint8_t     xnumBytesLenField = 0;
    /*3*/
    uint8_t     xpostLengthField[6];
    uint16_t    xprgInfoLength = 0;
    int         xdataSize = 0;
    uint8_t     *tempPmt = slotDataList->slotData.pmtData;
    uint16_t    prog_info_length = 0;
    uint8_t     *progLevelDescriptor = NULL;
    int         uLoop = 0;
    int         iLoop = 0;
    uint16_t    caDescIndexer[50];
    uint8_t     caDescLenIndexer[50];

    /*pmtTag coding*/
    xpmtTag[0] = ((Tca_pmt & 0xFF0000) >> 16 );
    xpmtTag[1] = ((Tca_pmt & 0xFF00) >> 8 );
    xpmtTag[2] = (Tca_pmt & 0xFF);
    xdataSize += 3;

    /*The length field has to be coded based on the total size of the body*/
    xpostLengthField[0] = CA_PMT_ONLY; /*ca_pmt_list_management*/
    /*program number 16 bits*/
    xpostLengthField[1] = tempPmt[3];
    xpostLengthField[2] = tempPmt[4];
    /*reserved - 2, versionNo - 5, currentNextIndicator -1 bit(s)*/
    xpostLengthField[3] = tempPmt[5];

    /*code the program_info_length, to calculate
     *the size of the descriptors of the pmt passed
     */
    prog_info_length = (((tempPmt[10] & 0x0f) << 8) |
                        tempPmt[11]);

    progLevelDescriptor = &tempPmt[12];

    for (uLoop = 0; uLoop < prog_info_length; ) {
        if (*progLevelDescriptor != 9 /*CA descriptor TAG*/) {
            uLoop += *(progLevelDescriptor + 1); /*This is not the CA descriptor*/
            uLoop += 2; /*This is for the descriptor tag and length field*/
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "NOT a CA descriptor, len = %dd\n",
                *(progLevelDescriptor + 1));
            progLevelDescriptor += *(progLevelDescriptor + 1) + 1 + 1;
        } else {
            /*Found the CA descriptor, calculte length including the descriptor_tag, and length field*/
            xprgInfoLength += *(progLevelDescriptor + 1) + 1 + 1;
            caDescIndexer[iLoop] = uLoop;
            caDescLenIndexer[iLoop] = *(progLevelDescriptor + 1) + 1 + 1;
            uLoop += caDescLenIndexer[iLoop];
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "FOUND a CA descriptor!!, len = %d\n",
                                 *(progLevelDescriptor + 1) + 1 + 1);            
            progLevelDescriptor += caDescLenIndexer[iLoop];
            iLoop++;
            if ((prog_info_length - uLoop) < 2) /*There can be another CA descriptor*/
                break;
        }
    }

    /*The extra + iLoop is to include the ca_pmt_id
     */
    /*4*/
    uint8_t xprogLevelCaDesc[xprgInfoLength+1];
    uint8_t tempCnter = 0;
    /*uint8_t kLoop = 0;*/
    if(xprgInfoLength){

        /*update the xpostLengthField for the prog_info_length*/
        xpostLengthField[4] = (((xprgInfoLength+1) & 0x0F00) >> 8);
        xpostLengthField[5] = ((xprgInfoLength+1) & 0xFF);
        xdataSize += 6;
        uLoop      = 0;

        progLevelDescriptor = &tempPmt[12];
        xprogLevelCaDesc[uLoop++] = ca_cmd_id;
        while ((tempCnter < iLoop)) {
            /*for (kLoop = 0; kLoop < caDescLenIndexer[tempCnter]; uLoop++, kLoop++) {
                xprogLevelCaDesc[uLoop] = *(progLevelDescriptor + caDescIndexer[tempCnter] + kLoop);
            }*/
            memcpy(&(xprogLevelCaDesc[uLoop]), (progLevelDescriptor + caDescIndexer[tempCnter]),
                caDescLenIndexer[tempCnter]);
            uLoop+= caDescLenIndexer[tempCnter];
            tempCnter++;
        }
        xdataSize += xprgInfoLength+1;
    }
    else{
        /*make the 4th and 5th cell of the xpostlengthfield to 0*/
        xpostLengthField[4] = (((0) & 0x0F00) >> 8);
        xpostLengthField[5] = ((0) & 0xFF);
        xdataSize += 6;
    }       
    /*+++++++++++++++++++++ elementary stream level +++++++++++++++++++*/

    int sectionLength = (((tempPmt[1] & 0x0f) << 8) |
                         tempPmt[2]);
    int elementryLevelLength = (sectionLength - 9 - prog_info_length);
    int number_of_pids = slotDataList->slotData.number_of_pids;
    uint8_t numberPIDsMatched = 0;
    uint8_t *elementryData = &tempPmt[12 + prog_info_length];
    /*5*/
    uint8_t *requiredPIDData[number_of_pids];
    uint16_t reqPIDDataLen[number_of_pids];

    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "section length = %d, prog info lengtth = %d, elemt len = %d\n",
                         sectionLength, prog_info_length, elementryLevelLength);
    for (uLoop = 0; uLoop < elementryLevelLength; ) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Checking for PID %d\n",
                             (((*(elementryData + 1) & 0x1f) << 8) | *(elementryData + 2)));
        if (xcheckIFPidMatches((((*(elementryData + 1) & 0x1f) << 8) | *(elementryData + 2)), slotDataList)) {
            /*A pid Matched*/
            int sizeData = 0;
            uint16_t esInfoLength = 0;
            uint16_t jLoop = 0;
            uint16_t elementryCaDescLength = 0;
            uint8_t  *elementryDesc = 0;
            uint8_t  *elementryCADesc[50]; /*there can not be section having more than 15 CA descriptors*/
            uint8_t  elementryDescLen[50];
            uint8_t  numElemCADescriptors = 0;

            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "A PID matched, PID = %d\n",
                                 (((*(elementryData + 1) & 0x1f) << 8) | *(elementryData + 2)));

            esInfoLength = (((*(elementryData + 3) & 0x0f) << 8) | *(elementryData + 4));
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Es Info Len = %d\n",
                                 esInfoLength);

            elementryDesc = (elementryData + 5);
            for (jLoop = 0; jLoop < esInfoLength; ) {
                if (*elementryDesc != 9 /*CA descriptor TAG*/) {
                    jLoop += *(elementryDesc + 1); /*This is not the CA descriptor*/
                    jLoop += 2; /*This is for the descriptor tag and the length*/
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Not a CA descriptor, tag = %d, len = %d\n", 
                        *elementryDesc, *(elementryDesc + 1));
                    elementryDesc += *(elementryDesc + 1) + 2;
                } else {
                    /*Found the CA descriptor, calculte length including the descr tag and the length fld*/
                    jLoop += *(elementryDesc + 1); /*This is not the CA descriptor*/
                    jLoop += 2; /*This is for the descriptor tag and the length*/
                    elementryCaDescLength += *(elementryDesc + 1) + 1 + 1;
                    elementryCADesc[numElemCADescriptors] = (elementryDesc);
                    elementryDescLen[numElemCADescriptors] = *(elementryDesc + 1) + 1 + 1;
                    elementryDesc += elementryDescLen[numElemCADescriptors];
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "CA desriptor Found, len = %d\n",
                        elementryDescLen[numElemCADescriptors] - 2);
                    numElemCADescriptors++;
                    //break;
                }
            }

            /*6 includes the ca_pmt_cmd_id also*/
            if (elementryCaDescLength)
                sizeData = 6 + elementryCaDescLength;
            else
                sizeData = 5;

            requiredPIDData[numberPIDsMatched] =
                (uint8_t *)DVBCI_MALLOC(sizeData);
            reqPIDDataLen[numberPIDsMatched] = sizeData;

            *(requiredPIDData[numberPIDsMatched] + 0) = *(elementryData + 0);
            *(requiredPIDData[numberPIDsMatched] + 1) = *(elementryData + 1);
            *(requiredPIDData[numberPIDsMatched] + 2) = *(elementryData + 2);
            if (elementryCaDescLength == 0) {
                *(requiredPIDData[numberPIDsMatched] + 3) = 0;
                *(requiredPIDData[numberPIDsMatched] + 4) = 0; /*No CA_descriptor*/

            } else {
                int i = 0;
                *(requiredPIDData[numberPIDsMatched] + 3) = ((elementryCaDescLength + 1) & 0x0F00) >> 8;
                *(requiredPIDData[numberPIDsMatched] + 4) = ((elementryCaDescLength + 1) & 0xFF);/*Including the cmd_id*/
                *(requiredPIDData[numberPIDsMatched] + 5) = ca_cmd_id;
                /*since we had included the cmd_id before, we will calculate the size
                 *as descLength - 1
                 */
                while(i < numElemCADescriptors){
                    memcpy((requiredPIDData[numberPIDsMatched] + 6 + (i?elementryDescLen[i - 1]:0)),
                       (elementryCADesc[i]), (elementryDescLen[i]));
                    i++;
                }
            }

            uLoop += (5 + esInfoLength);
            elementryData += (5 + esInfoLength);
            xdataSize += sizeData;
            numberPIDsMatched ++;
        } else {
            uint16_t esInfoLength = 0;

            esInfoLength = (((*(elementryData + 3) & 0x0f) << 8)| *(elementryData + 4));
            uLoop += (5 + esInfoLength);
            elementryData += (5 + esInfoLength);
        }
    }

    /*Now we have the total PMT structure, code the lengthField*/
    /*the datasize parameter includes the tag value which is of 3 bytes*/
    xnumBytesLenField = code_length_field((xdataSize - 3), xlengthField);

    /*The following will be the final data size*/
    xdataSize += xnumBytesLenField;

    /*----------------- Combining all the data extracted ---------------*/

    uint8_t finalData[xdataSize];
    int     numBytesUpdated = 0;

    finalData[0] = xpmtTag[0];
    finalData[1] = xpmtTag[1];
    finalData[2] = xpmtTag[2];

    numBytesUpdated += 3;

    uLoop = 0;
    while (uLoop < (xnumBytesLenField)) {
        finalData[uLoop + 3] = xlengthField[uLoop];
        numBytesUpdated++;
        uLoop++;
    }

    finalData[numBytesUpdated++] = xpostLengthField[0];
    finalData[numBytesUpdated++] = xpostLengthField[1];
    finalData[numBytesUpdated++] = xpostLengthField[2];
    finalData[numBytesUpdated++] = xpostLengthField[3];
    finalData[numBytesUpdated++] = xpostLengthField[4];
    finalData[numBytesUpdated++] = xpostLengthField[5];

    if(xprgInfoLength){
        memcpy(&finalData[numBytesUpdated], xprogLevelCaDesc, xprgInfoLength+1);
        numBytesUpdated += xprgInfoLength+1;
    }
    
    for (uLoop = 0; uLoop < numberPIDsMatched; uLoop++) {
        memcpy(&finalData[numBytesUpdated],
               requiredPIDData[uLoop],
               reqPIDDataLen[uLoop]);
        numBytesUpdated += reqPIDDataLen[uLoop];

        free(requiredPIDData[uLoop]);
    }

    if (numBytesUpdated == xdataSize) {
        /*This is just for debug, this should be SUCCESS*/
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "The pmt data is coded SUCCESSFULLY\n");
    } else {
        /*It should not come here, if it had, then ther is a BUG in coding*/
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "The pmt data is coded WRONGLY!!!, numBytesUpdate = %d, xdatasize = %d\n",
                             numBytesUpdated, xdataSize);
        //return CI_STATUS_NOT_OK;
    }

    {
        XDVBCI_SESSION_LIST ca_session = NULL;
        int retval = 0;
        /*int xLoop = 0;*/

        SESSION_LIST_FIND_MEMBER(ca_session, slot,
                                 slotDataList->slotData.slot_handle, 
                                 slotDataList->slotData.caSessionListHead,
                                 XDVBCI_);
        if(ca_session == NULL){
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "The CA session seems to closed!!\n");
            return NOT_OK;
        }
        /*while(xLoop < numBytesUpdated){
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"0x%02X,", finalData[xLoop]);
            xLoop++;
        }*/                

        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "ca_info : slothndle = %d, sessionHndle = %d, datasize = %d\n",
                             slotDataList->slotData.slot_handle, ca_session->session_handle, xdataSize);
        retval = xdvbci_apdu_send(slotDataList->slotData.slot_handle,
                                  ca_session->session_handle,
                                  numBytesUpdated,
                                  &finalData[0]);
        if (retval != 0) {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "xdvbci_apdu_send for Tca_info FAILED!!, errcode = %d\n"
                                 , errno);
            return NOT_OK;
        }

    }
    return CI_STATUS_OK;
}/*end xdvbciFramePMT_APDU*/


void xResource_task(void *data) {
    XDVBCIEvent eventData;
    int32_t     retval = 0;
    int         timeout = -1;//500; /*in milliseconds*/

    while (1) {
        retval = xdvbci_poll(&eventData, timeout);
        if ((retval == 0)) {
            xdvbciResourceActionCallback(eventData);
        } else {
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "xdvbci_poll returned -1, probable timeout\n");
        }
    }
}/*end xResource_task*/


CI_STATUS xdvbci_CheckIfDescriptorsMatchIDS(USHORT *pid,
                                UBYTE number_of_pids,
                                USHORT slot_id){
    XDVBCI_SLOT_DATA_LIST *slotDataList = NULL;
    int         uLoop = 0;
    uint8_t     *tempPmt;
    uint16_t    prog_info_length = 0;
    uint16_t    sectionLength = 0;
    uint8_t     *programInfoData = NULL;
    int         elementryLevelLength = 0;
    uint8_t     *elementryData = NULL; 
    
    SLOT_LIST_FIND_MEMBER(slotDataList,number,slot_id);
    if(slotDataList == NULL){
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Invalid slot ID\n");
        return CI_STATUS_NOT_OK; /**/
    }

    if((!slotDataList->slotData.pmtData) || (!slotDataList->slotData.pmt_length)){
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "PMT data is NULL\n");
        return CI_STATUS_NOT_OK; /**/
    }

    tempPmt          = slotDataList->slotData.pmtData;
    programInfoData  = &tempPmt[12];
    sectionLength    = (((tempPmt[1] & 0x0f) << 8) |
                             tempPmt[2]);
    prog_info_length = (((tempPmt[10] & 0x0f) << 8) |
                        tempPmt[11]);
    elementryLevelLength = (sectionLength - 9 - prog_info_length);
    elementryData        = &tempPmt[12 + prog_info_length];
    
    if(prog_info_length != 0){
        for(uLoop = 0; uLoop < prog_info_length; ){
            if(*programInfoData != 0x9){
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Not a CA descriptor, len = %d\n", 
                    *(programInfoData + 1));
                uLoop += *(programInfoData + 1) + 2;
                programInfoData += *(programInfoData + 1) + 2;
            }else{
                CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Found a CA descriptor, len = %d, CA id = 0x%04x\n",
                    *(programInfoData + 1), ((*(programInfoData + 2) << 8) | (*(programInfoData + 1))));
                if(xcheckIFCA_IDMatches(((*(programInfoData + 2) << 8) | (*(programInfoData + 1))),
                    slotDataList)){
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "A descriptor in the list matched!!\n");
                    return CI_STATUS_OK;
                }
                uLoop += *(programInfoData + 1) + 2;
                programInfoData += *(programInfoData + 1) + 2;
            }
        }
    } else {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "prog info length is zero");
    }    

    /*5*/
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "section length = %d, prog info lengtth = %d, elemt len = %d\n",
                         sectionLength, prog_info_length, elementryLevelLength);
    for (uLoop = 0; uLoop < elementryLevelLength; ) {
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Checking for PID %d\n",
                             (((*(elementryData + 1) & 0x1f) << 8) | *(elementryData + 2)));
        if (xcheckIFPidMatches((((*(elementryData + 1) & 0x1f) << 8) | *(elementryData + 2)), slotDataList)) {
            /*A pid Matched*/
            uint16_t esInfoLength = 0;
            uint16_t jLoop = 0;
            uint8_t  *elementryDesc = 0;

            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "A PID matched, PID = %d\n",
                                 (((*(elementryData + 1) & 0x1f) << 8) | *(elementryData + 2)));

            esInfoLength = (((*(elementryData + 3) & 0x0f) << 8) | *(elementryData + 4));
            CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Es Info Len = %d\n",
                                 esInfoLength);

            elementryDesc = (elementryData + 5);
            for (jLoop = 0; jLoop < esInfoLength; ) {
                if (*elementryDesc != 9 /*CA descriptor TAG*/) {
                    jLoop += *(elementryDesc + 1); /*This is not the CA descriptor*/
                    jLoop += 2; /*This is for the descriptor tag and the length*/
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Not a CA descriptor, tag = %d, len = %d\n", 
                        *elementryDesc, *(elementryDesc + 1));
                    elementryDesc += *(elementryDesc + 1) + 2;
                } else {
                    /*Found the CA descriptor, calculte length including the descr tag and the length fld*/
                    jLoop += *(elementryDesc + 1); /*This is not the CA descriptor*/
                    jLoop += 2; /*This is for the descriptor tag and the length*/
                    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "CA desriptor Found, len = %d\n",
                        *(elementryDesc + 1));
                    if(xcheckIFCA_IDMatches(((*(elementryDesc + 2) << 8) | (*(elementryDesc + 1))),
                        slotDataList)){
                        CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "A descriptor in the list matched!!\n");
                        return CI_STATUS_OK;
                    }                    
                    elementryDesc += *(elementryDesc + 1) + 1 + 1;
                }
            }
            uLoop += (5 + esInfoLength);
            elementryData += (5 + esInfoLength);        
        }else {
            uint16_t esInfoLength = 0;

            esInfoLength = (((*(elementryData + 3) & 0x0f) << 8)| *(elementryData + 4));
            uLoop += (5 + esInfoLength);
            elementryData += (5 + esInfoLength);
        }
    }
    CI_RSRCE(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "None of the PIDs are scrambled with ID supported by the CAM\n");
    return CI_STATUS_NOT_OK;    
}/*end xdvbci_CheckIfDescriptorsMatchIDS*/

/* The following function are for resource layer proc debug */
void xResource_proc_read(char *b,unsigned int buffer_size, char *arglist){
    int         buf_len = 0;
    UBYTE       OSErr   = 0;
    
    OSSemPend(gResourceLayer.rsrceSem, 0, &OSErr);
    if(OSErr != OS_NO_ERR){
        CI_RSRCE(ALL_FEATURES, SHIM_LOG_ERROR, "Pending on the semaphore failed\n");
        return;
    }

    buf_len += sprintf(b + buf_len, "DVBCI Resource Information\n");
    buf_len += sprintf(b + buf_len, "\tOpmode       = %s\n", gResourceLayer.opMode? "CI_DISABLED" : "CI_ENABLED");
    buf_len += sprintf(b + buf_len, "\tCA Supported = %s\n", gResourceLayer.CASupported? "TRUE" : "FALSE");
    buf_len += sprintf(b + buf_len, "\tMMI Supported= %s\n", gResourceLayer.MMISupported?"TRUE" : "FALSE");
    buf_len += sprintf(b + buf_len, "\tNum Slots    = %d\n", gResourceLayer.numberSlots);

    OSSemPost(gResourceLayer.rsrceSem);
    return;
}

int  xdvbciResource_ProcInit(void){
    int rval = 0;
    {
        PROC_REGISTRY p = {"ci", xResource_proc_read,DEFAULT_PROC_BUFFER};
        rval |= proc_register_hndlr(&p);
    }
    return rval;
}
#endif /* PLATFORM_STBS_FLIP */

