#include "CppUTest/TestHarness.h"

extern "C" {
#include "ofs_communicator_fake.h"
}

extern "C" STATUS PostToOfsTask(void *payload, int size_of_payload, int event_to_post);

TEST_GROUP(POSTTOOFSTASKTEST)
{	
	STATUS status;
	void init(void *payload, int size_of_payload, int event_to_post)
	{	
		status = PostToOfsTask(payload, size_of_payload, event_to_post);
	};
	void deinit()
	{
	FreeRecentPayload();
	};
}; 

TEST(POSTTOOFSTASKTEST,get_recent_event_as_HTT_TASK)
{
	char payload[1024];
	int size = 1024;
	memset((void *)payload,0,size);
	init(payload,size,HTT_TASK);
	CHECK(getrecentpostedevent() == HTT_TASK);
	deinit();
}

TEST(POSTTOOFSTASKTEST,get_recent_payload_as_AABBCCDDTESTTO)
{
	char payload[] = "AABBCCDDTESTTO";
	int size = sizeof(payload);
	init(payload,size,HTT_TASK);
	CHECK(strcmp((char *)GetRecentPayload(),"AABBCCDDTESTTO") == 0);
	deinit();
}

TEST(POSTTOOFSTASKTEST,get_size_as_size_of_payload)
{
	char payload[] = "AABBCCDDTESTTO";
	int size = sizeof(payload);
	init(payload,size,HTT_TASK);
	CHECK(GetPayloadSize() == size);
	deinit();
}