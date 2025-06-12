/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "gtest/gtest.h" 
#include "GtestHelper.h"

#include "SystemCounter.h"
#include "TimedWorkQueue.h"

namespace abr {
    // Simple counter that can be adjusted in the tests
    struct TestSystemCounter : public BaseSystemCounter
    {
        Primitive<AbsoluteTimeValue> m_now;

        virtual AbsoluteTimeValue get(const bool requestSystemClock = false) {
            return m_now;
        }
    };

    // Base class for items in queue
    struct Functor {
        virtual ~Functor() {}
        virtual void operator()() {}
    };

    class TimedWorkQueueTest : public ::testing::Test {
    public:
        TimedWorkQueueTest();
        ~TimedWorkQueueTest();
    protected:
        TimedWorkQueue<porting::shared_ptr<Functor> > m_queue;
        TestSystemCounter m_systemCounter;
        // location to accumulate results of tests, expect to get values 1, 2, 3, 4
        porting::vector<int> m_results;

        int executePendingTasks() {
            EXPECT_TRUE(m_queue.waitForWork(0));
            // execute all pending actions
            int countReceived = 0;
            porting::shared_ptr<Functor> item;
            while(m_queue.receive(item)) {
                ++countReceived;
                (*item)();
            }
            return countReceived;
        }

        void checkResults(int countReceived) {
            // check results
            EXPECT_EQ(4, countReceived);

            ASSERT_EQ(4u, m_results.size());
            EXPECT_EQ(1, m_results[0]);
            EXPECT_EQ(2, m_results[1]);
            EXPECT_EQ(3, m_results[2]);
            EXPECT_EQ(4, m_results[3]);
        }

        porting::shared_ptr<Functor> make_item(porting::vector<int> &a, int n);
    };

    TimedWorkQueueTest::TimedWorkQueueTest() {
        m_queue.setSystemCounter(m_systemCounter);
    }
    TimedWorkQueueTest::~TimedWorkQueueTest() {
    }

    // Cancellable tasks need a slightly different type for the queue
    template<typename T>
    class TimedWorkQueueCancellationTest : public ::testing::Test {
    public:
        TimedWorkQueueCancellationTest();
        ~TimedWorkQueueCancellationTest();
    protected:
        TimedWorkQueue<porting::shared_ptr<T> > m_queue;
        TestSystemCounter m_systemCounter;
        // location to accumulate results of tests, expect to get values 1, 2, 3, 4
        porting::vector<int> m_results;

        int executePendingTasks() {
            EXPECT_TRUE(m_queue.waitForWork(0));
            // execute all pending actions
            int countReceived = 0;
            porting::shared_ptr<T> item;
            while(m_queue.receive(item)) {
                ++countReceived;
                (*item)();
            }
            return countReceived;
        }

        void checkResults(int countReceived) {
            // check results
            EXPECT_EQ(4, countReceived);

            ASSERT_EQ(4u, m_results.size());
            EXPECT_EQ(1, m_results[0]);
            EXPECT_EQ(2, m_results[1]);
            EXPECT_EQ(3, m_results[2]);
            EXPECT_EQ(4, m_results[3]);
        }

        porting::shared_ptr<T> make_item(porting::vector<int> &a, int n);
    };
        
    template<typename T>
    TimedWorkQueueCancellationTest<T>::TimedWorkQueueCancellationTest() {
        m_queue.setSystemCounter(m_systemCounter);
    }
    template<typename T>
    TimedWorkQueueCancellationTest<T>::~TimedWorkQueueCancellationTest() {
    }

    // Class to add value to vector when removed from queue
    struct Updater: public Functor
    {
        porting::vector<int> &target;
        int value;

        Updater(porting::vector<int> &a, int n)
            : target(a)
            , value(n)
        {}

        virtual void operator()() {
            target.push_back(value);
        }
    };

    // Base class for cancellable items in queue
    struct CancellableFunctor {
    protected:
        mutable porting::mutex m_mutex;
        Primitive<bool, false> m_cancelled;
        Primitive<bool, false> m_executed;
    public:
        virtual ~CancellableFunctor() {}
        virtual void operator()() {}

        bool cancelled() const {
            porting::mutex::scoped_lock lock(m_mutex);
            return m_cancelled;
        }

        /// @returns true if the task has not been executed yet, will not be executed if so
        bool cancel() {
            porting::mutex::scoped_lock lock(m_mutex);
            m_cancelled = true; 
            return !m_executed;
        }
    };

    // Class to add value to vector when removed from queue
    struct CancellableUpdater: public CancellableFunctor
    {
        porting::vector<int> &target;
        int value;

        CancellableUpdater(porting::vector<int> &a, int n)
            : target(a)
            , value(n)
        {}
            
