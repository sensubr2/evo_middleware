#ifdef __cplusplus
extern "C" {
#endif
#include "type.h"  /* for apicontext.h */
#include "xtvtypes.h"
#include "apitype.h"    /* for apicontext.h */
#include "apicontext.h"
//#include "x37_ctlg.h"
#ifdef __cplusplus
}
#endif

#include "mspinc.h"
#include "msptypes.h"
#include "xcatalog_mock.h"
#include "stdafx.h"

using namespace bmock;

void SetBMockExpectations_XCatalog_TestCase1()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;

/* 1. To get src_prog_handle */
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDING;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 7. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_SCHEDULED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalog_TestCase2()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 1. To get transform_prog_handle */
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = 7; /* record complete */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 8. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_SCHEDULED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase3()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 1. To get transform_prog_handle */
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Event not IPPV, is event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
	FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase4()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 1. To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Event is IPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* . Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_SCHEDULED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* . Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase5()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 1. To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Is event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 9. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_SCHEDULED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase6()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Event is IPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase7()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0 ;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Is event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 9. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase_CAViewedIgnore()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 4;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 4; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase_PartialRecorded()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 0;
	unsigned long prog_id = 2;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0 ;

/* 1. To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &prog_handle, prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_PARTIAL_RECORDED; /* event partially recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Is event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 9. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get end guard time */
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XSETUP_GetEndRecordGuardTime((XDURATION *)&prop_value));

/* Event is partially recorded. So check if current time is past its (duration+end_guard_time) */
/* Get event start time, in seconds */
	xcat_prop = E_XCATALOG_PROP_START_TIME;
	prop_value = 1376924400; /* event start time in seconds */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get event duration, in millisecs */
	xcat_prop = E_XCATALOG_PROP_DURATION;
	prop_value = 1800000; /* event duration in milliseconds, 30mins = 1800000ms */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase8()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : is PDL download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 7. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_SCHEDULED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase9()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : is PDL download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : is PDL event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Is PDL event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

	#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 7. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase10()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : is PDL download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Event is IPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_SCHEDULED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase11()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : is PDL download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 9. Get Cat prop : Event is IPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_SCHEDULED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase12()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : is PDL download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Event is IPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase13()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : is PDL download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 9. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase_CAViewedIgnore_PDLASset()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : is PDL download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}


