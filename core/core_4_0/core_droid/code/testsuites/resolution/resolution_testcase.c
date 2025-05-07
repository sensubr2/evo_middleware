/************************************************************************ 
*Copyright (c) 2010     : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name         : NDS Core Droid
*  Task/Module Name     : Resolution
*  File Name            : resolution_testcase.c
*  Author               : Daniel Rex P
*  Originated           : 27/04/2011
*
*  Description          : Resolution test cases
*
*************************************************************************/

/* ANSI includes */
#include <stdio.h>


/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"


/* HDI includes */
#include "device.h"


/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apihdtv.h"


/* Intermodule includes */
#include "coredbg.h"
#include "semaphore.h"
#include "coretask.h"


/* Intramodule includes */
#include "resolution_testcase.h"


/* MACRO DECLERATIONS */
/* Delay 10 seconds (100 ticks = 1 second, so 1000 ticks = 10secs). This is the 
 * time taken to read the event from APP_QUEUE. The time taken is around 6 to 7 
 * secs, 10 seconds is used as buffer*/
#define   TEST_RESOLUTION_TIME_TO_READ_EXPECTED_EVENT  (1000)                                           


/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
/* none */


/* STATIC VARIABLE DECLERATIONS */
/* none */


/* GLOBAL VARIABLE DECLERATIONS */
/* none */


/* STATIC FUNCTION DECLERATIONS */
static ULONG Test_RESOLUTION_OSQPendOnResolutionEventsFromCore(void);


