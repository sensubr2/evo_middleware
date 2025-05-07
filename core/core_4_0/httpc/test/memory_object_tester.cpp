
#include "CppUTest/TestHarness.h"

extern "C" {
#include "type.h"
#include "apitype.h"
#include <string.h>
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
}

TEST_GROUP(MEMORYOBJECT_INVOCATION)
{
	STATUS ret_status;
	MEMORY_OBJECT mem_obj;

	void test_request(void)
	{
		mem_obj.size = 6;
		ret_status =  RequestMemory(&mem_obj);
		memcpy(mem_obj.ptr, "ABCDEF", 6);
	}
};

TEST(MEMORYOBJECT_INVOCATION, tets_memory_object_append)
{

	test_request();
	ret_status = AppendMemory(&mem_obj, "abcdefghi", 9);
	CHECK(ret_status == OK);
}

