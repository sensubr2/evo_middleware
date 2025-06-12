#include "PortableObjectsTest.h"
#include "PortableObjects.h"

namespace abr {

namespace porting {

TEST_F(PortableObjectsTest, abr_sprintfTest) {
    char buffer[5];
    int result = abr_sprintf(buffer, "%s", "abcd");
    EXPECT_TRUE(result > 0 && result < static_cast<int>(sizeof(buffer))); // abr_sprintf success
    EXPECT_EQ(4, result);

    result = abr_sprintf(buffer, "%s", "abcde");
    EXPECT_FALSE(result > 0 && result < static_cast<int>(sizeof(buffer))); // abr_sprintf failure
    EXPECT_EQ(-1, result);
}

};//porting

};//abr

