#ifdef ABR_NO_BOOST

#include "PortableObjectsNoBoostTest.h"

#include "PortableObjectsNoBoost.h"

namespace abr {

namespace porting {

// Access reference count using shared_ptr::use_count (provided by boost::shared_ptr, std::shared_ptr and porting::shared_ptr)
template <typename T>
unsigned int PortableObjectsNoBoostTest::getRefCount(abr::porting::shared_ptr<T> * ptr) {
    return ptr->use_count();
}

unsigned int PortableObjectsNoBoostTest::getConstructCount(abr::porting::shared_ptr<BoostStructorCounter> * ptr) {
    return (*ptr)->m_stats.m_valueConstructCount;
}

TEST_F(PortableObjectsNoBoostTest, comparisonTest){

    {
        abr::porting::shared_ptr<BoostStructorCounter> ptr1(new BoostStructorCounter(1));
        abr::porting::shared_ptr<BoostStructorCounter> ptr2(ptr1);
        abr::porting::shared_ptr<BoostStructorCounter> ptr3 = ptr1;
        abr::porting::shared_ptr<BoostStructorCounter> ptr4;

        // ptr3 created from ptr1 so should be equal
        EXPECT_EQ(ptr1, ptr3);
        // check assigned shared_ptr can be used in boolean context
        EXPECT_TRUE(ptr2);
        // empty shared_ptr counts as FALSE
        EXPECT_FALSE(ptr4);
        // an empty shared_ptr can be compared to an assigned shared_ptr but they don't match
        EXPECT_NE(ptr1, ptr4);

        // since we have 3 assigned shared_ptr objects, refcount must be 3
        EXPECT_EQ(3U, getRefCount<BoostStructorCounter>(&ptr3));
        // but we only constructed a single object
        EXPECT_EQ(1U, getConstructCount(&ptr3));
    }
    const bool noLeaks =
        BoostStructorCounter::m_stats.m_defaultConstructCount +
        BoostStructorCounter::m_stats.m_valueConstructCount +
        BoostStructorCounter::m_stats.m_copyConstructCount ==
        BoostStructorCounter::m_stats.m_destructCount;
    // some number of constructions and destructions
    EXPECT_TRUE(noLeaks);
}

TEST_F(PortableObjectsNoBoostTest, testRefCount){
    abr::porting::shared_ptr<int> p1(new int(2));
    // start off with a single reference to this integer
    EXPECT_EQ(1U, getRefCount<int>(&p1));
    {
        abr::porting::shared_ptr<int> p2 = p1;
        abr::porting::shared_ptr<int> p3(p1);
        // made two copies of the shared_ptr
        EXPECT_EQ(3U, getRefCount<int>(&p1));

        abr::porting::shared_ptr<int> pDiff(new int(5));
        p3 = pDiff;
        // since p3 points to a different integer, the reference count dropped by one
        EXPECT_EQ(2U, getRefCount<int>(&p1));
    }
    // now back to original reference count
    EXPECT_EQ(1U, getRefCount<int>(&p1));
}

// structures for testRefCountClassHierachy
struct base {
    int a;
    base(int v = 0) : a(v) {}
};
struct first : public base {
    int b;
    first() : base(1), b(2) {}
};
struct second : public base {
    int c;
    second() : base(7), c(9) {}
};

TEST_F(PortableObjectsNoBoostTest, testRefCountClassHierachy){

    abr::porting::shared_ptr<first> p1(new first);
    // start off with a single "first" shared_ptr
    EXPECT_EQ(1U, getRefCount<first>(&p1));
    {
        abr::porting::shared_ptr<first> p2 = p1;
        // can convert to base class and share the same reference count and underlying object
        abr::porting::shared_ptr<base> p3(p1);
        EXPECT_EQ(3U, getRefCount<first>(&p1));
        EXPECT_EQ(1, p3->a); // "first" constructor set "a" to 1, if base was constructed directly then "a" equals 0

        // any derived class can be assigned to base shared_ptr and share the reference count
        abr::porting::shared_ptr<second> pDiff(new second);
        p3 = pDiff;

        EXPECT_EQ(2U, getRefCount<first>(&p1));
        EXPECT_EQ(7, p3->a); // "second" constructor set "a" to 7

        // check reset allows assignment of a different pointer
        p2.reset(new first);
        // now two different "first" instances
        EXPECT_EQ(1U, getRefCount<first>(&p1));
        EXPECT_EQ(1U, getRefCount<first>(&p2));
        // check reset clears the assigned object
        p2.reset();
        EXPECT_EQ(0U, getRefCount<first>(&p2));
    }

    EXPECT_EQ(1U, getRefCount<first>(&p1));
}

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
    const abr::porting::string t3 = "4294967296";

    abr::porting::string testString;

    testString = t1;

    int four = abr::porting::lexical_cast<int>(t1);
    EXPECT_EQ(4, four);

    testString = abr::porting::lexical_cast<abr::porting::string>(4.2);
    EXPECT_TRUE(t2 == testString.substr(0, 3));

    abr::porting::uint64_t x = abr::porting::lexical_cast<abr::porting::uint64_t>(t3);
    EXPECT_EQ(4294967296ULL, x);
    
}

TEST_F(PortableObjectsNoBoostTest, testMapListOf) {
    typedef abr::porting::map<int, int> TestType;
    typedef abr::porting::map_list_of<int, int> TestMapListOf;
    //Try various construction scenarios
    TestType construct_me(TestMapListOf(1, 1)(2, 2)(3, 3).convert_to_container<TestType>());
    TestType assign_me = TestMapListOf(1, 1)(2, 2)(3, 3);
    EXPECT_EQ(3UL, construct_me.size());
    EXPECT_EQ(3UL, assign_me.size());
    for(int x=1;x<4;++x) {
        EXPECT_EQ(x, construct_me[x]);
        EXPECT_EQ(x, assign_me[x]);
    }

    assign_me = TestMapListOf(2, 2).to_container(assign_me);

    EXPECT_EQ(1UL, assign_me.size());
    EXPECT_EQ(2, assign_me[2]);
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
            c.wait(lock, porting::make_until_false(waiting));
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
        bool wait = true;
        //An attempt to wait should not be affected by the previous notify; this should timeout
        EXPECT_FALSE(c.timed_wait(lock, abr::porting::milliseconds(100), porting::make_until_false(wait)));
    }

    ConditionVariableThreadFixture().exercise();
}

}//porting

}//abr

#endif