void SetBMockExpectations_XCatalog_TestCase14()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : is PDL download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event OPPV ? */
#if 0 
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 9. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalog_TestCase_QueueSession()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 4; //from PrepareCreateSessionParams_2
	unsigned long transform_prog_id = 5; //from PrepareCreateSessionParams_2
	unsigned short src_prog_handle = 40;
	unsigned short transform_prog_handle = E_XCATALOG_PROP_OPPV;	
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0 ;
	unsigned short prog_handle;	

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = 7; /* event recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Is event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 9. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	prog_handle = 20; //prog_handle for the first session
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}


void SetBMockExpectations_TestCase_DestroyActiveSession()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 20;
	int xcat_prop = 0;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. Set suspend reason to E_SUSPEND_REASON_CANCELLED_BY_USER */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_ABORTED_BY_USER;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_TestCase_DestroyQueuedSession()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 1;
	unsigned long prog_id = 2;
	int xcat_prop = 0;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* Update Transcode_booking status */
	xcat_prop = E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS;
	prop_value = E_XTRANSCODE_BOOKING_STATUS_ENDED;
	prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set suspend reason to E_SUSPEND_REASON_ABORTED_BY_USER */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_ABORTED_BY_USER;
	prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_COMPLETED;
	prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Update list positions in catalog, of the active session */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	prog_handle = 20; // prog-handle for the active session is set as 0
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_TestCase_DestroyQueuedSession_RemoveHistory()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 1;
	unsigned long prog_id = 2;
	int xcat_prop = 0;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* Update Transcode_booking status */
	xcat_prop = E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS;
	prop_value = E_XTRANSCODE_BOOKING_STATUS_ENDED;
	prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set suspend reason to E_SUSPEND_REASON_STOPPED_FOR_DELETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_STOPPED_FOR_DELETION;
	prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_COMPLETED;
	prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Update list positions in catalog, of the active session */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	prog_handle = 20; // prog-handle for the active session is set as 0
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_TestCase_HandleSessionStoppedNotification_UP()
{
	STATUS stat = 0;
	CONTEXT_ID context_id = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 0;
	unsigned long prog_id = 2;
	int xcat_prop = 0;
	unsigned long prop_value = 0;

	BMOCK_EXPECT_RETURN(stat, APIDestroyContext(context_id));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_COMPLETED;
	prog_handle = 20; //as set in expectations
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_TestCase_HandleSessionStoppedEvent_UP()
{
	STATUS stat = 0;
	CONTEXT_ID context_id = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	int xcat_prop = 0;
	unsigned long prop_value = 0;
	unsigned short prog_handle = 0;

/* 1 */
	BMOCK_EXPECT_RETURN(stat, APIDestroyContext(context_id));

/* 2  set transcode error reason */
	xcat_prop = E_XCATALOG_PROP_TRANSCODE_ERROR_REASON;
	prop_value = 0; /* TRANSCODE_ERR_OK*/
	prog_handle = 20; //as set in expectations
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set session state to completed in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 5; /* E_SESSION_STATE_COMPLETED */
	prog_handle = 20; //as set in expectations
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	
}
void SetBMockExpectations_TestCase_HandleSessionStoppedEvent_OnSmartCardRemoval()
{
	STATUS stat = 0;
	CONTEXT_ID context_id = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	int xcat_prop = 0;
	unsigned long prop_value = 0;
	unsigned short prog_handle = 0;

/* 1 */
	BMOCK_EXPECT_RETURN(stat, APIDestroyContext(context_id));

/* 2. Set session state to completed in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 1; /* E_SESSION_STATE_COMPLETED */
	prog_handle = 20; //as set in expectations
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Set session state to completed in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 2; /* E_SESSION_STATE_COMPLETED */
	prog_handle = 20; //as set in expectations
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
	

/* 2. Set session state to completed in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 1; /* E_SESSION_STATE_COMPLETED */
	prog_handle = 20; //as set in expectations
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}
void SetBMockExpectations_XCatalog_TestCase_DiskUnavailableError()
{
		int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


	/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : is PDL download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* get config_options, contains ca_viewed_ignore flag */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event OPPV ? */
	#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 9. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif


/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to QUEUED, as PLAYER_SessionStart returns PLUGIN_TRANSCD_ERROR_DISK_UNAVAILABLE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 18. In adding to deferred list, set resume order */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 1; 
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalog_TestCase_DiskUnavailableNotification()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned long src_prog_id = 3; //from PrepareCreateSessionParams
	unsigned long transform_prog_id = 2; //from PrepareCreateSessionParams
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_handle, src_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_handle, transform_prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : is PDL download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : is PDL event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 9. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 18. Stooping the session, destroy context*/
	BMOCK_EXPECT_RETURN(stat, APIDestroyContext(context_id));

/* 19. Got disk_unavailable start_error_notification from UP, set state to QUEUED */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* get program expected size in KB */
	xcat_prop = E_XCATALOG_PROP_PROGRAM_SIZE_KB;
	prop_value = 1024; //1024KB = 1MB
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalog_TestCase_Reboot()
{	
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 0;
	int xcat_prop = 0;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = OK;

/* For InitPSCCatalog() */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* CreateAndLoadSessions() starts */
	unsigned long num_cat_items = 1;
	unsigned long cat_item_index = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetNumItems(cat_handle, &num_cat_items));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetItem(cat_handle, &prog_handle, cat_item_index));

/* GetCatalogProp - E_XCATALOG_PROP_IS_DOWNLOAD_EVENT */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetCatalogProp - E_XCATALOG_PROP_BOOKING_TYPE */

	xcat_prop = E_XCATALOG_PROP_BOOKING_TYPE;
	prop_value = F_XBOOKING_TYPE_TRANSCODE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetCatalogProp - is transcode complete? */
	xcat_prop = 325;
	prop_value = E_XTRANSCODE_BOOKING_STATUS_TRANSCODING;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetCatalogProp - get src prog id*/
	xcat_prop = E_XCATALOG_PROP_SOURCE_PROG_ID;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetCatalogProp - get dest prog id*/
	xcat_prop = E_XCATALOG_PROP_PROGRAM_ID;
	prop_value = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get profile id */
	xcat_prop = E_XCATALOG_PROP_TRANSCODE_PROFILE_ID;
	prop_value = 3;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get prog_handle */
	unsigned long prog_id = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &prog_handle, prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get booking client id */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Transcode Init() */

	/* Get session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* E_XCATALOG_PROP_MSP_LIST_POSITION */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_UNKNOWN;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR */
	xcat_prop =  E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set state to QUEUED */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set resume order, make the current one have resume order 1 */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Update positions in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set is_to_be_started to TRUE */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set is_to_be_started to TRUE, again */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set suspend reason to unknown before starting */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON ;
	prop_value = E_SUSPEND_REASON_UNKNOWN;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
	
/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalog_TestCase_Reboot_2()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 0;
	int xcat_prop = 0;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = OK;

/* For InitPSCCatalog() */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* CreateAndLoadSessions() starts */
	unsigned long num_cat_items = 2;
	unsigned long cat_item_index = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetNumItems(cat_handle, &num_cat_items));

