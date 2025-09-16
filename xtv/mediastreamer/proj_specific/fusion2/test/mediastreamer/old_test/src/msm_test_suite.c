/*
 *   Copyright (c) NDS Limited 2006
 * 
 *   P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 *   The copyright of this code and related documentation together with
 *   any other associated intellectual property rights are vested in
 *   NDS Limited and may not be used except in accordance with the terms
 *   of the licence that you have entered into with NDS Limited.
 *   Use of this material without an express licence from NDS Limited
 *   shall be an infringement of copyright and any other intellectual
 *   property rights that may be incorporated with this material.
 */

#include <stdio.h>
#include <stdlib.h>

/**********************************************/
/** Add by JMR : 18/05/09                    **/
/**********************************************/
#include "sys/mount.h"
#include "userinput.h"
#include <sys/stat.h>
#include <unistd.h>
#include "Automated.h"
#include "ms.h"


/* #include <nds/xstd.h> */
/**
   #define __TH_FULL_TEST_SPEED_500_MANAGED 
   #define __TH_FULL_TEST_SPEED_0_MANAGED 
   #define __TH_FULL_TEST_SPEED_MINUS_500_MANAGED 
   #define __TH_FULL_TEST_NEGATIVE_SPEED_MANAGED
   #define __TH_FULL_TEST_XCON_INFO_IMPLEMENTED
   #define __TH_FULL_TEST_MONITOR_IMPLEMENTED
   #define __TH_FULL_TEST_LIVE_CLIENT_IMPLEMENTED
   #define __TH_FULL_TEST_OUT_OF_BOUNDARY_POSITION
**/
#define __TH_FILE_MID_LOCATION 300000
#define TIMEOUT 2
int32_t addMSMTests(CU_pSuite pSuite);
void testNotificationManagement(void);
void testLocalPlayBackManagement(void);
void testSpeedWithLocalPlayback(void);
void testPositionWithLocalPlayback(void);
void testServerPlayBackManagement(void);
void testFramesAdvancedECWithLocalPlayback(void);
void testFramesAdvancedWithLocalPlayback(void);
void testItemControlWithLocalPlayBack (void) ;
void testGetXconInfoWithLocalPlayBack(void);
void testMonitorWithLocalPlayBack(void);
void testPositionECWithLocalPlayback(void);
void testClientLiveManagement(void);

extern void UserInputKeyPressedSim (int );
extern void CallSetPosition (MS_REF_POINT, int);
extern void CallAddMonitor (MS_MONITOR, MS_MONITOR_HANDLE);
extern void CallRemoveMonitor (MS_MONITOR_HANDLE);
extern void CallGetXconInfo (void);
extern int CallItemControlComponent (MS_COMPONENT_TYPE,XBOOL);
extern void CallFramesAdvanced ( XBOOL, XULONG);
extern void CallSetSpeed (int);
extern void CallGetPosition (void);
extern void CallGetSpeed (void);
extern void MSItemEvent(XCONNECTION,	const MS_ITEM_EVENT *);
extern void MSEofReached(XCONNECTION	,XBOOL);
extern void MSPrivateDataReached (XCONNECTION ,XLONG, XULONG,int, const void *);
extern void MSStateChanged(XCONNECTION,MS_STATUS ,MS_ITEM_STATE);
extern void MSSpeedSet(XCONNECTION, XBOOL, MS_STATUS, XLONG);
extern void MSPositionSet(XCONNECTION, XBOOL,MS_STATUS, XULONG);
extern void MSFramesAdvanced (XCONNECTION, MS_STATUS);


typedef void (*PtrFctTest_t) (void);

typedef struct ItemTest_Tag
{
  PtrFctTest_t PtrFct;
  char *Title;
} ItemTest_t;



ItemTest_t ListTests[] = {
  {testNotificationManagement            ,"testNotificationManagement"},
  {testLocalPlayBackManagement           ,"testLocalPlayBackManagement"} ,
  {testPositionECWithLocalPlayback       ,"testPositionECWithLocalPlayback"},
  {testFramesAdvancedECWithLocalPlayback ,"testFramesAdvancedECWithLocalPlayback"},
  {testClientLiveManagement              ,"testClientLiveManagement"},
  {testMonitorWithLocalPlayBack          ,"testMonitorWithLocalPlayBack"},
  {testPositionWithLocalPlayback         ,"testPositionWithLocalPlayback"} ,
  {testSpeedWithLocalPlayback            ,"testSpeedWithLocalPlayback"},
  {testFramesAdvancedWithLocalPlayback   ,"testFramesAdvancedWithLocalPlayback"},
  {testGetXconInfoWithLocalPlayBack      ,"testGetXconInfoWithLocalPlayBack"},

  {testItemControlWithLocalPlayBack      ,"testItemControlWithLocalPlayBack"}

};

#define __MSTEST_NTFY_FRAMESADVANCED      0
#define __MSTEST_NTFY_STATECHANGED        1
#define __MSTEST_NTFY_SPEEDSET            2
#define __MSTEST_NTFY_POSITIONSET         3
#define __MSTEST_NTFY_PRIVATEDATAREACHED  4
#define __MSTEST_NTFY_EOFREACHED          5
#define __MSTEST_NTFY_ITEMEVENT           6
#define __MSTEST_NTFY_XCON_INFO           7
#define __MSMTEST_MIDDLE_LOCATION         300000

int32_t gMsTestNtfyValue [] = {XFALSE,XFALSE,XFALSE,XFALSE,XFALSE,XFALSE,XFALSE, XFALSE};
int32_t gMsTestNtfyMask  [] = {XFALSE,XFALSE,XFALSE,XFALSE,XFALSE,XFALSE,XFALSE, XFALSE};
uint32_t gMsTestNbNNtfyFrameAdvanced = 0;
uint32_t gMsTestNbNNtfyState         = 0;
uint32_t gMsTestNbNNtfySpeed         = 0;
uint32_t gMsTestNbNNtfyPosition      = 0;
uint32_t gMsTestNbNNtfyPrivateData   = 0;
uint32_t gMsTestNbNNtfyEOF           = 0;
MS_STATUS gMsTestNtfyStatus[8][10] ;
MS_ITEM_STATE gMsTestNbNNtfyStateValue[10];
int32_t  gMsTestNbNNtfySpeedValue[10];
uint32_t gMsTestNbNNtfySpeedIsSetValue[10];
uint32_t gMsTestNbNNtfyPositionValue[10];
uint32_t gMsTestNbNNtfyPositionIsSetValue[10];
uint32_t gMsTestNbNNtfyEOFValue [10];

void MSTestNtfyFramesAdvanced     (XCONNECTION xcon, MS_STATUS status);
void MSTestNtfyStateChanged       (XCONNECTION xcon, MS_STATUS status, MS_ITEM_STATE newState);
void MSTestNtfySpeedSet           (XCONNECTION xcon, XBOOL is_set, MS_STATUS status, XLONG  speed);
void MSTestNtfyPositionSet        (XCONNECTION xcon, XBOOL is_set,MS_STATUS  status, XULONG position);
void MSTestNtfyPrivateDataReached (XCONNECTION xcon, XLONG ref_high, XULONG ref_low, int size, const void *data); 
void MSTestNtfyEOFReached         (XCONNECTION xcon, XBOOL	is_eof); 
void MSTestNtfyItemEvent          (XCONNECTION xcon, const MS_ITEM_EVENT *p_event);
void MSTestNtfyGetXconInfo        (XCONNECTION xcon, MS_STATUS	status, XLONG packetSize);
void MSTestNtfyInit (void);


int  MSTestNtfyCheck (void);


/***********************************************************************************************/
/**                                      TEST OF ERROR CODE                                   **/
/***********************************************************************************************/

