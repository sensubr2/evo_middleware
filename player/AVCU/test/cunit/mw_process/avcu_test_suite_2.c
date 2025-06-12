#include "avcu_test_common.h"
#include "avcu_test_suites.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <CUnit.h>
#include "diag.h"
#include "diag_log.h"
#include "memman_api.h"
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <spawn.h>




/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int avcuTestSuiteInit_2(void);
static int avcuTestSuiteCleanup_2(void);

static void avcuTest2_0(void);

static void sessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event);

static void avcuTest2_0a(void);
/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo avcuTestSuiteTestsArray_2[] = {
        { "[0.0] avcu init test process", avcuTest2_0a },
	{ "[2.0] Create AVCU Session", avcuTest2_0 }
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
static void avcuTest2_0a(void)
{
	DIAG_DECLARE_FUNCTION("avcuTest2_0a");

	DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

	AVCU_TEST_TRY(AVCU_API_Init());
E_EXIT:
        DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

static void sessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event)
{
	DIAG_DECLARE_FUNCTION("sessionCb");

	DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

	DIAG_LOG_PARAMS(AVCU_TEST_LoggingId, ("sessionHandle=%d event=%d\n", event.eventType));

	DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

static void avcuTest2_0(void)
{

    int32_t fd_fifo_message = -1;
    int32_t fd_fifo_reply = -1;
    AVCU_TEST_IPC_MSG msg;
    char * ppargv[] = { "client_process", NULL };
    char * ppenv[] = { NULL };
    pid_t fake_app_pid = -1;
    uint8_t url[64] = "avcu://1002";
    AVCU_API_PARAM_BAG avcu_param_bag;
    AVCU_API_CONTEXT_HANDLE contextHandle;
    int bytes_read = 0;
    int bytes_write = 0;
    AVCU_API_FRAME frame;
    SYSTEM_STATUS temp_stat;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuTest2_0");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

        

    if (mkfifo("/fifo/test_avcu_ipc_message", S_IWUSR | S_IRUSR | S_IRGRP | S_IROTH) != 0)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Cannot mkfifo /fifo/test_avcu_ipc_message\n"));
    }
    else if(mkfifo("/fifo/test_avcu_ipc_reply", S_IWUSR | S_IRUSR | S_IRGRP | S_IROTH) != 0)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Cannot mkfifo /fifo/test_avcu_ipc_reply\n"));
    }
   else if (posix_spawn(&fake_app_pid,"/NDS/bin/client_process", NULL, NULL, ppargv, ppenv) != 0)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Cannot spawn fake app\n"));
    }
    else
    {
        /* IPC communication between client and server */
        fd_fifo_message = open("/fifo/test_avcu_ipc_message", O_RDWR);
        if (fd_fifo_message == -1)
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Cannot open /fifo/test_avcu_ipc_message\n"));
        }
        else if((fd_fifo_reply = open("/fifo/test_avcu_ipc_reply", O_RDWR)) == -1)
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Cannot open /fifo/test_avcu_ipc_reply\n"));
        }
        else
        {    
            /* Wait for the message from client process*/
            while(1) 
            {
                bytes_read =  read(fd_fifo_message,(void*)&msg, sizeof(msg));
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("bytes_read = 0x%x, msg_size = 0x%x, msg_type = 0x%x\n", bytes_read, sizeof(msg), msg.type));
                if(bytes_read != sizeof(msg))
                {
                    char s[64];
                    strerror_r(errno,s,64);
                    DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("!! Unsure if Client_Process terminated -> %.*s", 64,s));
                    break;
                }
                else if(msg.type == AVCU_TEST_CALL_GET_CURRENT_FRAME_API)  
                {
                    status = AVCU_API_InitParameterBag(&avcu_param_bag);
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                         DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_InitParameterBag failed with status = 0x%x", status));
                    }
                    else
                    {
                        snprintf((char*)url, AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH, "avcu://%d", msg.msg_data);
                        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("URL = %s\n", url));
                        status = AVCU_API_CreateContext((const char *)url, &avcu_param_bag, &contextHandle);
                        if(!SYSTEM_STATUS_IS_OK(status))
                        {
                            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_CreateContext failed with status = 0x%x", status));
                        }
                        else
                        {
                            temp_stat = avcuTest_GetFrame(contextHandle, &frame);
                            if(temp_stat != AVCU_API_STATUS_EOF_REACHED)
                            {
                                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("avcuTest_GetFrame failed with status = 0x%x and expected_status = AVCU_API_STATUS_EOF_REACHED", temp_stat));
                            }
                            status = AVCU_API_DestroyContext(contextHandle);
                            if(!SYSTEM_STATUS_IS_OK(status))
                            {
                                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroyContext failed with status = 0x%x", status));
                            }
                        }
                    }
                    msg.type = AVCU_TEST_GET_CURRENT_FRAME_API_COMPLETED;
                    msg.msg_data = 0;
                    bytes_write = write(fd_fifo_reply, (void*)&msg, sizeof(msg));
                    if(bytes_write != sizeof(msg))
                    {
                        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("bytes_write failed actual = 0x%x and exp = 0x%x", bytes_write, sizeof(msg)));
                    }
                }
                else
                {
                   DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("<<< Fake APP_Process terminated with value %d\n",  msg.msg_data));
                    break;
                }
            }
        }
    }
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Closing the IPC FIFO\n"));
    if(fd_fifo_message != -1)
    {
        close(fd_fifo_message);
    }
    if(fd_fifo_reply != -1)
    {
        close(fd_fifo_reply);
    }

}



/*===========================================================================*/
void AVCU_TEST_addSuite_2(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, avcuTestSuiteInit_2, avcuTestSuiteCleanup_2);

	if (numOfTests == -1){
		for (i=0; i<(sizeof(avcuTestSuiteTestsArray_2)/sizeof(avcuTestSuiteTestsArray_2[0])); i++){
            CU_add_test(pSuite, avcuTestSuiteTestsArray_2[i].pName, avcuTestSuiteTestsArray_2[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, avcuTestSuiteTestsArray_2[testNumber].pName, avcuTestSuiteTestsArray_2[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*===========================================================================*/
static int avcuTestSuiteInit_2(void)
{
	return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuTestSuiteCleanup_2(void)
{
	return 0; /* SUCCESS */
}