/*lint -e717*/
/* GLOBAL FUNCTION IMPLEMENTATIONS */
/******************************************************************************
*  Function Name : RESOLUTION_001_SetResolutionTo576iHDPort
*
*  Description   : To test by setting the resolution to 576i for HD services in
*                  HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_001_SetResolutionTo576iHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,              \
                      "RESOLUTION_001_SetResolutionTo576iHDPort",      \
                      "Entry"));
        
    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;        
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_001_SetResolutionTo576iHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_001_SetResolutionTo576iHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_001_SetResolutionTo576iHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_001_SetResolutionTo576iHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_001_SetResolutionTo576iHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_001_SetResolutionTo576iHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to 576i in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }
                            
            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_001_SetResolutionTo576iHDPort", \
                                 "Resolution Event From Core : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_001_SetResolutionTo576iHDPort", \
                                 "Resolution Event From Core : !!!Event not Recieved!!, msg:[%u]", msg));
            }            
        }            
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_001_SetResolutionTo576iHDPort", \
                                 "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_001_SetResolutionTo576iHDPort", \
                                 "!!!Test Case Failed!!!"));
    }
        

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, \
                     "RESOLUTION_001_SetResolutionTo576iHDPort", 
                     "ret_status:[0x%x]", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_002_SetResolutionTo576pHDPort
*
*  Description   : To test by setting the resolution to 576p for HD services in 
*                  HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_002_SetResolutionTo576pHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,              \
                      "RESOLUTION_002_SetResolutionTo576pHDPort",      \
                      "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;        
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_002_SetResolutionTo576pHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_002_SetResolutionTo576pHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_002_SetResolutionTo576pHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_002_SetResolutionTo576pHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_002_SetResolutionTo576pHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_002_SetResolutionTo576pHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to 576p in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }
                            
            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_002_SetResolutionTo576pHDPort", \
                                 "Resolution Event From Core : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_002_SetResolutionTo576pHDPort", \
                                 "Resolution Event From Core : !!!Event not Recieved!!, msg:[%u]", msg));
            }            
        }            
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_002_SetResolutionTo576pHDPort", \
                                 "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_002_SetResolutionTo576pHDPort", \
                                 "!!!Test Case Failed!!!"));
    }
        

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, \
                     "RESOLUTION_002_SetResolutionTo576pHDPort", 
                     "ret_status:[0x%x]", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_003_SetResolutionTo720pHDPort
*
*  Description   : To test by setting the resolution to 720p for HD services in
*                  HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1280X720P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_003_SetResolutionTo720pHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,              \
                      "RESOLUTION_003_SetResolutionTo720pHDPort",      \
                      "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1280X720P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_003_SetResolutionTo720pHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_003_SetResolutionTo720pHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_003_SetResolutionTo720pHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_003_SetResolutionTo720pHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_003_SetResolutionTo720pHDPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_003_SetResolutionTo720pHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to 720p in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }
                            
            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_003_SetResolutionTo720pHDPort", \
                                 "Resolution Event From Core : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_003_SetResolutionTo720pHDPort", \
                                 "Resolution Event From Core : !!!Event not Recieved!!, msg:[%u]", msg));
            }            
        }            
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_003_SetResolutionTo720pHDPort", \
                                 "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_003_SetResolutionTo720pHDPort", \
                                 "!!!Test Case Failed!!!"));
    }
        

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, \
                     "RESOLUTION_003_SetResolutionTo720pHDPort", 
                     "ret_status:[0x%x]", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_004_SetResolutionTo1080iHDPort
*
*  Description   : To test by setting the resolution to 1080i for HD services in
*                  HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_004_SetResolutionTo1080iHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,              \
                      "RESOLUTION_004_SetResolutionTo1080iHDPort",      \
                      "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;
     
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_004_SetResolutionTo1080iHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_004_SetResolutionTo1080iHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_004_SetResolutionTo1080iHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_004_SetResolutionTo1080iHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_004_SetResolutionTo1080iHDPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_004_SetResolutionTo1080iHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to 1080i in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }
                            
            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_004_SetResolutionTo1080iHDPort", \
                                 "Resolution Event From Core : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_004_SetResolutionTo1080iHDPort", \
                                 "Resolution Event From Core : !!!Event not Recieved!!, msg:[%u]", msg));
            }            
        }            
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_004_SetResolutionTo1080iHDPort", \
                                 "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_004_SetResolutionTo1080iHDPort", \
                                 "!!!Test Case Failed!!!"));
    }
        

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, \
                     "RESOLUTION_004_SetResolutionTo1080iHDPort", 
                     "ret_status:[0x%x]", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name : RESOLUTION_005_SetResolutionTo576iYPrPbPort
*
*  Description   : To test by setting the resolution to 576i for HD services 
*                  in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_005_SetResolutionTo576iYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,              \
                      "RESOLUTION_005_SetResolutionTo576iYPrPbPort",      \
                      "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;
        
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_005_SetResolutionTo576iYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_005_SetResolutionTo576iYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_005_SetResolutionTo576iYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_005_SetResolutionTo576iYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_005_SetResolutionTo576iYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_005_SetResolutionTo576iYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to 576i in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }
                            
            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_005_SetResolutionTo576iYPrPbPort", \
                                 "Resolution Event From Core : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_005_SetResolutionTo576iYPrPbPort", \
                                 "Resolution Event From Core : !!!Event not Recieved!!, msg:[%u]", msg));
            }            
        }            
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_005_SetResolutionTo576iYPrPbPort", \
                                 "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_005_SetResolutionTo576iYPrPbPort", \
                                 "!!!Test Case Failed!!!"));
    }
        

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, \
                     "RESOLUTION_005_SetResolutionTo576iYPrPbPort", 
                     "ret_status:[0x%x]", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_006_SetResolutionTo576pYPrPbPort
*
*  Description   : To test by setting the resolution to 576p for HD services 
*                  in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_006_SetResolutionTo576pYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,              \
                      "RESOLUTION_006_SetResolutionTo576pYPrPbPort",      \
                      "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;
        
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_006_SetResolutionTo576pYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_006_SetResolutionTo576pYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_006_SetResolutionTo576pYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_006_SetResolutionTo576pYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_006_SetResolutionTo576pYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_006_SetResolutionTo576pYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to 576p in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }
                            
            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_006_SetResolutionTo576pYPrPbPort", \
                                 "Resolution Event From Core : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_006_SetResolutionTo576pYPrPbPort", \
                                 "Resolution Event From Core : !!!Event not Recieved!!, msg:[%u]", msg));
            }            
        }            
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_006_SetResolutionTo576pYPrPbPort", \
                                 "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_006_SetResolutionTo576pYPrPbPort", \
                                 "!!!Test Case Failed!!!"));
    }
        

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, \
                     "RESOLUTION_006_SetResolutionTo576pYPrPbPort", 
                     "ret_status:[0x%x]", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_007_SetResolutionTo720pYPrPbPort
*
*  Description   : To test by setting the resolution to 720p for HD services 
*                  in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1280X720P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_007_SetResolutionTo720pYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,              \
                      "RESOLUTION_007_SetResolutionTo720pYPrPbPort",      \
                      "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1280X720P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_007_SetResolutionTo720pYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_007_SetResolutionTo720pYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_007_SetResolutionTo720pYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_007_SetResolutionTo720pYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_007_SetResolutionTo720pYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_007_SetResolutionTo720pYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to 720p in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }
                            
            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_007_SetResolutionTo720pYPrPbPort", \
                                 "Resolution Event From Core : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_007_SetResolutionTo720pYPrPbPort", \
                                 "Resolution Event From Core : !!!Event not Recieved!!, msg:[%u]", msg));
            }            
        }            
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_007_SetResolutionTo720pYPrPbPort", \
                                 "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_007_SetResolutionTo720pYPrPbPort", \
                                 "!!!Test Case Failed!!!"));
    }
        

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, \
                     "RESOLUTION_007_SetResolutionTo720pYPrPbPort", 
                     "ret_status:[0x%x]", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_008_SetResolutionTo1080iYPrPbPort
*
*  Description   : To test by setting the resolution to 1080i for HD services 
*                  in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_008_SetResolutionTo1080iYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,              \
                      "RESOLUTION_008_SetResolutionTo1080iYPrPbPort",      \
                      "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_008_SetResolutionTo1080iYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_008_SetResolutionTo1080iYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_008_SetResolutionTo1080iYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_008_SetResolutionTo1080iYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_008_SetResolutionTo1080iYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_008_SetResolutionTo1080iYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to 720p in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }
                            
            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_008_SetResolutionTo1080iYPrPbPort", \
                                 "Resolution Event From Core : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_008_SetResolutionTo1080iYPrPbPort", \
                                 "Resolution Event From Core : !!!Event not Recieved!!, msg:[%u]", msg));
            }            
        }            
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_008_SetResolutionTo1080iYPrPbPort", \
                                 "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_008_SetResolutionTo1080iYPrPbPort", \
                                 "!!!Test Case Failed!!!"));
    }
        

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, \
                     "RESOLUTION_008_SetResolutionTo1080iYPrPbPort", 
                     "ret_status:[0x%x]", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_009_ChangeResolution576iTo576pInHDPort
*
*  Description   : To test by changing the resolution from 576i to 576p for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_009_ChangeResolution576iTo576pInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576P and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_009_ChangeResolution576iTo576pInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_009_ChangeResolution576iTo576pInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_010_ChangeResolution576iTo720pInHDPort
*
*  Description   : To test by changing the resolution from 576i to 720p for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1280X720P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_010_ChangeResolution576iTo720pInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1280X720P and RF_50HZ respectively */
                resolution_mode.resolution = DR_1280X720P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_010_ChangeResolution576iTo720pInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_010_ChangeResolution576iTo720pInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_011_ChangeResolution576iTo1080iInHDPort
