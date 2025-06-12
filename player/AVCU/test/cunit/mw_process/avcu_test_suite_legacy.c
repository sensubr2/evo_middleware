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
#include "systemutil_thread.h"
#include <pthread.h>
#include <fcntl.h>
#include <spawn.h>




/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int avcuTestSuiteInit_legacy(void);
static int avcuTestSuiteCleanup_legacy(void);

void avcuTestLegacy_0(void);


/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DECLARE_LOGGING_ID


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo avcuTestSuiteTestsArray_legacy[] = {
    { "[0.0] Legacy Test Start", avcuTestLegacy_0 },
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

void avcuTestLegacy_0(void)
{
    int ret = 0;
    char *envs[] = { NULL };
    char *argv[20];
    pid_t pid = -1, p = -1;
    int status;
    FILE *fp = 0;
    char *line = NULL;
    ssize_t re;
    size_t len = 0;
    char *pch;
    int argc = 0;

    DIAG_DECLARE_FUNCTION("avcuTestLegacy_0");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    fp = fopen("/NDS/samples_list.ci.txt", "r");
    if(fp == NULL)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Open samples_list.ci.txt failed"));
        return;
    }
    
    while((re = getline(&line, &len, fp)) != -1)
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Line  = %s", line)); 
        pch = strtok(line, "\t ");
        argc = 0;
        argv[argc] = "/NDS/bin/bins/avcu_process";
        argc++;
        while(pch != NULL)
        {
            argv[argc] = pch;
            argc++;
            pch = strtok(NULL, "\t \n");
        }
        argv[argc] = 0;

        
        ret = posix_spawn(&pid, "/NDS/bin/avcu_process", NULL, NULL, argv, envs);
        if(ret != 0)
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("posix_spawn failed\n"));
            return;
        }

        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("avcu_process pid = 0x%0x\n", pid));

        p = waitpid(pid, &status, 0);
        if(p == pid)
        {
              DIAG_LOG_INFO(AVCU_TEST_LoggingId, (" p = 0x%x, pid = 0x%x\n", p, pid));
        }
        if (WIFEXITED(status))
        {
              DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("The avcu_process exited normally"));
	      if(WEXITSTATUS(status) != 0)
	      {
                  DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("The legacy test failed, status = 0x%x", status));
                  CU_ASSERT(false);
	      } 
        }
        else
        {
              DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("The mw_process exited abnormally\n"));
        }
    }
    if(line)
    {
        free(line);
    }
    if(fp)
    {
        fclose(fp);
    }
    return;
}

/*===========================================================================*/
void AVCU_TEST_addSuite_legacy(const char *suiteName, int numOfTests, ...){
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuTestSuiteInit_legacy, avcuTestSuiteCleanup_legacy);

    if (numOfTests == -1){
        for (i=0; i<(sizeof(avcuTestSuiteTestsArray_legacy)/sizeof(avcuTestSuiteTestsArray_legacy[0])); i++){
            CU_add_test(pSuite, avcuTestSuiteTestsArray_legacy[i].pName, avcuTestSuiteTestsArray_legacy[i].pTestFunc);
        }
    }
    else{
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++){
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuTestSuiteTestsArray_legacy[testNumber].pName, avcuTestSuiteTestsArray_legacy[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuTestSuiteInit_legacy(void)
{
    return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuTestSuiteCleanup_legacy(void)
{
    return 0; /* SUCCESS */
}
