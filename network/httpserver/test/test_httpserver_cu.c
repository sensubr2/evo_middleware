/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */

#include <test_httpserver.h>
#include <memman_api.h>
#include <diag_log.h>
#include <diag.h>
#include <systemconfig.h>
#include <systemtime.h>
#include <systemutil_hash_md5.h>
#include <time.h>
#include <sys/stat.h>

/*TESTS SUITES ACTIVATION---------------------------------*/

#define HTTPSERVER_TEST_ACTIVATE_MONGOOSE        1
#define HTTPSERVER_TEST_ACTIVATE_COMMON          1
#define HTTPSERVER_TEST_ACTIVATE_DIGEST          1
#define HTTPSERVER_TEST_ACTIVATE_DOWNLOAD        1
#define HTTPSERVER_TEST_ACTIVATE_PARALLEL_DOWNLOAD	1
#define HTTPSERVER_TEST_ACTIVATE_GETSOCKET       1
#define HTTPSERVER_TEST_ACTIVATE_SECURITY        1
#define HTTPSERVER_TEST_ACTIVATE_ALIAS           1
#define HTTPSERVER_TEST_ACTIVATE_NOMINAL         0  /* Let this test suite to 0 as it is unstable */
#define HTTPSERVER_TEST_ACTIVATE_IPV6            0  /* Cannot be activated till CI does not support IPv6 */

/*define---------------------------------*/
#define HTTPSERVER_TEST_DIAG_NAME          "HTTPSERVER_TEST"
#define HTTPSERVER_TEST_CONFIG_FILE_NAME  "httpserver_test.cfg"
#define HTTPSERVER_TEST_MEMORY_POOL_SECTION_NAME "MEMORY_CONFIGURATION"
#define HTTPSERVER_TEST_POOL_NAME "POOL_NAME"
#define HTTPSERVER_TEST_POOL_SIZE "POOL_SIZE"
#define HTTPSERVER_TEST_POOL_FLAGS "POOL_FLAGS"

/*Global variables definition-------------------------*/
DIAG_LOG_uiSegmentId_t          g_httpserver_diag_tests = 0U;
MEMMAN_API_MemoryPoolHandle *g_HTTPSERVER_TEST_mem_pool = NULL;
char * gbuffer = NULL;
char * gbuffer2 = NULL;

/*Extern variables -------------------------*/
extern int HTTPSERVER_Mongoose_RegisterSuite(void);

extern int HTTPSERVER_Common_RegisterSuite(void);

extern int HTTPSERVER_Nominal_RegisterSuite(void);

extern int HTTPSERVER_Digest_RegisterSuite(void);

extern int HTTPSERVER_Download_RegisterSuite(void);

extern int HTTPSERVER_Parallel_Download_RegisterSuite(void);

extern int HTTPSERVER_GetSocket_RegisterSuite(void);

extern int HTTPSERVER_Security_RegisterSuite(void);

extern int HTTPSERVER_Alias_RegisterSuite(void);

extern int HTTPSERVER_IPV6_RegisterSuite(void);

/*local functions declaration-------------------------*/
static SYSTEM_STATUS HTTPSERVER_DiagInit(void);

static SYSTEM_STATUS HTTPSERVER_Test_ConfigureMemory(void);

/*local functions--------------------------------------*/
static SYSTEM_STATUS HTTPSERVER_DiagInit(void)
{
   SYSTEM_STATUS status = HTTPSERVER_TEST_STATUS_OK;
   SYSTEMTIME_CLOCK_CALENDAR  lUtcTime;

   (void)DIAG_Init();

   if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
   {
      printf("FATAL: Failed to init DIAG LOG for HTTPSERVER_TESTS !!!\n");
      status = HTTPSERVER_TEST_STATUS_ERROR;
   }
   else if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment( (const char*)HTTPSERVER_TEST_DIAG_NAME,
                                                                     (uint32_t)strlen(HTTPSERVER_TEST_DIAG_NAME),
                                                                     (DIAG_CMN_tRPCTable_t*)NULL,
                                                                     (DIAG_LOG_uiSegmentId_t*)&g_httpserver_diag_tests ))
   {
      printf("FATAL: Failed to register the trace segment of HTTPSERVER_TESTS \n");
      status = HTTPSERVER_TEST_STATUS_ERROR;
   }
   else if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_FormatTraceSegment(g_httpserver_diag_tests,
                                                                   "",
                                                                   "",
                                                                   " %p %t %T %f@%m %l"))
   {
      printf("FATAL: DIAG_LOG_FormatTraceSegment \n");
      status = HTTPSERVER_TEST_STATUS_ERROR;
   }
   else
   {
      /* Mis ra*/
   }

   /* Set Time */
   lUtcTime.year   = 2010U;
   lUtcTime.month  = 5U  ;
   lUtcTime.day    = 25U;
   lUtcTime.hour   = 10U;
   lUtcTime.minute = 0U;
   lUtcTime.second = 0U;

   (void)SYSTEMTIME_SetTime( &lUtcTime, 0);

   return status;
}