*
*  Description   : To test by changing the resolution from 576i to 1080i for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1920X1080I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_011_ChangeResolution576iTo1080iInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;    
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1920X1080I and RF_50HZ respectively */
                resolution_mode.resolution = DR_1920X1080I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_011_ChangeResolution576iTo1080iInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_012_ChangeResolution576pTo576iInHDPort
*
*  Description   : To test by changing the resolution from 576p to 576i for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from Core, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_012_ChangeResolution576pTo576iInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

     DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576I and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_012_ChangeResolution576pTo576iInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_012_ChangeResolution576pTo576iInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_013_ChangeResolution576pTo720pInHDPort
*
*  Description   : To test by changing the resolution from 576p to 720p for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1280X720P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_013_ChangeResolution576pTo720pInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1280X720P and RF_50HZ respectively */
                resolution_mode.resolution = DR_1280X720P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_013_ChangeResolution576pTo720pInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_013_ChangeResolution576pTo720pInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_014_ChangeResolution576pTo1080iInHDPort
*
*  Description   : To test by changing the resolution from 576p to 720p for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1920X1080I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_014_ChangeResolution576pTo1080iInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1920X1080I and RF_50HZ respectively */
                resolution_mode.resolution = DR_1920X1080I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_014_ChangeResolution576pTo1080iInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_015_ChangeResolution720pTo576iInHDPort
*
*  Description   : To test by changing the resolution from 720p to 576i for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1280X720P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_015_ChangeResolution720pTo576iInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1280X720P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576I and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_015_ChangeResolution720pTo576iInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_015_ChangeResolution720pTo576iInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_016_ChangeResolution720pTo576pInHDPort
*
*  Description   : To test by changing the resolution from 720p to 576p for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1280X720P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE form Core, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_016_ChangeResolution720pTo576pInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1280X720P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;    
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576P and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_016_ChangeResolution720pTo576pInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_016_ChangeResolution720pTo576pInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_017_ChangeResolution720pTo1080iInHDPort
*
*  Description   : To test by changing the resolution from 720p to 1080i for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1280X720P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1920X1080I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_017_ChangeResolution720pTo1080iInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1280X720P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;    
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1920X1080I and RF_50HZ respectively */
                resolution_mode.resolution = DR_1920X1080I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_017_ChangeResolution720pTo1080iInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_018_ChangeResolution1080iTo576iInHDPort
*
*  Description   : To test by changing the resolution from 1080i to 576i for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
                      DR_720X576I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_018_ChangeResolution1080iTo576iInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;    
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576I and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_018_ChangeResolution1080iTo576iInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_019_ChangeResolution1080iTo576pInHDPort
*
*  Description   : To test by changing the resolution from 1080i to 576p for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_019_ChangeResolution1080iTo576pInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;    
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576P and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_019_ChangeResolution1080iTo576pInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_020_ChangeResolution1080iTo720pInHDPort
*
*  Description   : To test by changing the resolution from 1080i to 720p for HD 
*                  services in HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1280X720P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_020_ChangeResolution1080iTo720pInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;   
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_020_ChangeResolution_1080iTo720p_HDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1280X720P and RF_50HZ respectively */
                resolution_mode.resolution = DR_1280X720P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_020_ChangeResolution1080iTo720pInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort
*
*  Description   : To test by changing the resolution from 576i to 576p for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576P and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort
*
*  Description   : To test by changing the resolution from 576i to 720p for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1280X720P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1280X720P and RF_50HZ respectively */
                resolution_mode.resolution = DR_1280X720P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort
*
*  Description   : To test by changing the resolution from 576i to 1080i for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1920X1080I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;    
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_023_ChangeResolution_576iTo1080i_YPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1920X1080I and RF_50HZ respectively */
                resolution_mode.resolution = DR_1920X1080I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort
*
*  Description   : To test by changing the resolution from 576p to 576i for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

     DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576I and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort
*
*  Description   : To test by changing the resolution from 576i to 576p for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1280X720P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1280X720P and RF_50HZ respectively */
                resolution_mode.resolution = DR_1280X720P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort
*
*  Description   : To test by changing the resolution from 576p to 1080i for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1920X1080I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1920X1080I and RF_50HZ respectively */
                resolution_mode.resolution = DR_1920X1080I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort
*
*  Description   : To test by changing the resolution from 720p to 576i for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1280X720P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1280X720P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576I and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort
*
*  Description   : To test by changing the resolution from 720p to 576p for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1280X720P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1280X720P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;    
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576P and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort
*
*  Description   : To test by changing the resolution from 720p to 1080i for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1920X1080I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1280X720P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;    
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORTt - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1920X1080I and RF_50HZ respectively */
                resolution_mode.resolution = DR_1920X1080I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort
