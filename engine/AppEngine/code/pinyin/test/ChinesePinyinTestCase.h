#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <CUnit.h>
#include <Automated.h>
#include <TestDB.h>
#include <Basic.h>
#include "ChinesePinyinCfg.h"
#include "ChinesePinyinTypes.h"


typedef struct
{
	UBYTE m_szPinyinStr[8];
	UBYTE m_szChineseChar[512];
} T_CanNode;

typedef struct
{
	UBYTE m_szKeyStroke[8];
	T_CanNode m_oCanNodes[10];
} T_KeySeq;

#ifdef PINYIN_MODULE_USE_OFS
#define PINYIN_UT_SANITY_TEST_FILE1 "file:/Sanity_Test1.txt"
#define PINYIN_UT_SANITY_TEST_FILE2 "file:/Sanity_Test2.txt"
#define PINYIN_UT_SANITY_TEST_FILE3 "file:/Sanity_Test3.txt"
#define PINYIN_UT_WHITEBOX_TEST_FILE1 "file:/WhiteBox_Test1.txt"
#define PINYIN_UT_BLACKBOX_TEST_FILE1 "file:/BlackBox_Test1.txt"
#define PINYIN_UT_BLACKBOX_DATA_FILE1 "/NDS/bin/BlackBox_Data1.txt"
#else
#ifdef WIN32_VC
#define PINYIN_UT_SANITY_TEST_FILE1 "Testcases\\DBFiles\\Sanity_Test1.txt"
#define PINYIN_UT_SANITY_TEST_FILE2 "Testcases\\DBFiles\\Sanity_Test2.txt"
#define PINYIN_UT_SANITY_TEST_FILE3 "Testcases\\DBFiles\\Sanity_Test3.txt"
#define PINYIN_UT_WHITEBOX_TEST_FILE1 "Testcases\\DBFiles\\WhiteBox_Test1.txt"
#define PINYIN_UT_BLACKBOX_TEST_FILE1 "Testcases\\DBFiles\\BlackBox_Test1.txt"
#define PINYIN_UT_BLACKBOX_DATA_FILE1 "Testcases\\DBFiles\\BlackBox_Data1.txt"
#else /* for FFS/JFFS */
#define PINYIN_UT_SANITY_TEST_FILE1 "Sanity_Test1.txt"
#define PINYIN_UT_SANITY_TEST_FILE2 "Sanity_Test2.txt"
#define PINYIN_UT_SANITY_TEST_FILE3 "Sanity_Test3.txt"
#define PINYIN_UT_WHITEBOX_TEST_FILE1 "WhiteBox_Test1.txt"
#define PINYIN_UT_BLACKBOX_TEST_FILE1 "BlackBox_Test1.txt"
#define PINYIN_UT_BLACKBOX_DATA_FILE1 "/NDS/bin/BlackBox_Data1.txt"
#endif
#endif


void AddTestSuite();

