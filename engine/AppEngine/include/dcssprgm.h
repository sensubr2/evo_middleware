/************************************************************************************
 *  Copyright (c)  : Synamedia
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for DCSS reprogramming
 *  File Name           :  dcssprgm.h
 *  Author              :  Raghu
 *  Originated          :
 *
 *************************************************************************************/

#ifndef _DCSSPRGM_H_
#define _DCSSPRGM_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

typedef enum
    _DCSS_REPROGRAMMING_STATUS
    {
        DCSS_STATUS_NONE=0,
        DCSS_TEST_STATUS_IN_PROGRESS = 1,    /* DCSS TS Scan Started */
        DCSS_TEST_STATUS_SUCCESS = 2,    /*DCSS TS Scan Success */
        DCSS_TEST_STATUS_FAILURE = 3,    /*DCSS TS Scan Failure*/
        DCSS_REPROGRAMMING_STATUS_IN_PROGRESS = 4,    /* Reprogramming Started */
        DCSS_REPROGRAMMING_STATUS_SUCCESS = 5,    /*Reprogramming Success */
        DCSS_REPROGRAMMING_STATUS_FAILURE = 6    /*Reprogramming Failure*/
    }DCSS_REPROGRAMMING_STATUS;

typedef enum
    _DCSS_PRE_REPROGRAMMING_STATUS
    {
        DCSS_PRE_REPROGRAMMING_SUCCESS = 0, /*No error to start reprogramming*/
        DCSS_INVALID_ACTIVE_EPG_ID = 1, /*Reprogramming/test scan didnt start as current stage is invalid */
        DCSS_NO_APPLICATION_IN_LDS = 2, /* Reprogramming/test scan didnt start as application files are not present in LDS */
        DCSS_READING_OF_FLASH_FAILED = 3, /*Reprogramming/test scan didnt start as flash read failed */
        DCSS_NO_PAIT_IN_FLASH = 4 ,/* Reprogramming/test scan didnt start as no PAIT present in flash */
        DCSS_INCORRECT_DATA_IN_APP = 5 /* Any of the tuning parameter is not present in App private data */
    }DCSS_PRE_REPROGRAMMING_STATUS;

#define FLASH_PREFIX_SIZE 14 /* size of "file:/STB_FFS/" */
/* Secondary Key is the property name given in pait.xml
  * Example - 'InvertoFile' or 'ZinwellFile'
  * If there is any increase in the filename, please change here accordingly*/
#define DCSS_SKEY_SIZE 15
#define DCSS_PKEY_SIZE 9 /* sizeof 'DCSSFiles'. Change here if there is any change done in pait.xml*/
#define APP_PATH_LENGTH_MAX 255 /* Maximum size of application path length*/
#define INVALID_APP_ID 0xFF /* Invlaid current stage version */
#define TUNING_PARAM_MAX_SIZE 10 /* Maximum size for tuning parameter*/
typedef void (*NotifyDCSSReprogStatusCallBack)(_in_ ULONG event); /* This define is for TMS related callback function*/
typedef void (*NotifyDCSSReprogStatusHandler) (_in_ ULONG event); /* This define is for non TMS related callback function */
/*******************************************************************************
 *  Function Name : ENGAPIDCSSRegisterTMSReProgrammingNotificationHandler
 *
 *  Description   : API to register the epgengine notification callback for reprogramming events.
 *
 *  Arguments In  : [in] callback function pointer
 *
 *  Returns       : None
 *
 *******************************************************************************/

void ENGAPIDCSSRegisterTMSReProgrammingNotificationHandler(_in_ NotifyDCSSReprogStatusCallBack  handler);

/*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSStartReProgramming
 *  Description   : This function used to start reprogramming.
 *  Parameters    : None
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIDCSSStartReProgramming(void);

/*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSStopReProgramming
 *  Description   : This function used to stop reprogramming.
 *  Parameters    : None
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIDCSSStopReProgramming(void);

/*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSStartTSScan
 *  Description   : This function used to start DCSS TS Scan
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIDCSSStartTSScan(void);

/*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSStopTSScan
 *  Description   : This function used to stop DCSS TS Scan
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIDCSSStopTSScan(void);

/*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSGetReprogrammingStatus
 *  Description   : This function used to get the current reprogramming status
 *  Parameters    : [out] *reprogramming_status
 *  Changes       :
 *  Returns       :OK/NOT_OK
 ******************************************************************************/
STATUS ENGAPIDCSSGetReprogrammingStatus( _out_ DCSS_REPROGRAMMING_STATUS *reprogramming_status);