/*********************/
/* HANDLE MANAGEMENT */
/*********************/
void testNotificationManagement(void)
{
  /*******************************************************************************/
  /**        TEST : testNotificationManagement                                  **/
  /*******************************************************************************/
  /**  AIM : Test Registering management                                        **/
  /**                                                                           **/
  /** REQ1   : Check that no error code is returned with fct = NULL             **/
  /**          (not registered)                                                 **/
  /** REQ2   : Check that an error code is returned when the registering is     **/
  /**          called more than once                                            **/
  /*******************************************************************************/
  
  MS_STATUS  lStat     ;
  uint32_t   lIteration; 
  printf ("-I : **********************************\n");
  printf ("-I : **  testNotificationManagement  **\n");
  printf ("-I : **********************************\n");
  memset (gMsTestNtfyValue, XFALSE, sizeof (gMsTestNtfyValue));
  memset (gMsTestNtfyMask , XFALSE, sizeof (gMsTestNtfyMask));

  /**>> MS_RegisterNfyState << **/
  printf ("-I : Call MS_RegisterNfyState with func = NULL\n");
  lStat = MS_RegisterNfyState(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyState with func = NULL\n");
  lStat = MS_RegisterNfyState(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyState with func != NULL\n");
  lStat = MS_RegisterNfyState(MSTestNtfyStateChanged);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyState with func != NULL\n");
  lStat = MS_RegisterNfyState(MSTestNtfyStateChanged);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  printf ("-I : Call MS_RegisterNfyState with func = NULL\n");
  lStat = MS_RegisterNfyState(XNULL);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  /**<< MS_RegisterNfyState >> **/

  /**>> MS_RegisterNfySpeed << **/
  printf ("-I : Call MS_RegisterNfySpeed with func = NULL\n");
  lStat = MS_RegisterNfySpeed(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfySpeed with func = NULL\n");
  lStat = MS_RegisterNfySpeed(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfySpeed with func != NULL\n");
  lStat = MS_RegisterNfySpeed(MSTestNtfySpeedSet);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfySpeed with func != NULL\n");
  lStat = MS_RegisterNfySpeed(MSTestNtfySpeedSet);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  printf ("-I : Call MS_RegisterNfySpeed with func = NULL\n");
  lStat = MS_RegisterNfySpeed(XNULL);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  /**<< MS_RegisterNfySpeed >> **/
  
  
  /**>> MS_RegisterNfyPosition << **/
  printf ("-I : Call MS_RegisterNfyPosition with func = NULL\n");
  lStat = MS_RegisterNfyPosition(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyPosition with func = NULL\n");
  lStat = MS_RegisterNfyPosition(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyPosition with func != NULL\n");
  lStat = MS_RegisterNfyPosition(MSTestNtfyPositionSet);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyPosition with func != NULL\n");
  lStat = MS_RegisterNfyPosition(MSTestNtfyPositionSet);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  printf ("-I : Call MS_RegisterNfyPosition with func = NULL\n");
  lStat = MS_RegisterNfyPosition(XNULL);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  /**<< MS_RegisterNfyPosition >> **/


  /**>> MS_RegisterNfyFramesAdvanced << **/
  printf ("-I : Call MS_RegisterNfyFramesAdvanced with func = NULL\n");
  lStat = MS_RegisterNfyFramesAdvanced(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyFramesAdvanced with func = NULL\n");
  lStat = MS_RegisterNfyFramesAdvanced(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyFramesAdvanced with func != NULL\n");
  lStat = MS_RegisterNfyFramesAdvanced(MSTestNtfyFramesAdvanced);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyFramesAdvanced with func != NULL\n");
  lStat = MS_RegisterNfyFramesAdvanced(MSTestNtfyFramesAdvanced);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  printf ("-I : Call MS_RegisterNfyFramesAdvanced with func = NULL\n");
  lStat = MS_RegisterNfyFramesAdvanced(XNULL);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  /**<< MS_RegisterNfyFramesAdvanced >> **/


  /**>> MS_RegisterNfyPosition << **/
  printf ("-I : Call MS_RegisterNfyPrivateData with func = NULL\n");
  lStat = MS_RegisterNfyPrivateData(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyPrivateData with func = NULL\n");
  lStat = MS_RegisterNfyPrivateData(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyPrivateData with func != NULL\n");
  lStat = MS_RegisterNfyPrivateData(MSTestNtfyPrivateDataReached);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyPrivateData with func != NULL\n");
  lStat = MS_RegisterNfyPrivateData(MSTestNtfyPrivateDataReached);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  printf ("-I : Call MS_RegisterNfyPrivateData with func = NULL\n");
  lStat = MS_RegisterNfyPrivateData(XNULL);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  /**<< MS_RegisterNfyPrivateData >> **/

  /**>> MS_RegisterNfyPrivateData << **/
  printf ("-I : Call MS_RegisterNfyEOF with func = NULL\n");
  lStat = MS_RegisterNfyEOF(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyEOF with func = NULL\n");
  lStat = MS_RegisterNfyEOF(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyEOF with func != NULL\n");
  lStat = MS_RegisterNfyEOF(MSTestNtfyEOFReached);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyEOF with func != NULL\n");
  lStat = MS_RegisterNfyEOF(MSTestNtfyEOFReached);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  printf ("-I : Call MS_RegisterNfyEOF with func = NULL\n");
  lStat = MS_RegisterNfyEOF(XNULL);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  /**<< MS_RegisterNfyEOF >> **/


  /**>> MS_RegisterNfyItemEvent << **/
  printf ("-I : Call MS_RegisterNfyItemEvent with func = NULL\n");
  lStat = MS_RegisterNfyItemEvent(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyItemEvent with func = NULL\n");
  lStat = MS_RegisterNfyItemEvent(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyItemEvent with func != NULL\n");
  lStat = MS_RegisterNfyItemEvent(MSTestNtfyItemEvent);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfyItemEvent with func != NULL\n");
  lStat = MS_RegisterNfyItemEvent(MSTestNtfyItemEvent);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  printf ("-I : Call MS_RegisterNfyItemEvent with func = NULL\n");
  lStat = MS_RegisterNfyItemEvent(XNULL);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  /**<< MS_RegisterNfyItemEvent >> **/

  /**>> MS_RegisterNfyXconInfo << **/
  printf ("-I : Call MS_RegisterNfySpeed with func = NULL\n");
  lStat = MS_RegisterNfyXConInfo(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfySpeed with func = NULL\n");
  lStat = MS_RegisterNfyXConInfo(XNULL);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfySpeed with func != NULL\n");
  lStat = MS_RegisterNfyXConInfo(MSTestNtfyGetXconInfo);
  CU_ASSERT(lStat == MS_STATUS_OK);
  printf ("-I : Call MS_RegisterNfySpeed with func != NULL\n");
  lStat = MS_RegisterNfyXConInfo(MSTestNtfyGetXconInfo);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  printf ("-I : Call MS_RegisterNfySpeed with func = NULL\n");
  lStat = MS_RegisterNfyXConInfo(XNULL);
  CU_ASSERT(lStat == MS_STATUS_ERROR);
  /**<< MS_RegisterNfyXconInfo >> **/

  printf ("-I : Check Notification raising \n");

  for (lIteration = 0; lIteration < (sizeof (gMsTestNtfyValue) / sizeof (gMsTestNtfyValue[0])); lIteration ++)
    {
      CU_ASSERT(gMsTestNtfyValue[lIteration] == gMsTestNtfyMask[lIteration]);
    }
  
  printf("\n\n");
}
/** ------------------------------------------------------------------------------- **/
void testFramesAdvancedECWithLocalPlayback()
{
  /*******************************************************************************/
  /**        TEST : testFramesAdvancedECWithLocalPlayback                       **/
  /*******************************************************************************/
  /**  AIM : This test allows to check Frames Advanced Managed (Error Case)     **/
  /**                                                                           **/
  /** REQ1   : Check Frames Advanced in Configured and Running Mode with Speed  **/
  /**          >= 1000                                                          **/
  /** REQ2   : Check Frames Advanced in Configured and Running Mode with Speed  **/
  /**          <= -1000                                                         **/
  /** REQ3   : Check with isFoward = XTRUE                                      **/
  /** REQ4   : Check with isFoward = XFALSE                                     **/
  /*******************************************************************************/
  int32_t  lValue;

  int32_t  lSpeed[2]       =  {1000, -1000};
  
  int32_t  lIteration       = 0;

  printf ("-I : **********************************\n");
  printf ("-I : **  testSpeedWithLocalPlayback  **\n");
  printf ("-I : **********************************\n");

  printf ("-I : Create an Item = Local PlayBack\n");
  MSTestNtfyInit ();
  printf ("-I : Check Notification raising \n");
  
  /************************************************************************/
  /**            CREATE AND CONFIGURED AN ITEM                           **/
  /************************************************************************/
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ZERO);
  
  printf ("-I : Select a file to be played\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ONE);
  sleep (TIMEOUT);
  
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 2);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_OPENED);
  CU_ASSERT(gMsTestNbNNtfyStateValue[1] == MS_ITEM_PREPARED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][1] == MS_STATUS_OK);
  
  
  /************************************************************************/
  /**            RUN ITEM                                                **/
  /************************************************************************/
  printf ("-I : Run file selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_FIVE);
  sleep (TIMEOUT);
  
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_RUNNING);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  
  /************************************************************************/
  /**            CHANGE CURRENT SPEED                                    **/
  /************************************************************************/
  printf ("-I : Set current speed\n");
  
  MSTestNtfyInit ();
  CallSetSpeed (lSpeed[0]);
  sleep (5);
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_SPEEDSET] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfySpeed == 1);
  CU_ASSERT(gMsTestNbNNtfySpeedValue[0] == lSpeed[0]);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_SPEEDSET][0] == MS_STATUS_OK);

  MSTestNtfyInit ();
  CallFramesAdvanced ( 0,1);
  sleep (TIMEOUT);

  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_FRAMESADVANCED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyFrameAdvanced == 1);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_FRAMESADVANCED][0] == MS_STATUS_ERROR);

  MSTestNtfyInit ();
  CallFramesAdvanced ( 1,1);
  sleep (TIMEOUT);

  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_FRAMESADVANCED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyFrameAdvanced == 1);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_FRAMESADVANCED][0] == MS_STATUS_ERROR);

#ifdef __TH_FULL_TEST_NEGATIVE_SPEED_MANAGED
  /************************************************************************/
  /**            CHANGE CURRENT SPEED                                    **/
  /************************************************************************/
  printf ("-I : Set current speed\n");
  
  MSTestNtfyInit ();
  CallSetSpeed (lSpeed[1]);
  sleep (TIMEOUT);
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_SPEEDSET] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfySpeed == 1);
  CU_ASSERT(gMsTestNbNNtfySpeedValue[0] == lSpeed[1]);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_SPEEDSET][0] == MS_STATUS_OK);

  MSTestNtfyInit ();
  CallFramesAdvanced (0,1);
  sleep (TIMEOUT);
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_FRAMESADVANCED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyFrameAdvanced == 1);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_FRAMESADVANCED][0] == MS_STATUS_ERROR);

  MSTestNtfyInit ();
  CallFramesAdvanced ( 1,1);
  sleep (TIMEOUT);

  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_FRAMESADVANCED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyFrameAdvanced == 1);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_FRAMESADVANCED][0] == MS_STATUS_ERROR);
