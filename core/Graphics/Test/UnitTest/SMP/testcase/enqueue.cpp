
#include "stdafx.h"
#include "testcases.h"

using namespace bmock;
JOB_DESCRIPTION jd = {JOB_TYPE_DECODE_IMAGE};
AsyncImageRequestData* imageRequestData;
AsyncRawImageDecode rawImageData;

int f_controlHeapAllocate = 1;
int f_controlOSQPostPayload = 1;

static void decodeImageUsingThread(void *params, int32_t paramsSize, int32_t requestID)
{
	return;
}

class WorkerThreadEnqueueTestCase
{
	public:
		int32_t retSuccess;
		int32_t retFailure;
		//uint8_t *imageData;
		unsigned char *imageData;
		void * userID;
		
        
		WorkerThreadEnqueueTestCase()
		{
			retSuccess = ERR_DAVINCI_OK;
			retFailure = ERR_DAVINCI_FAILED;

			//imageData = new(uint8_t);
			imageData = new(unsigned char);
			imageRequestData = new (AsyncImageRequestData);

			imageRequestData->ImageData.rawImageData.data = imageData;
			imageRequestData->ImageData.rawImageData.height = 0;
			imageRequestData->ImageData.rawImageData.length = sizeof(imageData);
			imageRequestData->ImageData.rawImageData.width = 0;
			imageRequestData->priority = 50;
			imageRequestData->type = RAW_IMAGE_DECODE_REQUEST;
			imageRequestData->userID = userID;

			jd.function = decodeImageUsingThread;
			jd.job_type = JOB_TYPE_DECODE_IMAGE;
			jd.params = imageRequestData;
			jd.paramsSize = sizeof(*imageRequestData);
			jd.priority = imageRequestData->priority;

			
		}

		~WorkerThreadEnqueueTestCase()
		{
			
		}
};

/*
 * Malloc success
 */
BMOCK_TEST(WorkerThreadEnqueueTestCase, tc0)
{	
	BMOCK_REPLAY;

	f_controlHeapAllocate = 1;

	BOOST_CHECK_NO_THROW(retSuccess = WorkerThread_JobEnqueue(&jd));	
	BOOST_CHECK_EQUAL(retSuccess, 2); /*Since JobEnqueue returns the job id*/
	
	BMOCK_VERIFY;
}

/*
 * Malloc failed
 */
BMOCK_TEST(WorkerThreadEnqueueTestCase, tc1)
{	
	BMOCK_REPLAY;

	f_controlHeapAllocate = 0;

	BOOST_CHECK_NO_THROW(retSuccess = WorkerThread_JobEnqueue(&jd));	
	BOOST_CHECK_EQUAL(retSuccess, ERR_DAVINCI_FAILED);
	
	BMOCK_VERIFY;
}

/*
 * 1st Malloc success
 * 2nd Malloc failed
 */
BMOCK_TEST(WorkerThreadEnqueueTestCase, tc2)
{	
	BMOCK_REPLAY;

	f_controlHeapAllocate = 2;

	BOOST_CHECK_NO_THROW(retSuccess = WorkerThread_JobEnqueue(&jd));	
	BOOST_CHECK_EQUAL(retSuccess, ERR_DAVINCI_FAILED);
	
	BMOCK_VERIFY;
}

///*
// * Malloc success
// * OSQPostPayload Failed
// */
//BMOCK_TEST(WorkerThreadEnqueueTestCase, tc3)
//{	
//	BMOCK_REPLAY;
//
//	f_controlHeapAllocate = 1;
//	f_controlOSQPostPayload = 0;
//
//	BOOST_CHECK_NO_THROW(retSuccess = WorkerThread_JobEnqueue(&jd));	
//	BOOST_CHECK_EQUAL(retSuccess, ERR_DAVINCI_FAILED);
//	
//	BMOCK_VERIFY;
//}