        /// Operator that checks if task has been cancelled before executing internal item
        virtual void operator()() {
            porting::mutex::scoped_lock lock(m_mutex);
            if(!m_cancelled) {
                m_executed = true;
                lock.unlock();
                target.push_back(value);
            }
        }
    };
        
    porting::shared_ptr<Functor> TimedWorkQueueTest::make_item(porting::vector<int> &a, int n) {
        return porting::shared_ptr<Functor>(new Updater(a, n));
    }
        
    template<>
    porting::shared_ptr<CancellableItem<Functor> > TimedWorkQueueCancellationTest<CancellableItem<Functor> >::make_item(porting::vector<int> &a, int n) {
        return porting::shared_ptr<CancellableItem<Functor> >(new CancellableItem<Functor>(new Updater(a, n)));
    }
    template<>
    porting::shared_ptr<CancellableFunctor> TimedWorkQueueCancellationTest<CancellableFunctor>::make_item(porting::vector<int> &a, int n) {
        return porting::shared_ptr<CancellableFunctor>(new CancellableUpdater(a, n));
    }
    template<>
    porting::shared_ptr<CancellableItem2<Functor> > TimedWorkQueueCancellationTest<CancellableItem2<Functor> >::make_item(porting::vector<int> &a, int n) {
        return porting::shared_ptr<CancellableItem2<Functor> >(new CancellableItem2<Functor>(new Updater(a, n)));
    }
        
    TEST_F(TimedWorkQueueTest, NoTimedActions) {
        m_systemCounter.m_now = 1000;
        // Add items to queue to be removed in order
        porting::shared_ptr<Functor> item;
        item = make_item(m_results, 1);
        m_queue.post(item);
        item = make_item(m_results, 2);
        m_queue.post(item);
        item = make_item(m_results, 3);
        m_queue.post(item);
        item = make_item(m_results, 4);
        m_queue.post(item);

        // move clock along and check for work, should trigger action for all items
        m_systemCounter.m_now = 2000;

        int countReceived = executePendingTasks();
        checkResults(countReceived);
    }

    TEST_F(TimedWorkQueueTest, preferHighPriorityEventInQueue) {
        porting::shared_ptr<Functor> item;

        //Only one PriorityQueue::PRIO_HIGH(10) item
        item = make_item(m_results, 10);
        m_queue.post(item, PriorityQueue::PRIO_HIGH);
        int countReceived = executePendingTasks();
        // check results
        EXPECT_EQ(1, countReceived);
        ASSERT_EQ(1u, m_results.size());
        EXPECT_EQ(10, m_results[0]);

        //one LOW(1) and one PriorityQueue::PRIO_HIGH(10) item
        m_results.clear();
        countReceived = 0;
        item = make_item(m_results, 1);
        m_queue.post(item);
        item = make_item(m_results, 10);
        m_queue.post(item, PriorityQueue::PRIO_HIGH);
        countReceived = executePendingTasks();
        // check results
        EXPECT_EQ(2, countReceived);
        ASSERT_EQ(2u, m_results.size());
        EXPECT_EQ(10, m_results[0]);
        EXPECT_EQ(1, m_results[1]);

        //Two LOW(1,2) and as many PriorityQueue::PRIO_HIGH(10,11,12) Items
        m_results.clear();
        countReceived = 0;
        item = make_item(m_results, 1);
        m_queue.post(item);
        item = make_item(m_results, 10);
        m_queue.post(item, PriorityQueue::PRIO_HIGH);
        item = make_item(m_results, 2);
        m_queue.post(item);
        item = make_item(m_results, 11);
        m_queue.post(item, PriorityQueue::PRIO_HIGH);
        item = make_item(m_results, 12);
        m_queue.post(item, PriorityQueue::PRIO_HIGH);
        countReceived = executePendingTasks();
        // check results
        EXPECT_EQ(5, countReceived);
        ASSERT_EQ(5u, m_results.size());
        EXPECT_EQ(10, m_results[0]);
        EXPECT_EQ(11, m_results[1]);
        EXPECT_EQ(12, m_results[2]);
        EXPECT_EQ(1, m_results[3]);
        EXPECT_EQ(2, m_results[4]);

        //As many LOW(1,2,3,4) and one PriorityQueue::PRIO_HIGH(10) item
        m_results.clear();
        countReceived = 0;
        item = make_item(m_results, 1);
        m_queue.post(item);
        item = make_item(m_results, 10);
        m_queue.post(item, PriorityQueue::PRIO_HIGH);
        item = make_item(m_results, 2);
        m_queue.post(item);
        item = make_item(m_results, 3);
        m_queue.post(item);
        item = make_item(m_results, 4);
        m_queue.post(item);
        countReceived = executePendingTasks();
        // check results
        EXPECT_EQ(5, countReceived);
        ASSERT_EQ(5u, m_results.size());
        EXPECT_EQ(10, m_results[0]);
        EXPECT_EQ(1, m_results[1]);
        EXPECT_EQ(2, m_results[2]);
        EXPECT_EQ(3, m_results[3]);
        EXPECT_EQ(4, m_results[4]);
    }

