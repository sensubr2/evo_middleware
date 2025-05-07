/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _PCDB_TEST_COMMON_H_
#define _PCDB_TEST_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "Automated.h"
#include "CUnit.h"
#include "CUerror.h"
#include "ctlg_tr_iface.h"
#include "TestResource_test_support.h"

#include "x37_client.h"
#include "x37_common.h"   /* component ids to be used in error codes generation */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
#include "xtvser_common.h"
#include "xtvtypes.h"  /* general type information */

#include "xinit_int.h"
#include "xtv_stubs.h"
#include "xsetup_tr_iface.h"
#include "xutil_disk_tr_iface.h"

/* project include files */
#include "pcdbif.h"
#include "Pcdb.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define PCDB_TEST_NULL (0)

#define PCDB_TEST_TRY(func) CU_ASSERT_FATAL((func)==X_OK)

#define PCDB_CHECK(expression) CU_ASSERT_FATAL((expression)==XTRUE)


#define OK 1

typedef void* PARTITION_TAG;
typedef unsigned long* MEMORY_TAG;
/*#ifndef STATUS
	typedef unsigned long STATUS;
#endif*/
typedef unsigned char UBYTE;



//extern PCDB_SEARCH_SESSION Test_Session; 


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Common initialization function for CUnit Suite
  *
  *  @return 0 if succeeds, other value otherwise 
  */
PUBFUNC int Pcdb_SuiteInit(void);

/*===========================================================================*/
/**  @brief Common clean up function for CUnit Suite
  *
  *  @return 0 if succeeds, other value otherwise 
  */
PUBFUNC int Pcdb_SuiteCleanup(void);

/*===========================================================================*/
/**  @brief Test function, which initializes Pcdb component
  */
PUBFUNC void PcdbInitTest(void);
/*===========================================================================*/
/**  @brief Test function, which calls updatetimerfunction (ALARM_ABS *pAlarm);
  */
XSTATUS updatetimerfunctionTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
XSTATUS dbtimerfunctionTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
/* XTV Callback function used to notify changes in Catalogue */
PRVFUNC XSTATUS PCDB_CatalogNotificationsCBTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */

/* PCDB Schema Related Prototypes */
PRVFUNC XSTATUS PCDB_CreateCtlgSchemaTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
PRVFUNC XSTATUS PCDB_InsertIntoCtlgTableTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
/* Functions used to retrieve the results */
PRVFUNC int PCDB_GetEventInfoCBTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
/* XCATALOG Notifications Handling Functions */
PRVFUNC XSTATUS PCDB_HandleDeleteNotificationTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
PRVFUNC XSTATUS PCDB_RetrieveProgInfoTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
/* Internal Queue Related Functions */
PRVFUNC XSTATUS PCDB_AddNotifyInfoToQueueTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
PRVFUNC XSTATUS PCDB_GetFirstNotifyInfoFromQueueTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
PRVFUNC XUSHORT PCDB_GetNumElementsInQueueTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
/* Deleted Program ID Cache */
PRVFUNC XSTATUS PCDB_MarkEventForDeletionTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
PRVFUNC XSTATUS PCDB_UnmarkEventForDeletionTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
/* General Utility Functions */
PRVFUNC void PCDB_PopulateDatabseTest (void);
#ifdef DVBEW
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
void PCDB_MwEventRefToDvbEventRefTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
void PCDB_DvbEventRefToMwEventRefTest (void);
#endif
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
XSTATUS PCDB_ConvertSqliteToPcdbStatusTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
XSTATUS PCDB_ConvertXTVToPCDBStatusTest (void);
/*===========================================================================*/
/**  @brief Test function, which calls dbtimerfunction (ALARM_ABS *pAlarm);
  */
int PCDB_PrintAllRowsOfOneTableCBTest (void);
/* External Functions */
extern XULONG OSTimeGetMod (struct timespec* ts);


/*===========================================================================*/
/**  @brief Adds the common tests to CUnits suites
  *
  *  @param[in] bCheckErrors if set to XTRUE, then the error conditions can be 
				checked. The value should be set to XTRUE only in release mode 
				or  in non-assert mode, because error conditions can cause 
				assertions in the code
  */


SYSTEM_STATUS  APIRegisterCompXDebug ( char *pSegmentName, UBYTE *SegmentId, bool xcoreDBG,
                           uint32_t dummytag,void *dummyptr1,void *dummyptr2);

SYSTEM_STATUS  APIPseudoFree (void* freePtr);

STATUS APIPartitionRequest(PARTITION_TAG *p_tag, size_t  size, void *base_addr);
void *APIPseudoMalloc(size_t size);
STATUS APIPartitionRelease(PARTITION_TAG p_tag);
SYSTEM_STATUS APIMemoryLockInPartition(PARTITION_TAG p_tag, MEMORY_TAG tag_in, void **point);
SYSTEM_STATUS APIMemoryRequestInPartition(PARTITION_TAG p_tag,  MEMORY_TAG *m_tag, 
													UBYTE   discard,  size_t  size);
STATUS APIMemoryReleaseInPartition(PARTITION_TAG p_tag,  MEMORY_TAG m_tag);


#endif /*_PCDB_TEST_COMMON_H_*/

