/**
 * Copyright (c) 2011: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

// Only run these tests if we're building with ABR's own STL
#ifdef ABR_NO_STL

#include "PortableObjectsNoStlTest.h"

#include "PortableObjects.h"
#include "PortableObjectsNoStl.h"
#include "StructorCounter.h"
#include "Tester.h"

#include <algorithm>
#include <map>
#include <memory>
#include <numeric>
#include <set>
#include <string>
#include <vector>


using namespace abr::porting::test;

typedef StructorCounter<CheckNoLeak<CheckCallCount<CheckCallOrdering<> > > > AutoPtrTestStructorCounter;
struct AutoPtrTest : public Tester<
	std::auto_ptr<AutoPtrTestStructorCounter>,
	abr::porting::auto_ptr<AutoPtrTestStructorCounter>,
	AutoPtrTestStructorCounter::EqualityPolicyType > {

	template<typename T>
	void run() {
		T impl(new AutoPtrTestStructorCounter(1));
		EXPECT_EQ(1, impl->m_value);
		EXPECT_EQ(1, (*impl).m_value);
		EXPECT_EQ(impl.get(), &*impl);
	};
};

typedef StructorCounter<CheckNoLeak<> > VectorTestStructorCounter;
struct VectorTest : public Tester<
	std::vector<VectorTestStructorCounter>,
	abr::porting::vector<VectorTestStructorCounter>,
	VectorTestStructorCounter::EqualityPolicyType> {

	template<typename T>
	void run() {
		T v;
		EXPECT_TRUE(v.empty());
		for (int count = 1; count <= 10; ++count) {
			v.push_back(VectorTestStructorCounter(count));
		}
		T v2 = v;

		EXPECT_EQ(static_cast<size_t>(10), v.size());
		EXPECT_EQ(static_cast<size_t>(10), v2.size());

		for (int count = 1; count <= 10; ++count) {
            SCOPED_TRACE(testing::Message() << "count = " << count);
			EXPECT_EQ(count, v[count - 1].m_value);
			EXPECT_EQ(count, v.at(count - 1).m_value);
			EXPECT_EQ(count, v2[count - 1].m_value);
		}

		EXPECT_FALSE(v.empty());
		typename T::iterator forwardIter = v.begin();
		typename T::reverse_iterator backwardIter = v.rbegin();
		for (int count = 1; count <= 10; ++count) {
            SCOPED_TRACE(testing::Message() << "count = " << count);
			EXPECT_NE(forwardIter, v.end());
			EXPECT_NE(backwardIter, v.rend());

			EXPECT_EQ(count, forwardIter->m_value);
			EXPECT_EQ(11 - count, backwardIter->m_value);
			++forwardIter;
			++backwardIter;
		}
		EXPECT_EQ(v.end(), forwardIter);
		EXPECT_EQ(v.rend(), backwardIter);
		for (int count = 10; count > 0; --count) {
            SCOPED_TRACE(testing::Message() << "count = " << count);
			EXPECT_EQ(count, v.back().m_value);
			v.pop_back();
			EXPECT_EQ(v.empty(), (count == 1));
		}

		for (int count = 1; count <= 5; ++count) {
			v.push_back(VectorTestStructorCounter(count));
		}

		v2 = v;

		EXPECT_EQ(static_cast<size_t>(5), v.size());
		EXPECT_EQ(static_cast<size_t>(5), v2.size());

		v.clear();
		EXPECT_EQ(static_cast<size_t>(0), v.size());

		for (int count = 2; count <= 8; count += 2) {
			v.push_back(VectorTestStructorCounter(count));
		}

		for (int count = 1; count <= 9; count += 2) {
			typename T::iterator i = v.begin();

			for (int adv = 1; adv < count; ++adv) {
				++i;
			}

			v.insert(i, VectorTestStructorCounter(count));
		}

		for (int count = 1; count <= 9; ++count) {
            SCOPED_TRACE(testing::Message() << "count = " << count);
			EXPECT_EQ(count, v[count - 1].m_value);
		}

		EXPECT_NE(v2, v);
		EXPECT_NE(v, v2);
		v2 = v;
		EXPECT_EQ(v2, v);
		EXPECT_EQ(v, v2);

		v.clear();
		v2.clear();
		for (int count = 1; count <= 10; ++count) {
			v.push_back(VectorTestStructorCounter(count));
			v2.push_back(VectorTestStructorCounter(count + 10));
		}
		v.insert(v.begin() + 5, v2.begin(), v2.end());

		T t;
		t.push_back(VectorTestStructorCounter(1));
		t.push_back(VectorTestStructorCounter(2));
		t.push_back(VectorTestStructorCounter(3));
		t.push_back(VectorTestStructorCounter(4));
		t.push_back(VectorTestStructorCounter(5));
		t.push_back(VectorTestStructorCounter(11));
		t.push_back(VectorTestStructorCounter(12));
		t.push_back(VectorTestStructorCounter(13));
		t.push_back(VectorTestStructorCounter(14));
		t.push_back(VectorTestStructorCounter(15));
		t.push_back(VectorTestStructorCounter(16));
		t.push_back(VectorTestStructorCounter(17));
		t.push_back(VectorTestStructorCounter(18));
		t.push_back(VectorTestStructorCounter(19));
		t.push_back(VectorTestStructorCounter(20));
		t.push_back(VectorTestStructorCounter(6));
		t.push_back(VectorTestStructorCounter(7));
		t.push_back(VectorTestStructorCounter(8));
		t.push_back(VectorTestStructorCounter(9));
		t.push_back(VectorTestStructorCounter(10));

		EXPECT_EQ(t, v);

		v.clear();
		for (int count = 1; count <= 10; ++count) {
			v.push_back(VectorTestStructorCounter(count));
		}

		// Use a temporary. Inserting into a vector from within
		// a range from the same vector is:
		//  a) undefined
		//  b) invalid if the vector is reallocated.
		T tmpV;
		tmpV.push_back(VectorTestStructorCounter(3));
		tmpV.push_back(VectorTestStructorCounter(4));
		v.insert(v.begin(), tmpV.begin(), tmpV.end());
		t.clear();

		t.push_back(VectorTestStructorCounter(3));
		t.push_back(VectorTestStructorCounter(4));
		t.push_back(VectorTestStructorCounter(1));
		t.push_back(VectorTestStructorCounter(2));
		t.push_back(VectorTestStructorCounter(3));
		t.push_back(VectorTestStructorCounter(4));
		t.push_back(VectorTestStructorCounter(5));
		t.push_back(VectorTestStructorCounter(6));
		t.push_back(VectorTestStructorCounter(7));
		t.push_back(VectorTestStructorCounter(8));
		t.push_back(VectorTestStructorCounter(9));
		t.push_back(VectorTestStructorCounter(10));

		EXPECT_EQ(t, v);

		v.clear();
		for (int count = 1; count <= 10; ++count) {
			v.push_back(VectorTestStructorCounter(count));
		}

		v.insert(v.end(), v.begin() + 2, v.begin() + 4);
		t.clear();
		t.push_back(VectorTestStructorCounter(1));
		t.push_back(VectorTestStructorCounter(2));
		t.push_back(VectorTestStructorCounter(3));
		t.push_back(VectorTestStructorCounter(4));
		t.push_back(VectorTestStructorCounter(5));
		t.push_back(VectorTestStructorCounter(6));
		t.push_back(VectorTestStructorCounter(7));
		t.push_back(VectorTestStructorCounter(8));
		t.push_back(VectorTestStructorCounter(9));
		t.push_back(VectorTestStructorCounter(10));
		t.push_back(VectorTestStructorCounter(3));
		t.push_back(VectorTestStructorCounter(4));

		EXPECT_EQ(t, v);

		v.clear();
		for (int count = 1; count <= 10; ++count) {
			v.push_back(VectorTestStructorCounter(count));
		}
		v.insert(v.end(), v.begin(), v.begin());
		t.clear();
		t.push_back(VectorTestStructorCounter(1));
		t.push_back(VectorTestStructorCounter(2));
		t.push_back(VectorTestStructorCounter(3));
		t.push_back(VectorTestStructorCounter(4));
		t.push_back(VectorTestStructorCounter(5));
		t.push_back(VectorTestStructorCounter(6));
		t.push_back(VectorTestStructorCounter(7));
		t.push_back(VectorTestStructorCounter(8));
		t.push_back(VectorTestStructorCounter(9));
		t.push_back(VectorTestStructorCounter(10));

		EXPECT_EQ(t, v);
		v.clear();
		for (int count = 1; count <= 10; ++count) {
			v.push_back(VectorTestStructorCounter(count));
		}

		v.insert(v.begin() + 5, v.begin(), v.end());
		t.clear();
		t.push_back(VectorTestStructorCounter(1));
		t.push_back(VectorTestStructorCounter(2));
		t.push_back(VectorTestStructorCounter(3));
		t.push_back(VectorTestStructorCounter(4));
		t.push_back(VectorTestStructorCounter(5));
		t.push_back(VectorTestStructorCounter(1));
		t.push_back(VectorTestStructorCounter(2));
		t.push_back(VectorTestStructorCounter(3));
		t.push_back(VectorTestStructorCounter(4));
		t.push_back(VectorTestStructorCounter(5));
		t.push_back(VectorTestStructorCounter(6));
		t.push_back(VectorTestStructorCounter(7));
		t.push_back(VectorTestStructorCounter(8));
		t.push_back(VectorTestStructorCounter(9));
		t.push_back(VectorTestStructorCounter(10));
		t.push_back(VectorTestStructorCounter(6));
		t.push_back(VectorTestStructorCounter(7));
		t.push_back(VectorTestStructorCounter(8));
		t.push_back(VectorTestStructorCounter(9));
		t.push_back(VectorTestStructorCounter(10));

		EXPECT_EQ(t, v);
	}
};

typedef StructorCounter<CheckNoLeak<> > SetTestStructorCounter;
struct SetTest : public Tester<
	std::set<SetTestStructorCounter>,
	abr::porting::set<SetTestStructorCounter>,
	SetTestStructorCounter::EqualityPolicyType> {

	template<typename T>
	void run() {
		T s;
		for (int again = 0; again < 2; ++again) {
            SCOPED_TRACE(testing::Message() << "again = " << again);
			s.insert(SetTestStructorCounter(3));
			s.insert(SetTestStructorCounter(1));
			s.insert(SetTestStructorCounter(5));
			s.insert(SetTestStructorCounter(2));
			s.insert(SetTestStructorCounter(4));

            // There seems to be some discrepancy between the return type of 
            // s.size() between the two classes, as using EXPECT_EQ under g++ 
            // fails to agree whether it is a size_t or an int...
			EXPECT_TRUE(s.size() == 5);

			typename T::const_iterator i = s.begin();

			for (int count = 1; count <= 5; ++count) {
                SCOPED_TRACE(testing::Message() << "count = " << count);
				EXPECT_EQ(count, i->m_value);
				i++;
			}

            EXPECT_TRUE(s.end() == i);
		}

		s.clear();

		s.insert(SetTestStructorCounter(2));
		s.insert(SetTestStructorCounter(4));
		s.insert(SetTestStructorCounter(6));
		s.insert(SetTestStructorCounter(8));
		s.insert(SetTestStructorCounter(10));

		EXPECT_TRUE(s.size() == 5);

		EXPECT_TRUE(s.begin() == s.upper_bound(SetTestStructorCounter(0)));
		EXPECT_EQ(4, s.upper_bound(SetTestStructorCounter(2))->m_value);
		EXPECT_EQ(6, s.upper_bound(SetTestStructorCounter(5))->m_value);
		EXPECT_TRUE(s.end() == s.upper_bound(SetTestStructorCounter(10)));
		EXPECT_TRUE(s.end() == s.upper_bound(SetTestStructorCounter(100)));
	}
};

typedef StructorCounter<CheckNoLeak<> > MapTestStructorCounter;
struct MapTest : public Tester<
	std::map<SetTestStructorCounter, char>,
	abr::porting::map<SetTestStructorCounter, char>,
	MapTestStructorCounter::EqualityPolicyType> {

	template<typename T>
	void run() {
		T m;
		m[MapTestStructorCounter(1)] = 'a';
		m[MapTestStructorCounter(2)] = 'c';
		m[MapTestStructorCounter(3)] = 'e';
		m[MapTestStructorCounter(4)] = 'd';
		m[MapTestStructorCounter(5)] = 'b';

		EXPECT_TRUE(m.size() == 5);

		typename T::iterator i = m.begin();

		EXPECT_EQ(1, i->first.m_value);
		EXPECT_EQ('a', i->second);
		++i;
		EXPECT_EQ(2, i->first.m_value);
		EXPECT_EQ('c', i->second);
		++i;
		EXPECT_EQ(3, i->first.m_value);
		EXPECT_EQ('e', i->second);
		++i;
		EXPECT_EQ(4, i->first.m_value);
		EXPECT_EQ('d', i->second);
		++i;
		EXPECT_EQ(5, i->first.m_value);
		EXPECT_EQ('b', i->second);
		++i;

		m[MapTestStructorCounter(3)] = 'z';
		EXPECT_TRUE(m.size() == 5);

		i = m.begin();

		EXPECT_EQ(1, i->first.m_value);
		EXPECT_EQ('a', i->second);
		++i;
		EXPECT_EQ(2, i->first.m_value);
		EXPECT_EQ('c', i->second);
		++i;
		EXPECT_EQ(3, i->first.m_value);
		EXPECT_EQ('z', i->second);
		++i;
		EXPECT_EQ(4, i->first.m_value);
		EXPECT_EQ('d', i->second);
		++i;
		EXPECT_EQ(5, i->first.m_value);
		EXPECT_EQ('b', i->second);
		++i;
	}
};

struct MapTests : public ::testing::Test {
};

// Test to check eraseBadly() method - the only supported erase() for the porting version of map.
// Disabled until CQ1816054 is fixed. Currently, the porting version of map::erase() does not work properly.
TEST_F(MapTests, DISABLED_mapEraseTest) {
    abr::porting::map<int, int> t = abr::porting::map_list_of<int, int>(0, 0)(1, 1)(2, 2)(3, 3);

    EXPECT_EQ(4U, t.size());

    typedef abr::porting::map<int, int>::iterator iteratorT;
    
    iteratorT zero = t.begin();
    EXPECT_NE(zero, t.end());
    EXPECT_EQ(0, zero->second);

    iteratorT three = t.find(3);
    EXPECT_NE(three, t.end());
    EXPECT_EQ(3, three->second);

    iteratorT two = t.find(2);
    EXPECT_NE(two, t.end());
    EXPECT_EQ(2, two->second);

    t.eraseBadly(two); // this will call std::map erase() method
    //removing two should have no impact on three at all
    EXPECT_NE(three, t.end()); // This will currently fail. CQ1816054.
    EXPECT_EQ(3, three->second);
}

// Test to check that eraseBadly() method can at least erase elements ok. 
// This test might not be needed anymore after CQ1816054 is fixed and mapEraseTest is re-enabled.
TEST_F(MapTests, mapEraseAllTest) {
    abr::porting::map<int, int> t = abr::porting::map_list_of<int, int>(0, 0)(1, 1)(2, 2)(3, 3)(4, 4);

    EXPECT_EQ(5U, t.size());

    for (abr::porting::map<int, int>::iterator i = t.begin(); i != t.end(); ) {
        t.eraseBadly(i);
        i = t.begin();
    }

    EXPECT_EQ(0U, t.size());
}

struct StringTest : public Tester<
	std::string,
	abr::porting::string,
	EndCheck> {

	template<typename T>
	void run() {
		T s = "abcde";

		EXPECT_EQ(static_cast<size_t>(5), s.length());
		EXPECT_EQ(static_cast<size_t>(5), s.size());

		s += "";

		EXPECT_EQ(static_cast<size_t>(5), s.length());
		EXPECT_EQ(static_cast<size_t>(5), s.size());

		s += T();

		EXPECT_EQ(static_cast<size_t>(5), s.length());
		EXPECT_EQ(static_cast<size_t>(5), s.size());

		s += "fg";

		EXPECT_EQ(static_cast<size_t>(7), s.length());
		EXPECT_EQ(static_cast<size_t>(7), s.size());

		s += T("hi");

		typename T::const_iterator i = s.begin();

			char c_str2[] = "abcdefghi";
		for (char *c = c_str2; *c != 0; ++c) {
            SCOPED_TRACE(testing::Message() << "c = " << c);
			EXPECT_NE(s.end(), i);
			EXPECT_EQ(*c, *i);
			++i;
		}

		s = "hel";
		T s2 = s + "lo";
		EXPECT_STREQ("hello", s2.c_str());
		EXPECT_STRNE("Hello", s2.c_str());
		EXPECT_STRNE("hello!", s2.c_str());

		s = "hel";
		s = s + T("lo");
		EXPECT_STREQ("hello", s.c_str());

		s = "hel";
		s = s + "lo";
		EXPECT_STREQ("hello", s.c_str());

		EXPECT_EQ(0, strcmp("hello", s.c_str()));

		EXPECT_FALSE(s.empty());
		s.clear();
		EXPECT_TRUE(s.empty());
		EXPECT_EQ(static_cast<size_t>(0), s.size());
		EXPECT_EQ(static_cast<size_t>(0), s.length());


		s = "hello";
		typename T::reverse_iterator ri = s.rbegin();

        char c_str[] = "olleh";
		for (char *c = c_str; *c != 0; ++c) {
            SCOPED_TRACE(testing::Message() << "c = " << c);
			EXPECT_NE(ri, s.rend());
			EXPECT_EQ(*c, *ri);
			++ri;
		}

		s = "0123456789";

		EXPECT_STREQ("01234", s.substr(0, 5).c_str());
		EXPECT_STREQ("", s.substr(10, 10).c_str());
		EXPECT_STREQ("56789", s.substr(5).c_str());
		EXPECT_STREQ("3456", s.substr(3, 4).c_str());

		s = "012355";

		EXPECT_EQ(static_cast<size_t>(0), s.rfind('0'));
		EXPECT_EQ(static_cast<size_t>(1), s.rfind('1'));
		EXPECT_EQ(static_cast<size_t>(2), s.rfind('2'));
		EXPECT_EQ(static_cast<size_t>(3), s.rfind('3'));
		EXPECT_EQ(static_cast<size_t>(5), s.rfind('5'));
		EXPECT_TRUE(T::npos == s.rfind('6'));

		EXPECT_EQ(static_cast<size_t>(0), s.find("0"));
		EXPECT_EQ(static_cast<size_t>(1), s.find("1"));
		EXPECT_EQ(static_cast<size_t>(2), s.find("2"));
		EXPECT_EQ(static_cast<size_t>(3), s.find("3"));
		EXPECT_EQ(static_cast<size_t>(4), s.find("5"));
		EXPECT_TRUE(T::npos == s.find("6"));

		s = "Fish and chips";
		EXPECT_EQ(static_cast<size_t>(5), s.find("and"));
		EXPECT_EQ(static_cast<size_t>(11), s.find("ips"));

        s = "";
        s.insert(0,"abcde");
        EXPECT_STREQ("abcde", s.c_str());
        s.insert(3,"012");
        EXPECT_STREQ("abc012de", s.c_str());
        s.insert(s.size(),"345");
        EXPECT_STREQ("abc012de345", s.c_str());
        s.erase(3,3);
        EXPECT_STREQ("abcde345", s.c_str());
        EXPECT_EQ(static_cast<size_t>(5), s.find_last_of("367"));
        EXPECT_TRUE(T::npos ==  s.find_last_of("67"));

	}
};

#ifdef WIN32
// Disable warning C4996: 'std::equal': Function call with parameters that may be unsafe
#pragma warning( disable : 4996 )
#endif

struct StlFunctions {
	template<typename T1, typename T2>
	static bool equal(T1 begin, T1 end, T2 begin2) {
		return std::equal(begin, end, begin2);
	}

	template<typename T1, typename T2>
	static T2 accumulate(T1 begin, T1 end, T2 initValue) {
		return std::accumulate(begin, end, initValue);
	}

	template<typename T1, typename T2>
	static void fill(T1 begin, T1 end, T2 value) {
		std::fill(begin, end, value);
    }
};

struct AbrPortingFunctions {
	template<typename T1, typename T2>
	static bool equal(T1 begin, T1 end, T2 begin2) {
		return abr::porting::equal(begin, end, begin2);
	}

	template<typename T1, typename T2>
	static T2 accumulate(T1 begin, T1 end, T2 initValue) {
		return abr::porting::accumulate(begin, end, initValue);
	}

	template<typename T1, typename T2>
	static void fill(T1 begin, T1 end, T2 value) {
		abr::porting::fill(begin, end, value);
    }
};
struct EqualTest : public Tester<
	StlFunctions,
	AbrPortingFunctions,
	EndCheck> {

	template<typename T>
	void run() {
		const char *str1 = "abcde";
		const char *str2 = "abcde";
		const char *str3 = "abcdf";
		EXPECT_TRUE(T::equal(str1, str1 + 5, str2));
		EXPECT_FALSE(T::equal(str1, str1 + 5, str3));
	}
};

struct AccumulateTest : public Tester<
	StlFunctions,
	AbrPortingFunctions,
	EndCheck> {

	template<typename T>
	void run() {
		int nums[10] = { 2, 4, 6, 8, 10, 12, 14, 16, 18, 20 };
		EXPECT_EQ(110, T::accumulate(nums, &nums[10], 0));
		EXPECT_EQ(160, T::accumulate(nums, &nums[10], 50));
	}
};

struct FillTest : public Tester<
	StlFunctions,
	AbrPortingFunctions,
	EndCheck> {
	template<typename T>
	void run() {
		int nums[5] = { 0 };
                T::fill(&nums[1], &nums[4], 5);
		EXPECT_EQ(0, nums[0]);
		EXPECT_EQ(5, nums[1]);
		EXPECT_EQ(5, nums[2]);
		EXPECT_EQ(5, nums[3]);
		EXPECT_EQ(0, nums[4]);
	}
};

template<typename T>
void run() {
    T test;
    SCOPED_TRACE(testing::Message() << "Type : " << typeid(T).name());
    test.run<typename T::reference_type>();
    test.setReferenceStats();
    test.run<typename T::implementation_type>();
    test.setImplStats();
    EXPECT_TRUE(test.m_refStats == test.m_implStats);
}


namespace abr {

namespace porting {


typedef ::testing::Types<AutoPtrTest, VectorTest, SetTest, MapTest, StringTest, EqualTest, AccumulateTest, FillTest> TestTypes;

TYPED_TEST_CASE(PortableObjectsNoStlTest, TestTypes);

TYPED_TEST(PortableObjectsNoStlTest, Check) {
    run<TypeParam>();
}

} // namespace porting

} // namespace abr

#endif