static SYSTEM_STATUS HTTPSERVER_Test_ConfigureMemory(void)
{
   SYSTEM_STATUS status = HTTPSERVER_TEST_STATUS_ERROR;
   SYSTEM_STATUS memman_status;

   uint8_t pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
   uint32_t pool_name_len = (uint32_t)MEMMAN_API_MAX_POOL_NAME_LEN;
   uint32_t pool_size, l_pool_flags;
   SYSTEMCONFIG_HANDLE config_handle;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_ConfigureMemory"));

   if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(HTTPSERVER_TEST_CONFIG_FILE_NAME,
                                                       &config_handle))
   {
      HTTPSERVER_TEST_DIAG_LOG_FATAL(("Could not open config file"));
   }
   else if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                  HTTPSERVER_TEST_MEMORY_POOL_SECTION_NAME,
                                                                  HTTPSERVER_TEST_POOL_NAME,
                                                                  &pool_name_len,
                                                                  (char*)pool_name))
   {
      HTTPSERVER_TEST_DIAG_LOG_FATAL(("Could not get memory pool name"));
   }
   else if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                   HTTPSERVER_TEST_MEMORY_POOL_SECTION_NAME,
                                                                   HTTPSERVER_TEST_POOL_SIZE,
                                                                   &pool_size))
   {
      HTTPSERVER_TEST_DIAG_LOG_FATAL(("Could not get memory pool size"));
   }
   else if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                   HTTPSERVER_TEST_MEMORY_POOL_SECTION_NAME,
                                                                   HTTPSERVER_TEST_POOL_FLAGS,
                                                                   &l_pool_flags))
   {
      HTTPSERVER_TEST_DIAG_LOG_FATAL(("Could not get memory pool flags"));
   }
   else if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
   {
      HTTPSERVER_TEST_DIAG_LOG_FATAL(("Could not close config file"));
   }
   else
   {
      memman_status = MEMMAN_API_MemoryPoolCreateP(&g_HTTPSERVER_TEST_mem_pool,
                                                   (char*)pool_name,
                                                   l_pool_flags,
                                                   NULL,
                                                   pool_size,
                                                   MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                   0U);

      if (memman_status != MEMMAN_API_STATUS_OK)
      {
         if (memman_status == MEMMAN_API_STATUS_POOL_EXISTS)
         {
            /* pool already created at higher level */
            /* pool handle is valid */
            status = HTTPSERVER_TEST_STATUS_OK;
         }
         else
         {
            memman_status = MEMMAN_API_MemoryPoolCreateP(&g_HTTPSERVER_TEST_mem_pool,
                                                         "HTTPSERVER_TEST",
                                                         0U, /* Flags not documented */
                                                         NULL,
                                                         (uint32_t)(64*1024),
                                                         MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                         0U);

            if (memman_status != MEMMAN_API_STATUS_OK)
            {
               if (memman_status == MEMMAN_API_STATUS_POOL_EXISTS)
               {
                  /* pool already created at higher level */
                  /* pool handle is valid */
                  status = HTTPSERVER_TEST_STATUS_OK;
               }
               else
               {
                  /* FAILURE (other error code) */
                  HTTPSERVER_TEST_DIAG_LOG_FATAL(("Could not create memory pool %x", memman_status));
               }
            }
         }
      }
      else
      {
         status = HTTPSERVER_TEST_STATUS_OK;
      }
   }

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(status);
   return status;
}