#endif
  /************************************************************************/
  /**            CHANGE CURRENT SPEED                                    **/
  /************************************************************************/
  printf ("-I : Set current speed\n");
  
  MSTestNtfyInit ();
  CallSetSpeed (lSpeed[0]);
  sleep (TIMEOUT);
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_SPEEDSET] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfySpeed == 1);
  CU_ASSERT(gMsTestNbNNtfySpeedValue[0] == lSpeed[0]);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_SPEEDSET][0] == MS_STATUS_OK);

  /************************************************************************/
  /**            CLOSED AN ITEM                                          **/
  /************************************************************************/
  printf ("-I : Stop Item selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_NINE);
  sleep (TIMEOUT);
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_CLOSED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  

}


void testPositionECWithLocalPlayback()
{  
  /*******************************************************************************/
  /**        TEST : testPositionWithLocalPlayback                               **/
  /*******************************************************************************/
  /**  AIM : This test allows to check Reading pointer management               **/
  /**                                                                           **/
  /** REQ1   : Check MS_REF_POINT_START, MS_REF_POINT_END, MS_REF_POINT_CURRENT **/
  /**          parameters                                                       **/
  /** REQ2   : Check that set pos can be called in configured and running state **/
  /** REQ3   : Check that get pos can be called in configured and running state **/
  /** REQ4   : Check that en error is generated once the position is without    **/
  /**          file boundary                                                    **/
  /*******************************************************************************/
  
  int32_t  lValue;
  int32_t  lPosition [2]   = {-1000000000,1000000000};
  int32_t  lMetaIteration   = 0;
  int32_t  lIteration       = 0;

  
  printf ("-I : **********************************\n");
  printf ("-I : ** testPositionWithLocalPlayback**\n");
  printf ("-I : **********************************\n");
  
  /*******************************************************************************/
  /**        STEP : Open and configured an Item (LocalPlayback) and TC.CFG file **/
  /*******************************************************************************/
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ZERO);
  
  printf ("-I : Select a file to be played\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ONE);
  sleep (TIMEOUT);
  
  /*******************************************************************************/
  /**        STEP : Check that two change state were generated                 **/
  /*******************************************************************************/
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 2);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_OPENED);
  CU_ASSERT(gMsTestNbNNtfyStateValue[1] == MS_ITEM_PREPARED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][1] == MS_STATUS_OK);

  for (lMetaIteration = 0; lMetaIteration <2; lMetaIteration ++)
    {
      /************************************************************************/
      /**            SET LOCATION  : MS_REF_POINT_START                      **/
      /************************************************************************/
      MSTestNtfyInit ();
      CallSetPosition (MS_REF_POINT_START , lPosition[lMetaIteration]);
      sleep (TIMEOUT);
      
      /*******************************************************************************/
      /**        STEP : Check that a position notification was generated            **/
      /*******************************************************************************/
      /**>> Check Notification <<**/
      gMsTestNtfyMask[__MSTEST_NTFY_POSITIONSET] = XTRUE;
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_POSITION_OUT_OF_BOUNDS);
      CU_ASSERT(gMsTestNbNNtfyPositionValue[0] == 0);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XTRUE);
      /************************************************************************/
      /**            SET LOCATION  : MS_REF_POINT_CURRENT                    **/
      /************************************************************************/
      MSTestNtfyInit ();
      CallSetPosition (MS_REF_POINT_CURRENT   , lPosition[lMetaIteration]);
      sleep (TIMEOUT);
      
      /*******************************************************************************/
      /**        STEP : Check that a position notification was generated            **/
      /*******************************************************************************/
      /**>> Check Notification <<**/
      gMsTestNtfyMask[__MSTEST_NTFY_POSITIONSET] = XTRUE;
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_POSITION_OUT_OF_BOUNDS);
      CU_ASSERT(gMsTestNbNNtfyPositionValue[0] == 0);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XTRUE);
      
      /************************************************************************/
      /**            SET LOCATION  : MS_REF_POINT_END                        **/
      /************************************************************************/
      MSTestNtfyInit ();
      CallSetPosition (MS_REF_POINT_END   , lPosition[lMetaIteration]);
      sleep (TIMEOUT);
      
      /*******************************************************************************/
      /**        STEP : Check that a position notification was generated            **/
      /*******************************************************************************/
      /**>> Check Notification <<**/
      /**>> Check Notification <<**/
      gMsTestNtfyMask[__MSTEST_NTFY_POSITIONSET] = XTRUE;
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_POSITION_OUT_OF_BOUNDS);
      CU_ASSERT(gMsTestNbNNtfyPositionValue[0] == 0);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XTRUE);
    }
  /************************************************************************/
  /**            SET LOCATION  : MS_REF_POINT_START                      **/
  /************************************************************************/
  MSTestNtfyInit ();
  CallSetPosition (MS_REF_POINT_START , 0x00);
  sleep (TIMEOUT);

  /*******************************************************************************/
  /**        STEP : Check that a position notification was generated            **/
  /*******************************************************************************/
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_POSITIONSET] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyPosition == 1);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_OK);
  CU_ASSERT(gMsTestNbNNtfyPositionValue[0] == 0);
  CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XTRUE);


  /************************************************************************/
  /**            RUN ITEM                                                **/
  /************************************************************************/
  printf ("-I : Run file selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_FIVE);
  sleep (TIMEOUT);
  
  /*******************************************************************************/
  /**        STEP : Check that a change state was generated                     **/
  /*******************************************************************************/
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_RUNNING);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);



  for (lMetaIteration = 0; lMetaIteration <2; lMetaIteration ++)
    {
      /************************************************************************/
      /**            SET LOCATION  : MS_REF_POINT_START                      **/
      /************************************************************************/
      MSTestNtfyInit ();
      CallSetPosition (MS_REF_POINT_START , lPosition[lMetaIteration]);
      sleep (TIMEOUT);
      
      /*******************************************************************************/
      /**        STEP : Check that a position notification was generated            **/
      /*******************************************************************************/
      /**>> Check Notification <<**/
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_POSITION_OUT_OF_BOUNDS);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XTRUE);
      /************************************************************************/
      /**            SET LOCATION  : MS_REF_POINT_CURRENT                    **/
      /************************************************************************/
      MSTestNtfyInit ();
      CallSetPosition (MS_REF_POINT_CURRENT   , lPosition[lMetaIteration]);
      sleep (TIMEOUT);
      
      /*******************************************************************************/
      /**        STEP : Check that a position notification was generated            **/
      /*******************************************************************************/
      /**>> Check Notification <<**/
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_POSITION_OUT_OF_BOUNDS);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XTRUE);
      
      /************************************************************************/
      /**            SET LOCATION  : MS_REF_POINT_END                        **/
      /************************************************************************/
      MSTestNtfyInit ();
      CallSetPosition (MS_REF_POINT_END   , lPosition[lMetaIteration]);
      sleep (TIMEOUT);
      
      /*******************************************************************************/
      /**        STEP : Check that a position notification was generated            **/
      /*******************************************************************************/
      /**>> Check Notification <<**/
      /**>> Check Notification <<**/
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_POSITION_OUT_OF_BOUNDS);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XTRUE);
    }

  /************************************************************************/
  /**            CLOSED AN ITEM                                          **/
  /************************************************************************/
  printf ("-I : Stop Item selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_NINE);
  sleep (TIMEOUT);
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_CLOSED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);

}

