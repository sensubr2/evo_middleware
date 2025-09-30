#include "stdafx.h"

using namespace xArchiver;

struct PosixFileTable_tester {
	static char FILE_NAME_SHORT[];
	static char FILE_NAME_LONG[];
	static PosixFile* FILE_SHORT;
	static PosixFile* FILE_LONG;
};

char PosixFileTable_tester::FILE_NAME_SHORT[] = "fil1.f1";
char PosixFileTable_tester::FILE_NAME_LONG[] = "asdas\\trun\\sdfd\\long.l2";
PosixFile* PosixFileTable_tester::FILE_SHORT = (PosixFile*)1232;
PosixFile* PosixFileTable_tester::FILE_LONG = (PosixFile*)34534621;

void addTwoFiles(PosixFileTable& table) {
	int handle = table.add(PosixFileTable_tester::FILE_SHORT);
	BOOST_CHECK(MIN_HANDLE == handle);
	handle = table.add(PosixFileTable_tester::FILE_LONG);
	BOOST_CHECK(MIN_HANDLE+1 == handle);
}

void addFiles(PosixFileTable& table) {
	for (int i=MIN_HANDLE; i<FILE_TABLE_SIZE; i++) {
		int handle = table.add(PosixFileTable_tester::FILE_SHORT);
		BOOST_CHECK(i == handle);
	}
}

BMOCK_TEST(PosixFileTable_tester, testFileTable_add_ok) {
	PosixFileTable table(false);
	addTwoFiles(table);
}

BMOCK_TEST(PosixFileTable_tester, testFileTable_add_fail) {
	PosixFileTable table(false);
	addFiles(table);
	int handle = table.add(PosixFileTable_tester::FILE_SHORT);
	BOOST_CHECK(-1 == handle);
}

BMOCK_TEST(PosixFileTable_tester, testFileTable_add_clean_ok) {
	PosixFileTable table(false);
	addTwoFiles(table);
	table.erase(MIN_HANDLE);
	int handle = table.add(PosixFileTable_tester::FILE_LONG);
	BOOST_CHECK(MIN_HANDLE+2 == handle);
	table.erase(MIN_HANDLE+2);
	handle = table.add(PosixFileTable_tester::FILE_SHORT);
	BOOST_CHECK(MIN_HANDLE+2 == handle);
}

BMOCK_TEST(PosixFileTable_tester, testFileTable_add_clean_full_ok) {
	PosixFileTable table(false);
	addFiles(table);
	table.erase(11);
	table.erase(12);
	int handle = table.add(PosixFileTable_tester::FILE_LONG);
	BOOST_CHECK(11 == handle);
}

BMOCK_TEST(PosixFileTable_tester, testFileTable_get_ok) {
	PosixFileTable table(false);
	addTwoFiles(table);
	BOOST_CHECK(FILE_SHORT == table.get(MIN_HANDLE));
	BOOST_CHECK(FILE_LONG == table.get(MIN_HANDLE+1));
}

BMOCK_TEST(PosixFileTable_tester, testFileTable_get_fail) {
	PosixFileTable table(false);
	PosixFile* file = table.get(12312);
	BOOST_CHECK(0 == file);
}
