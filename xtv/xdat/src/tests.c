/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

\*****************************************************************************/

/**********************************************\
\INCLUDE FILES
\**********************************************/

/* system include files */
#include <string.h>
#include <stdlib.h>

/* project include files */
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xtv1_037.h"
#include "xporting.h"

#include "xdat.h"
#include "tests.h"
#include "log.h"
#include "general.h"

#ifdef XTVSER_CONFIG_XDAT_ON
#include "xinfo.h"
#include "ctlg.h"
#include "meta_xdt.h"
#include "xtvfsapi.h"
#include "xinit_int.h"
/*********************************************\
\DEFINITIONS
\**********************************************/

XDEBUG_DEFINE_FILE("tests.c",XDAT)
/**********************************************\
\CONSTANTS
\**********************************************/

/* This is not used since we define it in terms of clusters */
#define MAX_FILE_SIZE_DIFFERENCE (1024*1024)		 /* 1MB */

/**********************************************\
\VARIABLES
\**********************************************/

/**********************************************\
\ EXTERNAL  FUNCTIONS PROTOTYPES
\**********************************************/

void            XTVFS_perform_disk_surface_scan_2_precent(void);
void            XTVFS_perform_disk_surface_scan(void);
XTVFSSTATUS     XTVFS_GetParClusterSize(XULONG * pDataClusterSize, XULONG * pStreamClusterSize);

/**********************************************\
\FUNCTIONS PROTOTYPES
\**********************************************/

/**********************************************\
\FUNCTIONS BODIES
\**********************************************/

