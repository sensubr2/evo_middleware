#include "stdafx.h"
#include "BaseBlitterStruct.cpp"

struct BeginActiveList:BaseBlitterStruct 
{
	BeginActiveList():status(-1)
	{
		f_blitterList[0].taskID = 100;
		f_blitterList[0].isBatchBlitStarted = TRUE;
	}
	int32_t status;
};

/*List is already Created*/
BMOCK_TEST(BeginActiveList, TestBeginActiveList)
{
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = BatchList_BeginActiveList());
	BOOST_CHECK_EQUAL(status, BLITTER_ERR_OK);
	BMOCK_VERIFY;
}

/*List not created and slot is available*/
BMOCK_TEST(BeginActiveList, TestBeginActiveList_InavalidTaskID)
{
	f_blitterList[0].taskID = 0xFF;
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = BatchList_BeginActiveList());
	BOOST_CHECK_EQUAL(status, BLITTER_ERR_OK);
	BMOCK_VERIFY;
	
}

/*List not created and slot is not available*/
BMOCK_TEST(BeginActiveList, TestBeginActiveList_diffTask)
{
	f_blitterList[0].taskID = 10;
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = BatchList_BeginActiveList());
	BOOST_CHECK_EQUAL(status, BLITTER_ERR_OVERFLOW);
	BMOCK_VERIFY;
}