/********* Engine internal function ******************************************/
/******************************************************************************
* Function    : DCSSReprogram_IsNetworkScanTypeDCSS
* Description : This function used to know the on going scan type dcss or not.
* Parameters  : [out] scan_type_dcss
* Changes     :
* Returns     : OK/NOT_OK
*******************************************************************************/
void DCSSReprogram_IsNetworkScanTypeDCSS(_out_ BOOLEAN *scan_type_dcss);


/******************************************************************************
* Function    : DCSSReprogram_SetNetworkScanStatus
* Description : This function used to set the newtwork scan status.
* Parameters  : [in] scan_status
* Changes     :
* Returns     : OK/NOT_OK
*******************************************************************************/
void DCSSReprogram_SetNetworkScanStatus(_in_ DCSS_REPROGRAMMING_STATUS scan_status);


/******************************************************************************
* Function    : DCSSReprogram_Handler
* Description : handles the core event for the search and also notify epg the search status.
* Parameters  : [in] event,[in] payload
* Changes     :
* Returns     : OK/NOT_OK
*****************************************************************************/
STATUS DCSSReprogram_Handler(_in_ ULONG event, _in_ PL_DCSS_REPROGRAM_STATUS *payload);

/*******************************************************************************
 *
 *  Function Name : DCSSReprogram_SetNetworkScanTypeDCSS
 *  Description   : This function to set the scan type DCSS on other files
 *  Parameters    : [in] scan_type_dcss
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/

void DCSSReprogram_SetNetworkScanTypeDCSS(_in_ BOOLEAN  scan_type_dcss);

/*******************************************************************************
 *  Function Name : DCSSReprogram_GetReprogramStageVersion
 *  Description   : This function to get the reprogramming stage version
 *  Parameters    : [out] reprogm_stage_version
 *  Changes       :
 *  Returns       : None
 *        ******************************************************************************/
void DCSSReprogram_GetReprogramStageVersion(_out_ UBYTE  *reprogm_stage_version);

/*******************************************************************************
 * Function Name : DCSSReprogram_NotifyReprogStatus
 * Description   : This function used to update the reprogamming status and send the notification to EPG
 * Parameters    : [int] reprog_status
 * Changes       :
 * Returns       : None
 *******************************************************************************/
void DCSSReprogram_NotifyReprogStatus(DCSS_REPROGRAMMING_STATUS reprog_status);

/*******************************************************************************
 * Function Name : DCSSReprogram_GetScanStatusAfterReprogramming
 * Description   : This function to know the scan/lock status after reprogramming.
 * Parameters    : [out] scan_after_reprogramming
 * Changes       :
 * Returns       : None
 * ******************************************************************************/
void DCSSReprogram_GetScanStatusAfterReprogramming(_out_ BOOLEAN  *scan_after_reprogramming);

/*******************************************************************************
 * *
 *  Function Name : DCSSReprogram_NextLNBReprogramming
 *  Description   : This function to proceed next LNB reprogramming depends on LNB reprogramming status.
 *                  LNB reprogramming success,however signal lock has failed then user will poceed with next LNB and at the end
 *                  GI case send the notification to EPG.
 *  Parameters    : [out] scan_after_reprogramming
 *  Changes       :
 *  Returns       : None
 * ******************************************************************************/
void DCSSReprogram_NextLNBReprogramming(void);

/*******************************************************************************
 *
 * Function Name : ENGAPIDCSSRegisterReProgrammingNotificationHandler
 * Description   : Callback to nofity the dcss reprogramming status for native layer
 * Parameters    : [in] handler
 * Changes       :
 * Returns       : None
 * ******************************************************************************/
void ENGAPIDCSSRegisterReProgrammingNotificationHandler(_in_ NotifyDCSSReprogStatusHandler handler);

/*****************************************************************************
*
* Function Name :DCSSReprogram_GetLastReprogStageNITPid
* Description   :   Function to get GHOST NIT PID
*                        for last successful reprogrammed stage
* Parameters    :  ULONG* ghost_nit_pid
*                           - returning ghost nit pid
*
* Returns       :   OK if success,
*                       otherwise ERROR is returned.
*
*****************************************************************************/
 STATUS DCSSReprogram_GetLastReprogStageNITPid(ULONG* ghost_nit_pid);

/*****************************************************************************
*
* Function Name : DCSSReprogram_SetNITPIDForLastReprogStage
* Description   : Function to set GHOST NIT PID
*
* Parameters    :  none
*
* Returns       :   OK if success,
*                       otherwise ERROR is returned.
*
*****************************************************************************/
STATUS DCSSReprogram_SetNITPIDForLastReprogStage(void);
#endif /*_DCSSPRGM_H_*/