/***********************************************************************************************/
/**                                      NOMINAL CASE TEST                                    **/
/***********************************************************************************************/
/** ------------------------------------------------------------------------------- **/

void testFramesAdvancedWithLocalPlayback()
{
  /*******************************************************************************/
  /**        TEST : testFramesAdvancedWithLocalPlayback                         **/
  /*******************************************************************************/
  /**  AIM : This test allows to check Frames Advanced management               **/
  /**                                                                           **/
  /** REQ1   : Check MS_AdvanceFrames() function                                **/
  /** REQ2   : Check that isFoward management                                   **/
  /** REQ3   : Check Notification of the Advance Frames process                 **/
  /*******************************************************************************/
 

  int32_t  lSpeed[2]       =  {1000, 0};
  
  int32_t  lIteration       = 0;

  /********************************************************************************/
  /**                 Functionnality not implemented yet                         **/
  /********************************************************************************/
#ifndef __TH_FULL_TEST_SPEED_0_MANAGED
  CU_FAIL("SPEED = 0x00 is exposed by the MS but It is not managed yet");
#else
    
  printf ("-I : **********************************\n");
  printf ("-I : **  testSpeedWithLocalPlayback  **\n");
  printf ("-I : **********************************\n");

  printf ("-I : Create an Item = Local PlayBack\n");
  MSTestNtfyInit ();
  printf ("-I : Check Notification raising \n");
  
  /************************************************************************/
  /**            CREATE AND CONFIGURED AN ITEM                           **/
  /************************************************************************/
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ZERO);
  
  printf ("-I : Select a file to be played\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ONE);
  sleep (TIMEOUT);
  
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 2);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_OPENED);
  CU_ASSERT(gMsTestNbNNtfyStateValue[1] == MS_ITEM_PREPARED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][1] == MS_STATUS_OK);
  
  
  /************************************************************************/
  /**            RUN ITEM                                                **/
  /************************************************************************/
  printf ("-I : Run file selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_FIVE);
  sleep (TIMEOUT);
  
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_RUNNING);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  
  /************************************************************************/
  /**            CHANGE CURRENT SPEED = 0x00                             **/
  /************************************************************************/
  printf ("-I : Set current speed\n");
  
  MSTestNtfyInit ();
  CallSetSpeed (lSpeed[1]);
  sleep (TIMEOUT);
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_SPEEDSET] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfySpeed == 1);
  CU_ASSERT(gMsTestNbNNtfySpeedValue[0] == lSpeed[1]);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_SPEEDSET][0] == MS_STATUS_OK);


  /************************************************************************/
  /**            ADVANCE FRAME WITH isFoward = XFALSE                    **/
  /************************************************************************/
  MSTestNtfyInit ();
  CallFramesAdvanced ( XFALSE,1);
  sleep (TIMEOUT);
  
  /************************************************************************/
  /**            CHECK NOTIFICATION                                      **/
  /************************************************************************/
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_FRAMESADVANCED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyFrameAdvanced == 1);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_FRAMESADVANCED][0] == MS_STATUS_OK);

  /************************************************************************/
  /**            ADVANCE FRAME WITH isFoward = XTRUE                    **/
  /************************************************************************/
  MSTestNtfyInit ();
  CallFramesAdvanced ( XTRUE,1);
  sleep (TIMEOUT);

  /************************************************************************/
  /**            CHECK NOTIFICATION                                      **/
  /************************************************************************/
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_FRAMESADVANCED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyFrameAdvanced == 1);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_FRAMESADVANCED][0] == MS_STATUS_OK);

  /************************************************************************/
  /**            CHANGE CURRENT SPEED                                    **/
  /************************************************************************/
  printf ("-I : Set current speed\n");
  
  MSTestNtfyInit ();
  CallSetSpeed (lSpeed[0]);
  sleep (TIMEOUT);
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_SPEEDSET] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfySpeed == 1);
  CU_ASSERT(gMsTestNbNNtfySpeedValue[0] == lSpeed[0]);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_SPEEDSET][0] == MS_STATUS_OK);

  /************************************************************************/
  /**            CLOSED AN ITEM                                          **/
  /************************************************************************/
  printf ("-I : Stop Item selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_NINE);
  sleep (TIMEOUT);
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_CLOSED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  
#endif
}

/** ------------------------------------------------------------------------------- **/
void testSpeedWithLocalPlayback()
{
  /*******************************************************************************/
  /**        TEST : testSpeedWithLocalPlayback                                  **/
  /*******************************************************************************/
  /**  AIM : This test allows to check Speed management                         **/
  /**                                                                           **/
  /** REQ1   : Check MS_SetSpeed() function                                     **/
  /** REQ2   : Check MS_GetSpeed() function                                     **/
  /** REQ3   : Check notification management                                    **/
  /*******************************************************************************/

  int32_t  lValue;

  int32_t  lSpeed[11]       =  {1000, 1000, 2000, 3000, 500, 0, -500, -1000, -2000, -3000,1000 };
  
  uint32_t  lNbSpeedMax      = sizeof(lSpeed) / sizeof (lSpeed[0]);
  uint32_t  lMetaIteration   = 0;



  printf ("-I : **********************************\n");
  printf ("-I : **  testSpeedWithLocalPlayback  **\n");
  printf ("-I : **********************************\n");

  for (lMetaIteration = 0; lMetaIteration < lNbSpeedMax; lMetaIteration ++)
    { 
      printf ("-I : Create an Item = Local PlayBack\n");
      MSTestNtfyInit ();
      printf ("-I : Check Notification raising \n");
       
      /************************************************************************/
      /**            CREATE AND CONFIGURED AN ITEM                           **/
      /************************************************************************/
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
       
      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ZERO);
       
      printf ("-I : Select a file to be played\n");
      MSTestNtfyInit ();
      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ONE);
      sleep (TIMEOUT);
       
      /**>> Check Notification <<**/
      gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
       
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyState == 2);
      CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_OPENED);
      CU_ASSERT(gMsTestNbNNtfyStateValue[1] == MS_ITEM_PREPARED);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][1] == MS_STATUS_OK);
      
               
      /************************************************************************/
      /**            RUN ITEM                                                **/
      /************************************************************************/
      printf ("-I : Run file selected\n");
      MSTestNtfyInit ();
      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_FIVE);
      sleep (TIMEOUT);
       
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyState == 1);
      CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_RUNNING);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);

      /************************************************************************/
      /**            CHANGE CURRENT SPEED                                    **/
      /************************************************************************/
      printf ("-I : Set current speed\n");
       
      if (lSpeed[lMetaIteration%lNbSpeedMax ] > 0)
        {
#ifndef __TH_FULL_TEST_SPEED_500_MANAGED
          if (lSpeed[lMetaIteration%lNbSpeedMax ]  == 500)
            {
              CU_FAIL ("Could not stop an Item with  SPEED = 500");
              lSpeed[lMetaIteration%lNbSpeedMax ] = 1000;
            }
#endif          

          MSTestNtfyInit ();
          CallSetSpeed (lSpeed[lMetaIteration%lNbSpeedMax ]);
          sleep (TIMEOUT);
          /**>> Check Notification <<**/
          gMsTestNtfyMask[__MSTEST_NTFY_SPEEDSET] = XTRUE;
          lValue = MSTestNtfyCheck ();
          CU_ASSERT(lValue == XFALSE);
          printf ("-I : Check State Status\n");
          CU_ASSERT(gMsTestNbNNtfySpeed == 1);
          CU_ASSERT(gMsTestNbNNtfySpeedValue[0] == lSpeed[lMetaIteration%lNbSpeedMax ]);
          CU_ASSERT (gMsTestNbNNtfySpeedIsSetValue[0] = XTRUE);
          CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_SPEEDSET][0] == MS_STATUS_OK);
        }
      else if (lSpeed[lMetaIteration%lNbSpeedMax ] < 0)
        {
#ifndef          __TH_FULL_TEST_NEGATIVE_SPEED_MANAGE
          CU_FAIL ("An Hang up occured with negative SPEED ");
            lSpeed[lMetaIteration%lNbSpeedMax ] = 1000;
#else
          /************************************************************************/
          /**            SET LOCATION  : MS_REF_POINT_END                        **/
          /************************************************************************/
          CallSetPosition (MS_REF_POINT_START ,__TH_FILE_MID_LOCATION );

          
#ifndef __TH_FULL_TEST_SPEED_MINUS_500_MANAGED
          if (lSpeed[lMetaIteration%lNbSpeedMax ]  == -500)
            {
              CU_FAIL ("An Hang up occured with SPEED = -500");
              lSpeed[lMetaIteration%lNbSpeedMax ] = -1000;
            }
#endif           
        
          MSTestNtfyInit ();
          CallSetSpeed (lSpeed[lMetaIteration%lNbSpeedMax ]);
          sleep (TIMEOUT);
           
          gMsTestNtfyMask[__MSTEST_NTFY_EOFREACHED]  = XTRUE;
          gMsTestNtfyMask[__MSTEST_NTFY_SPEEDSET] = XTRUE;
          lValue = MSTestNtfyCheck ();
          CU_ASSERT(lValue == XFALSE);
          printf ("-I : Check State Status\n");
          CU_ASSERT(gMsTestNbNNtfySpeed == 1);
          CU_ASSERT(gMsTestNbNNtfySpeedValue[0] == lSpeed[lMetaIteration%lNbSpeedMax ]);
          CU_ASSERT (gMsTestNbNNtfySpeedIsSetValue[0] = XTRUE);
          CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_SPEEDSET][0] == MS_STATUS_OK);
