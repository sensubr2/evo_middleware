/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "NoRttiHelpers.h"

namespace abr {

TEST(NoRttiTest, TypeNameTest) {
    int intVal = 7;
    unsigned short ushortVal = 7u;
    long longVal = 7;
    const char* strVal = "Hello";
    bool boolVal = true;
#if GTEST_HAS_RTTI
    SCOPED_TRACE("Has RTTI");
    EXPECT_EQ(typeid(int).name(), TypeName<int>());
    EXPECT_EQ(typeid(int).name(), TypeName(intVal));
    EXPECT_EQ(typeid(unsigned short).name(), TypeName<unsigned short>());
    EXPECT_EQ(typeid(unsigned short).name(), TypeName(ushortVal));
    EXPECT_EQ(typeid(long).name(), TypeName<long>());
    EXPECT_EQ(typeid(long).name(), TypeName(longVal));
    EXPECT_EQ(typeid(const char*).name(), TypeName<const char*>());
    EXPECT_EQ(typeid(const char*).name(), TypeName(strVal));
    EXPECT_EQ(typeid(bool).name(), TypeName<bool>());
    EXPECT_EQ(typeid(bool).name(), TypeName(boolVal));
#else
    SCOPED_TRACE("No RTTI");
    EXPECT_EQ(std::string("int"), TypeName<int>());
    EXPECT_EQ(std::string("int"), TypeName(intVal));
    EXPECT_EQ(std::string("unsigned short"), TypeName<unsigned short>());
    EXPECT_EQ(std::string("unsigned short"), TypeName(ushortVal));
    EXPECT_EQ(std::string("long"), TypeName<long>());
    EXPECT_EQ(std::string("long"), TypeName(longVal));
    EXPECT_EQ(std::string("const char*"), TypeName<const char*>());
    EXPECT_EQ(std::string("const char*"), TypeName(strVal));
    EXPECT_EQ(std::string("bool"), TypeName<bool>());
    EXPECT_EQ(std::string("bool"), TypeName(boolVal));
#endif
}

    struct testBase {
    TYPENAME_IMPL(testBase);
    virtual ~testBase() {}
    };
    struct testDerived : public testBase {
    TYPENAME_IMPL(testDerived);
    };
    struct testNoTypeName {
    };

TEST(NoRttiTest, templateDeductionTest) {
#if GTEST_HAS_RTTI
    EXPECT_FALSE(detail::CheckIfClassType<int>::VALUE);
    EXPECT_TRUE(detail::CheckIfClassType<testBase>::VALUE);
    EXPECT_TRUE(detail::CheckIfClassType<testDerived>::VALUE);
    EXPECT_TRUE(detail::CheckIfClassType<testNoTypeName>::VALUE);
#else
    EXPECT_FALSE(detail::CheckIfClassType<int>::VALUE);
    EXPECT_TRUE(detail::CheckIfClassType<testBase>::VALUE);
    EXPECT_TRUE(detail::CheckIfClassType<testDerived>::VALUE);
    EXPECT_TRUE(detail::CheckIfClassType<testNoTypeName>::VALUE);

    EXPECT_FALSE(detail::CheckForStaticTypenameFunc<int>::VALUE);
    EXPECT_TRUE(detail::CheckForStaticTypenameFunc<testBase>::VALUE);
    EXPECT_TRUE(detail::CheckForStaticTypenameFunc<testDerived>::VALUE);
    EXPECT_FALSE(detail::CheckForStaticTypenameFunc<testNoTypeName>::VALUE);

    EXPECT_FALSE(detail::CheckForStaticTypenameFunc<int*>::VALUE);
    EXPECT_FALSE(detail::CheckForStaticTypenameFunc<testBase*>::VALUE);
    EXPECT_FALSE(detail::CheckForStaticTypenameFunc<testDerived*>::VALUE);
    EXPECT_FALSE(detail::CheckForStaticTypenameFunc<testNoTypeName*>::VALUE);

    EXPECT_TRUE(detail::CheckForTypenameFunc<testBase>::VALUE);
    EXPECT_TRUE(detail::CheckForTypenameFunc<testDerived>::VALUE);
    EXPECT_FALSE(detail::CheckForTypenameFunc<testNoTypeName>::VALUE);
#endif
}

TEST(NoRttiTest, TypeNameImplTest) {
    testBase B;
    testDerived D;
    testBase* p1 = &B;
    testBase* p2 = &D;

#if GTEST_HAS_RTTI
    SCOPED_TRACE("Has RTTI");
    const std::type_info& tB_class = typeid(testBase);
    const std::type_info& tD_class = typeid(testDerived);

    EXPECT_EQ(tB_class.name(), TypeName<testBase>());
    EXPECT_EQ(tB_class.name(), TypeName(B));
    EXPECT_EQ(typeid(testBase*).name(), TypeName(p1));
    EXPECT_EQ(tD_class.name(), TypeName<testDerived>());
    EXPECT_EQ(tD_class.name(), TypeName(D));
    EXPECT_EQ(typeid(testDerived*).name(), TypeName(p2));

    EXPECT_EQ(tB_class.name(), TypeName(*p1));
    EXPECT_EQ(tD_class.name(), TypeName(*p2));

#else
    SCOPED_TRACE("No RTTI");
    EXPECT_EQ(std::string("testBase"), TypeName<testBase>());
    EXPECT_EQ(std::string("testBase"), TypeName(B));
    EXPECT_EQ(std::string("testBase*"), TypeName(p1));
    EXPECT_EQ(std::string("testDerived"), TypeName<testDerived>());
    EXPECT_EQ(std::string("testDerived"), TypeName(D));
    EXPECT_EQ(std::string("testDerived*"), TypeName(p2));

    EXPECT_EQ(std::string("testBase"), TypeName(*p1));
    EXPECT_EQ(std::string("testDerived"), TypeName(*p2));
#endif
}

TEST(NoRttiTest, toStringTest) {
    int intVal = 7;
    unsigned short ushortVal = 7u;
    long longVal = 7;
//    const char* strVal = "Hello";
    bool boolVal = true;
    testBase B;

    EXPECT_EQ(std::string("7"), toString(intVal));
    EXPECT_EQ(std::string("7"), toString(ushortVal));
    EXPECT_EQ(std::string("7"), toString(longVal));
//    EXPECT_EQ(std::string("Hello"), toString(strVal));
    EXPECT_EQ(std::string("true"), toString(boolVal));
    EXPECT_EQ(TypeName<testBase>(), toString(B));
}

} // namespace abr