*
*  Description   : To test by changing the resolution from 1080i to 576i for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576I.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;    
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576I and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort
*
*  Description   : To test by changing the resolution from 1080i to 576p for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;    
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORTt - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576P and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort
*
*  Description   : To test by changing the resolution from 1080i to 720p for HD 
*                  services in YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1280X720P.
*                   6)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/
STATUS RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;   
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1280X720P and RF_50HZ respectively */
                resolution_mode.resolution = DR_1280X720P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED == msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/*******************************************************************************
*  Function Name :  RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort
*
*  Description   :  Test case to set the resolution to 576i for HD Port, go to 
*                   stand by and come out of stand by and check the resolution
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got,
*                     APISetStandby() is called with STANDBY_MODE.
*                   6)If APISetStandby returns OK, call APIGetAVPortResolution
*                     with input parameter HDMI_AV_PORT.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED and the resolution mode is same as
*                     the resolution set before stand by the test case is passed
*                     or else the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got and if the resolution got is not 
*                           the same as as the resolution set.
*
*******************************************************************************/
STATUS RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    STATUS      standby_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    VIDEO_MODE  resol_mode_after_standby;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

               /* Sets the STB to Stand by mode */
               standby_status = APISetStandby(STANDBY_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                             "APISetStandby : !!!STANDBY_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }
               
               /* Sets the STB to normal mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                          "APISetStandby with OPERATING_MODE = NORMAL_MODE"));
               standby_status = APISetStandby(NORMAL_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                             "APISetStandby : !!!NORMAL_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }

               /* Gets the resolution set */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                          "APIGetAVPortResolution with Port=HDMI_AV_PORT"));
               resolution_status = APIGetAVPortResolution(HDMI_AV_PORT, 
                                                          &resol_mode_after_standby);
               if(OK != resolution_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                             "APIGetAVPortResolution : !!!Get Resolution - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
                    break;
               }

               if((resolution_mode.resolution == resol_mode_after_standby.resolution) &&
                  (resolution_mode.refresh_rate == resol_mode_after_standby.refresh_rate))
                {
                    ret_status = OK;
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                          "---resolution mode matched----"));
                }
                
               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/*******************************************************************************
*  Function Name :  RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort
*
*  Description   :  Test case to set the resolution to 576p for HD Port, go to 
*                   stand by and come out of stand by and check the resolution
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got,
*                     APISetStandby() is called with STANDBY_MODE.
*                   6)If APISetStandby returns OK, call APIGetAVPortResolution
*                     with input parameter HDMI_AV_PORT.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED and the resolution mode is same as
*                     the resolution set before stand by the test case is passed
*                     or else the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got and if the resolution got is not 
*                           the same as as the resolution set.
*
*******************************************************************************/
STATUS RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    STATUS      standby_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    VIDEO_MODE  resol_mode_after_standby;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

               /* Sets the STB to stand by mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                          "APISetStandby with OPERATING_MODE = STANDBY_MODE")); 
               standby_status = APISetStandby(STANDBY_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                             "APISetStandby : !!!STANDBY_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }

               /* Sets the STB to normal mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                          "APISetStandby with OPERATING_MODE = NORMAL_MODE"));
               standby_status = APISetStandby(NORMAL_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                             "APISetStandby : !!!NORMAL_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }

               /* Gets the resolution set */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                          "APIGetAVPortResolution for port=HDMI_AV_PORT"));
               resolution_status = APIGetAVPortResolution(HDMI_AV_PORT, 
                                                          &resol_mode_after_standby);
               if(OK != resolution_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                             "APIGetAVPortResolution : !!!Get Resolution - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
                    break;
               }

               if((resolution_mode.resolution == resol_mode_after_standby.resolution) &&
                  (resolution_mode.refresh_rate == resol_mode_after_standby.refresh_rate))
                {
                    ret_status = OK;
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                          "---resolution mode matched----"));
                }
                
               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/*******************************************************************************
*  Function Name :  RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort
*
*  Description   :  Test case to set the resolution to 720p for HD Port, go to 
*                   stand by and come out of stand by and check the resolution
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1280X720P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got,
*                     APISetStandby() is called with STANDBY_MODE.
*                   6)If APISetStandby returns OK, call APIGetAVPortResolution
*                     with input parameter HDMI_AV_PORT.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED and the resolution mode is same as
*                     the resolution set before stand by the test case is passed
*                     or else the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got and if the resolution got is not 
*                           the same as as the resolution set.
*
*******************************************************************************/
STATUS RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    STATUS      standby_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    VIDEO_MODE  resol_mode_after_standby;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1280X720P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

               /* Sets the STB to stand by mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                          "APISetStandby with OPERATING_MODE = STANDBY_MODE"));
               standby_status = APISetStandby(STANDBY_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                             "APISetStandby : !!!STANDBY_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }

               /* Sets the STB to normal mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                          "APISetStandby with OPERATING_MODE = NORMAL_MODE"));
               standby_status = APISetStandby(NORMAL_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                             "APISetStandby : !!!NORMAL_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }

               
               /* Gets the resolution set */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                          "APIGetAVPortResolution for port=HDMI_AV_PORT"));
               resolution_status = APIGetAVPortResolution(HDMI_AV_PORT, 
                                                          &resol_mode_after_standby);
               if(OK != resolution_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                             "APIGetAVPortResolution : !!!Get Resolution - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
                    break;
               }

               if((resolution_mode.resolution == resol_mode_after_standby.resolution) &&
                  (resolution_mode.refresh_rate == resol_mode_after_standby.refresh_rate))
                {
                    ret_status = OK;
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                          "---resolution mode matched----"));
                }              
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/*******************************************************************************
*  Function Name :  RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort
*
*  Description   :  Test case to set the resolution to 1080i for HD Port, go to 
*                   stand by and come out of stand by and check the resolution
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got,
*                     APISetStandby() is called with STANDBY_MODE.
*                   6)If APISetStandby returns OK, call APIGetAVPortResolution
*                     with input parameter HDMI_AV_PORT.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED and the resolution mode is same as
*                     the resolution set before stand by the test case is passed
*                     or else the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got and if the resolution got is not 
*                           the same as as the resolution set.
*
*******************************************************************************/
STATUS RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    STATUS      standby_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    VIDEO_MODE  resol_mode_after_standby;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

               /* Sets the STB to stand by mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                          "APISetStandby with OPERATING_MODE = STANDBY_MODE"));
               standby_status = APISetStandby(STANDBY_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                             "APISetStandby : !!!STANDBY_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }

               /* Sets the STB to normal mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                          "APISetStandby with OPERATING_MODE = NORMAL_MODE"));                        
               standby_status = APISetStandby(NORMAL_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                             "APISetStandby : !!!NORMAL_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }

               /* Gets the resolution set */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                          "APIGetAVPortResolution for port=HDMI_AV_PORT"));
               resolution_status = APIGetAVPortResolution(HDMI_AV_PORT, 
                                                          &resol_mode_after_standby);
               if(OK != resolution_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                             "APIGetAVPortResolution : !!!Get Resolution - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
                    break;
               }

               if((resolution_mode.resolution == resol_mode_after_standby.resolution) &&
                  (resolution_mode.refresh_rate == resol_mode_after_standby.refresh_rate))
               {
                    ret_status = OK;
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                          "---resolution mode matched----"));
               }
                
               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/*******************************************************************************
*  Function Name :  RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort
*
*  Description   :  Test case to set the resolution to 576i for YPrPb Port, go to 
*                   stand by and come out of stand by and check the resolution
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got,
*                     APISetStandby() is called with STANDBY_MODE.
*                   6)If APISetStandby returns OK, call APIGetAVPortResolution
*                     with input parameter YPrPb_AV_PORT.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED and the resolution mode is same as
*                     the resolution set before stand by the test case is passed
*                     or else the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got and if the resolution got is not 
*                           the same as as the resolution set.
*
*******************************************************************************/
STATUS RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    STATUS      standby_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    VIDEO_MODE  resol_mode_after_standby;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

               /* Sets the STB to stand by mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                          "APISetStandby OPERATING_MODE=STANDBY_MODE"));
               standby_status = APISetStandby(STANDBY_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                             "APISetStandby : !!!STANDBY_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }

               /* Sets the STB to normal mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                          "APISetStandby OPERATING_MODE=NORMAL_MODE"));
               standby_status = APISetStandby(NORMAL_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                             "APISetStandby : !!!NORMAL_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }
               
               /* Gets the set Resolution */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                          "APIGetAVPortResolution Port=YPrPb_AV_PORT"));
               resolution_status = APIGetAVPortResolution(YPrPb_AV_PORT, 
                                                          &resol_mode_after_standby);
               if(OK != resolution_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                             "APIGetAVPortResolution : !!!Get Resolution - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
                    break;
               }

               if((resolution_mode.resolution == resol_mode_after_standby.resolution) &&
                  (resolution_mode.refresh_rate == resol_mode_after_standby.refresh_rate))
                {
                    ret_status = OK;
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                          "---resolution mode matched----"));
                }
                
               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/*******************************************************************************
*  Function Name :  RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort
*
*  Description   :  Test case to set the resolution to 576p for YPrPb Port, go to 
*                   stand by and come out of stand by and check the resolution
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got,
*                     APISetStandby() is called with STANDBY_MODE.
*                   6)If APISetStandby returns OK, call APIGetAVPortResolution
*                     with input parameter YPrPb_AV_PORT.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED and the resolution mode is same as
*                     the resolution set before stand by the test case is passed
*                     or else the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got and if the resolution got is not 
*                           the same as as the resolution set.
*
*******************************************************************************/
STATUS RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    STATUS      standby_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    VIDEO_MODE  resol_mode_after_standby;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

               /* Sets the STB to stand by mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                          "APISetStandby OPERATING_MODE=STANDBY_MODE"));
               standby_status = APISetStandby(STANDBY_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                             "APISetStandby : !!!STANDBY_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }

               /* Sets the STB to stand by mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                          "APISetStandby OPERATING_MODE=NORMAL_MODE"));
               standby_status = APISetStandby(NORMAL_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                             "APISetStandby : !!!NORMAL_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }
               
               /* Gets the set Resolution */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                          "APIGetAVPortResolution Port=YPrPb_AV_PORT"));
               resolution_status = APIGetAVPortResolution(YPrPb_AV_PORT, 
                                                          &resol_mode_after_standby);
               if(OK != resolution_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                             "APIGetAVPortResolution : !!!Get Resolution - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
                    break;
               }

               if((resolution_mode.resolution == resol_mode_after_standby.resolution) &&
                  (resolution_mode.refresh_rate == resol_mode_after_standby.refresh_rate))
                {
                    ret_status = OK;
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                          "---resolution mode matched----"));
                }
                
               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/*******************************************************************************
*  Function Name :  RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort
*
*  Description   :  Test case to set the resolution to 720p for YPrPb Port, go to 
*                   stand by and come out of stand by and check the resolution
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1280X720P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got,
*                     APISetStandby() is called with STANDBY_MODE.
*                   6)If APISetStandby returns OK, call APIGetAVPortResolution
*                     with input parameter YPrPb_AV_PORT.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED and the resolution mode is same as
*                     the resolution set before stand by the test case is passed
*                     or else the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got and if the resolution got is not 
*                           the same as as the resolution set.
*
*******************************************************************************/
STATUS RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    STATUS      standby_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    VIDEO_MODE  resol_mode_after_standby;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

               /* Sets the STB to stand by mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                          "APISetStandby OPERATING_MODE=STANDBY_MODE"));
               standby_status = APISetStandby(STANDBY_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                             "APISetStandby : !!!STANDBY_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }

               /* Sets the STB to normal mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                          "APISetStandby OPERATING_MODE=NORMAL_MODE"));
               standby_status = APISetStandby(NORMAL_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                             "APISetStandby : !!!NORMAL_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }
               
               /* Gets the set Resolution */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                          "APIGetAVPortResolution Port=YPrPb_AV_PORT"));
               resolution_status = APIGetAVPortResolution(YPrPb_AV_PORT, 
                                                          &resol_mode_after_standby);
               if(OK != resolution_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                             "APIGetAVPortResolution : !!!Get Resolution - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
                    break;
               }

               if((resolution_mode.resolution == resol_mode_after_standby.resolution) &&
                  (resolution_mode.refresh_rate == resol_mode_after_standby.refresh_rate))
                {
                    ret_status = OK;
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                          "---resolution mode matched----"));
                }
                
               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/*******************************************************************************
*  Function Name :  RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort
*
*  Description   :  Test case to set the resolution to 1080i for YPrPb Port, go 
*                   to stand by and come out of stand by and check the resolution
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the 
*                     YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got,
*                     APISetStandby() is called with STANDBY_MODE.
*                   6)If APISetStandby returns OK, call APIGetAVPortResolution
*                     with input parameter YPrPb_AV_PORT.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED and the resolution mode is same as
*                     the resolution set before stand by the test case is passed
*                     or else the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got and if the resolution got is not 
*                           the same as as the resolution set.
*
*******************************************************************************/
STATUS RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    STATUS      standby_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    VIDEO_MODE  resol_mode_after_standby;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

               /* Sets the STB to stand by mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                          "APISetStandby OPERATING_MODE=STANDBY_MODE"));
               standby_status = APISetStandby(STANDBY_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                             "APISetStandby : !!!STANDBY_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }

               /* Sets the STB to normal mode */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                          "APISetStandby OPERATING_MODE=NORMAL_MODE"));
               standby_status = APISetStandby(NORMAL_MODE);
               if(OK != standby_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                             "APISetStandby : !!!NORMAL_MODE - Failed!!!, standby_status:[0x%x]",\
                             standby_status));           
                    break;
               }
               
               /* Gets the set Resolution */
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                          "APIGetAVPortResolution Port=YPrPb_AV_PORT"));
               resolution_status = APIGetAVPortResolution(YPrPb_AV_PORT, 
                                                          &resol_mode_after_standby);
               if(OK != resolution_status)
               {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                             "APIGetAVPortResolution : !!!Get Resolution - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
                    break;
               }

               if((resolution_mode.resolution == resol_mode_after_standby.resolution) &&
                  (resolution_mode.refresh_rate == resol_mode_after_standby.refresh_rate))
                {
                    ret_status = OK;
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                          "---resolution mode matched----"));
                }
                
               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_041_SetResolTo576iTwiceInHDPort
