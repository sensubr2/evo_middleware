#include "stdafx.h"
#include <bmock/bmock.hpp>

#include "aggregator_memory_helper.h"

struct aggregator_memory_tester
{
    MEMORY_HELPER_CONFIGURATION memory_configuration;
     MEMMAN_API_MemoryPoolHandle *pool;
    aggregator_memory_tester(){
         printf("Srini debug constructor of aggregator_memory_tester\n");
        MEMMAN_API_Init();
        strcpy((char *)memory_configuration.pool_name, "aggregator_memory_configuration");
        memory_configuration.pool_size = 10*1024;
        pool = NULL;
    }
    ~aggregator_memory_tester(){
         printf("Srini debug destructor of aggregator_memory_tester\n");
        MEMMAN_API_Term();
    }
};

BMOCK_TEST(aggregator_memory_tester,test_helper_init_deinit_sequence)
{
    MAG_STATUS ret_status;
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_OK;
    BMOCK_CREATE_MOCK("unsigned int MEMMAN_API_MemoryPoolCreateFixedSizeP(struct MEMMAN_API_MemoryPoolHandleTag **,char *,void *,unsigned int)");
    BMOCK_CREATE_MOCK("unsigned int MEMMAN_API_MemoryPoolDestroyP(struct MEMMAN_API_MemoryPoolHandleTag *)");
    BMOCK_EXPECT_RETURN(sys_status,MEMMAN_API_MemoryPoolCreateFixedSizeP(&pool,(char *)memory_configuration.pool_name,NULL,memory_configuration.pool_size));
    BMOCK_EXPECT_RETURN(sys_status,MEMMAN_API_MemoryPoolDestroyP(pool));
    BMOCK_REPLAY;  
    ret_status = InitAggregatorMemoryHelper(&memory_configuration);
    BOOST_CHECK_EQUAL(MAG_STATUS_OK, ret_status);
    ret_status = DeInitAggregatorMemoryHelper();
    BOOST_CHECK_EQUAL(MAG_STATUS_OK, ret_status);
    BMOCK_VERIFY;
}

BMOCK_TEST(aggregator_memory_tester,test_helper_init_sequence_failure)
{
    MAG_STATUS ret_status;
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_FAILURE;
    
    BMOCK_CREATE_MOCK("unsigned int MEMMAN_API_MemoryPoolCreateFixedSizeP(struct MEMMAN_API_MemoryPoolHandleTag **,char *,void *,unsigned int)");
    BMOCK_EXPECT_RETURN(sys_status,MEMMAN_API_MemoryPoolCreateFixedSizeP(&pool,(char *)memory_configuration.pool_name,NULL,memory_configuration.pool_size));
    BMOCK_REPLAY;  
    ret_status = InitAggregatorMemoryHelper(&memory_configuration);
    BOOST_CHECK_EQUAL(MAG_STATUS_INIT_FAILED, ret_status);
    BMOCK_VERIFY;
}

struct memory_allocation_tester : public aggregator_memory_tester
{
    memory_allocation_tester()
    {
        printf("Srini debug constructor of memory_allocation_tester\n");
        InitAggregatorMemoryHelper(&memory_configuration);
    }
    ~memory_allocation_tester()
    {
        printf("Srini debug destructor of memory_allocation_tester\n");
        DeInitAggregatorMemoryHelper();
    }
};


BMOCK_TEST(memory_allocation_tester,test_helper_memory_allocation_free)
{
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_OK;
    void *ret_val = (void *)50;
    void *memory_ret_val = NULL;
    uint32_t memory_allocation_size = 100;
    printf("Srini debug start of test\n");
  //  BMOCK_CREATE_MOCK("unsigned int MEMMAN_API_AllocStaticP(struct MEMMAN_API_MemoryPoolHandleTag *,unsigned int)");
   // BMOCK_CREATE_MOCK("void *MEMMAN_API_AllocStaticP(struct MEMMAN_API_MemoryPoolHandleTag *,unsigned int)");
    BMOCK_CREATE_MOCK("void * MEMMAN_API_AllocStaticP(struct MEMMAN_API_MemoryPoolHandleTag *,unsigned int)");
    BMOCK_CREATE_MOCK("unsigned int MEMMAN_API_FreeStaticP(struct MEMMAN_API_MemoryPoolHandleTag *,void *)");
    BMOCK_EXPECT_RETURN(ret_val,MEMMAN_API_AllocStaticP(GetAggregatorHelperPool(),memory_allocation_size));
    BMOCK_EXPECT_RETURN(sys_status,MEMMAN_API_FreeStaticP(GetAggregatorHelperPool(),ret_val));
    BMOCK_REPLAY;  
    memory_ret_val = AggregatorMgrAllocMemory(memory_allocation_size);
    BOOST_CHECK_EQUAL(memory_ret_val, ret_val);
    sys_status = AggregatorMgrFreeMemory(memory_ret_val);
    BOOST_CHECK_EQUAL(sys_status,SYSTEM_STATUS_OK);
    BMOCK_VERIFY;
}
