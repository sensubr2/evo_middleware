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
*  Task/Module Name    :  LoaderFactoryUT unit test                           *
*  File Name           :  LoaderFactoryUT.h                                  *
*  Author              :  Venkata G                                    *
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

#ifndef _LOADER_FACTORY_UT_H_
#define _LOADER_FACTORY_UT_H_

#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_EMMTRIGGER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

STATUS
	LoaderFactoryUT_ExecuteTestCase(_in_ ULONG testcase_id);

#endif /* _LOADER_FACTORY_UT_H_ */

