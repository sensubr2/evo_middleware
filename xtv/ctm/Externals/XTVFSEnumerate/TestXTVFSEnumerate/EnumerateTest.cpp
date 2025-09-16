#include "stdafx.h"
#include <boost/bind.hpp>

using namespace NDS_NS;
using namespace bmock;
using namespace boost;

struct XTVFSEnumerate_tester {
	static char FILE1[IP_DEFS_MAX_HTTP_URL_LEN];
	static char FILE2[IP_DEFS_MAX_HTTP_URL_LEN];
	static char DIR[IP_DEFS_MAX_HTTP_URL_LEN];
};

char XTVFSEnumerate_tester::FILE1[] = "abcde/fghij";
char XTVFSEnumerate_tester::FILE2[] = "abcde/qwd.str";
char XTVFSEnumerate_tester::DIR[] = "asd/adasy5/dfgdfv";

BMOCK_TEST(XTVFSEnumerate_tester, XTVFSEnumerate_Enumerate_test) {
	BMOCK_EXPECT_RETURN((XTVFSSTATUS)0,XTVFS_Enumerate(DIR, XTVFS_MATCH_FILES, 
		"*.*", 1, XTVFSEnumerate::XTVFSEnumerate_FileEnum));
	BMOCK_EXPECT_CALLBACK(bind(XTVFSEnumerate::XTVFSEnumerate_FileEnum, FILE1, 
		(xtvfsStatusObject*)0));
	BMOCK_EXPECT_CALLBACK(bind(XTVFSEnumerate::XTVFSEnumerate_FileEnum, FILE2, 
		(xtvfsStatusObject*)0));

	BMOCK_REPLAY;
	bool res;
	char* path;
	IMPEXP_AssetFileType type;
	BOOST_CHECK_NO_THROW(res = XTVFSEnumerate::enumerate(DIR));
	BOOST_CHECK(res);
	BOOST_CHECK_NO_THROW(res = XTVFSEnumerate::next(&path, &type));
	BOOST_CHECK(res);
	BOOST_CHECK(!strcmp(path, FILE1));
	BOOST_CHECK(IMPEXP_METADATA == type);
	BOOST_CHECK_NO_THROW(res = XTVFSEnumerate::next(&path, &type));
	BOOST_CHECK(res);
	BOOST_CHECK(!strcmp(path, FILE2));
	BOOST_CHECK(IMPEXP_CONTENT == type);
	BOOST_CHECK_NO_THROW(res = XTVFSEnumerate::next(&path, &type));
	BOOST_CHECK(!res);
	BMOCK_VERIFY;
} 

