#include "CppUTest/TestHarness.h"
extern "C" {
#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"

}

TEST_GROUP(CMM_LOCK_INVOCATION)
{
	MEMORY_TAG p_tag;
	STATUS ret_status;
	void test_request(void)
	{
		ret_status= CMIMemoryRequest(&p_tag,0,1024);
	}
};

TEST(CMM_LOCK_INVOCATION,invoke_request)
{
	test_request();	
	
	CHECK( ret_status == OK);
}

TEST(CMM_LOCK_INVOCATION,invoke_lock)
{
	test_request();	
	char *ptr;
	ret_status = CMIMemoryLock(p_tag,(void **) &ptr);
	CHECK( ret_status == OK);
}
	
TEST(CMM_LOCK_INVOCATION,invoke_copy)
{
	test_request();	
	char *ptr;
	ret_status = CMIMemoryLock(p_tag,(void **) &ptr);
	memset(ptr, 0, 1024);
	CHECK( ret_status == OK);
}

TEST(CMM_LOCK_INVOCATION,invoke_unlock)
{
	test_request();	
	char *ptr;
	ret_status = CMIMemoryLock(p_tag,(void **) &ptr);
	memset(ptr, 0, 1024);
	ret_status = CMIMemoryUnlock(p_tag);
	CHECK( ret_status == OK);
}


TEST(CMM_LOCK_INVOCATION,invoke_release)
{
	test_request();	
	char *ptr;
	ret_status = CMIMemoryLock(p_tag,(void **) &ptr);
	memset(ptr, 0, 1024);
	ret_status = CMIMemoryUnlock(p_tag);
	ret_status = CMIMemoryRelease(&p_tag);
	CHECK( ret_status == OK);
}