#endif
        }
      else
        {
#ifndef __TH_FULL_TEST_SPEED_0_MANAGED
          CU_FAIL ("An Hang up occured with SPEED = 0");
            lSpeed[lMetaIteration%lNbSpeedMax ] = 1000;
#endif
          MSTestNtfyInit ();
          CallSetSpeed (lSpeed[lMetaIteration%lNbSpeedMax ]);
          sleep (TIMEOUT);

          gMsTestNtfyMask[__MSTEST_NTFY_SPEEDSET] = XTRUE;
          lValue = MSTestNtfyCheck ();
          CU_ASSERT(lValue == XFALSE);
          printf ("-I : Check State Status\n");
          CU_ASSERT(gMsTestNbNNtfySpeed == 1);
          CU_ASSERT(gMsTestNbNNtfySpeedValue[0] == lSpeed[lMetaIteration%lNbSpeedMax ]);
          CU_ASSERT (gMsTestNbNNtfySpeedIsSetValue[0] = XTRUE);
          CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_SPEEDSET][0] == MS_STATUS_OK); 
        }
      /************************************************************************/
      /**            GET CURRENT SPEED                                       **/
      /************************************************************************/
      printf ("-I : Get current speed\n");
       
      MSTestNtfyInit ();
      CallGetSpeed ();
      sleep (TIMEOUT);
       
      /**>> Check Notification <<**/
      gMsTestNtfyMask[__MSTEST_NTFY_SPEEDSET] = XTRUE;
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfySpeed == 1);
      CU_ASSERT(gMsTestNbNNtfySpeedValue[0] == lSpeed[lMetaIteration%lNbSpeedMax ] );
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_SPEEDSET][0] == MS_STATUS_OK);
      /************************************************************************/
      /**            CLOSED AN ITEM                                          **/
      /************************************************************************/
      printf ("-I : Stop Item selected\n");
      MSTestNtfyInit ();
      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_NINE);
      sleep (TIMEOUT);
      gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
       
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyState == 1);
      CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_CLOSED);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
       
    }
}
/** ------------------------------------------------------------------------------- **/
void testPositionWithLocalPlayback()
{
  
  /*******************************************************************************/
  /**        TEST : testPositionWithLocalPlayback                               **/
  /*******************************************************************************/
  /**  AIM : This test allows to check Reading pointer management               **/
  /**                                                                           **/
  /** REQ1   : Check MS_REF_POINT_START, MS_REF_POINT_END, MS_REF_POINT_CURRENT **/
  /**          parameters                                                       **/
  /** REQ2   : Check that set pos can be called in configured and running state **/
  /** REQ3   : Check that get pos can be called in configured and running state **/
  /*******************************************************************************/
  
  int32_t  lValue;
  int32_t  lPosition [4] = {0,1,5,50};
  int32_t  lPositionMax = sizeof(lPosition) / sizeof (lPosition[0]);
  int32_t  lMetaIteration   = 0;
  int32_t  lIteration       = 0;
  int32_t  lPositionCumul   = 0;
  printf ("-I : **********************************\n");
  printf ("-I : ** testPositionWithLocalPlayback**\n");
  printf ("-I : **********************************\n");
  
  
  /*******************************************************************************/
  /**        STEP : Open and configured an Item (LocalPlayback) and TC.CFG file **/
  /*******************************************************************************/
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ZERO);
  
  printf ("-I : Select a file to be played\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ONE);
  sleep (TIMEOUT);
  
  /*******************************************************************************/
  /**        STEP : Check that two change state were generated                 **/
  /*******************************************************************************/
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 2);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_OPENED);
  CU_ASSERT(gMsTestNbNNtfyStateValue[1] == MS_ITEM_PREPARED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][1] == MS_STATUS_OK);

  /************************************************************************/
  /**            RUN ITEM                                                **/
  /************************************************************************/
  printf ("-I : Run file selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_FIVE);
  sleep (TIMEOUT);
  
  /*******************************************************************************/
  /**        STEP : Check that a change state was generated                     **/
  /*******************************************************************************/
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_RUNNING);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);


  for (lMetaIteration = 0; lMetaIteration < 4; lMetaIteration ++)
    {
      /************************************************************************/
      /**            SET LOCATION  : MS_REF_POINT_START                      **/
      /************************************************************************/
      MSTestNtfyInit ();
      CallSetPosition (MS_REF_POINT_START , lPosition[lMetaIteration%lPositionMax]);
      sleep (TIMEOUT);

      /*******************************************************************************/
      /**        STEP : Check that a position notification was generated            **/
      /*******************************************************************************/
      /**>> Check Notification <<**/
      gMsTestNtfyMask[__MSTEST_NTFY_POSITIONSET] = XTRUE;

      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_OK);
      CU_ASSERT(gMsTestNbNNtfyPositionValue[0] == lPosition[lMetaIteration%lPositionMax]);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XTRUE);


      /************************************************************************/
      /**            GET CURRENT SPEED                                       **/
      /************************************************************************/
      printf ("-I : Get current speed\n");       
      MSTestNtfyInit ();
      CallGetPosition ();
      sleep (TIMEOUT);
       
      /**>> Check Notification <<**/
      gMsTestNtfyMask[__MSTEST_NTFY_POSITIONSET] = XTRUE;
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_OK);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XFALSE);
    }

  lPositionCumul = 0;
  for (lMetaIteration = 0; lMetaIteration < 4; lMetaIteration ++)
    {
      /************************************************************************/
      /**            SET LOCATION  : MS_REF_POINT_CURRENT                    **/
      /************************************************************************/
      MSTestNtfyInit ();
      CallSetPosition (MS_REF_POINT_CURRENT   , lPosition[lMetaIteration]);
      sleep (TIMEOUT);
      lPositionCumul += lPosition[lMetaIteration];
      /*******************************************************************************/
      /**        STEP : Check that a position notification was generated            **/
      /*******************************************************************************/
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_OK);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XTRUE);
      
      /************************************************************************/
      /**            GET CURRENT SPEED                                       **/
      /************************************************************************/
      printf ("-I : Get current speed\n");       
      MSTestNtfyInit ();
      CallGetPosition ();
      sleep (TIMEOUT);
       
      /**>> Check Notification <<**/
      gMsTestNtfyMask[__MSTEST_NTFY_POSITIONSET] = XTRUE;
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_OK);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XFALSE);
    }

  /************************************************************************/
  /**            SET LOCATION  : MS_REF_POINT_END                        **/
  /************************************************************************/
  for (lMetaIteration = 0; lMetaIteration < 4; lMetaIteration ++)
    {
      /************************************************************************/
      /**            SET LOCATION  : MS_REF_POINT_CURRENT                    **/
      /************************************************************************/
      MSTestNtfyInit ();
      CallSetPosition (MS_REF_POINT_END   , -lPosition[lMetaIteration]);
      sleep (TIMEOUT);
      lPositionCumul += lPosition[lMetaIteration];
      /*******************************************************************************/
      /**        STEP : Check that a position notification was generated            **/
      /*******************************************************************************/
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_OK);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XTRUE);
      
      /************************************************************************/
      /**            GET CURRENT SPEED                                       **/
      /************************************************************************/
      printf ("-I : Get current speed\n");       
      MSTestNtfyInit ();
      CallGetPosition ();
      sleep (TIMEOUT);
       
      /**>> Check Notification <<**/
      gMsTestNtfyMask[__MSTEST_NTFY_POSITIONSET] = XTRUE;
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyPosition == 1);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_POSITIONSET][0] == MS_STATUS_OK);
      CU_ASSERT(gMsTestNbNNtfyPositionIsSetValue[0] == XFALSE);
    }

  /************************************************************************/
  /**            CLOSED AN ITEM                                          **/
  /************************************************************************/
  printf ("-I : Stop Item selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_NINE);
  sleep (TIMEOUT);
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_CLOSED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);

}


