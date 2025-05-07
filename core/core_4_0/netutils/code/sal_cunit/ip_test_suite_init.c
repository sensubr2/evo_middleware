/**********************************************************************************
*
*
*  File Name            : ip_test_suite_init.c
*  Authors              : Hemant Kumar and Deepika Kini
*  Description          : File contains the triggering of testcases  
**********************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "ip_test_internal.h"

#ifdef STB 
#include "ucos.h"
#include "coretask.h"
#ifndef IP_CUNIT_PRIORITY
#define IP_CUNIT_PRIORITY (204)
#endif
#ifndef IP_CUNIT_TASK
#define IP_CUNIT_TASK (0x90)
#endif
#define IP_CUNIT_QUE_SIZE         (100)
#define IP_CUNIT_TASK_STACK_SIZE  (1024 *5)
#endif

#define START_CASE 1
#define SERVER_END_CASE 4
#define CLIENT_END_CASE 6

#define CLIENT 1
#define SERVER 0
#define TRUE  1
#define FALSE 0

#define CLIENT_TO_SERVER 10
#define SERVER_TO_CLIENT 20

#ifdef STB
static uint32_t     f_ip_cunit_task_stack[IP_CUNIT_TASK_STACK_SIZE / 4];
static void *       f_ip_cunit_queue_buffer[IP_CUNIT_QUE_SIZE];
static OS_EVENT *   f_ip_cunit_event_queue;


void IP_CUNIT_Task(void *payload);


/******************************************************************************
 *  Function Name : IP_CUNIT_Init
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a buffer for postig events internally and adds the
 *                cunit ip cunit as new task.
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/

void IP_CUNIT_Init (void)
{
    OS_STATUS os_return_status;
    f_ip_cunit_event_queue = OSQCreate(f_ip_cunit_queue_buffer, IP_CUNIT_QUE_SIZE);
	
    if (NULL != f_ip_cunit_event_queue)
    {

        os_return_status = OSAddTask(
                                IP_CUNIT_Task,
                                IP_CUNIT_PRIORITY,
                                f_ip_cunit_task_stack,
                                IP_CUNIT_TASK_STACK_SIZE );

        if(OS_NO_ERR != os_return_status)
        {
            CU_ASSERT_FATAL(INVALID_VALUE);
        }
    }

}


/******************************************************************************
 *  Function Name : IP_CUNIT_Init
 *****************************************************************************/
 /*!
 *  \brief          This interface will trigger the cunit to run .. this is activated from a key press.
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/

void IP_CUNIT_Trigger(void)
{
    OSQEasyPost( NULL,0,f_ip_cunit_event_queue,
                          OSGetTaskID(),
                          IP_CUNIT_TASK,
                          IP_CUNIT_TRIGGER_SUITE) ;
}

/*****************************************************************************
 *  Function Name : IP_CUNIT_Task
 *****************************************************************************/
 /*!
 *  \brief          IP CUNIT task to process all events
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/

void IP_CUNIT_Task(void *payload)
{
    OSMsg *         msg;
    uint8_t  		err;
    uint16_t        mode;  
	uint16_t        cont;
	
    OSSemPend(task_sync_sem, 0, &err);
    OSSemPost(task_sync_sem);

    while (TRUE)
    {
        msg = OSQPend(f_ip_cunit_event_queue, 0, &err);

        if(msg != NULL)
        {
            switch ( msg->msg_ev)
            {
                case IP_CUNIT_TRIGGER_SUITE: 
                { 
                    mode=CLIENT;
					IP_Test_Harness_cunit_application(mode,START_CASE,CLIENT_END_CASE);
                    sleep(CLIENT_TO_SERVER);
					mode=SERVER;
                    IP_Test_Harness_cunit_application(mode,START_CASE,SERVER_END_CASE);                                             
                }
                break;
                
                default: 
                break;
            }
            /* free the buffer */
             OSFreeMsgBuffer (msg);
        }
    }
}
#else
int main()
{
uint16_t		  mode;
mode = SERVER;
IP_Test_Harness_cunit_application(mode,START_CASE,SERVER_END_CASE);
sleep(SERVER_TO_CLIENT);
mode = CLIENT;  
IP_Test_Harness_cunit_application(mode,START_CASE,CLIENT_END_CASE);
return 0;
}
#endif
/******************************************************************************
 *  Function Name : IP_Test_Harness_cunit_application
 *****************************************************************************/
 /*!
 *  \brief         This would  Register the cunit and intialise the suites and internally its respective
 *                testcase.Finally makes a call for running all testcase.
 *  \param[in]      mode - client=1 server=0
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/


void IP_Test_Harness_cunit_application(uint16_t mode, uint16_t suite_from, uint16_t suite_to)
{
    uint16_t registered=0;
    if (CUE_SUCCESS != CU_initialize_registry())
    {
       CU_ASSERT_FATAL(INVALID_VALUE);
	}
	else
    {
		if (CLIENT == mode)
        {
             if (TRUE != addTestSuite_IP_Client_Harness(mode,suite_from,suite_to))
             {
             	registered = 0;
             }
             else
             {
                registered=1;
             }
		}
    	else if (SERVER == mode)
        {
        	if (TRUE != addTestSuite_IP_Server_Harness(mode,suite_from,suite_to))
          	{
           		registered = 0;
          	}
         	else
         	{
                registered = 1;
         	}
		}
		else
		{
			CU_ASSERT_FATAL(INVALID_VALUE); 
			
		}
    
    	if (1 == registered)
        {
            IP_Run_Tests();
            CU_cleanup_registry();
        }
     }	
   }

/******************************************************************************
 *  Function Name : addTestSuite_IP_Client_Harness
 *****************************************************************************/
 /*!
 *  \brief         intialise the client suites and internally its respective testcase.
 *
 *  \param[in]      n_suites -total suites required. Parameter not used for future use only.
 *  \param[in]      suite_from - to run suites from the suite specifed
 *  \param[in]      suite_to - to run suites till the number specified
 *  \return         BOOL TRUE OR FALSE as a result of suite and testcase initilization.
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/


IP_RET_STATUS addTestSuite_IP_Client_Harness(uint16_t n_suites, uint16_t suite_from, uint16_t suite_to)
{
    IP_RET_STATUS return_status=FALSE;
    uint16_t  suite_loop;
    CU_ErrorCode error;

    for (suite_loop=suite_from;suite_loop<=suite_to;suite_loop++)
    {
        switch(suite_loop)
        {
            case 1:
                    error = CUNIT_IP_Suite_TCPV6CL();
                break;
            case 2:
                    error = CUNIT_IP_Suite_TCPV4CL();
                break;     
            case 3:
                    error = CUNIT_IP_Suite_UDPV6CL();
               break;
            case 4:
                    error = CUNIT_IP_Suite_UDPV4CL();
               break;
			case 5:
					error = CUNIT_IP_Suite_TCP_BadHostName();
			   break;				
			case 6:
					error = CUNIT_IP_Suite_TCP_serverdown();
			   break;			
         }
        if(error != CUE_SUCCESS)
        {
            return_status = FALSE;
        }
        else
        {
            return_status = TRUE;
        }
	}
return return_status;
}

/******************************************************************************
 *  Function Name : addTestSuite_IP_Server_Harness
 *****************************************************************************/
 /*!
 *  \brief         intialise the server suites and internally its respective testcase.
 *
 *  \param[in]      n_suites -total suites required. Parameter not used for future use only.
 *  \param[in]      suite_from - to run suites from the suite specifed
 *  \param[in]      suite_to - to run suites till the number specified
 *  \return         BOOL TRUE OR FALSE as a result of suite and testcase initilization.
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/


IP_RET_STATUS addTestSuite_IP_Server_Harness(uint16_t n_suites, uint16_t suite_from, uint16_t suite_to)
{
    IP_RET_STATUS return_status=FALSE;
    uint16_t  suite_loop;
    CU_ErrorCode error;

    for (suite_loop=suite_from;suite_loop<=suite_to;suite_loop++)
    {
        switch(suite_loop)
        {
            case 1:
                    error=CUNIT_IP_Suite_TCPV6SR();
               break;
            case 2:
                    error=CUNIT_IP_Suite_TCPV4SR();
               break;      
            case 3:
                    error=CUNIT_IP_Suite_UDPV6SR();
               break;
            case 4:
                    error=CUNIT_IP_Suite_UDPV4SR();
               break;
        }
        if(error != CUE_SUCCESS)
        {
            return_status = FALSE;
        }
        else
        {
            return_status = TRUE;
        }
    }
return  return_status;
}
/******************************************************************************
 *  Function Name : IP_Run_Tests
 *****************************************************************************/
 /*!
 *  \brief         to run testcase and output the result in the form of file or console for
 *            either automated or basic
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/

void IP_Run_Tests()
{
#ifdef CU_AUTOMATED
         CU_automated_run_tests();       /* runs the registered suites and tests */
        (void) CU_list_tests_to_file(); /* generates the test list XML file */
#else
#if CU_BASIC
        CU_basic_run_tests();
#endif
#endif
}

/******************************************************************************
 *  Function Name : test_suite_no
 *****************************************************************************/
 /*!
 *  \brief        To ouput to the file in case of automated and in basic  to set  the mode.
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/

void IP_Set_Result_Format(char * test_suite_no)
{
    char cunit_results_file[50];

#ifdef CU_AUTOMATED
    snprintf(cunit_results_file, sizeof(cunit_results_file), "/NDS/%s",test_suite_no);
    CU_set_output_filename(cunit_results_file);
#else
#if CU_BASIC
    CU_basic_set_mode( CU_BRM_VERBOSE );
#endif
#endif
}