*
*  Description   : To test by setting the resolution to 576i twice in 
*                  HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576I.
*                   6)EV_RESOLUTION_CHANGED event is not posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is not
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is not
*                           got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is got.
*
******************************************************************************/
STATUS RESOLUTION_041_SetResolTo576iTwiceInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_041_SetResolTo576iTwiceInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576I and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED != msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event not Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_041_SetResolTo576iTwiceInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_041_SetResolTo576iTwiceInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_042_SetResolTo576pTwiceInHDPort
*
*  Description   : To test by setting the resolution to 576p twice in 
*                  HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576P.
*                   6)EV_RESOLUTION_CHANGED event is not posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is not
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is not
*                           got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is got.
*
******************************************************************************/
STATUS RESOLUTION_042_SetResolTo576pTwiceInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_042_SetResolTo576pTwiceInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576P and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED != msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event not Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_042_SetResolTo576pTwiceInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_042_SetResolTo576pTwiceInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_043_SetResolTo720pTwiceInHDPort
*
*  Description   : To test by setting the resolution to 720p twice in 
*                  HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1280X720P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1280X720P.
*                   6)EV_RESOLUTION_CHANGED event is not posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is not
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is not
*                           got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is got.
*
******************************************************************************/
STATUS RESOLUTION_043_SetResolTo720pTwiceInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_043_SetResolTo720pTwiceInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1280X720P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1280X720P and RF_50HZ respectively */
                resolution_mode.resolution = DR_1280X720P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED != msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event not Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_043_SetResolTo720pTwiceInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_043_SetResolTo720pTwiceInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_044_SetResolTo1080iTwiceInHDPort