/* Item 1 : active */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetItem(cat_handle, &prog_handle, cat_item_index));

/* GetCatalogProp - E_XCATALOG_PROP_IS_DOWNLOAD_EVENT */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetCatalogProp - E_XCATALOG_PROP_BOOKING_TYPE */
	
	xcat_prop = E_XCATALOG_PROP_BOOKING_TYPE;
	prop_value = F_XBOOKING_TYPE_TRANSCODE; /*F_XBOOKING_TYPE_TRANSCODE = 0x2000*/
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetCatalogProp - is transcode complete? */
	xcat_prop = 325;
	prop_value = E_XTRANSCODE_BOOKING_STATUS_TRANSCODING;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetCatalogProp - get src prog id*/
	xcat_prop = E_XCATALOG_PROP_SOURCE_PROG_ID;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetCatalogProp - get dest prog id*/
	xcat_prop = E_XCATALOG_PROP_PROGRAM_ID;
	prop_value = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get profile id */
	xcat_prop = E_XCATALOG_PROP_TRANSCODE_PROFILE_ID;
	prop_value = 3;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get prog_handle */
	unsigned long prog_id = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &prog_handle, prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get booking client id */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Transcode Init() */

	/* Get session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* E_XCATALOG_PROP_MSP_LIST_POSITION */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_UNKNOWN;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR */
	xcat_prop =  E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set state to QUEUED */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set resume order, make the current one have resume order 1 */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Update positions in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set is_to_be_started to TRUE */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set is_to_be_started to TRUE, again */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set suspend reason to unknown before starting */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON ;
	prop_value = E_SUSPEND_REASON_UNKNOWN;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
	
/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


}

void SetBMockExpectations_XCatalog_TestCase_ConfirmDeleteCB_Test1()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 0;
	unsigned long prog_id = 2;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	prog_id = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &prog_handle, prog_id));

/* Get session type */
	/* is it a download event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* is it a transcode event? */
	xcat_prop = E_XCATALOG_PROP_BOOKING_TYPE;
	prop_value = F_XBOOKING_TYPE_TRANSCODE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get session state from catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_COMPLETED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));

	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_ConfirmDeleteCB_Test2a()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 0;
	unsigned long prog_id = 2;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;
	CONTEXT_ID context_id = 0;

