/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Common Utils
*  File Name			:	cmutex.cpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CMutex.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007		1.00		vijayr			Initial version
*
******************************************************************************/

#include "cmutex.hpp"

CMutex::CMutex ()
{
	m_taskId = INVALID_TASK_ID;
	m_semHandle = NULL;
	m_lockCount = 0;
	m_initStat = X_NDS_OS_CreateSemaphore (&m_semHandle, 1);

	if (m_initStat != X_NDS_OS_STATUS_OK) {

		Abort(__FILE__,__LINE__,"Unable to Create Semaphore");		
	}
}

int CMutex::Acquire ()
{
	int result = X_NDS_OS_STATUS_OK;

	do {

		if ((!m_semHandle) || (m_initStat != X_NDS_OS_STATUS_OK)) {

			result = X_NDS_OS_STATUS_FAIL;
			break;
		}

		if ((m_taskId == X_NDS_OS_Get_Task_Handle ()) && (m_lockCount > 0)) {

			m_lockCount ++;
			break;
		}

		result = X_NDS_OS_RequestSemaphore (m_semHandle);

		if (result != X_NDS_OS_STATUS_OK) {

			Log (E_LEVEL_SEVERE, "Failed to Acquire Semaphore %x" , m_semHandle);
			break;
		}

		m_taskId = X_NDS_OS_Get_Task_Handle ();
		m_lockCount ++;

	} while (FALSE);

	return result;
}

int CMutex::Release ()
{
	int result = X_NDS_OS_STATUS_OK;

	do {

		if ((!m_semHandle) || (m_initStat != X_NDS_OS_STATUS_OK)) {

			result = X_NDS_OS_STATUS_FAIL;
			break;
		}

		if (0 == m_lockCount) {

			Log (E_LEVEL_INFO, "Releasing Semaphore %x without locking", m_semHandle);
			break;
		}

		m_lockCount --;

		if (m_lockCount)
			break;

		m_taskId = INVALID_TASK_ID;
		result = X_NDS_OS_ReleaseSemaphore (m_semHandle);

		if (result != X_NDS_OS_STATUS_OK) {

			Log (E_LEVEL_SEVERE, "Error releasing semaphore %x.", m_semHandle);
			break;
		}

	} while (FALSE);

	return result;
}