*
*  Description   : To test by setting the resolution to 1080i twice in 
*                  HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1920X1080I.
*                   6)EV_RESOLUTION_CHANGED event is not posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is not
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is not
*                           got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is got.
*
******************************************************************************/
STATUS RESOLUTION_044_SetResolTo1080iTwiceInHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1920X1080I and RF_50HZ respectively */
                resolution_mode.resolution = DR_1920X1080I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
                resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED != msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event not Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_044_SetResolTo1080iTwiceInHDPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_044_SetResolTo1080iTwiceInHDPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort
*
*  Description   : To test by setting the resolution to 576i twice in 
*                  YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576I.
*                   6)EV_RESOLUTION_CHANGED event is not posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is not
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is not
*                           got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is got.
*
******************************************************************************/
STATUS RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576I and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576I and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED != msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : EV_RESOLUTION_CHANGED - Event not Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort
*
*  Description   : To test by setting the resolution to 576p twice in 
*                  YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_720X576P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_720X576P.
*                   6)EV_RESOLUTION_CHANGED event is not posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is not
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is not
*                           got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is got.
*
******************************************************************************/
STATUS RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_720X576P and RF_50HZ respectively */
    resolution_mode.resolution = DR_720X576P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_720X576P and RF_50HZ respectively */
                resolution_mode.resolution = DR_720X576P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_720X576P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_720X576P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED != msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : EV_RESOLUTION_CHANGED - Event not Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_720X576P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}



/******************************************************************************
*  Function Name :  RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort
*
*  Description   : To test by setting the resolution to 720p twice in 
*                  YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1280X720P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1280X720P.
*                   6)EV_RESOLUTION_CHANGED event is not posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is not
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is not
*                           got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is got.
*
******************************************************************************/
STATUS RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1280X720P and RF_50HZ respectively */
    resolution_mode.resolution = DR_1280X720P;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1280X720P and RF_50HZ respectively */
                resolution_mode.resolution = DR_1280X720P;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1280X720P and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1280X720P in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED != msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : EV_RESOLUTION_CHANGED - Event not Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_1280X720P : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}