/* 1. To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	prog_id = 2; //as set in PrepareCreateSessionParams()
	prog_handle = 20; //as set in expectations
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &prog_handle, prog_id));

/* Get session type */
	/* is it a download event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* is it a transcode event? */
	
	xcat_prop = E_XCATALOG_PROP_BOOKING_TYPE;
	prop_value = F_XBOOKING_TYPE_TRANSCODE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get session state from catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));

	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase2b()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 0;
	int xcat_prop = 0;
	unsigned long prop_value = 0;
	
	/* Set suspend reason to E_SUSPEND_REASON_STOPPED_FOR_DELETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_STOPPED_FOR_DELETION;
	prog_handle = 20; //as set in mock expectations
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_ConfirmDeleteCB_Test3a()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 0;
	unsigned long prog_id = 0;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;
	CONTEXT_ID context_id = 0;

/* 1. To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	
	prog_id = 5;
	prog_handle = E_XCATALOG_PROP_OPPV;//as set in expectations
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &prog_handle, prog_id));

/* Get session type */
	/* is it a download event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/* is it a transcode event? */
	xcat_prop = E_XCATALOG_PROP_BOOKING_TYPE;
	prop_value = F_XBOOKING_TYPE_TRANSCODE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get session state from catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, prog_handle, xcat_prop, &prop_value));

	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalog_TestCase3b()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short prog_handle = 1;
	int xcat_prop = 0;
	unsigned long prop_value = 0;

/* update transcode_booking_status */
	xcat_prop = E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS;
	prop_value = E_XTRANSCODE_BOOKING_STATUS_ENDED;
	prog_handle = E_XCATALOG_PROP_OPPV; //as set in expectations
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


/* Set suspend reason to E_SUSPEND_REASON_STOPPED_FOR_DELETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_STOPPED_FOR_DELETION;
	prog_handle = E_XCATALOG_PROP_OPPV; //as set in expectations
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set session state to E_SESSION_STATE_COMPLETED */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_COMPLETED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	prog_handle = 20; //prog_handle for the first session
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalogPropertyUpdate_RecordComplete()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event partially recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : Is event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 6. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* clear schedule reason */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_INVALID;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 7. Content is ready for record, set state to QUEUED */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. clear toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 10. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 12. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 13. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalogPropertyUpdate_RecordOutOfRB()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event partially recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : Is event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif 
/* 6. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* clear schedule reason */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_INVALID;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 7. Content is ready for record, set state to QUEUED */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. clear toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 10. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 12. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 13. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalogPropertyUpdate_RecordIPPVCAViewed()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* is event PDL? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 1. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event partially recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : Is event OPPV ? */
	#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 6. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* clear schedule reason */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_INVALID;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 7. Content is ready for record, set state to QUEUED */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. clear toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 10. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 12. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 13. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalogPropertyUpdate_RecordOPPVCAViewed()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* is event PDL? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 1. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event partially recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : Is event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 6. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* clear schedule reason */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_INVALID;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 7. Content is ready for record, set state to QUEUED */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. clear toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 10. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 12. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 13. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalogPropertyUpdate_PDLIPPVCAViewed()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* is event PDL? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 1. Get Cat prop : for a PDL event : is download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED; /* download complete */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Get Cat prop : is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : Event is IPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* clear schedule reason */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_INVALID;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 7. Content is ready for record, set state to QUEUED */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. clear toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 10. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 12. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 13. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalogPropertyUpdate_PDLOPPVCAViewed()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* is event PDL? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 1. Get Cat prop : for a PDL event : is download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED; /* download complete */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Get Cat prop : is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* is event OPPV? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 6. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* clear schedule reason */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_INVALID;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 7. Content is ready for record, set state to QUEUED */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. clear toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 10. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 12. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 13. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalogPropertyUpdate_DownloadComplete()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. Get Cat prop : for a PDL event : is download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED; /* download complete */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Get Cat prop : is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* is event OPPV? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 6. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* clear schedule reason */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_INVALID;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 7. Content is ready for record, set state to QUEUED */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. clear toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 10. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Set expectations for APICreateContext */
	FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 12. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 13. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_ACTIVE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalogPropertyUpdate_RecordFailed()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* safe-check: get is_failed value */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Removing the session, set transcode session's is_failed to TRUE */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set transcode_booking_status to completed */
	xcat_prop = E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS;
	prop_value = E_XTRANSCODE_BOOKING_STATUS_ENDED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	/*   set transcode error reason */
	xcat_prop = E_XCATALOG_PROP_TRANSCODE_ERROR_REASON;
	prop_value = TRANSCODE_ERR_SOURCE_FAILED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


/* set msp_session_state in catalog to completed */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_COMPLETED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


}

void SetBMockExpectations_XCatalogPropertyUpdate_RecordComplete_SourceInRB()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event partially recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


}

