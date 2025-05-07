#include "Xdebug_ng.h"
#include "PcdbTestCommon.h"
#include "pcdbxcatalogconfig.h"
#include "Pcdb.h"
#include "pcdbif.h"
#include "dbengine_api.h"
#include "gsa.h"
#include "gsa_plugin.h"
#include "pcdb_test.h"
#include "system_common.h"
#include "dbengine_api.h"
#include "pcdb_test.h"
#include "pcdb_gsaplugin_test.h"

XDEBUG_DEFINE_FILE("Pcdb_Gsa_test_db.c", PCDB);

PRVFUNC void PCDB_Gsa_Test_TestCase1(void);
PRVFUNC void PCDB_Gsa_Test_TestCase2(void);
PRVFUNC void PCDB_Gsa_Test_TestCase3(void);
PRVFUNC void PCDB_Gsa_Test_TestCase4(void);
PRVFUNC void PCDB_Gsa_Test_TestCase5(void);
PRVFUNC void PCDB_Gsa_Test_TestCase6(void);
PRVFUNC void PCDB_Gsa_Test_TestCase7(void);
PRVFUNC void PCDB_Gsa_Test_TestCase8(void);
PRVFUNC void PCDB_Gsa_Test_TestCase9(void);
PRVFUNC void PCDB_Gsa_Test_TestCase10(void);
PRVFUNC void PCDB_Gsa_Test_TestCase11(void);
PRVFUNC void PCDB_Gsa_Test_TestCase12(void);
PRVFUNC void PCDB_Gsa_Test_TestCase13(void);
PRVFUNC void PCDB_Gsa_Test_TestCase14(void);
PRVFUNC void PCDB_Gsa_Test_TestCase15(void);
PRVFUNC void PCDB_Gsa_Test_TestCase16(void);


CU_TestInfo GSA_Plugin_test_suite[] = {
    { " [0.1] PCDB_GSA_TEST Search Test Case: 1",   PCDB_Gsa_Test_TestCase1},
    { " [0.2] PCDB_GSA_TEST Search Test Case: 2",   PCDB_Gsa_Test_TestCase2},
    { " [0.3] PCDB_GSA_TEST Search Test Case: 3",   PCDB_Gsa_Test_TestCase3},
    { " [0.4] PCDB_GSA_TEST Search Test Case: 4",   PCDB_Gsa_Test_TestCase4},
    { " [0.5] PCDB_GSA_TEST Search Test Case: 5",   PCDB_Gsa_Test_TestCase5},
    { " [0.6] PCDB_GSA_TEST Search Test Case: 6",   PCDB_Gsa_Test_TestCase6},
    { " [0.7] PCDB_GSA_TEST Search Test Case: 7",   PCDB_Gsa_Test_TestCase7},
    { " [0.8] PCDB_GSA_TEST Search Test Case: 8",   PCDB_Gsa_Test_TestCase8},
    { " [0.9] PCDB_GSA_TEST Search Test Case: 9",   PCDB_Gsa_Test_TestCase9},
    { " [0.10] PCDB_GSA_TEST Search Test Case: 10", PCDB_Gsa_Test_TestCase10},
    { " [0.11] PCDB_GSA_TEST Search Test Case: 11", PCDB_Gsa_Test_TestCase11},
    { " [0.12] PCDB_GSA_TEST Autocomp Test Case: 12", PCDB_Gsa_Test_TestCase12},
    { " [0.13] PCDB_GSA_TEST Autocomp Test Case: 13", PCDB_Gsa_Test_TestCase13},
    { " [0.14] PCDB_GSA_TEST Autocomp Test Case: 14", PCDB_Gsa_Test_TestCase14},
    { " [0.15] PCDB_GSA_TEST Autocomp Test Case: 15", PCDB_Gsa_Test_TestCase15},
	{ " [0.16] PCDB_GSA_TEST Autocomp Test Case: 15", PCDB_Gsa_Test_TestCase16},
	CU_TEST_INFO_NULL
};

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase1(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase1")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 1");

    stat = PCDB_GSA_Test_start((XUSHORT)0);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[0].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[0].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 1");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase2(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase2")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 2");

    stat = PCDB_GSA_Test_start((XUSHORT)1);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[1].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[1].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 2");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase3(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase3")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 3");

    stat = PCDB_GSA_Test_start((XUSHORT)2);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[2].bsearchComplete);
    CU_ASSERT(XFALSE == pcdb_Gsa_Test[2].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 3");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase4(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase4")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 4");

    stat = PCDB_GSA_Test_start((XUSHORT)3);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[3].bsearchComplete);
    CU_ASSERT(XFALSE == pcdb_Gsa_Test[3].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 4");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase5(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase5")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 5");

    stat = PCDB_GSA_Test_start((XUSHORT)4);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[4].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[4].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 5");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase6(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase6")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 6");

    stat = PCDB_GSA_Test_start((XUSHORT)5);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[5].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[5].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 6");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase7(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase7")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 7");

    stat = PCDB_GSA_Test_start((XUSHORT)6);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[6].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[6].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 7");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase8(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase8")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 8");

    stat = PCDB_GSA_Test_start((XUSHORT)7);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[7].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[7].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 8");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase9(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase9")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 9");

    stat = PCDB_GSA_Test_start((XUSHORT)8);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[8].bsearchComplete);
    CU_ASSERT(XFALSE == pcdb_Gsa_Test[8].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 9");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase10(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase10")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 10");

    stat = PCDB_GSA_Test_start((XUSHORT)9);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[9].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[9].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 10");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase11(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase11")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 11");

    stat = PCDB_GSA_Test_start((XUSHORT)10);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[10].bsearchComplete);
    CU_ASSERT(XFALSE == pcdb_Gsa_Test[10].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 11");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase12(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase12")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 12");

    stat = PCDB_GSA_Test_start((XUSHORT)11);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[11].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[11].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 12");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase13(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase13")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 13");

    stat = PCDB_GSA_Test_start((XUSHORT)12);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[12].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[12].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 13");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase14(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase14")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 14");

    stat = PCDB_GSA_Test_start((XUSHORT)13);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[13].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[13].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 14");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase15(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase15")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 15");

    stat = PCDB_GSA_Test_start((XUSHORT)14);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[14].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[14].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 15");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_Gsa_Test_TestCase16(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_Gsa_Test_TestCase16")
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 16");

    stat = PCDB_GSA_Test_start((XUSHORT)15);
    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == pcdb_Gsa_Test[15].bsearchComplete);
    CU_ASSERT(pcdb_Gsa_Test[15].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 16");
}