/*--------------------------------------------------------------------------*/
void * HTTPSERVER_TEST_UTIL_malloc ( uint32_t size )
{
   void *ret = NULL;

   if( NULL == (ret = MEMMAN_API_AllocStaticP(g_HTTPSERVER_TEST_mem_pool, size)))
   {
      printf("Could not alloc memory %d !!!!\n", size);
   }

   return ret;
}

SYSTEM_STATUS HTTPSERVER_TEST_UTIL_free( void * ptr )
{
   return MEMMAN_API_FreeStaticP(g_HTTPSERVER_TEST_mem_pool, ptr);
}

int HTTPSERVER_TEST_UTIL_PrintMsg(char *msg)
{
   printf("%s\n",msg);
   return 0;
}

int HTTPSERVER_TEST_UTIL_PrintErrFunc(char *msg)
{
   printf("%s\n",msg);
   return 0;
}

/*-------------------------------------------------------------------------*/

int
main (int argc, char* argv[])
{
   SYSTEMTIME_CLOCK_CALENDAR utc_time;
   struct stat buf_stat;

   printf("Entering main() of unitary tests \n");

   argv = argv;

   /**** Prepare components needed for tests *****/
   /* Init DIAG LOG */
   if(HTTPSERVER_TEST_STATUS_OK != HTTPSERVER_DiagInit())
   {
      printf("HTTPSERVER_DiagInit() failed !!!\n");
   }

   /* Init memman */
   if( MEMMAN_API_STATUS_OK != MEMMAN_API_Init() )
   {
      printf("Failed MEMMAN_Init \n");
      return 1;
   }
   else if( HTTPSERVER_TEST_STATUS_OK != HTTPSERVER_Test_ConfigureMemory() )
   {
      printf("Failed HTTPSERVER_Test_ConfigureMemory");
   }
   else
   {
      /* Allocate a big buffer for requests to send */
      gbuffer = HTTPSERVER_TEST_UTIL_malloc(GBUFFERSIZE * sizeof(char));
      gbuffer2 = HTTPSERVER_TEST_UTIL_malloc(GBUFFERSIZE2 * sizeof(char));
   }

   /* Init time */
   /* Get Time from the SCD Process file,
    * which was copied with the last modified time matching to the scp on the NFS.
    */
   (void)memset(&buf_stat,0,sizeof(struct stat));
   if(0 != stat("/NDS/bin/SCD_Process",&buf_stat))
   {
       printf("Cannot stat test file  (errno : %d)\n",errno);
       return 1;
   }

   if(!SYSTEM_STATUS_IS_OK(SYSTEMTIME_Init()))
   {
      printf("Failed SYSTEMTIME_Init \n");
      return 1;
   }
   else if(!SYSTEM_STATUS_IS_OK(SYSTEMTIME_ConvertTimeDateToClockCalendar((SYSTEMTIME_TIMEDATE)buf_stat.st_mtime,
                                                                          &utc_time)))
   {
      printf("Failed SYSTEMTIME_ConvertTimeDateToClockCalendar");
      return 1;
   }
   else if(!SYSTEM_STATUS_IS_OK(SYSTEMTIME_SetTime(&utc_time,
                                                   0)))
   {
      printf("Failed SYSTEMTIME_SetTime");
      return 1;
   }
   else
   {
      /* Misra */
   }

   (void)SYSTEMUTIL_THR_Init();
   (void)SYSTEMUTIL_THR_SetProcessName("SCD_Process",(uint32_t)strlen("SCD_Process"));

   if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_MD5_Init()))
   {
      printf("Failed SYSTEMUTIL_HASH_MD5_Init \n");
      return 1;
   }

   /*********** Initialise CUnit ******************/
   if (CU_initialize_registry() != CUE_SUCCESS) {
       printf("Initialization of Test Registry failed.");
       return (-1);
   }
#if HTTPSERVER_TEST_ACTIVATE_MONGOOSE
   if (HTTPSERVER_Mongoose_RegisterSuite()) {
       printf("HTTPSERVER_Mongoose_RegisterSuite failed");
       return (-1);
   }
