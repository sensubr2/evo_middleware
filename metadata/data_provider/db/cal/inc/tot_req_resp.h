

#ifndef __TOT_REQ_RESP_INCLUDE__
#define __TOT_REQ_RESP_INCLUDE__

typedef struct
{
    BOOLEAN totInitialized; /* Flag to inditcate if totAcquisition has been initialized */
    ULONG   totRetries;     /* Number of TOT Retries */
    ULONG   totAlarmTime;   /* TOT poll time */
    RTC_CAL_TOT_CALL_BACK rtcCalTotCBFn;    /* Call back function in RTC to be called after TOT acquistion */
}CAL_TOT_GLOBAL_DATA_t;



/****************************************************************************
*
*  Function Name : SetTotPollTimer   
*  Description   : Schedule TOT again
*  Parameters    : none
*  Returns       : none
*    
*****************************************************************************/
void SetTotPollTimer(void);

/****************************************************************************
*
*  Function Name : GetRtcCallBackFn   
*  Description   : Gives the callback function registered by CAL
*  Parameters    : none
*  Returns       : RTC_CAL_TOT_CALL_BACK
*    
*****************************************************************************/
RTC_CAL_TOT_CALL_BACK GetRtcCallBackFn(void);

/****************************************************************************
*
*  Function Name : IsCalTotInitialized   
*  Description   : Checks whether cal tot is initialized or not
*  Parameters    : none
*  Returns       : BOOLEAN 
*    
*****************************************************************************/
BOOLEAN IsCalTotInitialized(void);

#endif /* !__TOT_REQ_RESP_INCLUDE__ */

