/*****************************************************************************
 *	File name : mhsi_test_bb.h
 *	Purpose	  : This file contains declerations for MHSI Cunit task
 *				related functions.
 *
 *****************************************************************************/

#ifndef __INC_MHSI_TEST_BB__
#define __INC_MHSI_TEST_BB__

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <semaphore.h>
#include <time.h>

/* CMCF Inc */
#include "system_common.h"
#include "diag_log.h"

/* mhsi */
/* MHSI API Includes  */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"

#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* mock */
#include "mhc_mock_internal.h"
#include "mhc_mock_config.h"

/* mhsi test */
#include "mhsi_test_internal.h"


typedef enum MHSI_TEST_BB_ACQU_TYPE_TAG
{
    MHSI_TEST_BB_ACQU_TYPE_FULL,
    MHSI_TEST_BB_ACQU_TYPE_SERVICE,
}MHSI_TEST_BB_ACQU_TYPE;


int TEST_MHSI_BB_WaitForResponse(sem_t      *p_sem,
                                 int         timeout);


MHSI_CUNIT_STATUS TEST_MHSI_BB_Term(void);
MHSI_CUNIT_STATUS TEST_MHSI_BB_Init(void);
MHSI_CUNIT_STATUS TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE acqu_type,
                                                MHSI_API_SCHEDULE_INFO_LISTENER override_listener);
MHSI_CUNIT_STATUS TEST_MHSI_BB_StopAcquisition(void);
MHSI_CUNIT_STATUS TEST_MHSI_BB_ConfigureMocks(char *files_path,
                                              char *language);
MHSI_CUNIT_STATUS TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs(
                                    char *p_files_path,
                                    char *p_language1,
                                    char *p_language2);

void MHSI_Test_BB_RemoveSvcBinxmlSupport(uint32_t service_db_flag_bits,
                                         uint32_t service_group_db_flag_bits);
void MHSI_Test_BB_RestoreSvcBinxmlSupport(void);

void TEST_MHSI_BB_InitMemCheck(void);
int Test_MHSI_BB_CheckMemLeak(void);


int TEST_MHSI_BB_GetSystemString(SYSTEMSTRING_Handle sys_string,
                                 uint8_t            *bytes,
                                 uint32_t            max_len,
                                 uint32_t           *length);

#endif /*__INC_MHSI_TEST_BB__*/

