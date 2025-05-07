#include "stdafx.h"
#include "testcases.h"

using namespace bmock;

/*Global Variables*/
int f_controlOSQCreate = 1;
int f_controlOSTaskCreate = 1;


class WorkerThreadInitTestCase
{
	public:
		int32_t retSuccess;
		int32_t retFailure;
        OS_EVENT* expect_sem;
        OS_EVENT* expect_err_sem;
		unsigned long int * ThreadId;
		unsigned char priority;
		void * arg;
		unsigned long * stack_start;
		unsigned long stack_size;

		WorkerThreadInitTestCase()
		{
			retSuccess = ERR_DAVINCI_OK;
			retFailure = ERR_DAVINCI_FAILED;
			expect_sem = new(OS_EVENT);
			expect_err_sem = NULL;

		}

		~WorkerThreadInitTestCase()
		{
			if(expect_sem != NULL)
			{
				delete expect_sem;
				expect_sem = NULL;
			}
		}
};

/*
 * Sem creation success
 */
BMOCK_TEST(WorkerThreadInitTestCase, tc0)
{	
	BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(retSuccess = WorkerThread_Init());	
	BOOST_CHECK_EQUAL(retSuccess, ERR_DAVINCI_OK);
	
	BMOCK_VERIFY;
}

/*
 * Sem creation failed
 */
BMOCK_TEST(WorkerThreadInitTestCase, tc1)
{	
	BMOCK_EXPECT_RETURN(expect_err_sem,OSSemCreate(1));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(retSuccess = WorkerThread_Init());	
	BOOST_CHECK_EQUAL(retSuccess, ERR_DAVINCI_FAILED);
	
	BMOCK_VERIFY;
}

/*
 * Sem creation success
 * Queue creation failed
 */
BMOCK_TEST(WorkerThreadInitTestCase, tc2)
{	
	BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));

	BMOCK_REPLAY;
	f_controlOSQCreate = 0;
	BOOST_CHECK_NO_THROW(retSuccess = WorkerThread_Init());	
	BOOST_CHECK_EQUAL(retSuccess, ERR_DAVINCI_FAILED);
	
	BMOCK_VERIFY;
}

/*
 * Sem creation success
 * 1st Queue creation success
 * 2nd Queue creation failed
 */
BMOCK_TEST(WorkerThreadInitTestCase, tc3)
{	
	BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));

	BMOCK_REPLAY;
	f_controlOSQCreate = 2;
	BOOST_CHECK_NO_THROW(retSuccess = WorkerThread_Init());	
	BOOST_CHECK_EQUAL(retSuccess, ERR_DAVINCI_FAILED);
	
	BMOCK_VERIFY;
}

/*
 * Sem creation success
 * Queue creation success
 * Task creation failed
 */
BMOCK_TEST(WorkerThreadInitTestCase, tc4)
{	
	BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));

	BMOCK_REPLAY;
	f_controlOSQCreate = 1;
	f_controlOSTaskCreate = 0;
	BOOST_CHECK_NO_THROW(retSuccess = WorkerThread_Init());	
	BOOST_CHECK_EQUAL(retSuccess, ERR_DAVINCI_FAILED);
	
	BMOCK_VERIFY;
}

/*
 * Sem creation success
 * Queue creation success
 * 1st Task creation success
 * 2nd Task creation failed
 */
BMOCK_TEST(WorkerThreadInitTestCase, tc5)
{	
	BMOCK_EXPECT_RETURN(expect_sem,OSSemCreate(1));

	BMOCK_REPLAY;
	f_controlOSQCreate = 1;
	f_controlOSTaskCreate = 2;
	BOOST_CHECK_NO_THROW(retSuccess = WorkerThread_Init());	
	BOOST_CHECK_EQUAL(retSuccess, ERR_DAVINCI_FAILED);
	
	BMOCK_VERIFY;
}