/** ------------------------------------------------------------------------------- **/

void testItemControlWithLocalPlayBack()
{
  /*******************************************************************************/
  /**        TEST : testItemControlWithLocalPlayBack                            **/
  /*******************************************************************************/
  /**  AIM : This test allows to check Control Item management                  **/
  /**                                                                           **/
  /** REQ1   : Check MS_ItemControlComponent ()                                 **/
  /** REQ2   : Check MS_COMPONENT_VIDEO and MS_COMPONENT_AUDIO management       **/
  /** REQ3   : Check isEnabled = XTRUE and XFALSE                               **/
  /*******************************************************************************/


  
  int32_t  lValue;
  MS_STATUS lStatItemControlComponent;

  printf ("-I : **********************************\n");
  printf ("-I : **  testLocalPlayBackManagement **\n");
  printf ("-I : **********************************\n");

  printf ("-I : Create an Item = Local PlayBack\n");
  MSTestNtfyInit ();
  printf ("-I : Check Notification raising \n");
  
  /************************************************************************/
  /**            CREATE AND CONFIGURED AN ITEM                           **/
  /************************************************************************/
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ZERO);
  
  printf ("-I : Select a file to be played\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ONE);
  sleep (TIMEOUT);
  
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 2);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_OPENED);
  CU_ASSERT(gMsTestNbNNtfyStateValue[1] == MS_ITEM_PREPARED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][1] == MS_STATUS_OK);
  
  /************************************************************************/
  /**            RUN ITEM                                                **/
  /************************************************************************/
  printf ("-I : Run file selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_FIVE);

  sleep (50);
  
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_RUNNING);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  
  /************************************************************************/
  /**            CONTROL COMPONENt                                       **/
  /************************************************************************/
  MSTestNtfyInit ();
  lStatItemControlComponent = CallItemControlComponent (MS_COMPONENT_VIDEO, XFALSE);
  CU_ASSERT(lStatItemControlComponent == MS_STATUS_OK);

  lStatItemControlComponent = CallItemControlComponent (MS_COMPONENT_VIDEO, XTRUE);
  CU_ASSERT(lStatItemControlComponent == MS_STATUS_OK);

  lStatItemControlComponent = CallItemControlComponent (MS_COMPONENT_AUDIO, XFALSE);
  CU_ASSERT(lStatItemControlComponent == MS_STATUS_OK);

  lStatItemControlComponent = CallItemControlComponent (MS_COMPONENT_AUDIO, XTRUE);
  CU_ASSERT(lStatItemControlComponent == MS_STATUS_OK);

  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);

  /************************************************************************/
  /**            CLOSED AN ITEM                                          **/
  /************************************************************************/
  printf ("-I : Stop Item selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_NINE);
  sleep (TIMEOUT);
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
      
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_CLOSED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);

}

/** ------------------------------------------------------------------------------- **/
/*********************/
/* HANDLE MANAGEMENT */
/*********************/
void testGetXconInfoWithLocalPlayBack()
{

  /*******************************************************************************/
  /**        TEST : testGetXconInfoWithLocalPlayBack                            **/
  /*******************************************************************************/
  /**  AIM : This test allows to check Get XCon Info management                 **/
  /**                                                                           **/
  /** REQ1   : Check MS_GetXConInfo ()                                          **/
  /*******************************************************************************/


  int32_t  lValue;

  printf ("-I : **************************************\n");
  printf ("-I : ** testGetXconInfoWithLocalPlayBack **\n");
  printf ("-I : **************************************\n");
#ifndef __TH_FULL_TEST_XCON_INFO_IMPLEMENTED
    CU_FAIL("Get XconInfo is exposed by MS public interface, but it is not implemented yet");
#else
  printf ("-I : Create an Item = Local PlayBack\n");
  MSTestNtfyInit ();
  printf ("-I : Check Notification raising \n");
  
  /************************************************************************/
  /**            CREATE AND CONFIGURED AN ITEM                           **/
  /************************************************************************/
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ZERO);
  
  printf ("-I : Select a file to be played\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ONE);
  sleep (TIMEOUT);
  
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 2);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_OPENED);
  CU_ASSERT(gMsTestNbNNtfyStateValue[1] == MS_ITEM_PREPARED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][1] == MS_STATUS_OK);
  
  /************************************************************************/
  /**            RUN ITEM                                                **/
  /************************************************************************/
  printf ("-I : Run file selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_FIVE);
  sleep (TIMEOUT);
  
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_RUNNING);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  
  /************************************************************************/
  /**            CONTROL COMPONENt                                       **/
  /************************************************************************/
  MSTestNtfyInit ();
  CallGetXconInfo ();
  gMsTestNtfyMask[__MSTEST_NTFY_XC] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);

  /************************************************************************/
  /**            CLOSED AN ITEM                                          **/
  /************************************************************************/
  printf ("-I : Stop Item selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_NINE);
  sleep (TIMEOUT);
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
      
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_CLOSED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
#endif  
}


/** ------------------------------------------------------------------------------- **/

void testMonitorWithLocalPlayBack(void)
{
  int32_t  lValue;

  
  /*******************************************************************************/
  /**        TEST : testGetXconInfoWithLocalPlayBack                            **/
  /*******************************************************************************/
  /**  AIM : This test allows to check Get XCon Info management                 **/
  /**                                                                           **/
  /** REQ1   : Check MS_GetXConInfo ()                                          **/
  /*******************************************************************************/

  printf ("-I : **********************************\n");
  printf ("-I : **  testMonitorWithLocalPlayBack **\n");
  printf ("-I : **********************************\n");

  printf ("-I : Create an Item = Local PlayBack\n");
  MSTestNtfyInit ();
  printf ("-I : Check Notification raising \n");
  
  /************************************************************************/
  /**            CREATE AND CONFIGURED AN ITEM                           **/
  /************************************************************************/
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ZERO);
  
  printf ("-I : Select a file to be played\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ONE);
  sleep (TIMEOUT);
  
  /**>> Check Notification <<**/
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 2);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_OPENED);
  CU_ASSERT(gMsTestNbNNtfyStateValue[1] == MS_ITEM_PREPARED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][1] == MS_STATUS_OK);
  
  /************************************************************************/
  /**            RUN ITEM                                                **/
  /************************************************************************/
  printf ("-I : Run file selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_FIVE);
  sleep (TIMEOUT);
  
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_RUNNING);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
#ifndef __TH_FULL_TEST_MONITOR_IMPLEMENTED  
  CU_FAIL("Monitor is exposed by MSM public interface but it is not implemented yet");
#else
  /************************************************************************/
  /**            CONTROL COMPONENT                                       **/
  /************************************************************************/
  {
    MS_MONITOR	        monitor;
    MS_MONITOR_HANDLE  lMonitorHandle;
    
    monitor.tag                     = MS_MONITOR_TAG_POSITION;
    monitor.data.position.fromWhere = MS_REF_POINT_START;
    monitor.data.position.offset    = 0 ;
    MSTestNtfyInit ();
    CallAddMonitor (monitor, &lMonitorHandle);
    sleep (TIMEOUT);

    CallRemoveMonitor (lMonitorHandle);
    sleep (TIMEOUT);
    
    lValue = MSTestNtfyCheck ();
    CU_ASSERT(lValue == XFALSE);

  }