/******************************************************************************
*  Function Name :  RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort
*
*  Description   : To test by setting the resolution to 1080i twice in 
*                  YPrPb_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the YPrPb_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the YPrPb_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_1920X1080I.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Once the EV_RESOLUTION_CHANGED event is got, again
*                     APISetAVPortResolution is called with resolution 
*                     DR_1920X1080I.
*                   6)EV_RESOLUTION_CHANGED event is not posted to APP_EV_QUEUE.
*                   7)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is not
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is not
*                           got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is got.
*
******************************************************************************/
STATUS RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_1920X1080I;
    resolution_mode.refresh_rate = RF_50HZ;
    
    do
    {
        /* Enabling YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                          "APIEnableAVOutputPort with port=YPrPb_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(YPrPb_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                             "APIEnableAVOutputPort : !!!Enable YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the YPrPb_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                          "APIGetAVOutputPortStatus for port=YPrPb_AV_PORT"));        
        resolution_status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                             "APIGetAVOutputPortStatus : !!!Status of YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
            resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }

            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));

                /* Initialising the resolution and refresh_rate members of VIDEO_MODE
                 * sructure to DR_1920X1080I and RF_50HZ respectively */
                resolution_mode.resolution = DR_1920X1080I;
                resolution_mode.refresh_rate = RF_50HZ;

                /* Set Resolution */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                          "APISetAVPortResolution with resolution=DR_1920X1080I and refresh_rate=RF_50HZ, Port=YPrPb_AV_PORT"));
                resolution_status = APISetAVPortResolution(YPrPb_AV_PORT, resolution_mode);
                if(OK != resolution_status)
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to DR_1920X1080I in YPrPb_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                    break;
                }

                /* Check the event posted by APISetAVPortResolution */
                msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
                if(EV_RESOLUTION_CHANGED != msg)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : EV_RESOLUTION_CHANGED - Event not Recieved, msg:[%u]", msg));
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event Recieved!!, msg:[%u]", msg));
                }               
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                                 "Resolution Event From Core for DR_1920X1080I : !!!Event not Recieved!!, msg:[%u]", msg));
            }
        }        
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                          "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort", \
                          "!!!Test Case Failed!!!"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,\
                     "RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort",\
                     "ret_status : 0x%x", ret_status));

    return(ret_status);
}

/******************************************************************************
*  Function Name :  RESOLUTION_049_SetResolutionTo4KHDPort
*
*  Description   : To test by setting the resolution to 4Kp for HD services in
*                  HDMI_AV_PORT.
*                  [Steps]:
*                   1)APIEnableAVOutputPort is called to enable the HDMI_AV_PORT.
*                   2)If APIEnableAVOutputPort returns OK, 
*                     APIGetAVOutputPortStatus is called to get the status of 
*                     the HDMI_AV_PORT.
*                   3)If APIGetAVOutputPortStatus returns OK and the BOOLEAN 
*                     variable is set to TRUE, APISetAVPortResolution is 
*                     called to set the resolution. The resolution to be set is
*                     DR_3840X2160P.
*                   4)When the resolution is set EV_RESOLUTION_CHANGED event
*                     is posted to APP_EV_QUEUE.
*                   5)Using OSQPend() read the events being posted to
*                     APP_EV_QUEUE from CORE, if the event read is 
*                     EV_RESOLUTION_CHANGED the test case is passed or else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes and expected event is got.
*                           NOT_OK if anyone of the API fails and the expected
*                           event is not got.
*
******************************************************************************/

STATUS RESOLUTION_049_SetResolutionTo4KHDPort()
{
    BOOLEAN     port_status;
    STATUS      ret_status = NOT_OK;
    STATUS      resolution_status = NOT_OK;
    ULONG       msg;    
    VIDEO_MODE  resolution_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,              \
                      "RESOLUTION_049_SetResolutionTo4KHDPort",      \
                      "Entry"));

    /* Initialising the resolution and refresh_rate members of VIDEO_MODE
     * structure to DR_1920X1080I and RF_50HZ respectively */
    resolution_mode.resolution = DR_3840X2160P;
    resolution_mode.refresh_rate = RF_50HZ;
     
    do
    {
        /* Enabling HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_049_SetResolutionTo4KHDPort", \
                          "APIEnableAVOutputPort with port=HDMI_AV_PORT, TRUE"));
        resolution_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_049_SetResolutionTo4KHDPort", \
                             "APIEnableAVOutputPort : !!!Enable HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]",\
                             resolution_status));           
            break;
        }

        /* Get the status of the HDMI_AV_PORT */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_049_SetResolutionTo4KHDPort", \
                          "APIGetAVOutputPortStatus for port=HDMI_AV_PORT"));
        resolution_status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &port_status);
        if(OK != resolution_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_049_SetResolutionTo4KHDPort", \
                             "APIGetAVOutputPortStatus : !!!Status of HDMI Port - Failed!!!, resolution_status:[0x%x], port_status:[%d]", \
                              resolution_status, port_status));
            break;
        }

        if(TRUE == port_status)
        {
            /* Set Resolution */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_049_SetResolutionTo4KHDPort", \
                          "APISetAVPortResolution with resolution=DR_3840X2160P and refresh_rate=RF_50HZ, Port=HDMI_AV_PORT"));
            resolution_status = APISetAVPortResolution(HDMI_AV_PORT, resolution_mode);
            if(OK != resolution_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_049_SetResolutionTo4KHDPort", \
                                 "APISetAVPortResolution : !!!Set Resolution to 4K in HDMI_AV_PORT - Failed!!!, resolution_status:[0x%x]", \
                                 resolution_status));
                break;
            }
                            
            /* Check the event posted by APISetAVPortResolution */
            msg = Test_RESOLUTION_OSQPendOnResolutionEventsFromCore();
            if(EV_RESOLUTION_CHANGED == msg)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_049_SetResolutionTo4KHDPort", \
                                 "Resolution Event From Core : EV_RESOLUTION_CHANGED - Event Recieved, msg:[%u]", msg));
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                                 "RESOLUTION_049_SetResolutionTo4KHDPort", \
                                 "Resolution Event From Core : !!!Event not Recieved!!, msg:[%u]", msg));
            }            
        }            
    }while(FALSE);

    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_049_SetResolutionTo4KHDPort", \
                                 "---Test Case Passed---"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                                 "RESOLUTION_049_SetResolutionTo4KHDPort", \
                                 "!!!Test Case Failed!!!"));
    }
        

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, \
                     "RESOLUTION_049_SetResolutionTo4KHDPort", 
                     "ret_status:[0x%x]", ret_status));

    return(ret_status);
}

