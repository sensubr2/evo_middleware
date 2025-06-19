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
*  Project Name        :  Girgit Manager                                      *
*  Task/Module Name    :  Trigger Handler unit test                           *
*  File Name           :  TriggerHandlerUT.h                                  *
*  Author              :  Gokulakrishnan R                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#ifndef _TRRIGER_HANDLER_UT_H_
#define _TRRIGER_HANDLER_UT_H_

#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_EMMTRIGGER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

typedef enum
    _E_TH_TEST_CASE_STATUS
    {
    	TH_TEST_CASE_5_STATUS_NONE,
    	TH_TEST_CASE_5_STATUS_BASE_LOADED,
    	TH_TEST_CASE_5_STATUS_BDU_LOADED,
    	TH_TEST_CASE_5_STATUS_THEME_LOADED,
       TH_TEST_CASE_5_STATUS_TDU_LOADED  
    }E_TH_TEST_CASE_STATUS;


void TestTriggerHandlerCB(_in_ E_GiM_TRIGGER_ACTION trigger_action, _in_ TRIGGER_CONTROL* trigger_control, ULONG triggerHandle);

STATUS
	TRIGGERHANDLERUT_ExecuteTestCase(_in_ ULONG testcase_id);



#endif /* _TRRIGER_HANDLER_UT_H_ */