#endif
  /************************************************************************/
  /**            CLOSED AN ITEM                                          **/
  /************************************************************************/
  printf ("-I : Stop Item selected\n");
  MSTestNtfyInit ();
  UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_NINE);
  sleep (TIMEOUT);
  gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  lValue = MSTestNtfyCheck ();
  CU_ASSERT(lValue == XFALSE);
      
  printf ("-I : Check State Status\n");
  CU_ASSERT(gMsTestNbNNtfyState == 1);
  CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_CLOSED);
  CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);

}

/** ------------------------------------------------------------------------------- **/
/*******************************************************************************/
/**        TEST : testLocalPlayBackManagement                                 **/
/*******************************************************************************/
/**  AIM : This test allows to check Local PlayBack management                **/
/**                                                                           **/
/** REQ1   : Check that an Item can be OPENED, CONFIGURED, RUN AND CLOSED     **/
/** REQ2   : Check notification                                               **/
/*******************************************************************************/
/*********************/
/* HANDLE MANAGEMENT */
/*********************/
void testLocalPlayBackManagement()
{
  int32_t  lValue;
  uint32_t lMetaIteration; 
  uint32_t lIteration; 

  printf ("-I : **********************************\n");
  printf ("-I : **  testLocalPlayBackManagement **\n");
  printf ("-I : **********************************\n");

  for (lMetaIteration = 0; lMetaIteration <1; lMetaIteration ++)
    {
      printf ("-I : Create an Item = Local PlayBack\n");
      MSTestNtfyInit ();
      printf ("-I : Check Notification raising \n");

      /************************************************************************/
      /**            CREATE AND CONFIGURED AN ITEM                           **/
      /************************************************************************/
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);

      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ZERO);
      
      printf ("-I : Select a file to be played\n");
      MSTestNtfyInit ();
      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ONE);
      sleep (TIMEOUT);
      
      /**>> Check Notification <<**/
      gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyState == 2);
      CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_OPENED);
      CU_ASSERT(gMsTestNbNNtfyStateValue[1] == MS_ITEM_PREPARED);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][1] == MS_STATUS_OK);

      /************************************************************************/
      /**            RUN ITEM                                                **/
      /************************************************************************/
      printf ("-I : Run file selected\n");
      MSTestNtfyInit ();
      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_FIVE);
      sleep (TIMEOUT);
  
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyState == 1);
      CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_RUNNING);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);


      /************************************************************************/
      /**            CLOSED AN ITEM                                          **/
      /************************************************************************/
      printf ("-I : Stop Item selected\n");
      MSTestNtfyInit ();
      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_NINE);
      sleep (TIMEOUT);
      gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyState == 1);
      CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_CLOSED);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
    }
}

/*******************************************************************************/
/**        TEST : testClientLiveManagement                                    **/
/*******************************************************************************/
/**  AIM : This test allows to check Client Live management                   **/
/**                                                                           **/
/** REQ1   : Check that an Item can be OPENED, CONFIGURED, RUN AND CLOSED     **/
/** REQ2   : Check notification                                               **/
/*******************************************************************************/

void testClientLiveManagement()
{
  int32_t  lValue;
  uint32_t lMetaIteration; 
  uint32_t lIteration; 

#ifndef  __TH_FULL_TEST_LIVE_CLIENT_IMPLEMENTED
  {
    CU_FAIL  (" MS_XCON_TYPE_CLIENT_LIVE is not implemented yet ");      
  }
#else

  printf ("-I : **********************************\n");
  printf ("-I : **  testClientLiveManagement    **\n");
  printf ("-I : **********************************\n");

  for (lMetaIteration = 0; lMetaIteration <1; lMetaIteration ++)
    {
      printf ("-I : Create an Item = Local PlayBack\n");
      MSTestNtfyInit ();
      printf ("-I : Check Notification raising \n");

      /************************************************************************/
      /**            CREATE AND CONFIGURED AN ITEM                           **/
      /************************************************************************/
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);

      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_TWO);
      
      printf ("-I : Select a file to be played\n");
      MSTestNtfyInit ();
      
      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ONE);
      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_ONE);

      sleep (120);
      
      /**>> Check Notification <<**/
      gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
  
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyState == 2);
      CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_OPENED);
      CU_ASSERT(gMsTestNbNNtfyStateValue[1] == MS_ITEM_PREPARED);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][1] == MS_STATUS_OK);

      /************************************************************************/
      /**            RUN ITEM                                                **/
      /************************************************************************/
      printf ("-I : Run file selected\n");
      MSTestNtfyInit ();
      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_FIVE);
      sleep (TIMEOUT);
  
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyState == 1);
      CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_RUNNING);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);


      /************************************************************************/
      /**            CLOSED AN ITEM                                          **/
      /************************************************************************/
      printf ("-I : Stop Item selected\n");
      MSTestNtfyInit ();
      UserInputKeyPressedSim (USER_INPUT_KEY_NUMERIC_NINE);
      sleep (TIMEOUT);
      gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED] = XTRUE;
      lValue = MSTestNtfyCheck ();
      CU_ASSERT(lValue == XFALSE);
      
      printf ("-I : Check State Status\n");
      CU_ASSERT(gMsTestNbNNtfyState == 1);
      CU_ASSERT(gMsTestNbNNtfyStateValue[0] == MS_ITEM_CLOSED);
      CU_ASSERT(gMsTestNtfyStatus[__MSTEST_NTFY_STATECHANGED][0] == MS_STATUS_OK);
    }
#endif
}




int32_t addMSMTests(CU_pSuite pSuite)
{
  int i;
  CU_pTest pT_Run;

  for (i = 0; i < sizeof(ListTests) / sizeof(ListTests[0]); i++)
    {
      pT_Run = CU_add_test(pSuite, ListTests[i].Title, ListTests[i].PtrFct);
      if (pT_Run == NULL)
        {
          CU_cleanup_registry();
          return CU_get_error();
        }
    }

  return CU_get_error();
}




/****************************************************************************************/
/** TOOLS                                                                              **/
/****************************************************************************************/
void MSTestNtfyFramesAdvanced     (XCONNECTION xcon, MS_STATUS status)
{
  printf ("-I : ---------------------------------\n");
  printf ("-I : -- Fames Advanced Notification --\n");
  printf ("-I : ---------------------------------\n");
  printf ("-I : -- Status       = %s (%d)      --\n", MS_StatusToString(status), status  );
  printf ("-I : ---------------------------------\n");

  gMsTestNtfyValue [__MSTEST_NTFY_FRAMESADVANCED] = XTRUE;
  gMsTestNtfyStatus [__MSTEST_NTFY_FRAMESADVANCED] [gMsTestNbNNtfyFrameAdvanced] = status;
  gMsTestNbNNtfyFrameAdvanced  ++;
  MSFramesAdvanced (xcon,status);


}

void MSTestNtfyStateChanged       (XCONNECTION xcon, MS_STATUS status, MS_ITEM_STATE newState)
{
  printf ("-I : ---------------------------------\n");
  printf ("-I : --        State Notification   --\n");
  printf ("-I : ---------------------------------\n");
  printf ("-I : -- Status       = %d           --\n", status  );
  printf ("-I : -- newState     = %d           --\n", newState);
  printf ("-I : ---------------------------------\n");


  gMsTestNtfyValue  [__MSTEST_NTFY_STATECHANGED] = XTRUE;
  gMsTestNtfyStatus [__MSTEST_NTFY_STATECHANGED][gMsTestNbNNtfyState] = status;
  gMsTestNbNNtfyStateValue[gMsTestNbNNtfyState] = newState;
  gMsTestNbNNtfyState ++;
  MSStateChanged(xcon,status, newState) ;
}

void MSTestNtfySpeedSet           (XCONNECTION xcon, XBOOL is_set, MS_STATUS status, XLONG  speed)
{
  printf ("-I : ---------------------------------\n");
  printf ("-I : --        Speed Notification   --\n");
  printf ("-I : ---------------------------------\n");
  printf ("-I : -- Status       = %d           --\n", status  );
  printf ("-I : -- Speed        = %d           --\n", speed);
  printf ("-I : -- is_set       = %d           --\n", is_set);
  printf ("-I : ---------------------------------\n");

  gMsTestNtfyValue[__MSTEST_NTFY_SPEEDSET] = XTRUE;
  gMsTestNtfyStatus [__MSTEST_NTFY_SPEEDSET] [gMsTestNbNNtfySpeed]= status;
  gMsTestNbNNtfySpeedValue [gMsTestNbNNtfySpeed] = speed; 
  gMsTestNbNNtfySpeedIsSetValue [gMsTestNbNNtfySpeed] = is_set; 
  gMsTestNbNNtfySpeed ++;
  MSSpeedSet(xcon, is_set, status, speed);
}