/******************************************************************************
*  Function Name :  RESOLUTION_050_Disable_EDID_Preference
*
*  Description   : To test by setting the EEDID override mode to FALSE
*                  [Steps]:
*                   1) Call APISetEEDIDPreference with mode as FALSE
*                   2) If it returns Status as OK, test case passes else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes 
*                           NOT_OK if anyone of the API fails
*
******************************************************************************/


STATUS RESOLUTION_050_Disable_EDID_Preference()
{
    STATUS status = ERROR;
	UBYTE mode = 0;
	DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
						 "RESOLUTION_050_Disable_EDID_Preference", "Entry"));

	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                          "RESOLUTION_050_Disable_EDID_Preference", \
                          "APISetEEDIDPreference with mode= 0"));
	status = APISetEEDIDPreference(mode);

    if(OK != status)
    {
       DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
                             "RESOLUTION_050_Disable_EDID_Preference", \
                             "APISetEEDIDPreference : !!!Mode 0 - Failed!!!, status:[0x%x]",\
                             status));     
    }
        


	return status;


}

/******************************************************************************
*  Function Name :  RESOLUTION_051_Enable_EDID_Preference
*
*  Description   : To test by setting the EEDID override mode to TRUE
*                  [Steps]:
*                   1) Call APISetEEDIDPreference with mode as FALSE
*                   2) If it returns Status as OK, test case passes else
*                     the test case fails.
*
*  Param         : NONE.
*
*  Returns       : status - OK / NOT_OK.
*                           OK if all the API passes 
*                           NOT_OK if anyone of the API fails
*
******************************************************************************/

STATUS RESOLUTION_051_Enable_EDID_Preference()
{
    
	STATUS status = ERROR;
		UBYTE mode = 1;
		DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
							 "RESOLUTION_051_Enable_EDID_Preference", "Entry"));
	
		DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
							  "RESOLUTION_051_Enable_EDID_Preference", \
							  "APISetEEDIDPreference with mode= 1"));
		status = APISetEEDIDPreference(mode);
	
		if(OK != status)
		{
		   DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, \
								 "RESOLUTION_051_Enable_EDID_Preference", \
								 "APISetEEDIDPreference : !!!Mode 1 - Failed!!!, status:[0x%x]",\
								 status));	   
		}
			
	
	    return status;
	    

}


/*lint -e506*/
/* STATIC FUNCTION IMPLEMENTATIONS */
/*******************************************************************************
*  Function Name :  Test_RESOLUTION_OSQPendOnResolutionEventsFromCore
*
*  Description   :  Check the event posted by APISetAVPortResolution
*
*  Param[in]     :  ULONG system_time [gives the current system time].
*
*  Returns       :  EV_RESOLUTION_CHANGED - This event will be returned if the
*                                           resolution is set.
*                   EV_HDMI_DVI_INCOMPATIBLE_RESOLUTION - This event will be
*                                           returned if the resolution is not
*                                           set.                   
*
*******************************************************************************/
static ULONG Test_RESOLUTION_OSQPendOnResolutionEventsFromCore()
{
    UBYTE   err;
    ULONG   loop_time = 0;
    ULONG   system_time;
    OSMsg   *msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "Test_RESOLUTION_OSQPendOnResolutionEventsFromCore",\
                     "Entry"));

     /* get the current system time */
     system_time = OSTimeGet();
     DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                     "Test_RESOLUTION_OSQPendOnResolutionEventsFromCore",\
                     "system_time:[%u]", system_time));

    do
    {
        /* Get the current system time */
        loop_time = OSTimeGet();        

        /*pending on resolution change event - EV_RESOLUTION_CHANGED*/
        msg = OSQPend(APP_EV_QUEUE, 0, &err);
        if(EV_RESOLUTION_CHANGED == (msg->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,\
                           "Test_RESOLUTION_OSQPendOnResolutionEventsFromCore",\
                           "APISetAVPortResolution - EV_RESOLUTION_CHANGED"));
            break;
        }
        else if(EV_HDMI_DVI_INCOMPATIBLE_RESOLUTION == (msg->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, \
                            "Test_RESOLUTION_OSQPendOnResolutionEventsFromCore",\
                            "APISetAVPortResolution - EV_HDMI_DVI_INCOMPATIBLE_RESOLUTION"));
            break;
        }
        else if(loop_time >= (system_time + TEST_RESOLUTION_TIME_TO_READ_EXPECTED_EVENT))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,\
                            "Test_RESOLUTION_OSQPendOnResolutionEventsFromCore",\
                            "APISetAVPortResolution - !!!Event FAILED!!!"));
            break;
        }
    }while(TRUE);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, \
                     "Test_RESOLUTION_OSQPendOnResolutionEventsFromCore", \
                     "msg->msg_ev:[%d]", msg->msg_ev));

    return (msg->msg_ev);
}