/*============================================================================*/
PUBFUNC XSTATUS XDAT_TESTS_Format(void)
{
    XDEBUG_DEFINE_FUNC(XDAT_TESTS_Format)
	XDEBUG_LOW_REPORT_0(0u, "Formatting...\n");

	XUTIL_DiskFormat();

	return XSTATUS_OK;
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_TEST_RunRegularTests(_out_ XDAT_STATUS * test_status, _out_ XULONG * private_data)
{
    XDEBUG_DEFINE_FUNC(XDAT_TEST_RunRegularTests)
	XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_REGULAR_TESTS, E_XDAT_LOG_LEVEL_TRACE, "Running normal XDAT tests");
	*private_data = 0;
	*test_status = XDAT_STATUS_PASS;
	XDAT_LOG_SetTestResult(E_XDAT_TEST_XDAT_REGULAR_TESTS, *test_status, *private_data);
	return XSTATUS_OK;
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_TEST_Loop(void)
{
    XDEBUG_DEFINE_FUNC(XDAT_TEST_Loop)
	int             i = 0;
	XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_LOOP, E_XDAT_LOG_LEVEL_TRACE, "All tests have finished. The Test Summary chart will be printed every minute");
	while (1) {
		i++;
		XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_LOOP, E_XDAT_LOG_LEVEL_TRACE, "Periodic summary #%d", i);

		XDAT_LOG_PrintResults();
		X_NDS_OS_Time_Delay(60 * X_NDS_OS_Time_Tick_Per_Sec());
	}
	/* Never returns */
	//  return XSTATUS_OK;
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_TEST_CheckMDIFiles(_out_ XDAT_STATUS * test_status, _out_ XULONG * private_data)
{
    XDEBUG_DEFINE_FUNC(XDAT_TEST_CheckMDIFiles)
/* General Variables */
	XCATHANDLE      catalog_handle;
	XCLIENT_ID      client_id;
	XSTATUS         stat = XSTATUS_OK;
	XPROGHANDLE     prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG          num = 0;
	XULONG          i;
	XULONG          dataClusterSize = 0;
	XULONG          streamClusterSize = 0;
	/* Per Event */
	XUCHAR          event_file_name[XFILE_NAME_MAX_LEN];
	XUCHAR          event_title[MW_MAX_EVENT_NAME + 1];
	XULONG          event_id;
	XULONG          event_stat;
	XBOOL           is_partial;
	XBOOL           is_review_buffer;

	META_XDAT_STATUS mdi_stat;
	META_XDAT_HANDLE mdi_handle;

	XULONG          event_duration = 0;
	XULONG          mdi_duration;
	XULONG          psc_file_size;
	XULONG          mdi_file_size;

/* MDI Problem variables */
	XUCHAR          num_psc_problem = 0;
	XUCHAR          num_mdi_relevant = 0;
	XUCHAR          num_mdi_primary_missing = 0;
	XUCHAR          num_mdi_secondary_missing = 0;
	XUCHAR          num_mdi_both_missing = 0;
	XUCHAR          num_mdi_no_files = 0;
	XUCHAR          num_wrong_duration = 0;
	XUCHAR          num_wrong_size = 0;
	XUCHAR          num_mdi_problem = 0;
	XUCHAR          num_mdi_convert_time_packet = 0;
	XUCHAR          num_mdi_packet_size = 0;
	XUCHAR          num_mdi_no_first_pmt = 0;
	XUCHAR          num_mdi_cant_get_pmt = 0;
	XUCHAR          num_mdi_no_pmt = 0;
	XUCHAR          num_mdi_broken_list = 0;
	XUCHAR          num_linked_list = 0;
	XUCHAR          num_assignment_offset = 0;
	XUCHAR          num_mdi_cant_read_assign_offset = 0;
	XUCHAR          num_mdi_wrong_assign_offset = 0;
	XUCHAR          num_mdi_invalid_index_entry = 0;
	XUCHAR          num_mdi_index = 0;
	XUCHAR          num_mdi_cant_read_pecm = 0;
	XUCHAR          num_mdi_missing_pecm = 0;
	XUCHAR          num_mdi_no_pecm = 0;

	XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_TRACE, "Analyzing the MDI files for all catalog events");

	stat = XCATALOG_Open(&catalog_handle, (XUCHAR *) "XDAT");
	if (stat != XSTATUS_OK) {
		XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_ERR, "Couldn't open catalog!");
		XDAT_LOG_SetTestResult(E_XDAT_TEST_XDAT_CHECKMDI, XDAT_STATUS_FAIL, stat);
		XDAT_LOG_SetTestText(E_XDAT_TEST_XDAT_CHECKMDI, "Couldn't open catalog!");
		return XSTATUS_ERROR;
	}

	stat = XINIT_GetClient(&client_id);
	if (stat != XSTATUS_OK) {
		XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_ERR, "Couldn't get ClientID!");
		XDAT_LOG_SetTestResult(E_XDAT_TEST_XDAT_CHECKMDI, XDAT_STATUS_FAIL, stat);
		XDAT_LOG_SetTestText(E_XDAT_TEST_XDAT_CHECKMDI, "Couldn't get ClientID!");
		return XSTATUS_ERROR;
	}

	stat = XCATALOG_SetClient(catalog_handle, client_id);
	if (stat != XSTATUS_OK) {
		XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_ERR, "Couldn't set ClientID!");
		XDAT_LOG_SetTestResult(E_XDAT_TEST_XDAT_CHECKMDI, XDAT_STATUS_FAIL, stat);
		XDAT_LOG_SetTestText(E_XDAT_TEST_XDAT_CHECKMDI, "Couldn't set ClientID!");
		return XSTATUS_ERROR;
	}

	stat = XCATALOG_GetNumItems(catalog_handle, &num);
	if (stat != X_OK) {
		XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_ERR, "Couldn't get number of events!");
		XDAT_LOG_SetTestResult(E_XDAT_TEST_XDAT_CHECKMDI, XDAT_STATUS_FAIL, stat);
		XDAT_LOG_SetTestText(E_XDAT_TEST_XDAT_CHECKMDI, "Couldn't get numItems!");
		return XSTATUS_ERROR;
	}

	XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_TRACE, "The Catalog has %d events", num);

