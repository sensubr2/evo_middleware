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
*  Task/Module Name    :                                      *
*  File Name           :  persistencetheme_testcase1.c                                 *
*  Author              :  Prithvi R                                   *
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

#include "gimtypes.h"
#include "gimutil.h"
#include "gimadapter.h"
#include "girgitconfig.h"
#include "girgitcontrol.h"
#include "girgitparser.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"

#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "persistencetheme_testcase.h"


/* First Init of persistence controller, should create list of atleast base theme */

GiM_STATUS persistence_controller_status_cb(_in_ PERSISTENCE_NOTIFICATION event,
		    										     _in_ ULONG payload)
{
	PERSISTENCE_SKIN_LIST *skin_list = NULL;

	GiM_STATUS			  status     = GiM_ERROR;

	PERSISTENCE_INIT_PAYLOAD *payload_pointer  = (PERSISTENCE_INIT_PAYLOAD *) payload;

	PERSISTENCE_INIT_PAYLOAD pay = *payload_pointer;

	switch (event)
	{
	case PERSISTENCE_NOTIFY_INIT_DONE:
		status = pay.init_status;
		
		if (GiM_OK == status)
		{
			PERSISTENCECONTROLLER_GetListOfUpdates();
		}
		else
		{
			Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_1, GiM_TEST_CASE_FAIL);
		}
		break;

	case PERSISTENCE_NOTIFY_LIST_DONE:
		if (0 != payload)
		{
			skin_list = (PERSISTENCE_SKIN_LIST *)payload;
			/* Check if atleast one skin present for base */
			if (skin_list->no_of_control > 0)
			{
				Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_1, GiM_TEST_CASE_PASS);
			}
			else
			{
				Notify_GiM_TestCase_Status(GiM_PERSISTENCE_THEME_TEST_CASE_ID_1, GiM_TEST_CASE_FAIL);
			}
		}
		break;
	default:
		break;
	}

	return GiM_OK;
}




STATUS PersistenceTheme_TestCase1()
{
	STATUS status = GiM_ERROR;
    ULONG file_handle = 0;

	GiM_DBG(("PersistenceTheme_TestCase1"));
	PERSISTENCECONTROLLER_UnInit();

	if (GiM_ASYNCHRONOUS != PERSISTENCECONTROLLER_Init(persistence_controller_status_cb))
	{
		status = GiM_ERROR;
	}
	else
	{
		status = 30000; /* 30 seconds wait */
	}

	GiM_DBG(("PersistenceTheme_TestCase1 Return_status:: 0x%x",status));
	return status;
}
