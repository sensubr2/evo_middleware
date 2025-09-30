#ifndef _OMNI_COMMON_H_
#define _OMNI_COMMON_H_


typedef enum {
        RESULT_CODE_SUCCESS,                       //0
        RESULT_CODE_MEMORY_NOT_SUFFICIENT,         //1
        RESULT_CODE_RCU_BATTERY_LOW,               //2     
        RESULT_CODE_PARAM_INVALID,                 //3
        RESULT_CODE_OTA_ONGOING,                   //4
        RESULT_CODE_RCU_NOT_CONNECTED,             //5
        RESULT_CODE_INVALID_IMAGE,                 //6
        RESULT_CODE_NO_IMAGE_LOADED,               //7
        RESULT_CODE_OTA_COMPLETED_SUCCESSFULLY,    //8
        RESULT_CODE_IMAGE_SIZE_LIMIT_EXCEEDED,     //9
        RESULT_CODE_CRC_ERROR,                     //10
        RESULT_CODE_RCU_ABORTED_OTA,               //11
        RESULT_CODE_NO_ONGOING_OTA,                //12
        RESULT_CODE_OMNISCI_OTA_STOP,              //13
        RESULT_CODE_OTA_TIMEOUT,                   //14
        RESULT_CODE_OMNI_SCI_SERVICE_ERROR,        //15
	RESULT_CODE_BT_ERR_STATUS_FAIL 				= -1, 
    	RESULT_CODE_BT_ERR_STATUS_NOT_READY 	= -2,
    	RESULT_CODE_BT_ERR_STATUS_NOMEM 		= -3,
    	RESULT_CODE_BT_ERR_STATUS_BUSY 			= -4,
    	RESULT_CODE_BT_ERR_STATUS_DONE 			= -5,        
    	RESULT_CODE_BT_STATUS_UNSUPPORTED 		= -6,
    	RESULT_CODE_BT_STATUS_PARM_INVALID 		= -7,
    	RESULT_CODE_BT_STATUS_UNHANDLED			= -8,
    	RESULT_CODE_BT_STATUS_AUTH_FAILURE 		= -9,
    	RESULT_CODE_BT_STATUS_RMT_DEV_DOWN 		= -10,
    	RESULT_CODE_BT_STATUS_INVALID_PARM_NUMS = -11,
    	RESULT_CODE_BT_STATUS_NULL_POINTER 		= -12,
    	RESULT_CODE_BT_STATUS_END 				= -100

} RESULT_CODE;


RESULT_CODE OMNI_OTA_Register_Client(void);
RESULT_CODE OMNI_OTA_GATT_Connect(int *pu32Profile, char *pu8MacAddr);
RESULT_CODE OMNI_OTA_ImageBlk_Notification(void);
RESULT_CODE OMNI_OTAHandle_SetNotification(void);

RESULT_CODE OMNI_OTA_INIT(char* addr, char* fw_name);
RESULT_CODE OMNI_OTA_LoadImage(char* fw_name);
RESULT_CODE OMNI_OTA_GetImageVersionAndID(char* fw_name, unsigned short *pVersion, unsigned short *pSWID);
RESULT_CODE OMNI_OTA_GetRCUVersion(unsigned short *pVersion, unsigned short *pSWID);
RESULT_CODE OMNI_OTA_Start(void (*callback_getprogress)(unsigned short*, unsigned short*, unsigned short*, RESULT_CODE));
RESULT_CODE OMNI_OTA_Stop();

#endif