void SetBMockExpectations_XCatalogPropertyUpdate_RecordOutOfRB_IPPVNotCAViewed()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event partially recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : Event is IPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


}

void SetBMockExpectations_XCatalogPropertyUpdate_RecordOutOfRB_OPPVNotCAViewed()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event partially recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : Is event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 6. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalogPropertyUpdate_DownloadComplete_IPPVCANotViewed()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. Get Cat prop : for a PDL event : is download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED; /* download complete */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Get Cat prop : is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : Event is IPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalogPropertyUpdate_DownloadComplete_OPPVCANotViewed()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

/* 1. Get Cat prop : for a PDL event : is download complete? */
	xcat_prop = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	prop_value = E_XDOWNLOAD_BOOKING_STATUS_ENDED; /* download complete */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Get Cat prop : is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* is event OPPV? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 6. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalog_CardNotReady()
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 30;
	unsigned short transform_prog_handle = 20;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_DEFERRED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCaseReorderSessions_1()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 20; //from SetBMockExpectations_XCatalog_TestCase3()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = E_XCATALOG_PROP_OPPV; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 20; //from SetBMockExpectations_XCatalog_TestCase3()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = E_XCATALOG_PROP_OPPV; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* swapping sessions, set positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 2;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* after swapping queued session has to be started so mark it as to_be_started */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ;
	bool_prop_value = XTRUE;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_DEFERRED;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

// handle stopped notification for the actve session that was stopped for reordering
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APIDestroyContext(context_id));

/* now set the MSP session state to queued */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 2;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 1;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* About to start session, clear toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 2;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCaseReorderSessions_2()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

/* GetSessionsList to find initial posn of session to be reordered */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 20; //from SetBMockExpectations_XCatalog_TestCase3()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = E_XCATALOG_PROP_OPPV; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetSessionsList called for inside scheduler */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 20; //from SetBMockExpectations_XCatalog_TestCase3()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = E_XCATALOG_PROP_OPPV; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* swapping sessions, set positions */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 2;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* after swapping queued session has to be started so mark it as to_be_started */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ;
	bool_prop_value = XTRUE;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* deferring the active session */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_DEFERRED;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

// handle stopped notification for the actve session that was stopped for reordering
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APIDestroyContext(context_id));

/* now set the MSP session state to queued */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 2;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 1;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* starting the session, clear toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 2;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase_SetupQueuedSession(PROGRAM_DETAILS src_prog_details,
															   PROGRAM_DETAILS transform_prog_details,
															   ULONG list_posn,
															   int numOfSessions,
															   unsigned short *prog_handles)
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 0;
	unsigned short transform_prog_handle = 0;	
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0 ;
	unsigned short prog_handle;	

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_details.prog_handle, src_prog_details.prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* To get transform_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_details.prog_handle, transform_prog_details.prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	src_prog_handle = src_prog_details.prog_handle;
	transform_prog_handle = transform_prog_details.prog_handle; 

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = list_posn;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = 7; /* event recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Is event OPPV ? */
#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
/* 9. Get Cat prop : Event is OPPV, is it viewed? */
	xcat_prop = E_XCATALOG_PROP_CA_VIEWED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));


	#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	for(int i = 1; i <= numOfSessions; i++)
	{
		xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
		prop_value = i;
		prog_handle = *prog_handles; //prog_handle
		prog_handles++;
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
	}
}

void SetBMockExpectations_XCatalog_TestCaseReorderSessions_3()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

/* GetSessionsList to find initial posn of session to be reordered */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 20; //from SetBMockExpectations_XCatalog_TestCase3()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = E_XCATALOG_PROP_OPPV; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 70; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 90; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetSessionsList called for inside scheduler */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 20; //from SetBMockExpectations_XCatalog_TestCase3()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = E_XCATALOG_PROP_OPPV; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 70; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 90; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* swapping sessions, set positions */
/* 1st swap */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 3;
	transform_prog_handle = 90;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 4;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2nd swap */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 2;
	transform_prog_handle = 90;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 3;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalog_TestCaseReorderSessions_4()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

