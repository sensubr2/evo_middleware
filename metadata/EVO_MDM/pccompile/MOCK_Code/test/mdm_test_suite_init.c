/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     :
*  File Name            : mdm_test_suite_init.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file has all suites init & Cleanup functions.
*
*******************************************************************************/
/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <nds/xstd.h>
#include <stdlib.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"


/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"

/* MDM External Includes */
#include "content_util.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_log.h"
#include "mdm_test_internal.h"
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "semaphore.h"


int suite1_init_func(void)
{
    /* Remove Index Files */
    /* system("rm -fr *.db"); */

    return 0;
}

int suite1_cleanup_func(void)
{
    return 0;
}

int suite2_init_func(void)
{
    return 0;
}

int suite2_cleanup_func(void)
{
    return 0;
}

int suite3_init_func(void)
{
    return 0;
}

int suite3_cleanup_func(void)
{
    return 0;
}

int suite4_init_func(void)
{
    return 0;
}

int suite4_cleanup_func(void)
{
    return 0;
}

int suite5_init_func(void)
{
    return 0;
}

int suite5_cleanup_func(void)
{
    return 0;
}

int suite6_init_func(void)
{
    return 0;
}

int suite6_cleanup_func(void)
{
    return 0;
}

int suite7_init_func(void)
{
    return 0;
}

int suite7_cleanup_func(void)
{
    return 0;
}

int suite8_init_func(void)
{
    return 0;
}

int suite8_cleanup_func(void)
{
    return 0;
}

int suite9_init_func(void)
{
#if 0
    /* Remove Index Files */
    if(remove("HDD/TNL.db"))
    {
        printf("Remove Failed for filename: TNL.db");
    }
#endif /* #if 0 */
    return 0;
}

int suite9_cleanup_func(void)
{
    return 0;
}

int suite10_init_func(void)
{
    return 0;
}

int suite10_cleanup_func(void)
{
    return 0;
}

int suite11_init_func(void)
{
    /* Remove Index Files */
//    if(remove("HDD/TNL.db"))
    {
//        printf("Remove Failed for filename: TNL.db");
    }
    return 0;
}

int suite11_cleanup_func(void)
{
    return 0;
}

int suite12_init_func(void)
{
    /* Remove Index Files */
//    if(remove("HDD/TNL.db"))
    {
//        printf("Remove Failed for filename: TNL.db");
    }
    return 0;

}

int suite12_cleanup_func(void)
{
    return 0;
}

int suite13_init_func(void)
{
    /* Remove Index Files */
    if(remove("HDD/TNL.db"))
    {
        printf("Remove Failed for filename: TNL.db");
    }
    return 0;
}

int suite13_cleanup_func(void)
{
    return 0;
}


int suite14_init_func(void)
{
    return 0;
}

int suite14_cleanup_func(void)
{
    return 0;
}


int suite15_init_func(void)
{
    return 0;
}

int suite15_cleanup_func(void)
{
    return 0;
}

int suite16_init_func(void)
{
    return 0;
}

int suite16_cleanup_func(void)
{
    return 0;
}

int suite17_init_func(void)
{
    return 0;
}

int suite17_cleanup_func(void)
{
    return 0;
}

int suite18_init_func(void)
{
    return 0;
}

int suite18_cleanup_func(void)
{
    return 0;
}

int suite19_init_func(void)
{
    return 0;
}

int suite19_cleanup_func(void)
{
    return 0;
}
int suite20_init_func(void)
{
    return 0;
}

int suite20_cleanup_func(void)
{
    return 0;
}
int suite21_init_func(void)
{
    return 0;
}

int suite21_cleanup_func(void)
{
    return 0;
}

int suite22_init_func(void)
{
    return 0;
}

int suite22_cleanup_func(void)
{
    return 0;
}

int suite23_init_func(void)
{
    return 0;
}

int suite23_cleanup_func(void)
{
    return 0;
}

int suite24_init_func(void)
{
    return 0;
}

int suite24_cleanup_func(void)
{
    return 0;
}

int suite25_init_func(void)
{
    return 0;
}

int suite25_cleanup_func(void)
{
    return 0;
}

int suite26_init_func(void)
{
    return 0;
}

int suite26_cleanup_func(void)
{
    return 0;
}

int suite27_init_func(void)
{
    return 0;
}

