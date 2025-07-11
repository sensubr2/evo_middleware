/*****************************************************************************
*  Copyright (c) 2025  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Droid test which triggers QTest framework.
*  Task/Module Name       :
*  File Name              : droidqtest.h
*  Author                 :
*  Originated             :
*  Description            : IPC Implementation details for Droid Qt Test framework
*
********************************************************************************/

#ifndef _DROIDQTEST_H_
#define _DROIDQTEST_H_

/*********************External Functions ****************************************/
/**
@brief Droid QTEST Function pointer declaration for callback function
**/
typedef void (*DROIDQTEST_CALLBACK_FUNC)(void);

/******************************************************************************
 *  Function    : ENGAPIDroidQTestInit
 *
 *  Description : Init Droid QTest framework
 *
 *  Parameters  : None
 *
 *  Returns     : None
 *****************************************************************************/
void ENGAPIDroidQTestInit(void);
/******************************************************************************
 *  Function    : ENGAPIDroidQTestRegisterTestHandler
 *
 *  Description : Register Callback function for Droid QTest
 *
 *  Parameters  : [IN] clbkFunc to initiate Pre-Integrated OTT App Reset
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIDroidQTestRegisterTestHandler(_in_ DROIDQTEST_CALLBACK_FUNC clbkFunc);

/******************************************************************************
 *  Function    : ENGAPIDroidQTestDeRegisterTestHandler
 *
 *  Description : De-Register Callback function for Droid QTest
 *
 *  Parameters  : None.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIDroidQTestDeRegisterTestHandler(void);

/******************************************************************************
 *  Function    : DroidQTestNotifyStartTest
 *
 *  Description : Notify Test start event to client
 *
 *  Parameters  : None.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS DroidQTestNotifyStartTest(void);

/************************************************************************************
 *  Function    : ENGAPIDroidQTestSetTestResult
 *
 *  Description : Caches the status in middleware about the test result
 *
 *  Parameters  : test_result
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  ***********************************************************************************/
STATUS ENGAPIDroidQTestSetTestResult(_in_ UBYTE test_result);

#endif /* _DROIDQTEST_H_ */