/* GetSessionsList to find initial posn of session to be reordered */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 20; //from SetBMockExpectations_XCatalog_TestCase3()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = E_XCATALOG_PROP_OPPV; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 70; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 90; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetSessionsList called for inside scheduler */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 20; //from SetBMockExpectations_XCatalog_TestCase3()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = E_XCATALOG_PROP_OPPV; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 70; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10; //from TestCase_ReorderSession_1()
	transform_prog_handle = 90; //from SetBMockExpectations_XCatalog_TestCase_QueueSession()
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* swapping sessions, set positions */
/* 1st swap */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 3;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 2;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2nd swap */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 4;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 3;
	transform_prog_handle = 90;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(PROGRAM_DETAILS src_prog_details,
															   PROGRAM_DETAILS transform_prog_details,
															   ULONG list_posn,
															   int numOfSessions,
															   unsigned short *prog_handles)
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 0;
	unsigned short transform_prog_handle = 0;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	unsigned short prog_handle = 0;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_details.prog_handle, src_prog_details.prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 1. To get transform_prog_handle */
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_details.prog_handle, transform_prog_details.prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	src_prog_handle = src_prog_details.prog_handle;
	transform_prog_handle = transform_prog_details.prog_handle;

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = list_posn;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = 7; /* record complete */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* set schdule reason to E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION */
	xcat_prop = E_XCATALOG_PROP_MSP_SCHEDULE_REASON;
	prop_value = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 8. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_SCHEDULED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Update list positions */
	for(int i = 1; i <= numOfSessions; i++)
	{
		xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
		prop_value = i;
		prog_handle = *prog_handles; //prog_handle
		prog_handles++;
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
	}
}
void SetBMockExpectations_XCatalog_TestCase_Transfer()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

/* GetSessionsList to find initial posn of session to be reordered */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase_ReorderSession_5()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

/* GetSessionsList to find initial posn of session to be reordered */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase_ReorderSession_6()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

/* GetSessionsList to find initial posn of session to be reordered */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetSessionsList called from scheduler */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase_ReorderSession_7()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

/* GetSessionsList to find initial posn of session to be reordered */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetSessionsList called from scheduler */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* swapping sessions, set positions */
/* 1st swap */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 2;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 1;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 2nd swap */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 3;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 2;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* after swapping queued session has to be started so mark it as to_be_started */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ;
	bool_prop_value = XTRUE;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* deferring the active session */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_DEFERRED;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

// handle stopped notification for the actve session that was stopped for reordering
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APIDestroyContext(context_id));

/* now set the MSP session state to queued */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 2;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 1;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* starting the session, clear toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 2;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase_ReorderSession_ScheduleToQueued()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

/* GetSessionsList to find initial posn of session to be reordered */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 50;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* GetSessionsList called from scheduler */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 50;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* swapping sessions, set positions */
/* 1st swap */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 2;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 3;
	transform_prog_handle = 50;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

#if 0
/* 2nd swap */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 3;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = 2;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* after swapping queued session has to be started so mark it as to_be_started */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ;
	bool_prop_value = XTRUE;
	transform_prog_handle = 50;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* deferring the active session */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = E_SUSPEND_REASON_DEFERRED;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

// handle stopped notification for the actve session that was stopped for reordering
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APIDestroyContext(context_id));

/* now set the MSP session state to queued */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 2;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER;
	prop_value = 1;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	transform_prog_handle = 50;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* starting the session, clear toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	transform_prog_handle = 50;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	transform_prog_handle = 50;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 15. Set expectations for APICreateContext */
	FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 2;
	transform_prog_handle = 50;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif
}

void SetBMockExpectations_TestCase_ReorderSession_ToNegativePosition()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

/* GetSessionsList to find initial posn of session to be reordered */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_TestCase_ReorderSession_PositionOutOfList()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