#endif

#if HTTPSERVER_TEST_ACTIVATE_COMMON
   if (HTTPSERVER_Common_RegisterSuite()) {
       printf("HTTPSERVER_Common_RegisterSuite failed");
       return (-1);
   }
#endif

#if defined(HTTP_AUTHORIZE_PDL_WITH_OTHER_DIGEST_ALGO)
#if HTTPSERVER_TEST_ACTIVATE_DIGEST
   if (HTTPSERVER_Digest_RegisterSuite()) {
       printf("HTTPSERVER_Digest_RegisterSuite failed");
       return (-1);
   }
#endif
#endif

#if HTTPSERVER_TEST_ACTIVATE_DOWNLOAD
   if (HTTPSERVER_Download_RegisterSuite()) {
       printf("HTTPSERVER_Download_RegisterSuite failed");
       return (-1);
   }
#endif

#if defined(HTTP_AUTHORIZE_PDL_WITH_OTHER_DIGEST_ALGO)
#if HTTPSERVER_TEST_ACTIVATE_PARALLEL_DOWNLOAD
   if (HTTPSERVER_Parallel_Download_RegisterSuite()) {
       printf("HTTPSERVER_Parallel_Download_RegisterSuite failed");
       return (-1);
   }
#endif
#endif

#if HTTPSERVER_TEST_ACTIVATE_GETSOCKET
   if (HTTPSERVER_GetSocket_RegisterSuite()) {
       printf("HTTPSERVER_GetSocket_RegisterSuite failed");
       return (-1);
   }
#endif

#if HTTPSERVER_TEST_ACTIVATE_SECURITY
   if (HTTPSERVER_Security_RegisterSuite()) {
       printf("HTTPSERVER_Security_RegisterSuite failed");
       return (-1);
   }
#endif

#if HTTPSERVER_TEST_ACTIVATE_ALIAS
   if (HTTPSERVER_Alias_RegisterSuite()) {
       printf("HTTPSERVER_Alias_RegisterSuite failed");
       return (-1);
   }
#endif

#if HTTPSERVER_TEST_ACTIVATE_NOMINAL
   if (HTTPSERVER_Nominal_RegisterSuite()) {
       printf("HTTPSERVER_Nominal_RegisterSuite failed");
       return (-1);
   }
#endif

#if HTTPSERVER_TEST_ACTIVATE_IPV6
   if (HTTPSERVER_IPV6_RegisterSuite()) {
       printf("HTTPSERVER_IPV6_RegisterSuite failed");
       return (-1);
   }
#endif

   printf("cunit_init succeeded \n");

#ifndef HTTP_MOUNT_PLUGFS
    CU_set_output_filename("/NDS/httpserver_test");
#else
    CU_set_output_filename("/mnt/plugfs/httpserver_test");
#endif

   /******** Execute CUnit *******************/
   if (CUE_SUCCESS != CU_list_tests_to_file())
   {
      printf("CU_list_tests_to_file() fails: %s.\n",
             CU_get_error_msg());
   }
   else
   {
      printf("CU_automated_run_tests() running \n");
      CU_automated_run_tests();
      printf("CU_automated_run_tests() terminated \n");
   }

   CU_cleanup_registry();

   printf("CU_cleanup_registry() \n");


   /*********** Clean components used for tests ****************/
   (void)HTTPSERVER_TEST_UTIL_free(gbuffer);
   (void)HTTPSERVER_TEST_UTIL_free(gbuffer2);

   if(MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolDestroyP(g_HTTPSERVER_TEST_mem_pool))
   {
      printf("HTTPSERVER_TEST memory pool was badly destroyed !!!! \n");
   }

   (void)SYSTEMUTIL_HASH_MD5_Init();
   (void)SYSTEMUTIL_THR_Term();
   (void)SYSTEMTIME_Term();
   (void)MEMMAN_API_Term();
   (void)DIAG_LOG_UnregisterTraceSegment(g_httpserver_diag_tests);
   (void)DIAG_LOG_Term();
   (void)DIAG_Term();

   printf("Leaving main() of unitary tests \n");

   return (int) CU_get_error();
}
