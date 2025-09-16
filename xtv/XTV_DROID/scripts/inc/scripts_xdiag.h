#ifndef SCRIPTS_XDIAG
#define SCRIPTS_XDIAG
#ifdef XTVSER_FEATURE_REMOTEDIAG_PANORAMA
#include "xdebug_ng.h" 
#include "corediag_datatype.h"
#include "corediag_client.h"
#include "xdiag_prv.h"
#include "xtvtypes.h"
#include "droid_xtv_interface.h"
#include "xdiag.h"
#include "middleware.h"
#include "xapp.h"

#define  Xdiag_TestCase_1 XDIAG_TESTCASE_ID_BASE+1
#define  Xdiag_TestCase_2 XDIAG_TESTCASE_ID_BASE+2
#define  Xdiag_TestCase_3 XDIAG_TESTCASE_ID_BASE+3
#define  Xdiag_TestCase_4 XDIAG_TESTCASE_ID_BASE+4
#define  Xdiag_TestCase_5 XDIAG_TESTCASE_ID_BASE+5
#define  Xdiag_TestCase_6 XDIAG_TESTCASE_ID_BASE+6
#define  Xdiag_TestCase_7 XDIAG_TESTCASE_ID_BASE+7
#define  Xdiag_TestCase_8 XDIAG_TESTCASE_ID_BASE+8
#define  Xdiag_TestCase_9 XDIAG_TESTCASE_ID_BASE+9
#define  Xdiag_TestCase_10 XDIAG_TESTCASE_ID_BASE+10
#define  Xdiag_TestCase_11 XDIAG_TESTCASE_ID_BASE+11
#define  Xdiag_TestCase_12 XDIAG_TESTCASE_ID_BASE+12
#define  Xdiag_TestCase_13 XDIAG_TESTCASE_ID_BASE+13
#define  Xdiag_TestCase_14 XDIAG_TESTCASE_ID_BASE+14
#define  Xdiag_TestCase_15 XDIAG_TESTCASE_ID_BASE+15
#define  Xdiag_TestCase_16 XDIAG_TESTCASE_ID_BASE+16
#define  Xdiag_TestCase_17 XDIAG_TESTCASE_ID_BASE+17
#define  Xdiag_TestCase_18 XDIAG_TESTCASE_ID_BASE+18
#define  Xdiag_TestCase_19 XDIAG_TESTCASE_ID_BASE+19
#define  Xdiag_TestCase_20 XDIAG_TESTCASE_ID_BASE+20
#define  Xdiag_TestCase_21 XDIAG_TESTCASE_ID_BASE+21
#define  Xdiag_TestCase_22 XDIAG_TESTCASE_ID_BASE+22
#define  Xdiag_TestCase_23 XDIAG_TESTCASE_ID_BASE+23
#define  Xdiag_TestCase_24 XDIAG_TESTCASE_ID_BASE+24
#define  Xdiag_TestCase_25 XDIAG_TESTCASE_ID_BASE+25
#define  Xdiag_TestCase_26 XDIAG_TESTCASE_ID_BASE+26
#define  Xdiag_TestCase_27 XDIAG_TESTCASE_ID_BASE+27
#define  Xdiag_TestCase_28 XDIAG_TESTCASE_ID_BASE+28
#define  Xdiag_TestCase_29 XDIAG_TESTCASE_ID_BASE+29
#define  Xdiag_TestCase_30 XDIAG_TESTCASE_ID_BASE+30
#define  Xdiag_TestCase_31 XDIAG_TESTCASE_ID_BASE+31
#define  Xdiag_TestCase_32 XDIAG_TESTCASE_ID_BASE+32
#define  Xdiag_TestCase_33 XDIAG_TESTCASE_ID_BASE+33
#define  Xdiag_TestCase_34 XDIAG_TESTCASE_ID_BASE+34
#define  Xdiag_TestCase_35 XDIAG_TESTCASE_ID_BASE+35
#define  Xdiag_TestCase_36 XDIAG_TESTCASE_ID_BASE+36
#define  Xdiag_TestCase_37 XDIAG_TESTCASE_ID_BASE+37
#define  Xdiag_TestCase_38 XDIAG_TESTCASE_ID_BASE+38
#define  Xdiag_TestCase_39 XDIAG_TESTCASE_ID_BASE+39
#define  Xdiag_TestCase_40 XDIAG_TESTCASE_ID_BASE+40
#define  Xdiag_TestCase_41 XDIAG_TESTCASE_ID_BASE+41
#define  Xdiag_TestCase_42 XDIAG_TESTCASE_ID_BASE+42
#define  Xdiag_TestCase_43 XDIAG_TESTCASE_ID_BASE+43
#define  Xdiag_TestCase_44 XDIAG_TESTCASE_ID_BASE+44
#define  Xdiag_TestCase_45 XDIAG_TESTCASE_ID_BASE+45
#define  Xdiag_TestCase_46 XDIAG_TESTCASE_ID_BASE+46
#define  Xdiag_TestCase_47 XDIAG_TESTCASE_ID_BASE+47


XSTATUS Testsuit_xdiag(unsigned long testcaseid);

XSTATUS Xdiag_Test_1();
XSTATUS Xdiag_Test_2();
XSTATUS Xdiag_Test_3();
XSTATUS Xdiag_Test_4();
XSTATUS Xdiag_Test_5();
XSTATUS Xdiag_Test_6();
XSTATUS Xdiag_Test_7();
XSTATUS Xdiag_Test_8();
XSTATUS Xdiag_Test_9();
XSTATUS Xdiag_Test_10();
XSTATUS Xdiag_Test_11();
XSTATUS Xdiag_Test_12();
XSTATUS Xdiag_Test_13();
XSTATUS Xdiag_Test_14();
XSTATUS Xdiag_Test_15();
XSTATUS Xdiag_Test_16();
XSTATUS Xdiag_Test_17();
XSTATUS Xdiag_Test_18();
XSTATUS Xdiag_Test_19();
XSTATUS Xdiag_Test_20();
XSTATUS Xdiag_Test_21();
XSTATUS Xdiag_Test_22();
XSTATUS Xdiag_Test_23();
XSTATUS Xdiag_Test_24();
XSTATUS Xdiag_Test_25();
XSTATUS Xdiag_Test_26();
XSTATUS Xdiag_Test_27();
XSTATUS Xdiag_Test_28();
XSTATUS Xdiag_Test_29();
XSTATUS Xdiag_Test_30();
XSTATUS Xdiag_Test_31();
XSTATUS Xdiag_Test_32();
XSTATUS Xdiag_Test_33();
XSTATUS Xdiag_Test_34();
XSTATUS Xdiag_Test_35();
XSTATUS Xdiag_Test_36();
XSTATUS Xdiag_Test_37();
XSTATUS Xdiag_Test_38();
XSTATUS Xdiag_Test_39();
XSTATUS Xdiag_Test_40();
XSTATUS Xdiag_Test_41();
XSTATUS Xdiag_Test_42();
XSTATUS Xdiag_Test_43();
XSTATUS Xdiag_Test_44();
XSTATUS Xdiag_Test_45();
XSTATUS Xdiag_Test_46();
XSTATUS Xdiag_Test_47();

XSTATUS Record_Failed();
XSTATUS Current_Recording();
XSTATUS BookForRecord();

#endif
#endif