/* GetSessionsList to find initial posn of session to be reordered */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_XCatalog_TestCase_SetupActiveSession(PROGRAM_DETAILS src_prog_details,
														PROGRAM_DETAILS transform_prog_details,
														ULONG list_posn,
														int numOfSessions,
														unsigned short *prog_handles)
{
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	unsigned short src_prog_handle = 0;
	unsigned short transform_prog_handle = 0;
	int xcat_prop = 18;
	unsigned long prop_value = 0;
	XBOOL bool_prop_value = XFALSE;
	int i = 0;
	STATUS stat = 0;
	unsigned short prog_handle;

/* 1. To get src_prog_handle */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &src_prog_details.prog_handle, src_prog_details.prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 1. To get transform_prog_handle */
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_FindById(cat_handle, &transform_prog_details.prog_handle, transform_prog_details.prog_id));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	src_prog_handle = src_prog_details.prog_handle;
	transform_prog_handle = transform_prog_details.prog_handle;

/* 2. Get Cat prop : BOOKING_CLIENT_ID */
	xcat_prop = 18;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 3. Set Cat prop : set session type as TRANSCODE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_TYPE;
	prop_value = E_TRANSCODE_MEDIA_SESSION;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Set config options in catalog */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 4. Set Cat prop : set list position */
	xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
	prop_value = list_posn;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Check src_failed before starting transcode */
	xcat_prop = E_XCATALOG_PROP_IS_FAILED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 5. Get Cat prop : is event a PDL event? */
	xcat_prop = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 6. Get Cat prop : for a recording event : is recording complete? */
	xcat_prop = E_XCATALOG_PROP_EVENT_STATUS;
	prop_value = E_XEVENT_STAT_RECORDED; /* event recorded */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, src_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 7. Get Cat prop : recording is complete, is recording in review buffer? */
	xcat_prop = E_XCATALOG_PROP_REVIEW_BUFFER;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* Get Cat prop : check if ignore_ca_viewed is set */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS;
	prop_value = 0; /* ignore_ca_viewed prop is not set */
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 8. Get Cat prop : Recording is not in RB, is event IPPV ? */
	xcat_prop = E_XCATALOG_PROP_IPPV;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 9. Get Cat prop : Event not IPPV, is event OPPV ? */
	#if 0
	xcat_prop = E_XCATALOG_PROP_OPPV;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

#ifdef ENABLE_UCCS_SUPPORT
	xcat_prop = E_XCATALOG_PROP_IS_SIDELOADABLE;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropBool(cat_handle, src_prog_handle, xcat_prop, &bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
#endif

/* 10. Set Cat prop : set MSP session state */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = E_SESSION_STATE_QUEUED;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 11. Update list positions */
	for(int i = 1; i <= numOfSessions; i++)
	{
		xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
		prop_value = i;
		prog_handle = *prog_handles; //prog_handle
		prog_handles++;
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
	}

/* 12. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XTRUE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 13. About to start session, set toBeStarted */
	xcat_prop = E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED;
	bool_prop_value = XFALSE;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropBool(cat_handle, transform_prog_handle, xcat_prop, bool_prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* 14. Before starting session set suspend reason to unknown */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON;
	prop_value = 0; //E_SUSPEND_REASON_UNKNOWN
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

/* E_XCATALOG_PROP_EVENT_STATUS. Set expectations for APICreateContext */
		FEATURE_ID feature_id = FEATURE_ID_SYNC_AND_GO;
	CONTEXT_ID context_id = 0;
	BMOCK_EXPECT_RETURN(stat, APICreateContext(feature_id, 0, &context_id));

/* 16. Set expectations for APIUpdateContext */
	int context_type = 0x00000040;
	CONTEXT context ;
	BMOCK_EXPECT_RETURN(stat, APIUpdateContext(context_id, &context, context_type));

/* 17. Set session state to ACTIVE */
	xcat_prop = E_XCATALOG_PROP_MSP_SESSION_STATE;
	prop_value = 2;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, transform_prog_handle, xcat_prop, prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
}

void SetBMockExpectations_TestCase_ActiveOnTop()
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;

/* GetSessionsList to find initial posn of session to be reordered */
	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = E_XCATALOG_PROP_OPPV;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 20;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 70;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

	xcat_prop = E_XCATALOG_PROP_BOOKING_CLIENT_ID;
	prop_value = 10;
	transform_prog_handle = 90;
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_GetPropNumber(cat_handle, transform_prog_handle, xcat_prop, &prop_value));
	BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));

}

