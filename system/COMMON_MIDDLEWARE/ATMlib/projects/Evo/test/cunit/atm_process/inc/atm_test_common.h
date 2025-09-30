/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _ATM_TEST_COMMON_H_
#define _ATM_TEST_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdarg.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/wait.h>

/* project include files */
#include <CUnit.h>
#include <Automated.h>

#include "diag.h"
#include "diag_log.h"
#include "atm_test_itc.h"
#include "atm.h"
#include "system_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ATM_TEST_NULL							0
#define ATM_TEST_ASYNC_EVENT_QUEUE_PENDING_TIME	(1000*90) //90 sec
#define ALL_SUITE_TESTS							(-1)
#define ATM_TEST_TRY(func)						CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(func))
#define ATM_TEST_FAILURE(func)					CU_ASSERT_FATAL(!SYSTEM_STATUS_IS_OK(func))

#define ATM_TEST_RUN_LEVEL_FIRST		0
#define ATM_TEST_RUN_LEVEL_INIT			1
#define ATM_TEST_RUN_LEVEL_PREPARE		2
#define ATM_TEST_RUN_LEVEL_ACTIVE		3
#define ATM_TEST_RUN_LEVEL_PVR			4
#define ATM_TEST_RUN_LEVEL_STANDBY		5
#define ATM_TEST_RUN_LEVEL_SHUTDOWN 	6
#define ATM_TEST_RUN_LEVEL_LOWPOWER     7
#define ATM_TEST_RUN_LEVEL_LAST 		13

/* mock function identifier enaumeration */

typedef enum
{
     ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName,
     ATM_TEST_MOCK_FUNC_MHC_API_SESSION_CreateSession,
     ATM_TEST_MOCK_FUNC_Last
} ATM_TEST_MOCK_FUNC;

const char* ATM_TEST_MOCK_FUNC_Name(ATM_TEST_MOCK_FUNC mock);

/*event/message types*/
typedef enum ATM_TEST_ASYNC_EVENT_TYPE_
{
    ATM_TEST_ASYNC_EVENT_TYPE_None = 0,
    ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
	ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
    ATM_TEST_ASYNC_EVENT_TYPE_Last
}ATM_TEST_ASYNC_EVENT_TYPE;

/*number of different queues to create*/
typedef enum {
	ATM_TEST_QUEUE_MAIN = 0,
	ATM_TEST_QUEUE_LAST 
} ATM_TEST_QUEUE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

void ATM_Test_InitialiseMocks(void);

void ATM_Test_UnInitialiseMocks(void);

/**
 * @brief Waits for a given mock function to be called by SPM a certain number of times
 * @param[in] mockFunc mock function you want to wait for
 * @param[in] timeout time out value in seconds
 * @param[in] nb_of_times how many times the mock function has to be called
 * @return ATM_STATUS_OK on success
 * @return ATM_STATUS_ERROR on error
 */
SYSTEM_STATUS ATM_TEST_WaitForMock(ATM_TEST_MOCK_FUNC mockFunc, uint32_t timeout, uint32_t nb_of_times);



/*===========================================================================*/
/**
 * @brief Reset the mock function executed count
 * @param[in] mockFunc mock function
 */
void ATM_TEST_ResetMockFuncExecutedCount(ATM_TEST_MOCK_FUNC mockFunc);

/*===========================================================================*/
/**
 * @brief Increment the mock function executed count
 *        This function must be called by the mocks which are in the SPM_TEST_MOCK_FUNC enum.
 * @param[in] mockFunc mock function
 */
void ATM_TEST_IncrementMockFuncExecutedCount(ATM_TEST_MOCK_FUNC mockFunc);

/*===========================================================================*/
/**
 * @brief Check the number of times the mock function has been executed against the expected count.
 * @param[in] mockFunc mock function
 * @param[in] expectedCount expected execution count
 */

/*===========================================================================*/
SYSTEM_STATUS ATM_TEST_CheckMockFuncExecutedCount(ATM_TEST_MOCK_FUNC mockFunc, uint32_t expectedCount);