void MSTestNtfyPositionSet        (XCONNECTION xcon, XBOOL is_set,MS_STATUS  status, XULONG position)
{
  printf ("-I : ---------------------------------\n");
  printf ("-I : --       Position Notification --\n");
  printf ("-I : ---------------------------------\n");
  printf ("-I : -- Status       = %d           --\n", status  );
  printf ("-I : -- position     = %d           --\n", position);
  printf ("-I : -- is_set       = %d           --\n", is_set);
  printf ("-I : ---------------------------------\n");

  gMsTestNtfyValue[__MSTEST_NTFY_POSITIONSET] = XTRUE;
  gMsTestNtfyStatus [__MSTEST_NTFY_POSITIONSET][gMsTestNbNNtfyPosition]= status;
  gMsTestNbNNtfyPositionValue [gMsTestNbNNtfyPosition] = position; 
  gMsTestNbNNtfyPositionIsSetValue [gMsTestNbNNtfyPosition] = is_set;
  gMsTestNbNNtfyPosition ++;
  MSPositionSet(xcon,is_set, status, position);
}
void MSTestNtfyPrivateDataReached (XCONNECTION xcon, XLONG ref_high, XULONG ref_low, int size, const void *data)
{
  /**gMsTestNtfyValue[__MSTEST_NTFY_PRIVATEDATAREACHED] = XTRUE;**/
  gMsTestNbNNtfyPrivateData ++;
  MSPrivateDataReached (xcon, ref_high, ref_low, size,data) ;
}

void MSTestNtfyEOFReached         (XCONNECTION xcon, XBOOL	is_eof)
{
  printf ("-I : ---------------------------------\n");
  printf ("-I : --       EOF Notification      --\n");
  printf ("-I : ---------------------------------\n");
  printf ("-I : -- is_eof       = %d           --\n", is_eof );
  printf ("-I : ---------------------------------\n");
  gMsTestNtfyValue[ __MSTEST_NTFY_EOFREACHED]= XTRUE;
  gMsTestNbNNtfyEOFValue [gMsTestNbNNtfyEOF] = is_eof;
  gMsTestNbNNtfyEOF ++;

  MSEofReached(xcon, is_eof);
}
void MSTestNtfyItemEvent          (XCONNECTION xcon, const MS_ITEM_EVENT *p_event)
{
  gMsTestNtfyValue[__MSTEST_NTFY_ITEMEVENT] = XTRUE;

  printf ("-I : ---------------------------------\n");
  printf ("-I : --   ITEM Event Notification   --\n");
  printf ("-I : ---------------------------------\n");
  printf ("-I : ---------------------------------\n");

  MSItemEvent(xcon,p_event);
}
void MSTestNtfyGetXconInfo          (XCONNECTION      xcon, MS_STATUS	status, XLONG            packetSize)
{
  printf ("-I : ---------------------------------\n");
  printf ("-I : --  GetXconInfo Notification   --\n");
  printf ("-I : ---------------------------------\n");
  printf ("-I : -- Status       = %d           --\n", status  );
  printf ("-I : -- packetSize   = %d           --\n", packetSize);
  printf ("-I : ---------------------------------\n");
  gMsTestNtfyValue[__MSTEST_NTFY_XCON_INFO] = XTRUE;
}

void MSTestNtfyInit ()
{
  memset (gMsTestNtfyStatus, MS_STATUS_LAST ,  sizeof (gMsTestNtfyStatus));
  memset (gMsTestNtfyValue , 0x00,  sizeof (gMsTestNtfyValue));
  memset (gMsTestNtfyMask , XFALSE, sizeof (gMsTestNtfyMask));
  memset (gMsTestNbNNtfyStateValue, MS_ITEM_STATE_LAST, sizeof (gMsTestNbNNtfyStateValue));
  memset (gMsTestNbNNtfySpeedValue, 0x00, sizeof (gMsTestNbNNtfySpeedValue));
  memset (gMsTestNbNNtfyPositionValue, 0x00, sizeof (gMsTestNbNNtfyPositionValue));
  memset (gMsTestNbNNtfyEOFValue, 0x00, sizeof(gMsTestNbNNtfyEOFValue));
  memset (gMsTestNbNNtfyPositionIsSetValue, 0x00, sizeof (gMsTestNbNNtfyPositionIsSetValue));
  memset (gMsTestNbNNtfySpeedIsSetValue, 0x00, sizeof (gMsTestNbNNtfySpeedIsSetValue));
  gMsTestNbNNtfyFrameAdvanced = 0;
  gMsTestNbNNtfyState         = 0;
  gMsTestNbNNtfySpeed         = 0;
  gMsTestNbNNtfyPosition      = 0;
  gMsTestNbNNtfyPrivateData   = 0;
  gMsTestNbNNtfyEOF           = 0;

  
}

int MSTestNtfyCheck ()
{
  int32_t    lValue    ;
  
  lValue = XFALSE;
  printf ("-I : Check Notification raising \n");  
  
  CU_ASSERT(gMsTestNtfyValue[__MSTEST_NTFY_FRAMESADVANCED]     == gMsTestNtfyMask[__MSTEST_NTFY_FRAMESADVANCED]);
  CU_ASSERT(gMsTestNtfyValue[__MSTEST_NTFY_STATECHANGED]       == gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED]);
  CU_ASSERT(gMsTestNtfyValue[__MSTEST_NTFY_SPEEDSET]           == gMsTestNtfyMask[__MSTEST_NTFY_SPEEDSET]);
  CU_ASSERT(gMsTestNtfyValue[__MSTEST_NTFY_POSITIONSET]        == gMsTestNtfyMask[__MSTEST_NTFY_POSITIONSET]);
  CU_ASSERT(gMsTestNtfyValue[__MSTEST_NTFY_PRIVATEDATAREACHED] == gMsTestNtfyMask[__MSTEST_NTFY_PRIVATEDATAREACHED]);
  CU_ASSERT(gMsTestNtfyValue[__MSTEST_NTFY_EOFREACHED]         == gMsTestNtfyMask[__MSTEST_NTFY_EOFREACHED]);
  CU_ASSERT(gMsTestNtfyValue[__MSTEST_NTFY_ITEMEVENT]          == gMsTestNtfyMask[__MSTEST_NTFY_ITEMEVENT]);
  CU_ASSERT(gMsTestNtfyValue[__MSTEST_NTFY_XCON_INFO]          == gMsTestNtfyMask[__MSTEST_NTFY_XCON_INFO]);
  
  if ((gMsTestNtfyValue[__MSTEST_NTFY_FRAMESADVANCED]     != gMsTestNtfyMask[__MSTEST_NTFY_FRAMESADVANCED]) ||
      (gMsTestNtfyValue[__MSTEST_NTFY_STATECHANGED]       != gMsTestNtfyMask[__MSTEST_NTFY_STATECHANGED])||
      (gMsTestNtfyValue[__MSTEST_NTFY_SPEEDSET]           != gMsTestNtfyMask[__MSTEST_NTFY_SPEEDSET]) ||
      (gMsTestNtfyValue[__MSTEST_NTFY_POSITIONSET]        != gMsTestNtfyMask[__MSTEST_NTFY_POSITIONSET]) ||
      (gMsTestNtfyValue[__MSTEST_NTFY_PRIVATEDATAREACHED] != gMsTestNtfyMask[__MSTEST_NTFY_PRIVATEDATAREACHED]) ||
      (gMsTestNtfyValue[__MSTEST_NTFY_EOFREACHED]         != gMsTestNtfyMask[__MSTEST_NTFY_EOFREACHED]) ||
      (gMsTestNtfyValue[__MSTEST_NTFY_ITEMEVENT]          != gMsTestNtfyMask[__MSTEST_NTFY_ITEMEVENT]) ||
      (gMsTestNtfyValue[__MSTEST_NTFY_XCON_INFO]          != gMsTestNtfyMask[__MSTEST_NTFY_XCON_INFO]))
    {
      lValue = XTRUE;
    }
  return (lValue);
  
}