void SetBMockExpectations_XCatalog_BringActiveOnTop(int numOfSessions,
													unsigned short *prog_handles)
{
	int xcat_prop ;
	unsigned long prop_value = 0;
	unsigned short transform_prog_handle = 0;
	int xcatalog_handle = 2;
	XSTATUS xstatus = 0;
	void *cat_handle = &xcatalog_handle;
	XBOOL bool_prop_value = XFALSE;
	STATUS stat = 0;
	unsigned short prog_handle = 0;

/* 11. Update list positions */
	for(int i = 1; i <= numOfSessions; i++)
	{
		xcat_prop = E_XCATALOG_PROP_MSP_LIST_POSITION;
		prop_value = i;
		prog_handle = *prog_handles; //prog_handle
		prog_handles++;
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Lock(cat_handle));
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_SetPropNumber(cat_handle, prog_handle, xcat_prop, prop_value));
		BMOCK_EXPECT_RETURN(xstatus, XCATALOG_Unlock(cat_handle));
	}

}

unsigned short XCATALOG_Lock(void *cat_handle)
{
	MOCK(1, (IGN(cat_handle)));
	return 0;
}

unsigned short XCATALOG_FindById(void *cat_handle, unsigned short *prog_handle, unsigned long prog_id)
{
	MOCK(3, (IGN(cat_handle), OUT(prog_handle), IN(prog_id)));
	return 0;
}

XSTATUS XCATALOG_FindAllTranscodeBookings(
                                        _in_  XCATHANDLE     cat_handle,
                                         _in_  XPROGHANDLE src_prog_handle,
                                         _out_ int            *pNum_items_found,
                                         _out_ XPROGHANDLE    *pProg_handle  )
{
	MOCK(4, (IGN(cat_handle), IN(src_prog_handle), OUT(pNum_items_found), OUT(pProg_handle)));
	return 0;
}

unsigned short XCATALOG_GetPropNumber(void *cat_handle,
									  unsigned short prog_handle,
									  int property,
									  unsigned long *prop_value)
{
	MOCK(4, (IGN(cat_handle), IN(prog_handle), IN(property), OUT(prop_value)));
	return 0;
}

unsigned short XCATALOG_GetPropBool(void *cat_handle,
									unsigned short prog_handle,
									int property,
									XBOOL *prop_value)
{
	MOCK(4, (IGN(cat_handle), IN(prog_handle), IN(property), OUT(prop_value)));
	return 0;
}

unsigned short XCATALOG_Unlock(void *cat_handle)
{
	MOCK(1, (IGN(cat_handle)));
	return 0;
}

unsigned short XCATALOG_SetPropNumber(void *cat_handle,
									  unsigned short prog_handle,
									  int property,
									  unsigned long prop_value)
{
	MOCK(4, (IGN(cat_handle), IN(prog_handle), IN(property), IN(prop_value)));
	return 0;
}

unsigned short XCATALOG_SetPropBool(void *cat_handle,
									unsigned short prog_handle,
									int property,
									XBOOL prop_value)
{
	MOCK(4, (IGN(cat_handle), IN(prog_handle), IN(property), IN(prop_value)));
	return 0;
}

 unsigned short XCATALOG_GetNumItems (XCATHANDLE cat_handle,
                                      XULONG *num )
 {
	MOCK(2, (IGN(cat_handle), OUT(num)));
	return 0;
 }

 XSTATUS XCATALOG_GetItem(XCATHANDLE cat_handle, XPROGHANDLE* pProg_handle, XULONG index)
{
	MOCK(3, (IGN(cat_handle), OUT(pProg_handle), IN(index)));
	return 0;
}

 XSTATUS XSETUP_GetEndRecordGuardTime (XDURATION *pEnd_guard_time)
 {
	 MOCK(1, (OUT(pEnd_guard_time)));

	 return 0;
 }

 XSTATUS XCLIENT_GetPropNumber(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal)
{
	return 0;
}

 XSTATUS XCATALOG_ApproxedFreeDisk(XCATHANDLE cat_handle,
									XBOOL      addDeleted,
									XBOOL      removeBooked,
									XULONG     *pSize)
 {
	 MOCK(4, (IN(cat_handle), IN(addDeleted), IN(removeBooked), OUT(pSize) ));
	 return 0;
 }