/* Filesystem Cluster Size */
	XTVFS_GetParClusterSize(&dataClusterSize, &streamClusterSize);

	for (i = 0; i < num; i++) {
		prog_handle = XPROGHANDLE_ILLEGAL;
		event_duration = 0;
		event_id = 0;
		event_stat = 0;
		psc_file_size = 0;
		mdi_file_size = 0;
		mdi_duration = 0;
		memset(event_file_name, 0, sizeof (event_file_name));

		stat = XCATALOG_GetItem(catalog_handle, &prog_handle, i);
		if (stat != X_OK) {
			XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "Error retreiving program handle for event %d/%d (0x%X)!", i + 1, num, stat);
			num_psc_problem++;
			continue;
		}

		stat = XCATALOG_GetPropNumber(catalog_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & event_id);
		if (stat != X_OK) {
			XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "Error retreiving event ID for event %d/%d (0x%X)!", i + 1, num, stat);
			num_psc_problem++;
			continue;
		}

		stat = XCATALOG_GetPropNumber(catalog_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) & event_stat);
		if (stat != X_OK) {
			XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "Error retreiving status for event %d/%d (0x%X)!", i + 1, num, stat);
			num_psc_problem++;
			continue;
		}

		memset(event_title, 0, sizeof (event_title));
		stat = XCATALOG_GetPropString(catalog_handle, prog_handle, E_XCATALOG_PROP_EVENT_NAME, event_title);
		if (stat != X_OK) {
			XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "Error retreiving Title for event %d/%d (0x%X)!", i + 1, num, stat);
			num_psc_problem++;
			continue;
		}

		mdi_stat = META_XDAT_SUCCESS;
		switch (event_stat) {
		case E_XEVENT_STAT_RECORDED:
		case E_XEVENT_STAT_PARTIAL_RECORDED:
		case E_XEVENT_STAT_RECORDING:
		case E_XEVENT_STAT_PARTIAL_RECORDING:
			memset(event_file_name, 0, sizeof (event_file_name));
			stat = CATALOG_GetProgramFileName(catalog_handle, prog_handle, event_file_name);
			if (stat != X_OK) {
				XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "Error retreiving filename for event %d/%d (0x%X)!", i + 1, num, stat);
				num_psc_problem++;
				continue;
			}

			stat = CATALOG_GetProgramSizeInKB(catalog_handle, prog_handle, &psc_file_size);
			if (stat != X_OK) {
				XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "Error retreiving size for event %d/%d (0x%X)!", i + 1, num, stat);
				num_psc_problem++;
				continue;
			}

			stat = XCATALOG_GetPropNumber(catalog_handle, prog_handle, E_XCATALOG_PROP_DURATION_REAL, (XULONG *) & event_duration);
			if (stat != X_OK) {
				XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "Error retreiving duration for event %d/%d (0x%X)!", i + 1, num, stat);
				num_psc_problem++;
				continue;
			}
			/*Fall through */
		case E_XEVENT_STAT_FAILED_RECORDING:

			stat = XCATALOG_GetPropBool(catalog_handle, prog_handle, E_XCATALOG_PROP_REVIEW_BUFFER, &is_review_buffer);
			if (stat != X_OK) {
				XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "Error checking RB for event %d/%d (0x%X)!", i + 1, num, stat);
				continue;
			}

			if ((event_stat == E_XEVENT_STAT_PARTIAL_RECORDING) | (event_stat == E_XEVENT_STAT_PARTIAL_RECORDED) | (is_review_buffer == XTRUE)) {
				is_partial = XTRUE;
			} else {
				is_partial = XFALSE;
			}
			XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_TRACE, "%d/%d\t|%s| event_id: %d, stat %d in \"%s\" for %dms (%s) (~%d MB)", i + 1, num, event_title, event_id, event_stat, event_file_name, event_duration, is_partial ? "P" : "NP", psc_file_size / 1024);

			if (event_stat == E_XEVENT_STAT_FAILED_RECORDING) {
				XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_TRACE, "\tFailed Recording!");
				/* No point in continuing */
				continue;
			}

			/* Begin MDI Tests */
			num_mdi_relevant++;
			mdi_handle = INVALID_META_XDAT_HANDLE;

			/* MDI Test: Open Session. If this fails, we can't do anything */
			mdi_stat = MetaXdatOpenEventSession((char *) event_file_name, &mdi_handle);
			if (mdi_stat != META_XDAT_SUCCESS) {
				XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_ERR, "\tCan't open MDI session for %s (%d)!", event_file_name, mdi_stat);
				mdi_handle = INVALID_META_XDAT_HANDLE;
				num_mdi_problem++;
			}

			/* MDI Test: Check Files Existance */
			if (mdi_handle != INVALID_META_XDAT_HANDLE) {
				mdi_stat = MetaXdatMdiFilesExistenceCheck(mdi_handle);
				if (mdi_stat != META_XDAT_SUCCESS) {
					switch (mdi_stat) {
					case META_XDAT_PRIMARY_FILE_MISSING:
						num_mdi_primary_missing++;
						break;
					case META_XDAT_SECONDARY_FILE_MISSING:
						num_mdi_secondary_missing++;
						break;
					case META_XDAT_PRIMARY_AND_SECONDARY_FILES_MISSING:
						num_mdi_both_missing++;
						break;
					default:
						break;
					}
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tMissing MDI Files (%d)!", mdi_stat);
					num_mdi_no_files++;
				}
			}

			/* MDI Test: Check Duration */
			if (mdi_handle != INVALID_META_XDAT_HANDLE) {
				mdi_stat = MetaXdatGetLastTime(mdi_handle, &mdi_duration);
				if (mdi_stat != META_XDAT_SUCCESS) {
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tError getting MDI Duration (%d)!", mdi_stat);
					num_wrong_duration++;
				} else if ((event_duration != mdi_duration) && !is_partial) {
					/* Not a partial event, Duration Mismatch */
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tDuration mismatch! MDI: %d, PSC: %d", mdi_duration, event_duration);
					num_wrong_duration++;
				} else if ((event_duration != mdi_duration) && is_partial) {
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tDuration mismatch! MDI: %d, PSC: %d. Partial, so ignoring!", mdi_duration, event_duration);
				} else {
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_TRACE, "\tDuration (agreed): %d", event_duration);
				}
			}

			/* MDI Test: Check Stream File Size */
			if (mdi_handle != INVALID_META_XDAT_HANDLE) {
				mdi_stat = MetaXdatGetStreamFileSize(mdi_handle, &mdi_file_size);
				if (mdi_stat != META_XDAT_SUCCESS) {
					switch (mdi_stat) {
					case META_XDAT_CAN_NOT_CONVERT_TIME_TO_PACKET:
						num_mdi_convert_time_packet++;
						break;
					case META_XDAT_CAN_NOT_GET_PACKET_SIZE:
						num_mdi_packet_size++;
						break;
					default:
						num_wrong_size++;
						break;
					}
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tCouldn't retreive MDI Stream File Size (%d)!", mdi_stat);
				} else if (abs((int) (psc_file_size * 1024 - mdi_file_size)) > (3 * streamClusterSize)) {
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tSize Mismatch! MDI: %lu, PSC: %lu (%lu KB) (%lu > max of %lu)", mdi_file_size, psc_file_size * 1024, psc_file_size, mdi_file_size - (psc_file_size * 1024), 3 * streamClusterSize);
					num_wrong_size++;
				} else {
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_TRACE, "\tSize Match: MDI: %lu, PSC: %lu (%lu KB) (diff %dB)", mdi_file_size, psc_file_size * 1024, psc_file_size, mdi_file_size - (psc_file_size * 1024));
				}
			}

			/* MDI Test: Check for a PMT */
			if (mdi_handle != INVALID_META_XDAT_HANDLE) {
				mdi_stat = MetaXdatCheckFirstPmt(mdi_handle);
				if (mdi_stat != META_XDAT_SUCCESS) {
					switch (mdi_stat) {
					case META_XDAT_NO_PMT_AT_BEGIN_OF_EVENT:
						num_mdi_no_first_pmt++;
						break;
					case META_XDAT_CAN_NOT_GET_PMT_INFO:
						num_mdi_cant_get_pmt++;
						break;
					default:
						break;
					}
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tFirst PMT Problem (%d)!", mdi_stat);
					num_mdi_no_pmt++;
				}
			}

			/* MDI Test: Check the Linked List */
			if (mdi_handle != INVALID_META_XDAT_HANDLE) {
				mdi_stat = MetaXdatCheckLinkList(mdi_handle);
				if (mdi_stat != META_XDAT_SUCCESS) {
					switch (mdi_stat) {
					case META_XDAT_BROKEN_LINK_LIST:
						num_mdi_broken_list++;
						break;
					default:
						break;
					}
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tLink List Problem (%d)!", mdi_stat);
					num_linked_list++;
				}
			}

			/* MDI Test: Check that the Assignment Offsets are correct */
			if (mdi_handle != INVALID_META_XDAT_HANDLE) {
				mdi_stat = MetaXdatCheckAssignmentValueOffset(mdi_handle);
				if (mdi_stat != META_XDAT_SUCCESS) {
					switch (mdi_stat) {
					case META_XDAT_CAN_NOT_READ_MDI_DATA:
						num_mdi_cant_read_assign_offset++;
						break;
					case META_XDAT_WRONG_ASSIGNMENT_VALUE_OFFSET:
						num_mdi_wrong_assign_offset++;
						break;
					default:
						break;
					}
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tAssignment Value Offset problem (%d)!", mdi_stat);
					num_assignment_offset++;

				}
			}

			/* MDI Test: Check the Index Files */
			if (mdi_handle != INVALID_META_XDAT_HANDLE) {
				mdi_stat = MetaXdatCheckIndexEntries(mdi_handle);
				if (mdi_stat != META_XDAT_SUCCESS) {
					switch (mdi_stat) {
					case META_XDAT_INVALID_INDEX_ENTRY:
						num_mdi_invalid_index_entry++;
						break;
					default:
						break;
					}
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tIndex Entries Problem (%d)!", mdi_stat);
					num_mdi_index++;

				}
			}

			/* MDI Test: Check that PECMs exist for all KPs */
			if (mdi_handle != INVALID_META_XDAT_HANDLE) {
				mdi_stat = MetaXdatCheckPecmExistenceForAllKp(mdi_handle);
				if (mdi_stat != META_XDAT_SUCCESS) {
					switch (mdi_stat) {
					case META_XDAT_CAN_NOT_READ_MDI_DATA:
						num_mdi_cant_read_pecm++;
						break;
					case META_XDAT_FOUND_KP_WITH_NO_PECM:
						num_mdi_missing_pecm++;
						break;
					default:
						break;
					}
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tMissing PECMs (%d)!", mdi_stat);
					num_mdi_no_pecm++;

				}
			}

			/* MDI Test: Close the session */
			if (mdi_handle != INVALID_META_XDAT_HANDLE) {
				mdi_stat = MetaXdatCloseEventSession(mdi_handle);
				if (mdi_stat != META_XDAT_SUCCESS) {
					XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_ERR, "\tCan't close MDI session for %s (%d)!", event_file_name, mdi_stat);
					mdi_handle = INVALID_META_XDAT_HANDLE;
				}
			}
			break;

		case E_XEVENT_STAT_RECORD:
		case E_XEVENT_STAT_REMIND:
		case E_XEVENT_STAT_REMINDED:
		case E_XEVENT_STAT_REMINDER_SHOWN:
		case E_XEVENT_STAT_LIVE:
			XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_TRACE, "%d/%d\t|%s| event_id: %d, stat %d.", i + 1, num, event_title, event_id, event_stat);
			XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_TRACE, "\tNothing to do!");
			break;
		default:
			XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_TRACE, "%d/%d\t|%s| event_id: %d, stat %d.", i + 1, num, event_title, event_id, event_stat);
			XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, E_XDAT_TEST_XDAT_CHECKMDI, E_XDAT_LOG_LEVEL_WARN, "\tUnknown State!");
			break;
		}																						 /* switch */
	}																							 /* for (each event) */

	stat = XCATALOG_Close(catalog_handle);

	/* Global Result */
	*private_data = ((XULONG) num << 24) + ((XULONG) num_psc_problem << 16) + ((XULONG) num_mdi_relevant << 8) + ((XULONG) num_mdi_problem);
	*test_status = (num_mdi_problem + num_mdi_no_files + num_wrong_size + num_wrong_duration + num_mdi_no_first_pmt + num_linked_list + num_assignment_offset + num_mdi_index + num_mdi_no_pecm) ? XDAT_STATUS_WARN : XDAT_STATUS_PASS;
	XDAT_LOG_SetTestResult(E_XDAT_TEST_XDAT_CHECKMDI, *test_status, *private_data);
	XDAT_LOG_SetTestText(E_XDAT_TEST_XDAT_CHECKMDI, "Tot:%d RelMDI:%d (P:%d)", num, num_mdi_relevant, num_mdi_problem);

	/* Specific Results */
	XDAT_LOG_SetTestResult(E_XDAT_TEST_MDI_FILE_EXIST, num_mdi_no_files ? XDAT_STATUS_WARN : XDAT_STATUS_PASS, ((XULONG) num_mdi_primary_missing << 24) + ((XULONG) num_mdi_secondary_missing << 16) + ((XULONG) num_mdi_both_missing << 8) + (XULONG) num_mdi_no_files);

	XDAT_LOG_SetTestResult(E_XDAT_TEST_MDI_STREAM_FILE_SIZE, num_wrong_size ? XDAT_STATUS_WARN : XDAT_STATUS_PASS, ((XULONG) num_mdi_convert_time_packet << 16) + ((XULONG) num_mdi_packet_size << 8) + (XULONG) num_wrong_size);

	XDAT_LOG_SetTestResult(E_XDAT_TEST_MDI_EVENT_LAST_TIME, num_wrong_duration ? XDAT_STATUS_WARN : XDAT_STATUS_PASS, num_wrong_duration);

	XDAT_LOG_SetTestResult(E_XDAT_TEST_MDI_FIRST_PMT, num_mdi_no_pmt ? XDAT_STATUS_WARN : XDAT_STATUS_PASS, ((XULONG) num_mdi_no_first_pmt << 16) + ((XULONG) num_mdi_cant_get_pmt << 8) + (XULONG) num_mdi_no_pmt);

	XDAT_LOG_SetTestResult(E_XDAT_TEST_MDI_LINK_LIST, num_linked_list ? XDAT_STATUS_WARN : XDAT_STATUS_PASS, ((XULONG) num_mdi_broken_list << 8) + (XULONG) num_linked_list);

	XDAT_LOG_SetTestResult(E_XDAT_TEST_MDI_ASSIGNMENT_VALUE_OFFSET, num_assignment_offset ? XDAT_STATUS_WARN : XDAT_STATUS_PASS, ((XULONG) num_mdi_cant_read_assign_offset << 16) + ((XULONG) num_mdi_wrong_assign_offset << 8) + (XULONG) num_assignment_offset);

	XDAT_LOG_SetTestResult(E_XDAT_TEST_MDI_INDEX_ENTRIES, num_mdi_index ? XDAT_STATUS_WARN : XDAT_STATUS_PASS, ((XULONG) num_mdi_invalid_index_entry << 8) + (XULONG) num_mdi_index);

	XDAT_LOG_SetTestResult(E_XDAT_TEST_MDI_PECM_FOR_ALL_KP, num_mdi_no_pecm ? XDAT_STATUS_WARN : XDAT_STATUS_PASS, ((XULONG) num_mdi_cant_read_pecm << 16) + ((XULONG) num_mdi_missing_pecm << 8) + (XULONG) num_mdi_no_pecm);

	return (stat);

}

#endif											 /* XTVSER_CONFIG_XDAT_ON */
