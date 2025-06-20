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
*  Task/Module Name    :                            *
*  File Name           :  updatemanager_testcase.h                                  *
*  Author              :  Pranay J                                    *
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

#ifndef _UPDATE_MANAGER_TEST_CASE_H_
#define _UPDATE_MANAGER_TEST_CASE_H_
#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_EMMTRIGGER_DBG(params)
#else
    #define GiM_DBG(params)
#endif


STATUS updateFileversion(_in_ ULONG fv, _out_ GIRGIT_CONTROL* girgit_control);

STATUS
	UpdateManager_ExecuteTestCase(_in_ ULONG testcase_id);

/* Returns the control structure for action and project type */
extern GiM_STATUS GiM_TestCase_getThemeControlForActionType(_in_ UBYTE action, _in_ UBYTE project_type,
												_out_ GIRGIT_CONTROL* girgit_control);

#endif /* _UPDATE_MANAGER_TEST_CASE_H_ */


