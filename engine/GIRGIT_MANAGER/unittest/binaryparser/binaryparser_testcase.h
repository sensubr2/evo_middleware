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
*  File Name           :  binaryparser_testcase.h                                  *
*  Author              :  Prithvi R                                    *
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

#ifndef _BINARY_PARSER_TEST_CASE_H_
#define _BINARY_PARSER_TEST_CASE_H_

#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_EMMTRIGGER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

STATUS
	BinaryParser_ExecuteTestCase(_in_ ULONG testcase_id);

GiM_STATUS
   girgit_control_analyser(GIRGIT_CONTROL *girgit_control);

#endif /* _BINARY_PARSER_TEST_CASE_H_ */