/*===========================================================================*/
/**
 * @brief Get the mock function executed count
 * @param[in] mockFunc mock function
 * @param[out] callCount execution count
 */
void ATM_TEST_GetMockFuncExecutedCount(ATM_TEST_MOCK_FUNC mockFunc, uint32_t *callCount);

/*===========================================================================*/
/** @brief  Inits other components which are initialized BEFORE ATM to requested run-level
    @return None 
*/
void ATM_TEST_OtherCompsSuite(const char *suiteName, int numOfTests, ...);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Inits other components which are initialized BEFORE ATM to requested run-level
    @return None 
*/
void ATM_TEST_AddSuite_InitCompsPreATM(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Terms components which are initialized BEFORE ATM
    @return None 
*/
void ATM_TEST_AddSuite_TermCompsPreATM(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the run level test suites
    @return None 
*/
void ATM_TEST_AddSuite_Runlevel(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the run level test suites for CanalD configuration (No Campaign processing)
    @return None 
*/
void ATM_TEST_AddSuite_Runlevel_CanalD(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the dpe test suites
    @return None 
*/
void ATM_TEST_AddSuite_Dpe(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the dpe test suites
    @return None 
*/
void ATM_TEST_AddSuite_Dpe_Launch1(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the dpe lowpower test suites
    @return None
*/
void ATM_TEST_AddSuite_Dpe_Lowpower(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the dpg test suites (blacklist disabled)
    @return None
*/
void ATM_TEST_AddSuite_Dpg_Launch1(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the MplCat test suties
    @return None 
*/
void ATM_TEST_AddSuite_MplCat(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the MplCat Lowpower test suties
    @return None
*/
void ATM_TEST_AddSuite_MplCat_Lowpower(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the Mpl PS test suties
    @return None 
*/
void ATM_TEST_AddSuite_MplProfileStorage(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the Mpl PM test suties
    @return None 
*/
void ATM_TEST_AddSuite_MplProfileMessage(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the Mpl Blacklist test suties
    @return None 
*/
void ATM_TEST_AddSuite_MplBlacklist(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the MplContent test suites
    @return None 
*/
void ATM_TEST_AddSuite_MplContent(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the Campman test suties
    @return None 
*/
void ATM_TEST_AddSuite_Campman(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the Campman lowpower test suties
    @return None
*/
void ATM_TEST_AddSuite_Campman_Lowpower(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the carman test suites
    @return None
*/
void ATM_TEST_AddSuite_Carman(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the api test suites
    @return None 
*/
void ATM_TEST_AddSuite_Api(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the dpg test suites
    @return None 
*/
void ATM_TEST_AddSuite_Dpg(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add the dpg test suites
    @return None
*/
void ATM_TEST_AddSuite_Performance(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Add Suite that change the atm run level
    @param[in] suiteName	The new suite Name
	@param[in] numOfTests	The number of tests in the suite
	@param[in] ...			The tests ids
    @return None 
*/
void ATM_TEST_RUNLEVEL_ChangeLevelSuite(const char *suiteName, int numOfTests, ...);
/*===========================================================================*/


/*===========================================================================*/
/** @brief  
    @return  
*/
ATM_TEST_SYSTEMITC_API_QUEUE* ATM_TEST_asyncEventQueue_getQueue(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @return  
*/
ATM_TEST_SYSTEMITC_API_QUEUE* ATM_TEST_asyncEventQueue_getQueueByNum(ATM_TEST_QUEUE queue);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @return None 
*/
void ATM_TEST_DeleteTestQueues(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @return None 
*/
void ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, 
                                        ATM_TEST_ASYNC_EVENT_TYPE expectedEvent, 
                                        uint32_t expectedPayloadsize, 
                                        void *payload);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @return None 
*/
    void ATM_TEST_asyncEventQueue_checkNoEventReceived(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @param[in] sec
	@param[in] milly
    @return None 
*/
void ATM_TEST_Time_Delay(uint32_t sec, uint16_t milly);
/*===========================================================================*/

#endif /* _ATM_TEST_COMMON_H_ */