int suite27_cleanup_func(void)
{
    return 0;
}

int suite28_init_func(void)
{
    return 0;
}

int suite28_cleanup_func(void)
{
    return 0;
}

int suite29_init_func(void)
{
    return 0;
}

int suite29_cleanup_func(void)
{
    return 0;
}

int suite30_init_func(void)
{
    return 0;
}

int suite30_cleanup_func(void)
{
    return 0;
}

int suite31_init_func(void)
{
    return 0;
}

int suite31_cleanup_func(void)
{
    return 0;
}

int suite32_init_func(void)
{
    return 0;
}

int suite32_cleanup_func(void)
{
    return 0;
}

int suite33_init_func(void)
{
    return 0;
}

int suite33_cleanup_func(void)
{
    return 0;
}

int suite34_init_func(void)
{
    return 0;
}

int suite34_cleanup_func(void)
{
    return 0;
}

int suite35_init_func(void)
{
    return 0;
}

int suite35_cleanup_func(void)
{
    return 0;
}

int suite36_init_func(void)
{
    return 0;
}

int suite36_cleanup_func(void)
{
    return 0;
}

int suite37_init_func(void)
{
    return 0;
}

int suite37_cleanup_func(void)
{
    return 0;
}

int suite38_init_func(void)
{
    return 0;
}

int suite38_cleanup_func(void)
{
    return 0;
}

int suite39_init_func(void)
{
    return 0;
}

int suite39_cleanup_func(void)
{
    return 0;
}

int suite40_init_func(void)
{
    return 0;
}

int suite40_cleanup_func(void)
{
    return 0;
}

int suite41_init_func(void)
{
    return 0;
}

int suite41_cleanup_func(void)
{
    return 0;
}

int suite42_init_func(void)
{
    return 0;
}

int suite42_cleanup_func(void)
{
    return 0;
}

int suite43_init_func(void)
{
    return 0;
}

int suite43_cleanup_func(void)
{
    return 0;
}

int suite44_init_func(void)
{
    return 0;
}

int suite44_cleanup_func(void)
{
    return 0;
}

int suite45_init_func(void)
{
    return 0;
}

int suite45_cleanup_func(void)
{
    return 0;
}

int suite46_init_func(void)
{
    return 0;
}

int suite46_cleanup_func(void)
{
    return 0;
}

int suite47_init_func(void)
{
    return 0;
}

int suite47_cleanup_func(void)
{
    return 0;
}

int suite48_init_func(void)
{
    return 0;
}

int suite48_cleanup_func(void)
{
    return 0;
}

int suite49_init_func(void)
{
    return 0;
}

int suite49_cleanup_func(void)
{
    return 0;
}

int suite50_init_func(void)
{
    return 0;
}

int suite50_cleanup_func(void)
{
    return 0;
}

int suite51_init_func(void)
{
    return 0;
}

int suite51_cleanup_func(void)
{
    return 0;
}

int suite52_init_func(void)
{
    return 0;
}

int suite52_cleanup_func(void)
{
    return 0;
}

int suite53_init_func(void)
{
    return 0;
}

int suite53_cleanup_func(void)
{
    return 0;
}

int suite54_init_func(void)
{
    return 0;
}

int suite54_cleanup_func(void)
{
    return 0;
}

int suite55_init_func(void)
{
    return 0;
}

int suite55_cleanup_func(void)
{
    return 0;
}

int suite56_init_func(void)
{
    return 0;
}

int suite56_cleanup_func(void)
{
    return 0;
}

int suite57_init_func(void)
{
    return 0;
}

int suite57_cleanup_func(void)
{
    return 0;
}

int suite58_init_func(void)
{
    return 0;
}

int suite58_cleanup_func(void)
{
    return 0;
}

int suite59_init_func(void)
{
    return 0;
}

int suite59_cleanup_func(void)
{
    return 0;
}

int suite60_init_func(void)
{
    return 0;
}

int suite60_cleanup_func(void)
{
    return 0;
}

int suite61_init_func(void)
{
    return 0;
}

int suite61_cleanup_func(void)
{
    return 0;
}

int suite62_init_func(void)
{
    return 0;
}

int suite62_cleanup_func(void)
{
    return 0;
}

int suite63_init_func(void)
{
    return 0;
}

int suite63_cleanup_func(void)
{
    return 0;
}

