#ifdef ABR_NO_BOOST

#include "PortableObjectsNoBoostTest.h"

#include "PortableObjectsNoBoost.h"

namespace abr {

namespace porting {

//Can't access reference count using 3rd part shared_ptr
#ifdef ABR_NO_STL
template <typename T>
unsigned int PortableObjectsNoBoostTest::getRefCount(abr::porting::shared_ptr<T> * ptr) {
    return ptr->m_data->m_refCount;
}

unsigned int PortableObjectsNoBoostTest::getConstructCount(abr::porting::shared_ptr<BoostStructorCounter> * ptr) {
    return ptr->m_data->m_thePointer->m_stats.m_valueConstructCount;
}

TEST_F(PortableObjectsNoBoostTest, comparisonTest){

	{
		abr::porting::shared_ptr<BoostStructorCounter> ptr1(new BoostStructorCounter(1));
		abr::porting::shared_ptr<BoostStructorCounter> ptr2(ptr1);
		abr::porting::shared_ptr<BoostStructorCounter> ptr3 = ptr1;
	
        EXPECT_EQ(3U, getRefCount<BoostStructorCounter>(&ptr3));
        EXPECT_EQ(1U, getConstructCount(&ptr3));
	}
	const bool noLeaks =
		BoostStructorCounter::m_stats.m_defaultConstructCount +
		BoostStructorCounter::m_stats.m_valueConstructCount +
		BoostStructorCounter::m_stats.m_copyConstructCount ==
		BoostStructorCounter::m_stats.m_destructCount;

	EXPECT_TRUE(noLeaks);
}

TEST_F(PortableObjectsNoBoostTest, testRefCount){
	abr::porting::shared_ptr<int> p1(new int(2));
	{
		abr::porting::shared_ptr<int> p2 = p1;
		abr::porting::shared_ptr<int> p3(p1);
        EXPECT_EQ(3U, getRefCount<int>(&p1));

        abr::porting::shared_ptr<int> pDiff(new int(5));
        p3 = pDiff;

        EXPECT_EQ(2U, getRefCount<int>(&p1));
	}

    EXPECT_EQ(1U, getRefCount<int>(&p1));
}
#endif

TEST_F(PortableObjectsNoBoostTest, testTrim){
    const char test[] = " \ttrimmage\t \t \t";
    abr::porting::string expected("trimmage");
    abr::porting::string testString(test);
    abr::porting::trim(testString);
    //grumble, grumble ... no iterator on porting::string so can't use EXPECT_EQ
    EXPECT_TRUE(expected == testString);
    abr::porting::string noop(expected);
    abr::porting::trim(noop);
    EXPECT_TRUE(expected == noop);
}

TEST_F(PortableObjectsNoBoostTest, testToLower){
    const char test[] = "HeLlO";
    abr::porting::string expected("hello");
    abr::porting::string testString(test);
    EXPECT_TRUE(expected == abr::porting::to_lower_copy(testString));
}

TEST_F(PortableObjectsNoBoostTest, testLexicalCast){
    const abr::porting::string t1 = "4";
    const abr::porting::string t2 = "4.2";

    abr::porting::string testString;

    testString = t1;

    int four = abr::porting::lexical_cast<int>(t1);
    EXPECT_EQ(4, four);

    testString = abr::porting::lexical_cast<abr::porting::string>(4.2);
    EXPECT_TRUE(t2 == testString.substr(0, 3));
}

struct ThreadFixture {
    int count;
    ThreadFixture() : count(0) {
    }
    void threadFunc() {
        ++count;
    }
};

TEST_F(PortableObjectsNoBoostTest, testThreadLifetime) {
    ThreadFixture counter;
    abr::porting::thread workerSwap(&ThreadFixture::threadFunc, &counter);
    abr::porting::thread tmp;
    tmp.swap(workerSwap);
    tmp.join();
    EXPECT_EQ(1, counter.count) << "the thread swapped but only one run should have happened";

    abr::porting::thread worker(&ThreadFixture::threadFunc, &counter);
    worker.join();
    EXPECT_EQ(2, counter.count) << "regular run, counter should have incremented";
}

/**
 * Co-ordinate counting to 100 between two threads using condition variable.
 */
struct ConditionVariableThreadFixture {
    abr::porting::condition_variable c;
    abr::porting::mutex m;
    int count;
    bool waiting;
    bool running;
    int t1Count;
    int t2Count;

    ConditionVariableThreadFixture() : count(0), waiting(false), running(true), t1Count(0), t2Count(0) {
    }

    void addTen() {
        count += 10;
    }

    void threadFunc() {
        abr::porting::mutex::scoped_lock lock(m);
        while(running) {
            m.unlock();
            porting::sleep(10);
            m.lock();
            if(waiting) {
                addTen();
                ++t2Count;
                waiting = false;
                c.notify_one();
            }
        }
    }

    /**
     * Use the calling thread for half of the work and spawn a new thread for the other half.
     */
    void exercise() {
        abr::porting::mutex::scoped_lock lock(m);
        abr::porting::thread t(&ConditionVariableThreadFixture::threadFunc, this);

        const int finalCount = 100;

        while(count < finalCount) {
            addTen();
            ++t1Count;
            waiting = true;
            c.wait(lock);
        }
        running = false;
        m.unlock();
        t.join();
        m.lock();
        
        EXPECT_EQ(finalCount, count) << " should have counted to " << finalCount;
        EXPECT_EQ(t1Count, t2Count) << " the work should have split equally between the two threads";
        EXPECT_EQ(t1Count, finalCount / 20);
    }
};

TEST_F(PortableObjectsNoBoostTest, testConditionVariable) {
    abr::porting::condition_variable c;
    abr::porting::mutex m;

    //The assertion in braces below would fail on previous WINDOWS_SPECIFIC_BUILD versions because condition variable was not sufficiently implemented!
    {
        abr::porting::mutex::scoped_lock lock(m);
        //Calling notify on 'c' with no waiting threads should be a no-op.
        c.notify_one();
        //An attempt to wait should not be affected by the previous notify; this should timeout
        EXPECT_FALSE(c.timed_wait(lock, abr::porting::milliseconds(100)));
    }

    ConditionVariableThreadFixture().exercise();
}

};//porting

};//abr

#endif

