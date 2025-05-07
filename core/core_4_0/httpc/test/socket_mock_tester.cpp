
#include "CppUTest/TestHarness.h"
#include "socket_mock.h"



TEST_GROUP(AddRecvSessionBufferShould)
{
	int socket_number;
	SOCKET_OBJECT test_socket_object;
	void init()
	{
		InitFakeSocketMember();
		InitFakeSocket(&test_socket_object);
		socket_number = test_socket_object.socket_number;
		AddRecvSessionBuffer("ABCDEFGH",8,socket_number);
	}
};

TEST(AddRecvSessionBufferShould, allocateMemoryOfGivenSize)
{
	init();

	CHECK((8 == getRecentlyAllocatedMemorySize()));
}

TEST(AddRecvSessionBufferShould, reallocateMemoryOfGivenSize)
{
	init();
	AddRecvSessionBuffer("ABCDEFGH",8,socket_number);
	CHECK(16 == getRecentlyAllocatedMemorySize());
}

TEST(AddRecvSessionBufferShould,GiveDataSetEarlierWhenRecvFakeCalled)
{
	char temp_buffer[10];
	int return_num_bytes;
	MEMORY_OBJECT  mem_obj;
	init();
	mem_obj.size = 10;
	RequestMemory(&mem_obj);
	AddRecvSessionBuffer("ABCDEFGH",8,socket_number);
	RecvDataFake(&test_socket_object,&mem_obj,(ULONG*)&return_num_bytes);
	CHECK(return_num_bytes == 10);
}

TEST(AddRecvSessionBufferShould,GiveDataSetSendFakeCalled)
{
	char temp_buffer[10];
	int return_num_bytes;
	MEMORY_OBJECT  mem_obj;
	init();
	return_num_bytes = mem_obj.size = 10;
	RequestMemory(&mem_obj);
	memcpy(mem_obj.ptr, "abcdefghij", 10);
	SendDataFake(&test_socket_object, &mem_obj,(ULONG*)&return_num_bytes);
	CHECK(return_num_bytes == 10);
}