    TEST_F(TimedWorkQueueTest, InsertionOrderNoRollover) {
        m_systemCounter.m_now = 1000;
        // Add items to queue to be removed in order
        porting::shared_ptr<Functor> item;
        item = make_item(m_results, 1);
        m_queue.postDeferredBy(50, item);
        item = make_item(m_results, 2);
        m_queue.postDeferredBy(100, item);
        item = make_item(m_results, 3);
        m_queue.postDeferredBy(150, item);
        item = make_item(m_results, 4);
        m_queue.postDeferredBy(200, item);

        // move clock along and check for work, should trigger action for all timed items
        m_systemCounter.m_now = 2000;

        int countReceived = executePendingTasks();
        checkResults(countReceived);
    }

    TEST_F(TimedWorkQueueTest, TimeOrderNoRollover) {
        m_systemCounter.m_now = 1000;
        // Add items to queue to be removed based on time, not insertion order
        porting::shared_ptr<Functor> item;
        item = make_item(m_results, 3);
        m_queue.postDeferredBy(150, item);
        item = make_item(m_results, 2);
        m_queue.postDeferredBy(100, item);
        item = make_item(m_results, 4);
        m_queue.postDeferredBy(200, item);
        item = make_item(m_results, 1);
        m_queue.postDeferredBy(50, item);
            
        // move clock along and check for work, should trigger action for all timed items
        m_systemCounter.m_now = 2000;

        int countReceived = executePendingTasks();
        checkResults(countReceived);
    }

    TEST_F(TimedWorkQueueTest, PostWithoutTimeJumpsOrder) {
        m_systemCounter.m_now = 1000;
        // Add items to queue to be removed based on time
        porting::shared_ptr<Functor> item;
        item = make_item(m_results, 2);
        m_queue.postDeferredBy(100, item);
        item = make_item(m_results, 3);
        m_queue.postDeferredBy(150, item);
        item = make_item(m_results, 4);
        m_queue.postDeferredBy(200, item);
        // Add item to queue to be removed first
        item = make_item(m_results, 1);
        m_queue.post(item);
            
        // move clock along and check for work, should trigger action for all timed items
        m_systemCounter.m_now = 2000;

        int countReceived = executePendingTasks();
        checkResults(countReceived);
    }

    TEST_F(TimedWorkQueueTest, Rollover) {
        m_systemCounter.m_now = porting::numeric_limits<AbsoluteTimeValue>::max() - 100;
            
        // Add items to queue to be removed based on time (clock will rollover)
        porting::shared_ptr<Functor> item;
        item = make_item(m_results, 1);
        m_queue.postDeferredBy(50, item);
        item = make_item(m_results, 2);
        m_queue.postDeferredBy(100, item);
        item = make_item(m_results, 3);
        m_queue.postDeferredBy(150, item);
        item = make_item(m_results, 4);
        m_queue.postDeferredBy(200, item);
            
        // move clock along (rollover) and check for work, should trigger action for all timed items
        m_systemCounter.m_now = 500;

        int countReceived = executePendingTasks();
        checkResults(countReceived);
    }
        
    // Test with CancellableItem wrapper class and class that implements cancelled() directly
    typedef ::testing::Types<CancellableItem<Functor>, CancellableFunctor, CancellableItem2<Functor> > CancellationTypes;
    TYPED_TEST_CASE(TimedWorkQueueCancellationTest, CancellationTypes);

    TYPED_TEST(TimedWorkQueueCancellationTest, Cancellation) {
        EXPECT_TRUE(abr::detail::CheckForCancelledFunc<TypeParam>::VALUE);

        this->m_systemCounter.m_now = 1000;
        // Add items to queue to be removed based on time, not insertion order
        porting::shared_ptr<TypeParam> item;
        item = this->make_item(this->m_results, 3);
        this->m_queue.postDeferredBy(150, item);
        item = this->make_item(this->m_results, 2);
        this->m_queue.postDeferredBy(100, item);
        item = this->make_item(this->m_results, 4);
        this->m_queue.postDeferredBy(200, item);
        item = this->make_item(this->m_results, 1);
        this->m_queue.postDeferredBy(50, item);
        item = this->make_item(this->m_results, 0);
        this->m_queue.postDeferredBy(20, item);

        // cancel task
        EXPECT_TRUE(item->cancel());
            
        // move clock along and check for work, should trigger action for all timed items
        this->m_systemCounter.m_now = 2000;

        int countReceived = this->executePendingTasks();
        this->checkResults(countReceived);
    }
}
