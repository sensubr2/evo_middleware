#include "abr_wrapper_circular_buffer.hpp"
#include <vector>
#include <string>

#include "CppUTest/TestHarness.h"
#include "systemutil_api.fff.h"

#define CHECK_CAPACITY_CHANGED(buffer, cmd) { \
  size_t current_capacity = (buffer).available_capacity();\
  cmd;\
  CHECK(current_capacity != (buffer).available_capacity());\
}

typedef struct mutex_map_entry {
    mutex_map_entry() : locked(false) {}
    bool locked;
} MUTEX_MAP_ENTRY;

typedef struct condition_map_entry {
    condition_map_entry() : signalled(false) {}
    bool signalled;
} COND_MAP_ENTRY;

static MUTEX_MAP_ENTRY f_mutex;
static COND_MAP_ENTRY f_cond;



static SYSTEM_STATUS custom_SYSTEMUTIL_THR_MutexInit(SYSTEMUTIL_THR_Mutex_t *mutex,
                                                     SYSTEMUTIL_THR_MutexAttr_t *attr,
                                                     SYSTEMUTIL_CTX_Context ctx)
{
    MUTEX_MAP_ENTRY * allocation = (MUTEX_MAP_ENTRY *)calloc(1, sizeof(MUTEX_MAP_ENTRY ));
    std::memcpy((char *)mutex, &allocation, sizeof(MUTEX_MAP_ENTRY  *));

    return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS custom_SYSTEMUTIL_THR_MutexDestroy(SYSTEMUTIL_THR_Mutex_t *mutex)
{
    MUTEX_MAP_ENTRY  * allocation;
    std::memcpy(&allocation, mutex, sizeof(MUTEX_MAP_ENTRY *));

    free(allocation);

    return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS custom_SYSTEMUTIL_THR_MutexLock(SYSTEMUTIL_THR_Mutex_t *mutex)
{
    MUTEX_MAP_ENTRY  * allocation;
    std::memcpy(&allocation, mutex, sizeof(MUTEX_MAP_ENTRY *));

    CHECK_FALSE(allocation->locked);
    allocation->locked = true;

    return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS custom_SYSTEMUTIL_THR_MutexUnlock(SYSTEMUTIL_THR_Mutex_t *mutex)
{
    MUTEX_MAP_ENTRY  * allocation;
    std::memcpy(&allocation, mutex, sizeof(MUTEX_MAP_ENTRY *));

    CHECK_TRUE(allocation->locked);
    allocation->locked = false;

    return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS custom_SYSTEMUTIL_SYNC_CondInit(SYSTEMUTIL_SYNC_Cond_t *cond, bool shared)
{
    COND_MAP_ENTRY * allocation = (COND_MAP_ENTRY *)calloc(1, sizeof(COND_MAP_ENTRY ));
    std::memcpy((char *)cond, &allocation, sizeof(COND_MAP_ENTRY  *));

    return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS custom_SYSTEMUTIL_SYNC_CondDestroy(SYSTEMUTIL_SYNC_Cond_t *cond)
{
    COND_MAP_ENTRY  * allocation;
    std::memcpy(&allocation, cond, sizeof(COND_MAP_ENTRY *));

    free(allocation);

    return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS custom_SYSTEMUTIL_SYNC_CondWait(SYSTEMUTIL_SYNC_Cond_t *cond,
                                                     SYSTEMUTIL_THR_Mutex_t *mutex)
{
    COND_MAP_ENTRY  * condition;
    std::memcpy(&condition, cond, sizeof(COND_MAP_ENTRY *));

    return custom_SYSTEMUTIL_THR_MutexUnlock(mutex);
}

static SYSTEM_STATUS custom_SYSTEMUTIL_SYNC_CondSignal(SYSTEMUTIL_SYNC_Cond_t *cond)
{
   return SYSTEMUTIL_STATUS_OK;
}

TEST_GROUP(CircularBufferGroup) {

    void load_custom_fake() {
        SYSTEMUTIL_THR_MutexInit_fake.custom_fake = custom_SYSTEMUTIL_THR_MutexInit;
        SYSTEMUTIL_THR_MutexDestroy_fake.custom_fake = custom_SYSTEMUTIL_THR_MutexDestroy;
        SYSTEMUTIL_THR_MutexLock_fake.custom_fake = custom_SYSTEMUTIL_THR_MutexLock;
        SYSTEMUTIL_THR_MutexUnlock_fake.custom_fake = custom_SYSTEMUTIL_THR_MutexUnlock;
        SYSTEMUTIL_SYNC_CondInit_fake.custom_fake = custom_SYSTEMUTIL_SYNC_CondInit;
        SYSTEMUTIL_SYNC_CondDestroy_fake.custom_fake = custom_SYSTEMUTIL_SYNC_CondDestroy;
        SYSTEMUTIL_SYNC_CondWait_fake.custom_fake = custom_SYSTEMUTIL_SYNC_CondWait;
        SYSTEMUTIL_SYNC_CondSignal_fake.custom_fake = custom_SYSTEMUTIL_SYNC_CondSignal;
    }

    void setup() {
        //f_mutex.mutex = 0;
        //f_mutex.memory_alloc = 0;
        //f_cond.cond = 0;
        //f_cond.memory_alloc = 0;

        RESET_FAKE(SYSTEMUTIL_THR_MutexInit);
        RESET_FAKE(SYSTEMUTIL_THR_MutexDestroy);
        RESET_FAKE(SYSTEMUTIL_THR_MutexLock);
        RESET_FAKE(SYSTEMUTIL_THR_MutexUnlock);

        RESET_FAKE(SYSTEMUTIL_SYNC_CondInit);
        RESET_FAKE(SYSTEMUTIL_SYNC_CondDestroy);
        RESET_FAKE(SYSTEMUTIL_SYNC_CondWait);
        RESET_FAKE(SYSTEMUTIL_SYNC_CondSignal);
        load_custom_fake();
    }
    void teardown() {
        RESET_FAKE(SYSTEMUTIL_SYNC_CondInit);
        RESET_FAKE(SYSTEMUTIL_SYNC_CondDestroy);
        RESET_FAKE(SYSTEMUTIL_SYNC_CondWait);
        RESET_FAKE(SYSTEMUTIL_SYNC_CondSignal);

        RESET_FAKE(SYSTEMUTIL_THR_MutexInit);
        RESET_FAKE(SYSTEMUTIL_THR_MutexDestroy);
        RESET_FAKE(SYSTEMUTIL_THR_MutexLock);
        RESET_FAKE(SYSTEMUTIL_THR_MutexUnlock);
    }
};


TEST(CircularBufferGroup, the_capacity_of_the_buffer_initialy_should_match_the_size) {
    AbrWrapper::CircularBuffer buffer(5u);
    CHECK_EQUAL(5u, buffer.total_capacity());
    CHECK_EQUAL(buffer.total_capacity(), buffer.available_capacity());
    CHECK_EQUAL(0u, buffer.used_capacity());
    CHECK(!buffer.is_full());
    CHECK(buffer.is_empty());
    CHECK(buffer.total_capacity() == buffer.size());
}


TEST(CircularBufferGroup, it_should_be_possible_to_store_content) {
    AbrWrapper::CircularBuffer buffer(5u);
    AbrWrapper::CircularBuffer::Allocation allocations[2] = {{0, 2}, {0, 6}};
    size_t initial_available_capacity = buffer.available_capacity();

    buffer.store_content((unsigned char*)"ABC", 3, allocations);

    CHECK_EQUAL(3, allocations[0].m_data_size);
    MEMCMP_EQUAL((unsigned char*)"ABC", allocations[0].m_data, 3);
    CHECK_EQUAL(0, allocations[1].m_data_size);
    CHECK_EQUAL(0, allocations[1].m_data);
    CHECK(initial_available_capacity > buffer.available_capacity());
}

TEST(CircularBufferGroup, when_releasing_content_the_free_capacity_should_increase) {
    AbrWrapper::CircularBuffer buffer(5u);
    AbrWrapper::CircularBuffer::Allocation allocations[2];

    buffer.store_content((unsigned char*)"ABC", 3, allocations);
    CHECK_EQUAL(2, buffer.available_capacity());
    CHECK_EQUAL(3, buffer.used_capacity());
    buffer.release_content(allocations[0].m_data, allocations[0].m_data_size);
    CHECK_EQUAL(0, buffer.used_capacity());
    CHECK_TRUE(buffer.is_empty());
    CHECK_FALSE(buffer.is_full());
    CHECK_EQUAL(5, buffer.available_capacity());
}

TEST(CircularBufferGroup, it_should_be_possible_to_repeatedly_store_content) {
    AbrWrapper::CircularBuffer buffer(100u);
    AbrWrapper::CircularBuffer::Allocation allocations[2];
    for(size_t i = 0; buffer.available_capacity() > 0 ; i += 5) {
        CHECK_CAPACITY_CHANGED(buffer, buffer.store_content((unsigned char*)"abcde", 5, allocations));
    }
    CHECK(buffer.available_capacity() >= 0);
}

TEST(CircularBufferGroup, if_the_capacity_does_not_allow_to_store_more_content_it_should_not_change_the_buffer) {
    AbrWrapper::CircularBuffer buffer(5u);
    AbrWrapper::CircularBuffer::Allocation allocations[2];

    size_t initial_capacity = buffer.available_capacity();

    CHECK(! buffer.store_content((unsigned char*)"blabla", 6u, allocations));

    CHECK_EQUAL(initial_capacity, buffer.available_capacity());
}

TEST(CircularBufferGroup, if_I_consume_as_much_as_I_store_I_can_store_more_than_the_size_of_the_buffer) {
    AbrWrapper::CircularBuffer buffer(5u);
    AbrWrapper::CircularBuffer::Allocation allocations[2];

    CHECK(buffer.store_content((unsigned char*)"abcd", 4u, allocations));
    CHECK(buffer.release_content(allocations[0].m_data, allocations[0].m_data_size));
    CHECK_TRUE(buffer.is_empty());
    CHECK(buffer.store_content((unsigned char*)"efgh", 4u, allocations));
    CHECK_EQUAL(4, buffer.used_capacity());
    CHECK_EQUAL(1, buffer.available_capacity());

    CHECK(buffer.release_content(allocations[0].m_data, allocations[0].m_data_size));
    CHECK_TRUE(buffer.is_empty());
    CHECK(buffer.store_content((unsigned char*)"ijkl", 4u, allocations));
    CHECK(buffer.release_content(allocations[0].m_data, allocations[0].m_data_size));
    CHECK(buffer.store_content((unsigned char*)"mnop", 4u, allocations));
    CHECK(buffer.release_content(allocations[0].m_data, allocations[0].m_data_size));
    CHECK(buffer.store_content((unsigned char*)"qrst", 4u, allocations));
    CHECK(buffer.release_content(allocations[0].m_data, allocations[0].m_data_size));
    CHECK(buffer.store_content((unsigned char*)"uvwx", 4u, allocations));
}


TEST(CircularBufferGroup, I_can_t_store_more_data_than_the_buffer_capacity) {
    AbrWrapper::CircularBuffer buffer(9u);
    AbrWrapper::CircularBuffer::Allocation allocation1[2],
        allocation2[2],
        allocation3[2],
        allocation4[2],
        allocation5[2];

    CHECK(!buffer.store_content((unsigned char*)"abcdefghij", 10u, allocation1));
    //Partially fill the buffer
    buffer.store_content((unsigned char*)"abcde", 5u, allocation1);
    CHECK(!buffer.store_content((unsigned char*)"abcdefghij", 10u, allocation2));
    // Buffer is full
    CHECK(buffer.store_content((unsigned char*)"fghi", 4u, allocation2));
    CHECK(buffer.is_full());
    // Make space for more write and address the wrap around logic
    CHECK(buffer.release_content(allocation2[0].m_data, allocation2[0].m_data_size));
    CHECK(buffer.store_content((unsigned char*)"kl", 2u, allocation3));
    CHECK_EQUAL(2, buffer.available_capacity());
    CHECK(buffer.store_content((unsigned char*)"mn", 2u, allocation4));
    CHECK(buffer.is_full());
    CHECK(buffer.release_content(allocation1[0].m_data, allocation1[0].m_data_size));
    CHECK(buffer.release_content(allocation3[0].m_data, allocation3[0].m_data_size));
    CHECK(buffer.release_content(allocation4[0].m_data, allocation4[0].m_data_size));
    CHECK(!buffer.store_content((unsigned char*)"abcdefghij", 10u, allocation5));
    CHECK(buffer.store_content((unsigned char*)"abcdefghi", 9u, allocation5));
}

// TODO: more edge case scenario
// TODO: retrieval from the session hook when implemented
TEST(CircularBufferGroup, I_can_retrieve_content_that_was_previously_stored) {
    AbrWrapper::CircularBuffer buffer(100U);
    std::vector<std::string> testStrings;
    testStrings.push_back("this");
    testStrings.push_back("is");
    testStrings.push_back("an");
    testStrings.push_back("array");
    testStrings.push_back("of");
    testStrings.push_back("strings");
    testStrings.push_back("to");
    testStrings.push_back("check");
    testStrings.push_back("that");
    testStrings.push_back("we");
    testStrings.push_back("can");
    testStrings.push_back("read");
    testStrings.push_back("back");
    testStrings.push_back("the");
    testStrings.push_back("data");
    testStrings.push_back("written");
    testStrings.push_back("to");
    testStrings.push_back("the");
    testStrings.push_back("circular");
    testStrings.push_back("buffer");

    AbrWrapper::CircularBuffer::Allocation allocations[40];
    int alloc_num = 0;
    // Write data and check while writing
    for (std::vector<std::string>::iterator it = testStrings.begin();
            it != testStrings.end();
            it++) {
        CHECK_TRUE(buffer.store_content((unsigned char *)(it->c_str()), it->size() + 1, &allocations[alloc_num]));
        STRCMP_EQUAL(it->c_str(), (char *)allocations[alloc_num].m_data);
        LONGS_EQUAL(it->size() + 1, allocations[alloc_num].m_data_size);
        alloc_num += 2;
    }
    alloc_num = 0;
    // Check again once all writes has completed
    for (std::vector<std::string>::iterator it = testStrings.begin();
            it != testStrings.end();
            it++) {
        STRCMP_EQUAL(it->c_str(), (char *)allocations[alloc_num].m_data);
        LONGS_EQUAL(it->size() + 1, allocations[alloc_num].m_data_size);
        alloc_num += 2;
    }
}

TEST(CircularBufferGroup, Content_wraps_around_buffer_correctly) {
    AbrWrapper::CircularBuffer buffer(20);
    std::vector<std::string> testStrings;
    testStrings.push_back("longer");
    testStrings.push_back("string");
    testStrings.push_back("checking");
    testStrings.push_back("wrapping");
    testStrings.push_back("combining");
    testStrings.push_back("freeing");
    testStrings.push_back("for completeness");

    AbrWrapper::CircularBuffer::Allocation allocations[2];
    std::vector<AbrWrapper::CircularBuffer::Allocation> stored_allocations;
    // Write data and check while writing
    for (std::vector<std::string>::iterator it = testStrings.begin();
            it != testStrings.end();
            it++) {
        // If the buffer is full, release the first allocation
        while (buffer.available_capacity() < it->size()) {
            buffer.release_content(stored_allocations.front().m_data, stored_allocations.front().m_data_size);
            stored_allocations.erase(stored_allocations.begin());
        }
        CHECK_TRUE(buffer.store_content((unsigned char *)(it->c_str()), it->size(), allocations));

        STRNCMP_EQUAL(it->substr(0, allocations[0].m_data_size).data(), (char *)allocations[0].m_data, allocations[0].m_data_size);
        CHECK_FALSE(allocations[0].m_data_size == 0);
        stored_allocations.push_back(allocations[0]);
        if (allocations[0].m_data_size < it->size()) {
            STRNCMP_EQUAL(it->substr(allocations[0].m_data_size, allocations[1].m_data_size).data(), (char *)allocations[1].m_data, allocations[1].m_data_size);
            stored_allocations.push_back(allocations[1]);
        } else {
            LONGS_EQUAL(0, allocations[1].m_data_size);
        }
    }
}

TEST(CircularBufferGroup, I_can_release_data_from_front_or_back_of_the_buffer)
{
    AbrWrapper::CircularBuffer buffer(5u);
    AbrWrapper::CircularBuffer::Allocation allocations1[2], allocations2[2];

    buffer.store_content((unsigned char*)"ABC", 3, allocations1);
    buffer.store_content((unsigned char*)"DE", 2, allocations2);
    CHECK_EQUAL(0, buffer.available_capacity());
    CHECK_TRUE(buffer.release_content(allocations2[0].m_data, allocations2[0].m_data_size));
    CHECK_EQUAL(2, buffer.available_capacity());
    CHECK_FALSE(buffer.is_empty());
    CHECK_FALSE(buffer.is_full());
    CHECK_EQUAL(3, buffer.used_capacity());

    buffer.store_content((unsigned char*)"DE", 2, allocations2);
    STRNCMP_EQUAL("ABC", (char *)allocations1[0].m_data, 3);
    CHECK_TRUE(buffer.release_content(allocations1[0].m_data, allocations1[0].m_data_size));
    CHECK_EQUAL(2, buffer.used_capacity());
}

TEST(CircularBufferGroup, A_buffer_is_not_freed_until_all_references_to_it_are_released)
{
    AbrWrapper::CircularBuffer buffer(10u);
    AbrWrapper::CircularBuffer::Allocation allocations[2];
    CHECK_TRUE(buffer.store_content((unsigned char*)"Test_Data", 9, allocations));
    CHECK_TRUE(buffer.add_reference(allocations[0].m_data+2,1));
    CHECK_TRUE(buffer.add_reference(allocations[0].m_data+3,1));
    CHECK_EQUAL(9, buffer.used_capacity());
    CHECK_TRUE(buffer.release_content(allocations[0].m_data, allocations[0].m_data_size));
    CHECK_EQUAL(9, buffer.used_capacity());
    CHECK_TRUE(buffer.del_reference(allocations[0].m_data+2,1));
    CHECK_EQUAL(9, buffer.used_capacity());
    CHECK_TRUE(buffer.del_reference(allocations[0].m_data+3,1));
    CHECK_EQUAL(0, buffer.used_capacity());
    CHECK_FALSE(buffer.release_content(allocations[0].m_data, 1));

    CHECK_FALSE(buffer.add_reference(allocations[0].m_data,1));
}

TEST(CircularBufferGroup, release_multiple_allocations_with_single_range)
{
    AbrWrapper::CircularBuffer buffer(10u);
    AbrWrapper::CircularBuffer::Allocation allocations[2];

    unsigned char data[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };

    CHECK_TRUE(buffer.store_content(&data[0], 1, allocations));

    unsigned char * release_addr = allocations[0].m_data;

    for (int i = 1; i < 10; i++)
    {
        CHECK_TRUE(buffer.store_content(&data[i], 1, allocations));
    }

    CHECK_EQUAL(10, buffer.used_capacity());
    CHECK_TRUE(buffer.release_content(release_addr, 10));
    CHECK_EQUAL(0, buffer.used_capacity());
}

TEST(CircularBufferGroup, release_multiple_allocations_with_single_range_and_reference_counting)
{
    AbrWrapper::CircularBuffer buffer(10u);
    AbrWrapper::CircularBuffer::Allocation allocations[2];

    unsigned char data[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };

    CHECK_TRUE(buffer.store_content(&data[0], 2, allocations));

    unsigned char * release_addr = allocations[0].m_data;

    CHECK_TRUE(buffer.store_content(data+2, 2, allocations));
    CHECK_TRUE(buffer.add_reference(allocations[0].m_data,1));
    CHECK_TRUE(buffer.add_reference(allocations[0].m_data + 1,1));
    CHECK_TRUE(buffer.store_content(data+4, 2, allocations));
    CHECK_TRUE(buffer.add_reference(allocations[0].m_data,1));
    CHECK_TRUE(buffer.add_reference(allocations[0].m_data + 1,1));
    // Gaps are on purpose
    CHECK_TRUE(buffer.store_content(data+6, 2, allocations));
    CHECK_TRUE(buffer.store_content(data+8, 2, allocations));
    CHECK_TRUE(buffer.add_reference(allocations[0].m_data,1));
    CHECK_TRUE(buffer.add_reference(allocations[0].m_data + 1,1));

    CHECK_EQUAL(10, buffer.used_capacity());
    CHECK_TRUE(buffer.release_content(release_addr, 10));
    CHECK_EQUAL(8, buffer.used_capacity());

    CHECK_TRUE(buffer.del_reference(release_addr + 4,1));
    CHECK_TRUE(buffer.del_reference(release_addr + 5,1));

    CHECK_TRUE(buffer.del_reference(release_addr + 8,1));
    CHECK_TRUE(buffer.del_reference(release_addr + 9,1));

    CHECK_TRUE(buffer.del_reference(release_addr + 2,1));
    CHECK_TRUE(buffer.del_reference(release_addr + 3,1));
    CHECK_EQUAL(0, buffer.used_capacity());
}


TEST(CircularBufferGroup, release_after_wrap_up)
{
    AbrWrapper::CircularBuffer buffer(6u);
    AbrWrapper::CircularBuffer::Allocation allocations[2];

    unsigned char data[9] = { 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i' };

    CHECK_TRUE(buffer.store_content(&data[0], 1, allocations));

    unsigned char * start_address = allocations[0].m_data;

    for (int i = 1; i < 6; i++)
    {
        CHECK_TRUE(buffer.store_content(&data[i], 1, allocations));
    }
    STRNCMP_EQUAL("abcdef", (char *)start_address, 6);

    /* release: a b c */
    CHECK_TRUE(buffer.release_content(start_address, 3));

    /* store: g h i */
    CHECK_TRUE(buffer.store_content(&data[6], 3, allocations));
    STRNCMP_EQUAL("ghidef", (char *)start_address, 6);

    /* release: f and g h i*/
    CHECK_TRUE(buffer.release_content(start_address + 5, 1));
    CHECK_TRUE(buffer.release_content(start_address, 3));

    /* store: a b c d */
    CHECK_TRUE(buffer.store_content(data, 4, allocations));
    STRNCMP_EQUAL("bcddea", (char *)start_address, 6);

    CHECK_EQUAL(6, buffer.used_capacity());
    CHECK_TRUE(buffer.release_content(start_address, 6));
    CHECK_EQUAL(0, buffer.used_capacity());
}

struct TestAvailabilityNotification : public AbrWrapper::AvailabilityNotifier
{
    TestAvailabilityNotification () :
        m_notified(false),
        m_callCount(0)
    {
    }
    virtual ~TestAvailabilityNotification () {};

    void circular_buffer_space_notification() { m_notified = true; m_callCount++; }

    bool m_notified;
    int m_callCount;
};


TEST(CircularBufferGroup, buffer_signals_availability_immediately_if_space_available)
{
    AbrWrapper::CircularBuffer buffer(6u);

    AbrWrapper::Utils::Lock lock;
    AbrWrapper::Utils::Condition condition;

    TestAvailabilityNotification availability_notification;

    // Notifier will be called back immediately
    buffer.set_availability_notifier(&availability_notification);
    CHECK_TRUE(availability_notification.m_notified);

    CHECK_TRUE(buffer.signal_availability(3, &condition, &lock));

    // The notifier should not have been called again
    LONGS_EQUAL(1, availability_notification.m_callCount);


}

TEST(CircularBufferGroup, buffer_signals_availability_later_if_space_not_available)
{
    AbrWrapper::CircularBuffer buffer(6u);
    AbrWrapper::CircularBuffer::Allocation allocations[2];
    unsigned char data[6] = { 'a', 'b', 'c', 'd', 'e', 'f'};

    TestAvailabilityNotification availability_notification;

    CHECK_TRUE(buffer.store_content(data, 6, allocations));

    AbrWrapper::Utils::Lock lock;
    AbrWrapper::Utils::Condition condition;

    // Buffer is full so notifier will not be called immediately
    buffer.set_availability_notifier(&availability_notification);
    CHECK_FALSE(buffer.signal_availability(4, &condition, &lock));

    LONGS_EQUAL(0, availability_notification.m_callCount);
    CHECK_FALSE(availability_notification.m_notified);
    LONGS_EQUAL(0, SYSTEMUTIL_SYNC_CondSignal_fake.call_count);

    CHECK_TRUE(buffer.release_content(allocations[0].m_data, 2));

    LONGS_EQUAL(1, availability_notification.m_callCount);
    CHECK_TRUE(availability_notification.m_notified);
    LONGS_EQUAL(1, SYSTEMUTIL_SYNC_CondSignal_fake.call_count);

    // Store and release more content - should not get called again
    // for the notifier
    CHECK_TRUE(buffer.store_content(data, 2, allocations));
    CHECK_TRUE(buffer.release_content(allocations[0].m_data, 1));

    LONGS_EQUAL(1, availability_notification.m_callCount);
}


TEST(CircularBufferGroup, a_reference_across_two_regions_keeps_both_regions_alive_when_range_is_freed)
{
    AbrWrapper::CircularBuffer buffer(10u);
    AbrWrapper::CircularBuffer::Allocation allocations[2];

    unsigned char data[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };

    // First region
    CHECK_TRUE(buffer.store_content(&data[0], 5, allocations));

    unsigned char * release_addr = allocations[0].m_data;

    // Second region
    CHECK_TRUE(buffer.store_content(data+5, 5, allocations));

    // Add a reference that spans both
    CHECK_TRUE(buffer.add_reference(release_addr + 3, 4));

    CHECK_EQUAL(10, buffer.used_capacity());
    CHECK_TRUE(buffer.release_content(release_addr, 10));
    CHECK_EQUAL(10, buffer.used_capacity());

    CHECK_TRUE(buffer.del_reference(release_addr + 3, 4));
    CHECK_EQUAL(0, buffer.used_capacity());
}

TEST(CircularBufferGroup, a_reference_across_three_regions_keeps_all_regions_alive_when_range_is_freed)
{
    AbrWrapper::CircularBuffer buffer(10u);
    AbrWrapper::CircularBuffer::Allocation allocations[2];

    unsigned char data[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };

    // First region
    CHECK_TRUE(buffer.store_content(&data[0], 3, allocations));

    unsigned char * release_addr = allocations[0].m_data;

    // Second region
    CHECK_TRUE(buffer.store_content(data+3, 3, allocations));
    // Third region
    CHECK_TRUE(buffer.store_content(data+6, 4, allocations));

    // Add a reference that spans both
    CHECK_TRUE(buffer.add_reference(release_addr + 2, 5));

    CHECK_EQUAL(10, buffer.used_capacity());
    CHECK_TRUE(buffer.release_content(release_addr, 10));
    CHECK_EQUAL(10, buffer.used_capacity());

    CHECK_TRUE(buffer.del_reference(release_addr + 2, 5));
    CHECK_EQUAL(0, buffer.used_capacity());
}
