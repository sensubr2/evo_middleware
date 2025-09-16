/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: setup functions for XTV.

    CODE STANDARDS - for developer to do:
    1. Add implementation details above
    2. Fill in function headers
    3. Move public functions to beginning, statics to end
    4. Write comments for lines with "????"
    5. Translate comments to understandable English
    6. Write routine XSETUP_Shut


  ===========================================================================
  VSS file:    $Workfile: xsetup.c $    $Revision: 76 $
  VSS last change:    $Author: Isloutsk $    $Date: 8/12/04 11:38a $    $Modtime: 8/12/04 11:22a $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xdebug_ng.h"

/* project include files */
#include "xsetup_common.h"
#include "xtvfsapi.h"
/* #include "xdb.h" */
#include "xutil_disk.h"
#include "xutils.h"
#include "xt_t048.h"
#include "xinfo.h"
#include "ctlg.h"
#include "xsetup.h"
#include "xsetup_version.h"

#ifdef XTVSER_FEATURE_DECODER_CONFIG
#include "systemconfig.h"
#include "systemconfig_common.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XLANGUAGE_LEN   (3) /* single language data length */

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV

/* no default grace period for the DirecTV project*/
#define EXPIRATION_GRACE_PERIOD  (0)
#define DEFAULT_RB_LIMIT            (MILI_PER_MIN * 90)
#define START_RECORD_GUARD_TIME     (MILI_PER_MIN * 0)
#define END_RECORD_GUARD_TIME       (MILI_PER_MIN * 0)
#define AUTO_RECORD_GUARD_TIME      (MILI_PER_MIN * 0)
#define DEFAULT_AVG_BITRATE			(5 * BYTE_PER_MEGA)
#define DEFAULT_MAX_BITRATE			(5 * BYTE_PER_MEGA + 1)

#elif defined (XTVSER_CONFIG_PROJECT_SKY_PLUS) /* Sky+ project */

/* grace period default - 6 hours */
#if defined (XTVSER_CONFIG_PROJECT_SKYIT)
	#define EXPIRATION_GRACE_PERIOD  (0*MILI_PER_HOUR)
#else
#define EXPIRATION_GRACE_PERIOD  (6*MILI_PER_HOUR)
#endif /* defined (XTVSER_CONFIG_PROJECT_SKYIT) */

#define DEFAULT_RB_LIMIT            (MILI_PER_MIN * 30)
#define START_RECORD_GUARD_TIME     (MILI_PER_MIN * 2)
#define END_RECORD_GUARD_TIME       (MILI_PER_MIN * 2)
#define AUTO_RECORD_GUARD_TIME      (MILI_PER_MIN * 2)
#define DEFAULT_AVG_BITRATE			(11 * BYTE_PER_MEGA)
#define DEFAULT_MAX_BITRATE			(11 * BYTE_PER_MEGA + 1)

#elif defined (XTVSER_CONFIG_PROJECT_MOR) /* Sky+ project */

/* grace period default - 6 hours */
#define EXPIRATION_GRACE_PERIOD  (6*MILI_PER_HOUR)
#define DEFAULT_RB_LIMIT            (MILI_PER_MIN * 90)
#define START_RECORD_GUARD_TIME     (MILI_PER_MIN * 2)
#define END_RECORD_GUARD_TIME       (MILI_PER_MIN * 2)
#define AUTO_RECORD_GUARD_TIME      (MILI_PER_MIN * 2)
#define DEFAULT_AVG_BITRATE			(11 * BYTE_PER_MEGA)  /* we use BYTE_PER_MEGA as const of 1024*1024 regardless its units */
#define DEFAULT_MAX_BITRATE			(11 * BYTE_PER_MEGA + 1)
#define PDL_CONVERSION_DONE         (5)


#else
#error "undefined project settings"
#endif

#define XSETUP_DB_FILE_NAME "xsetup.dbf"

#define XSETUP_CHECK_PVR_STATUS	\
		if (Is_XSetupDB_Active != XTRUE){ \
		XDEBUG_HIGH_REPORT_1 (0u, "XSETPU - NOT_IN_PVR_MODE Is_XSetupDB_Active[%d]\n", Is_XSetupDB_Active); \
		return XSTATUS_PVR_NOT_ENABLED; }




#ifdef XSETUP_CONFIG_FILE_UPDATE


typedef struct _SETUPDB_init {
    XLANG           lang;
    XLED_MODE       led_mode;
    XDEL_MODE       del_mode;
    XLONG           TimeZone;
    XDURATION       TimeBeforeRecord;
    XDURATION       ReviewBufferLimit; //NEW_RB
    XDURATION       TimeBeforeTune;
    XDURATION       StartRecordGuardTime;
    XDURATION       EndRecordGuardTime;
    XDURATION       DiskTimeBeforeRecord;
    XLONG           DiskSizeLimit; /* disk size limit in seconds*/
    XDURATION       allowed_latency;
    XULONG          max_bitrate; /* average bitrate */
    XULONG          avg_bitrate; /* maximum bitrate */
    XUSHORT         Num_Tuners;
    XUSHORT         delay;
    XUCHAR			VersionID;
    XUCHAR          cleanup_attempts;
    XPROGRAM_ID		last_played_prog;
} SETUPDB_init ;

typedef struct _SETUPDB {
    SETUPDB_init data;
    XULONG       StrChecksum;
} SETUPDB;

#endif

typedef enum _XSETUP_FLAGS
{
	E_XSETUP_CLOSED_CAPTIONS=0,
	E_XSETUP_REDUNDANT_SUBTITLES,
	E_XSETUP_SINGLE_TUNER
} XSETUP_FLAGS;

typedef enum _indexes {			/* NEW DB */
    NDX_XSETUP = 0,
    NDX_LAST					/* Dummy - indicates last prop. */
} INDEXES ;

typedef enum _tables {
    TBL_XSETUP = 0,
    TBL_LAST					/* Dummy - indicates last prop. */
} TABLES;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

XDEBUG_DEFINE_VAR(XSET)
XDEBUG_DEFINE_FILE(__FILE__, XSET)
/* version string for WHAT.COM */
const char* XSET_VersionString = XTVSER_VERSION_STRING("XSETUP", XSETUP_VERSION);


#ifdef XSETUP_CONFIG_FILE_UPDATE

#ifdef XTVSER_CONFIG_PLATFORM_PC
static const XCHAR *Setupfname = (XCHAR *)"SETUP.DAT";
#else
static const XCHAR *Setupfname = (XCHAR *)"\\SETUP.DAT";
#endif

#endif

/*****************************************************************************\
  \Variables
\*****************************************************************************/

#ifdef XSETUP_CONFIG_FILE_UPDATE
static SETUPDB   Setupdata;
static SETUPDB   Setupdiskdata;
#endif

static XBOOL     Disk_EXISTS = XTRUE;


static XDB_PROP Props[] = {
	{E_XSETUP_PROP_ID,							XDB_PROP_ULONG | XDB_PROP_PRIMARY | XDB_PROP_SEQ,		1},
	{E_XSETUP_PROP_NULLMAP,						XDB_PROP_ULONG | XDB_PROP_NULLMAP | XDB_PROP_PRIMARY,	2},
	{E_XSETUP_PROP_LED_MODE,					XDB_PROP_SHORT | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_DEL_MODE,					XDB_PROP_SHORT | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_TIME_ZONE,					XDB_PROP_LONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_TIME_BEFORE_RECORD,			XDB_PROP_LONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_REVIEW_BUFFER_LIMIT,			XDB_PROP_LONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_TIME_BEFORE_TUNE,			XDB_PROP_LONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_START_RECORD_GUARD_TIME,		XDB_PROP_LONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_END_RECORD_GUARD_TIME,		XDB_PROP_LONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_DISK_TIME_BEFORE_RECORD,		XDB_PROP_LONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_DISK_SIZE_LIMIT,				XDB_PROP_LONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_ALLOWED_LATENCY,				XDB_PROP_LONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_MAX_BITRATE,					XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_AVG_BITRATE,					XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_NUM_TUNERS,					XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_VERSION_ID,					XDB_PROP_UCHAR | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_LAST_PLAYED_PROG,			XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_AUDIO_LANG_NAME,			XDB_PROP_UCHAR | XDB_PROP_PRIMARY,						XLANGUAGES_MAX_LEN},
	{E_XSETUP_PROP_AUDIO_LANG_LEN,			XDB_PROP_USHORT | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_SUBTITLE_LANG_NAME,			XDB_PROP_UCHAR | XDB_PROP_PRIMARY,						XLANGUAGES_MAX_LEN},
	{E_XSETUP_PROP_SUBTITLE_LANG_LEN,			XDB_PROP_USHORT | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_GRACE_PERIOD,				XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_FLAGS,						XDB_PROP_UCHAR | XDB_PROP_PRIMARY,						1},
    {E_XSETUP_PROP_CLEANUP_ATTEMPTS,            XDB_PROP_ULONG | XDB_PROP_PRIMARY,                      1},
	{E_XSETUP_PROP_EPG_CRASH_COUNTER,			XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_LAST_SUCCESSFUL_CLEANUP_TIME,		XDB_PROP_ULONG | XDB_PROP_PRIMARY,				1},
	{E_XSETUP_PROP_MAX_SR,	                	XDB_PROP_ULONG | XDB_PROP_PRIMARY,				        1},
	{E_XSETUP_PROP_CABLE_FRONTEND_MAX_SR,	    XDB_PROP_ULONG | XDB_PROP_PRIMARY,				        1},
	{E_XSETUP_PROP_SATELLITE_FRONTEND_MAX_SR,	XDB_PROP_ULONG | XDB_PROP_PRIMARY,				        1},
	{E_XSETUP_PROP_IP_FRONTEND_MAX_SR,	        XDB_PROP_ULONG | XDB_PROP_PRIMARY,				        1},
	{E_XSETUP_PROP_HTTP_FRONTEND_MAX_SR,	    XDB_PROP_ULONG | XDB_PROP_PRIMARY,				        1},
    {E_XSETUP_PROP_TERRESTRIAL_FRONTEND_MAX_SR,	XDB_PROP_ULONG | XDB_PROP_PRIMARY,				        1},	
    {E_XSETUP_PROP_ISDBT_FRONTEND_MAX_SR,	    XDB_PROP_ULONG | XDB_PROP_PRIMARY,				        1},
    {E_XSETUP_PROP_XMEMORY_FRONTEND_MAX_SR,	    XDB_PROP_ULONG | XDB_PROP_PRIMARY,				        1},
	{E_XSETUP_PROP_PDL_DURATION_CONVERSION, 	XDB_PROP_UCHAR | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_XFER_THRESHOLD,				XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1},
	{E_XSETUP_PROP_FEATURE_SET_BITS,			XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1}
};

static XDB_INDEX_INIT Index_init[] =
{
	{
	 NDX_XSETUP,    // index id
	 TBL_XSETUP,    // table id
	 NULL,           // sort string
	 NULL,           // filter string
	 INDEX_AUTO, 	 // flags
	 1  ,             // max_clients
	 NULL,
	 XDB_NO_LINK
	}
};


static XDB_TABLE_INIT Tbl_init[] =
{
   {
       TBL_XSETUP,        // XUSHORT      index;
      /* Alarm!!!Update Schema no on property addition or change */       
       6,                  // XULONG       schema;
       XSETUP_DB_FILE_NAME, // XCHAR[32]    filename;
       XELEMENTS(Props),   // XUCHAR       num_props;
       Props,              // TBL_PROP     *props;
		/*have to change for multi configuration*/
       1,                 // XSHORT       max_records;
       1,                 // XSHORT       max_cached;
	   0,
       5,                 // XUCHAR       max_listeners;
	   XTRUE,            // XBOOL		  is_use_backup;,
	   XDB_TYPE_FLAT
   }
};

static XDB_INIT Db_init =
{
	XDB_XSETUP,           // XUSHORT      id;
	0,                     // XULONG       version;
	Tbl_init,              // TBL_INIT     *db_inits;
	XELEMENTS(Tbl_init),   // XUSHORT      num_tables;
	Index_init,            // INDEX_INIT   *index_inits;
	XELEMENTS(Index_init), // XUSHORT      num_indexes;
	1, 						// XUSHORT      num_cursors;
	1, 						// XUSHORT      num_clients;
	NULL,                  // TRANS_INIT   trans_init;
	5000,                  // XLONG        max_lock_milli;
	3000                  // XLONG        flush_milli; !!!
};

/* DB client and cursor */
static XDB_CLIENT *XsetupDbClient = XNULL;
static XDB_CURSOR *XsetupDbCursor = XNULL;

/*defined for future possible multi-configuration*/
/*In multi config have to be created functions
of locking and unlocking of CfgID*/
static XULONG CfgID=1; //Currently only first record is filled inDB

/* stored fatal status of xsetup module */
static XSTATUS Xsetup_fatal_stat = X_ERROR;

static XBOOL Is_XSetupDB_Active = XFALSE;

static XULONG gMaxSr;
static XULONG gFrontEndMaxSr[XLAST_FRONTEND];
static XBOOL gs_live_tuner_reserved = XFALSE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS XSETUP_lock(void);

PRVFUNC XSTATUS XSETUP_unlock(void);

#ifdef XSETUP_CONFIG_FILE_UPDATE
PRVFUNC XTVFSSTATUS XSETUP_OpenSetupFile (xtvfsFile *pSetupfilemode);
PRVFUNC XULONG XSETUP_calcchecksum (_in_ XCHAR  *pBuffer, _in_ XUCHAR numbytes);
#endif


PRVFUNC XSTATUS XSETUP_manual_setup (void);

#ifdef XSETUP_CONFIG_FILE_UPDATE
PRVFUNC XSTATUS XSETUP_validateDiskData(void);

/*Igor: old style config file*/
PRVFUNC XSTATUS XSETUP_validateDiskData_Old(void);
#endif

PRVFUNC XSTATUS XSETUP_AppendRec (void);


#ifdef XSETUP_CONFIG_FILE_UPDATE
PRVFUNC XSTATUS XSETUP_WriteFile (void);
PRVFUNC XSTATUS XSETUP_WriteDB (void);
#endif

PRVFUNC XSTATUS XSETUP_SetPropNum(_in_ E_XSETUP_PROP prop_num,
								  _in_ const XULONG val);

PRVFUNC XSTATUS XSETUP_GetPropNum(_in_ E_XSETUP_PROP prop_num,
								  _out_ XULONG *pVal);

PRVFUNC XSTATUS XSETUP_SetPropData(_in_ E_XSETUP_PROP prop_num,
								   _in_ const XUCHAR *propVal,
								   _in_ const XULONG propLen);

PRVFUNC XSTATUS XSETUP_GetPropData(_in_ E_XSETUP_PROP prop_num,
								   _in_ XUCHAR *propVal,
								   _in_ XULONG *propLen);

#ifdef XSETUP_CONFIG_FILE_UPDATE
PRVFUNC XSTATUS XSETUP_validateSetupData (void);
#endif

PRVFUNC XSTATUS XSETUP_Print (void);

PRVFUNC XSTATUS XSETUP_SetFatalErrorInfo (XSTATUS fatal_stat);
PRVFUNC XSTATUS XSETUP_GetFatalError (void);
PRVFUNC XSTATUS XSETUP_Prepare (void);
PRVFUNC XSTATUS XSETUP_Enable (void);
PUBFUNC XSTATUS XSETUP_Run (void); 
PUBFUNC XSTATUS XSETUP_InitSetup(void);
PUBFUNC XSTATUS XSETUP_HasDisk (_out_ XBOOL *pHasDisk);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_Init (void)
{
	XDEBUG_DEFINE_FUNC(XSETUP_Init)

	XSTATUS	ret_stat;

	#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
		ret_stat = XDEBUG_REGISTER(XSET, XFALSE, NORMAL_DEBUG, XSET_VersionString, XDEBUG_UNIT_TEST_NONE);
	#else
	ret_stat = XDEBUG_REGISTER(XSET, XTRUE, NORMAL_DEBUG, XSET_VersionString, XDEBUG_UNIT_TEST_NONE);
	#endif
	if (ret_stat != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "XSETUP_Init: XDEBUG_REGISTER failed (status = %d)", ret_stat);
		ret_stat = XSTATUS_OK;
	}
	gMaxSr = DEFAULT_SR_VALUE;
	memset(gFrontEndMaxSr,DEFAULT_SR_VALUE,sizeof(gFrontEndMaxSr));

	XDEBUG_APIENTER_0(0u,"(void)");
	XDEBUG_HIGH_REPORT_1(0u, "XSETUP_Init finished stat=%d\n",(XLONG)ret_stat);
	return ret_stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSETUP_InitSetup(void) // goes to XSETUP
/*!<
  \Description: Initialize setups of the PSC.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

       XDEBUG_DEFINE_FUNC(XSETUP_InitSetup)
	XSTATUS stat = X_OK;
	XDEBUG_HIGH_REPORT_1(0u, "XSETUP_Init finished stat=%d\n",(XLONG)stat);
	 return stat;
}
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSETUP_Run(void) // goes to XSETUP
/*!<
  \Description: Initialize setups of the PSC.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(XSETUP_Run)

	XSTATUS stat = X_OK;
    XLED_MODE led_mode;
    XDURATION start_guard_time, end_guard_time;
    XDATA langs;    /* for updating language settings */
	XUCHAR langs_data[XLANGUAGES_MAX_LEN];  /* buffer for langs variable */
	XBOOL is_on = XFALSE; /* for updating close captions and redundant subtitle settings */

    stat = X_OK;

    /* set led mode to driver module */
    if (stat == X_OK) {
        stat = XSETUP_GetLedMode (&led_mode);
        if (stat == X_OK)
            stat = XSETUP_SetMWLedMode (led_mode);
    }
    /* set time defaults */
    if (stat == X_OK) {
        stat = XSETUP_SetAllowedLatency (MILI_PER_MIN * 2);
    }
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
    if (stat == X_OK) {
        stat = XSETUP_SetTimeBeforeRecord (MILI_PER_MIN * 5);
    }
#else
	if (stat == X_OK) {
        stat = XSETUP_SetTimeBeforeRecord (MILI_PER_MIN * 3);
    }
#endif /* XTVSER_CONFIG_PROJECT_DIRECTV*/

#ifdef XTVSER_CONFIG_PROJECT_SKYIT
	if (stat == X_OK) {
		stat = XSETUP_SetGracePeriod (MILI_PER_MIN * 0);
	}
#endif /* XTVSER_CONFIG_PROJECT_SKYIT */
#if 0
/*Commenting out this portion of code. This is not the proper way to set MAX_SR. It has to be done in client.h*/
#if defined XTVSER_FEATURE_ENABLE_TUNER_RESERVATION && defined MW_MAX_SR
	if (stat == X_OK)
	{
		stat = XSETUP_SetMaxSR(MW_MAX_SR);
	}

	if (stat == X_OK)
	{
		stat = XSETUP_SetMaxSRforFrontEnd( XSATELLITE_FRONTEND, MW_MAX_SR);
	}
	
#endif
#endif

    if (stat == X_OK) {
        stat = XSETUP_SetTimeBeforeReminder (MILI_PER_MIN);
    }
    if (stat == X_OK) {
        stat = XSETUP_SetDiskWarningTimeBeforeRecord(MILI_PER_MIN * 5);
    }
    if (stat == X_OK) {
        stat = XSETUP_SetDefaultAverageBitrate (11 * BYTE_PER_MEGA);
    }
    if (stat == X_OK) {
        stat = XSETUP_SetDefaultMaxBitrate (11 * BYTE_PER_MEGA);
    }
#ifdef XTVSER_CONFIG_PLATFORM_PC /*in PC*/
    if (stat == X_OK) { /*set disk size limit in seconds*/
        stat = XSETUP_SetDiskSizeLimit (1 * SEC_PER_MIN);
    }
    if (stat == X_OK) {
        stat = XSETUP_SetDefaultAverageBitrate (BYTE_PER_MEGA);
    }
    if (stat == X_OK) {
        stat = XSETUP_SetDefaultMaxBitrate (BYTE_PER_MEGA);
    }
    if (stat == X_OK) {
        stat = XSETUP_SetDiskWarningTimeBeforeRecord(MILI_PER_MIN * 0.1);
    }
#else /*in box*/
    if (stat == X_OK) { /*set disk size limit in seconds*/
        stat = XSETUP_SetDiskSizeLimit (XSETUP_MINIMUM_DISKSIZE_LIMIT);
    }
#endif
    /*needs to set language in trec, so we take lang and re-put it*/
    if (stat == X_OK) {
		/* update audio code */
		langs.data = langs_data;
		langs.length = XLANGUAGES_MAX_LEN;
        stat = XSETUP_GetFavoriteAudioLanguage (&langs);
	}
    if (stat == X_OK) {
        stat = XSETUP_SetFavoriteAudioLanguage (&langs);
	}
	/* reset buffer max length before re-using the buffer */
	langs.length = XLANGUAGES_MAX_LEN;
    if (stat == X_OK) {
        stat = XSETUP_GetFavoriteSubtitleLanguage (&langs);
	}
    if (stat == X_OK) {
        stat = XSETUP_SetFavoriteSubtitleLanguage (&langs);
	}
    if (stat == X_OK) {
        stat = XSETUP_GetClosedCaptions (&is_on);
	}
    if (stat == X_OK) {
        stat = XSETUP_SetClosedCaptions (is_on);
	}
    if (stat == X_OK) {
        stat = XSETUP_GetShowRedundantSubtitle (&is_on);
	}
    if (stat == X_OK) {
        stat = XSETUP_SetShowRedundantSubtitle (is_on);
	}
    /* need to set start and end record guard times in panel */
    if (stat == X_OK) {
        stat = XSETUP_GetStartRecordGuardTime (&start_guard_time);
        if (stat == X_OK) {
            stat = XSETUP_SetStartRecordGuardTime (start_guard_time);
        }
    }

    if (stat == X_OK) {
        stat = XSETUP_GetEndRecordGuardTime (&end_guard_time);
        if (stat == X_OK) {
            stat = XSETUP_SetEndRecordGuardTime (end_guard_time);
        }
    }

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, 
								   _in_ XSYSTEM_MODE_ACTION action, 
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb, 
								   _in_ XULONG tag)
{
	XDEBUG_DEFINE_FUNC(XSETUP_EnterMode)

	XSTATUS stat = X_OK;
	XFRONTEND_TYPE   	front_end_index;
	E_XSETUP_PROP		FE_prop[XLAST_FRONTEND] = XSETUP_PROP_FOR_FE_TYPE;
    
	switch (mode)
	{
		case SYSTEM_MODE_LIVE_ONLY:
			if (action == E_XMODE_ACTION_RUN )
			{
				if ( Is_XSetupDB_Active == XTRUE ) 
				{
					stat  = XSETUP_Term ();
					Is_XSetupDB_Active = XFALSE;
				}
			}
			break;	
		case SYSTEM_MODE_FULL_PVR:
			if (action == E_XMODE_ACTION_PREPARE ) 
			{
				stat = XSETUP_Prepare ();
				stat = XSETUP_Enable ();
				Is_XSetupDB_Active =  XTRUE;

				/*this is the special case for SR property,
				only if the global values are set by the ENGINE before 
					the box goes to PVR mode then only need those values to be set
					for persistant storage*/
					/*these values are set directly with XSETUP_SetPropNum 
				because validation was not required, validation will happen before 
				initiaizing to global variable*/
				if(gMaxSr != DEFAULT_SR_VALUE)
				{
					stat = XSETUP_GetFatalError();
					if(X_OK == stat)
					{
						stat=XSETUP_SetPropNum(E_XSETUP_PROP_MAX_SR,gMaxSr);
						XERR_GO(X_OK == stat);
					}
				}
				
				for(front_end_index = XCABLE_FRONTEND; front_end_index < XLAST_FRONTEND;front_end_index++)
				{
					if(gFrontEndMaxSr[front_end_index] != DEFAULT_SR_VALUE)
					{
						if(FE_prop[front_end_index ] != INVALID_SR_PROPERTY)
						{
							stat=XSETUP_SetPropNum(FE_prop[front_end_index ], 
												gFrontEndMaxSr[front_end_index]);
							XERR_GO(X_OK == stat);
						}
						/*if the new front end type is added in XINC and the corresponding
						XSETUP property is not added , it will assert*/
						else
						{
							XDEBUG_ASSERT_ZERO("Invalid FE type \n");
						}
					}
				}
							
			}
			else if (action == E_XMODE_ACTION_RUN) 
			{
				stat = XSETUP_Run ();
			}
			break;
		default:
			XDEBUG_HIGH_REPORT_1(0u,  "Unsupported mode=%d\n",mode);
			break;	
	}	
	
	XDEBUG_HIGH_REPORT_1(0u, "XSETUP_EnterMode finished stat=%d\n",(XLONG)stat);
	
	XDEBUG_EXIT_POINT;    
	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag)
{
    XDEBUG_DEFINE_FUNC(XSETUP_StopDeviceActivity)
	XSTATUS stat = X_OK;

	/* currently, do nothing. The closure is done in EnterMode function, 
	when moving from PVR mode to LIVE mode. */

	XDEBUG_HIGH_REPORT_1(0u, "XSETUP_StopDeviceActivity finished stat=%d\n",(XLONG)stat);
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS XSETUP_Prepare (void)
{
	XDEBUG_DEFINE_FUNC(XSETUP_Prepare)

	XSTATUS     ret_stat = X_OK;

	XSETUP_SetFatalErrorInfo (X_OK);

	/*Initializes XSETUP DB (create if not exists) */
	if (ret_stat == X_OK)         /* NEW DB */
		ret_stat = XDB_DBInit(&Db_init);

	if (ret_stat == X_OK) {
		ret_stat = XDB_ClientAdd (XDB_XSETUP, &XsetupDbClient, XTRUE);
	}
	if (ret_stat == X_OK) {
		ret_stat = XDB_CursorAdd ( XsetupDbClient, &XsetupDbCursor );
	}

    if (ret_stat == X_OK) {
        ret_stat = XDB_CursorSetTable ( XsetupDbCursor, TBL_XSETUP );
	}

    if (ret_stat == X_OK) {
        ret_stat = XDB_CursorSetIndex ( XsetupDbCursor, NDX_XSETUP);
	}

	return ret_stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS XSETUP_Enable (void)
{
	XDEBUG_DEFINE_FUNC(XSETUP_Enable)

	XUSHORT num=0;
	XBOOL 	alloc = XTRUE;

	XSTATUS     ret_stat = X_OK;
#ifdef XSETUP_CONFIG_FILE_UPDATE
	xtvfsFile setupfilemode = 0;
	XSTATUS     lock_stat = X_ERROR;
	XUCHAR versionID = 0;
	XBOOL bDefault=XTRUE;//default settings should be loaded to DB
	//Igor:for old style config file
    XTVFSSTATUS lvret;
#endif /* XSETUP_CONFIG_FILE_UPDATE */

	/*check if here is a new DB*/
	if (ret_stat == X_OK)
		ret_stat = XDB_IndexGetNumItems(XsetupDbCursor, &num);

#ifdef XSETUP_CONFIG_FILE_UPDATE
	if(ret_stat == X_OK)
	{
		lvret = XTVFS_Open ((char *)Setupfname, XFS_MODE_RDWR,0, &setupfilemode) ;
	}

    if (ret_stat == X_OK && lvret == XTVFS_SUCCEED)
	{
		ret_stat = XSETUP_validateDiskData_Old();
	}

	if (ret_stat == X_OK && (num>0) && lvret == XTVFS_SUCCEED)
	{
		ret_stat = XSETUP_GetXTVVersionID(&versionID);
	}

	if(lvret == XTVFS_SUCCEED)
	{
		lvret = XTVFS_Close (setupfilemode) ;
		setupfilemode = 0;
	}

	/*If new DB fill its record*/
	if ((ret_stat == X_OK) && ((num == 0) || (versionID > Setupdiskdata.data.VersionID)))
#else
	if ((ret_stat == X_OK) && (num == 0))
#endif
	{
		if((ret_stat == X_OK) && (num == 0))
		{
			/*create new empty record in DB*/
            ret_stat = XSETUP_AppendRec();
		}

#ifdef XSETUP_CONFIG_FILE_UPDATE
		if ((ret_stat == X_OK) && (Disk_EXISTS)) {
			/*if old style config file exists, read settings from the file*/
			lvret = XTVFS_Open ((char *)Setupfname, XFS_MODE_RDWR,0,
								&setupfilemode) ;

	        if (lvret != XTVFS_SUCCEED) {

				/*if config file not exists,
				create it for backward compatibility*/
				lvret = XTVFS_Open ((char *)Setupfname, XFS_MODE_CREATE |
					XFS_MODE_RDWR , 0, &setupfilemode) ;
			}
			else
			{
				bDefault = XFALSE;
			}

			if (lvret == XTVFS_SUCCEED) {
				lvret = XTVFS_Close (setupfilemode) ;
				setupfilemode = 0;
			}
		}

		if (bDefault)
		{
#endif
			/*if old style config file don`t exists,
			set default settings to new DB*/
			if(ret_stat == X_OK)
                ret_stat = XSETUP_manual_setup();

#ifdef XSETUP_CONFIG_FILE_UPDATE
		}
			/*otherwise try to read settings from the file*/
		else {
			if ((ret_stat == X_OK) && (Disk_EXISTS)) {
				if (lvret == XTVFS_SUCCEED)
				{
					/*read data from config file*/
					ret_stat = XSETUP_validateDiskData_Old ();

					/*if here is valid data, copy it to work structure and DB*/
					if (ret_stat == X_OK){
						memcpy (&Setupdata , &Setupdiskdata,
							((XUCHAR) (sizeof (SETUPDB))) );
						if (ret_stat == X_OK) {
                            lock_stat = XSETUP_lock();
							ret_stat = lock_stat;
						}
						if(ret_stat == X_OK)
						{
							/*write settings to the empty record*/
                            ret_stat = XSETUP_WriteDB();
						}
						if (lock_stat == X_OK) {
                            lock_stat = XSETUP_unlock();
							ret_stat = lock_stat;
						}
					}
					else
                        ret_stat = XSETUP_manual_setup();
				}
				else
				{
                    ret_stat = XSETUP_manual_setup();
				}
			}
			else
			{
                ret_stat = XSETUP_manual_setup();
			}
		}
#endif

	}

#ifdef XSETUP_CONFIG_FILE_UPDATE
	else{

		/*validate recorded data*/
		if (ret_stat == X_OK) {
            ret_stat = XSETUP_validateDiskData (); //???_old_???
		}
		/*if here is a valid data, copy it to work structure*/
		if (ret_stat == X_OK)
			memcpy (&Setupdata , &Setupdiskdata, ((XUCHAR) (sizeof (SETUPDB))) );
		if ((ret_stat == X_OK) && (Disk_EXISTS)) {
				/*if config file not exists,
				create it for backward compatibility*/
			lvret = XTVFS_Open ((char *)Setupfname, XFS_MODE_RDWR,0,
								&setupfilemode) ;

			if (lvret != XTVFS_SUCCEED) {

				lvret = XTVFS_Open ((char *)Setupfname, XFS_MODE_CREATE |
					XFS_MODE_RDWR , 0, &setupfilemode) ;
			}

			if (lvret == XTVFS_SUCCEED) {
				lvret = XTVFS_Close (setupfilemode) ;
				setupfilemode = 0;
			}


			if (ret_stat == X_OK) {
                lock_stat = XSETUP_lock();
				ret_stat = lock_stat;
			}
			if (ret_stat == X_OK)
			{
				/*Synchronizes DB data with cfg file data
				(write the same data to the DB and to the config file)*/
                XSETUP_WriteFile();
			}
			if (lock_stat == X_OK) {
                lock_stat = XSETUP_unlock();
				ret_stat = lock_stat;
			}
		}

	}
#endif

	if(ret_stat == X_OK){
		XBOOL internal_alloc = XTRUE;
		ret_stat = XDB_IsPropSet(XsetupDbCursor, E_XSETUP_PROP_EPG_CRASH_COUNTER, &internal_alloc);
		if(ret_stat == X_OK && internal_alloc == XFALSE){
			ret_stat = XSETUP_ResetEPG_CRASH_COUNTER();
		}
	}

	if(ret_stat == X_OK)
	{
		ret_stat = XDB_IsPropSet(XsetupDbCursor, E_XSETUP_PROP_LAST_SUCCESSFUL_CLEANUP_TIME, &alloc);
		if(ret_stat == X_OK && alloc == XFALSE){
			printf("E_XSETUP_PROP_LAST_SUCCESSFUL_CLEANUP_TIME:Prop Not set\n");
			ret_stat = XSETUP_SetPropNum(E_XSETUP_PROP_LAST_SUCCESSFUL_CLEANUP_TIME, (XULONG)0);
		}
	}
	
	/*prints debug info*/
	if (ret_stat == X_OK) {
    	XSETUP_Print();
	}

	if (ret_stat != X_OK) {
   		XSETUP_SetFatalErrorInfo (ret_stat);
	}

	return ret_stat;
}	
/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_Term (void)
{
	XDEBUG_DEFINE_FUNC(XSETUP_Term)

	XSTATUS lv_ret = X_OK ;

	XDEBUG_APIENTER_0(0u,"(void)");
	/*terminates database*/
	XDB_DBTerm(Db_init.id);


#ifdef XSETUP_CONFIG_FILE_UPDATE
	/* behave as if disk doesn't exist - so xsetup will not attempt writings */
	Disk_EXISTS = XFALSE;
#endif

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", lv_ret);
    return lv_ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetNumAvailableTuners (_in_ XULONG num_tuners)
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetNumAvailableTuners)
    XSTATUS ret_stat = X_OK;

	XDEBUG_EAPIENTER_1(0u,"(XULONG:%d)", num_tuners);
    
	XSETUP_CHECK_PVR_STATUS
		
#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }

    if (ret_stat == X_OK)
        ret_stat =  XSETUP_validateDiskData_Old();

    if (ret_stat == X_OK)
        Setupdata.data.Num_Tuners = num_tuners;

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile ();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_NUM_TUNERS, num_tuners);

    XDEBUG_HIGH_REPORT_1(0u, "Tuner number = %6d \n", num_tuners);

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetNumAvailableTuners (_out_ XULONG *pNum_tuners)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetNumAvailableTuners)
    XSTATUS ret_stat = X_OK;
	XULONG tuns;

	XSETUP_CHECK_PVR_STATUS
		
	XDEBUG_EAPIENTER_0(0u,"(void)");
	if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(E_XSETUP_PROP_NUM_TUNERS, &tuns);

	*pNum_tuners=tuns;

    XDEBUG_HIGH_REPORT_1(0u, "Tuners number= %d\n",*pNum_tuners);
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XULONG*:%d)", ret_stat, *pNum_tuners);
	return ret_stat;
}

/*===========================================================================*/
/* We really need this function??? */
PUBFUNC XSTATUS XSETUP_HasDisk (_out_ XBOOL *pHasDisk)
{
	XDEBUG_DEFINE_FUNC(XSETUP_HasDisk)
    XSTATUS ret_stat = X_OK;

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    /* Need to see how this function can be implemented.
       -If this function needs to be part of PSC at all.
       Might be: File system size,number of file systems, or somehow from OpenTV.
    */
    if (ret_stat == X_OK)
        *pHasDisk = Disk_EXISTS;

    XDEBUG_HIGH_REPORT_1(0u, "%d \n", *pHasDisk);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetTimeBeforeRecord (_in_ XDURATION duration )
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetTimeBeforeRecord)
    XSTATUS ret_stat = X_OK;

	XDEBUG_APIENTER_1(0u, "(XDURATION:%d)", duration);

#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif /* XSETUP_CONFIG_FILE_UPDATE */

	XSETUP_CHECK_PVR_STATUS

#ifdef XSETUP_CONFIG_FILE_UPDATE
    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.TimeBeforeRecord = duration;

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n",Setupdata.data.TimeBeforeRecord);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_TIME_BEFORE_RECORD, (XULONG)duration);

    /*FOR QC*/
    XDEBUG_HIGH_REPORT_2(0u, "Time before record was set:duration:%d,status:0x%x\n",
                duration, ret_stat);

    XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
	return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetTimeBeforeRecord (_out_ XDURATION *pDuration)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetTimeBeforeRecord)
    XSTATUS ret_stat = X_OK;

   	XDEBUG_APIENTER_0(0u, "(void)");
	if (ret_stat == X_OK) {
	XSETUP_CHECK_PVR_STATUS
		
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_TIME_BEFORE_RECORD, (XULONG*)pDuration);

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", *pDuration);
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDURATION*:%d)", ret_stat, *pDuration);
    return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetConflictResolutionTime (_out_ XDURATION *pDuration)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetConflictResolutionTime)
	XSTATUS ret_stat = X_OK;

  	XDEBUG_APIENTER_0(0u, "(void)");
	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}


#if defined XTVSER_CONFIG_PROJECT_SKY_PLUS || defined XTVSER_CONFIG_PROJECT_MOR
	*pDuration =  (1*MILI_PER_MIN);


#elif defined (XTVSER_CONFIG_PROJECT_DIRECTV)

	*pDuration =  (5*MILI_PER_MIN);

#else
#error "Project Not Defined"
#endif

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", *pDuration);
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDURATION*:%d)", ret_stat, *pDuration);
    return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetStartRecordGuardTime (_in_ XDURATION start_guard_time )
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetStartRecordGuardTime)
    XSTATUS ret_stat = X_OK;

	XDEBUG_EAPIENTER_1(0u, "(XDURATION:%d)", start_guard_time);
#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif

	XSETUP_CHECK_PVR_STATUS
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

#ifdef XSETUP_CONFIG_FILE_UPDATE

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.StartRecordGuardTime = start_guard_time;

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n",
                 Setupdata.data.StartRecordGuardTime);


    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile();


    /* unlock setup db */
    if (lock_stat == X_OK) {
        lock_stat = XSETUP_unlock();
    }

#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_START_RECORD_GUARD_TIME, (XULONG)start_guard_time);

    /*FOR QC*/
    XDEBUG_HIGH_REPORT_2(0u, "duration:%d,status:0x%x\n",
                 start_guard_time, ret_stat);
	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetStartRecordGuardTime (_out_ XDURATION *pStart_guard_time )
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetStartRecordGuardTime)
    XSTATUS ret_stat = X_OK;
	XULONG sgt;

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_START_RECORD_GUARD_TIME, &sgt);

	*pStart_guard_time=(XDURATION)sgt;

	if (*pStart_guard_time < 0)
        *pStart_guard_time = START_RECORD_GUARD_TIME;

	XDEBUG_HIGH_REPORT_1(0u, "%4d \n", *pStart_guard_time);
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDURATION*:%d)", ret_stat, *pStart_guard_time);	
    return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetEndRecordGuardTime (_in_ XDURATION end_guard_time)
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetEndRecordGuardTime)
	XSTATUS ret_stat = X_OK;
#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif

	XDEBUG_EAPIENTER_1(0u, "(XDURATION:%d)", end_guard_time);

	XSETUP_CHECK_PVR_STATUS
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

#ifdef XSETUP_CONFIG_FILE_UPDATE

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.EndRecordGuardTime = end_guard_time;

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n",
                 Setupdata.data.EndRecordGuardTime);


    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();

#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_END_RECORD_GUARD_TIME, (XULONG)end_guard_time);

	/* FOR QC */
    XDEBUG_HIGH_REPORT_2(0u, "duration:%d,status:0x%x\n", end_guard_time, ret_stat);
	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);	
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetEndRecordGuardTime (_out_ XDURATION *pEnd_guard_time)
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetEndRecordGuardTime)
    XSTATUS ret_stat = X_OK;
	XULONG egt;

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_END_RECORD_GUARD_TIME, &egt);

	*pEnd_guard_time=(XDURATION)egt;

    if ((ret_stat==X_OK)&&(*pEnd_guard_time < 0))
        *pEnd_guard_time = END_RECORD_GUARD_TIME;

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", *pEnd_guard_time);
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDURATION*:%d)", ret_stat, *pEnd_guard_time);	
    return ret_stat ;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetStartAutoRecordGuardTime (_out_ XBOOL *pStart_auto_guard_time )
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetStartAutoRecordGuardTime)

    XSTATUS ret_stat = X_OK;

	XDURATION start_guard_time;
	XSTATUS lock_stat = X_ERROR;

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_START_RECORD_GUARD_TIME, (XULONG*)(&start_guard_time));

    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();

	if ((lock_stat != X_OK) && (ret_stat == X_OK))
		ret_stat = lock_stat;

    if (ret_stat == X_OK) {
		if (start_guard_time < 0 ) {
			*pStart_auto_guard_time = XTRUE;
		}
    }

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n",  *pStart_auto_guard_time);

    return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetEndAutoRecordGuardTime (_out_ XBOOL *pEnd_auto_guard_time )
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetEndAutoRecordGuardTime)

    XSTATUS ret_stat = X_OK;

	XDURATION end_guard_time;
	XSTATUS lock_stat = X_ERROR;

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_END_RECORD_GUARD_TIME, (XULONG*)(&end_guard_time));

    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();

	if ((lock_stat != X_OK) && (ret_stat == X_OK))
		ret_stat = lock_stat;

    if (ret_stat == X_OK) {
		if (end_guard_time < 0) {
			*pEnd_auto_guard_time = XTRUE;
		}
    }

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", *pEnd_auto_guard_time);

    return ret_stat ;
}



/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDiskSizeLimit (_in_ XDURATION duration)
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetDiskSizeLimit)
    XSTATUS ret_stat = X_OK;
#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif

	XDEBUG_EAPIENTER_1(0u, "(XDURATION:%d)", duration);

	XSETUP_CHECK_PVR_STATUS
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

#ifdef XSETUP_CONFIG_FILE_UPDATE

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }

    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.DiskSizeLimit = duration;

    XDEBUG_HIGH_REPORT_1(0u, "%4d\n",
                 Setupdata.data.DiskSizeLimit);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_DISK_SIZE_LIMIT, (XULONG)duration);


    XDEBUG_HIGH_REPORT_2(0u, "duration:%d,status:0x%x\n", duration, ret_stat);
	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDiskSizeLimit (_out_ XDURATION *pDuration)
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetDiskSizeLimit)
    XSTATUS ret_stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "(void)");

XSETUP_CHECK_PVR_STATUS
	if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_DISK_SIZE_LIMIT, (XULONG*)pDuration);

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", *pDuration);
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDURATION*:%d)", ret_stat, *pDuration);
    return ret_stat ;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetAllowedLatency (_in_ XDURATION duration )
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetAllowedLatency)
	XSTATUS ret_stat = X_OK;
#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif

	XDEBUG_EAPIENTER_1(0u, "(XDURATION:%d)", duration);

	XSETUP_CHECK_PVR_STATUS
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

#ifdef XSETUP_CONFIG_FILE_UPDATE

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();

    if (ret_stat == X_OK)
        Setupdata.data.allowed_latency = duration;

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", Setupdata.data.allowed_latency);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_ALLOWED_LATENCY, (XULONG)duration);

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", duration);
	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetAllowedLatency (_out_ XDURATION *pDuration)
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetAllowedLatency)
    XSTATUS ret_stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "(void)");

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_ALLOWED_LATENCY, (XULONG*)pDuration);

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", *pDuration);
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDURATION*:%d)", ret_stat, *pDuration);
    return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetMinimumRecordingSizeLimit (_out_ XDURATION *pDuration)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetMinimumRecordingSizeLimit)

	XSTATUS stat = X_OK;

	XSETUP_CHECK_PVR_STATUS
		
    if (stat == X_OK) {
		stat = XSETUP_GetFatalError();
	}

    /* SARA: Currently make it a constant. */
    *pDuration = XSETUP_MINIMUM_RECORDING_LIMIT;

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", *pDuration);

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDiskSizeLimitInKB (_out_ XULONG *pSize)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetDiskSizeLimitInKB)

	XSTATUS   ret_stat = X_OK;
    XULONG    max_bitrate, average_bitrate;
    XDURATION duration;
	XSTATUS lock_stat = X_ERROR;

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_GetDiskSizeLimit (&duration);
    if (ret_stat == X_OK)
        XSETUP_GetDefaultMaxBitrate (&max_bitrate);
    if (ret_stat == X_OK)
        ret_stat = XSETUP_GetDefaultAverageBitrate (&average_bitrate);
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
	if ((lock_stat != X_OK) && (ret_stat == X_OK))
		ret_stat = lock_stat;
    if (ret_stat == X_OK)
        ret_stat = XUTIL_DISK_ComputeApproxSizeByBitrate(duration, max_bitrate, average_bitrate, pSize);

    return ret_stat;
}


/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_GetMinimumRecordingDiskSize (_out_ XULONG *pSize)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetMinimumRecordingDiskSize)

	XULONG    max_bitrate, average_bitrate;
    XDURATION duration;
    XSTATUS   ret_stat = X_OK;

	XSTATUS lock_stat = X_ERROR;

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }

    if (ret_stat == X_OK)
        ret_stat = XSETUP_GetMinimumRecordingSizeLimit (&duration);
    if (ret_stat == X_OK)
        ret_stat = XSETUP_GetDefaultMaxBitrate (&max_bitrate);
    if (ret_stat == X_OK)
        ret_stat = XSETUP_GetDefaultAverageBitrate(&average_bitrate);
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
	if ((lock_stat != X_OK) && (ret_stat == X_OK))
		ret_stat = lock_stat;
    if (ret_stat == X_OK)
        ret_stat = XUTIL_DISK_ComputeApproxSizeByBitrate(duration, max_bitrate,
			average_bitrate, pSize);
    return ret_stat;
}
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_GetMinimumRecordingDiskSizesCSERPartition (_out_ XULONG *pSize)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetMinimumRecordingDiskSize)

	XULONG    max_bitrate, average_bitrate;
    XDURATION duration = XSETUP_MINIMUM_CSER_RECORDING_LIMIT;
    XSTATUS   ret_stat = X_OK;

	XSTATUS lock_stat = X_ERROR;

	XSETUP_CHECK_PVR_STATUS

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }

    if (ret_stat == X_OK)
        ret_stat = XSETUP_GetDefaultMaxBitrate (&max_bitrate);
    if (ret_stat == X_OK)
        ret_stat = XSETUP_GetDefaultAverageBitrate(&average_bitrate);
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
	if ((lock_stat != X_OK) && (ret_stat == X_OK))
		ret_stat = lock_stat;
    if (ret_stat == X_OK)
        ret_stat = XUTIL_DISK_ComputeApproxSizeByBitrate(duration, max_bitrate,
			average_bitrate, pSize);
    return ret_stat;
}

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDefaultAverageBitrate (_in_ XULONG bitrate)
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetDefaultAverageBitrate)
    XSTATUS ret_stat = X_OK;
#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif

	XDEBUG_EAPIENTER_1(0u, "(XULONG:%d)", bitrate);

	XSETUP_CHECK_PVR_STATUS

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

#ifdef XSETUP_CONFIG_FILE_UPDATE

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.avg_bitrate = (XULONG) bitrate;

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", Setupdata.data.avg_bitrate);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile ();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_AVG_BITRATE, bitrate);

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", bitrate);
	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDefaultAverageBitrate (_out_ XULONG *pBitrate)
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetDefaultAverageBitrate)
    XSTATUS ret_stat = X_OK;

	XSETUP_CHECK_PVR_STATUS
		
    *pBitrate = 0;

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_AVG_BITRATE, pBitrate);

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", *pBitrate);
    return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDefaultMaxBitrate (_in_ XULONG bitrate )
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetDefaultMaxBitrate)

    XSTATUS ret_stat = X_OK;
	
	XSETUP_CHECK_PVR_STATUS

#ifdef XSETUP_CONFIG_FILE_UPDATE

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.max_bitrate = (XULONG) bitrate;

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n",
                 Setupdata.data.max_bitrate);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile ();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_MAX_BITRATE, bitrate);

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", bitrate);

    return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDefaultMaxBitrate (_out_ XULONG *pBitrate)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetDefaultMaxBitrate)

    XSTATUS ret_stat = X_OK;

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_MAX_BITRATE, pBitrate);

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", *pBitrate);

    return ret_stat ;
}


/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_SetMWLedMode (_in_ XLED_MODE mode)
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetMWLedMode)

    XSTATUS ret_stat = X_OK;

    XLED_REQUEST led_request;

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK) {
        switch (mode) {
            case E_XLED_MODE_OFF:
                /* Turn OFF the demo mode */
                led_request.mode = E_XLED_OP_MODE_OFF;
                led_request.led_id = XLED_ID_DEMO;
                ret_stat = XMW_LED_Request(led_request);
                /* Turn OFF the spin led */
                led_request.led_id = XLED_ID_SPIN;
                ret_stat = XMW_LED_Request(led_request);
                break;

            case E_XLED_MODE_NORMAL:
                /* Turn OFF the demo mode */
                led_request.mode = E_XLED_OP_MODE_OFF;
                led_request.led_id = XLED_ID_DEMO;
                ret_stat = XMW_LED_Request(led_request);
                break;

            case E_XLED_MODE_DEMO:
                /* Turn ON the demo mode */
                led_request.mode = E_XLED_OP_MODE_ON;
                led_request.led_id = XLED_ID_DEMO;
                ret_stat = XMW_LED_Request(led_request);
                break;

            default: /*given wrong mode value*/
                XDEBUG_ERROR_0(0u, "wrong parameters");

                ret_stat = XSETUP_ERR_INVALID_PARAMS;
                break;
        } /* switch */
    }
    return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetLedMode (_in_ XLED_MODE mode)
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetLedMode)
    XSTATUS ret_stat = X_OK;
#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif

	XDEBUG_EAPIENTER_1(0u, "(XLED_MODE:%d)", mode);

	XSETUP_CHECK_PVR_STATUS
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK) {
        if (mode > E_XLED_MODE_DEMO)
            ret_stat = XSETUP_ERR_INVALID_PARAMS;
    }

#ifdef XSETUP_CONFIG_FILE_UPDATE
    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.led_mode = (XULONG) mode;

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n",
                 Setupdata.data.led_mode);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile ();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_LED_MODE, (XULONG)mode);

    /* we might need to check here about modes and deal with them */
    if (ret_stat == X_OK)
        XSETUP_SetMWLedMode (mode);

    /*FOR QC*/
    XDEBUG_HIGH_REPORT_2(0u, "Led mode was set:mode:%d,status:0x%x\n", mode, ret_stat);
	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetLedMode (_out_ XLED_MODE *pMode)
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetLedMode)
    XSTATUS ret_stat = X_OK;
    XULONG  Mode;

	XDEBUG_EAPIENTER_0(0u, "(void)");

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK) {
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_LED_MODE, &Mode);
		*pMode = (XLED_MODE)Mode;
	}

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n",  *pMode);
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XLED_MODE*:%d)", ret_stat, *pMode);
    return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDeletionMode (_in_ XDEL_MODE mode)
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetDeletionMode)
    XSTATUS ret_stat = X_OK;
#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif

	XDEBUG_EAPIENTER_1(0u, "(XDEL_MODE:%d)", mode);

	XSETUP_CHECK_PVR_STATUS
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK) {
        if (mode > E_XDEL_MODE_MANUAL)
            ret_stat = XSETUP_ERR_INVALID_PARAMS;
    }

#ifdef XSETUP_CONFIG_FILE_UPDATE
    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.del_mode = (XULONG) mode;

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", Setupdata.data.del_mode);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile ();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_DEL_MODE, (XULONG)mode);

    /*FOR QC*/
    XDEBUG_HIGH_REPORT_2(0u, "Deletion mode was set:mode:%d,status:0x%x\n", mode, ret_stat);
	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDeletionMode (_out_ XDEL_MODE *pMode)
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetDeletionMode)
    XSTATUS ret_stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "(void)");

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
	{
	  XULONG temp_long = 0;
     ret_stat=XSETUP_GetPropNum(	E_XSETUP_PROP_DEL_MODE, (XULONG*)&temp_long);
	  *pMode = (XDEL_MODE)temp_long;
	}

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", *pMode);
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDEL_MODE*:%d)", ret_stat, *pMode);
    return ret_stat ;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetLastPlayedProg (_in_ XPROGRAM_ID progId)
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetLastPlayedProg)

    XSTATUS ret_stat = X_OK;
#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;

#endif

	XSETUP_CHECK_PVR_STATUS
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

#ifdef XSETUP_CONFIG_FILE_UPDATE

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.last_played_prog = progId;

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", Setupdata.data.last_played_prog);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_LAST_PLAYED_PROG, (XULONG)progId);

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n", progId);

    return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetLastPlayedProg (_out_ XPROGRAM_ID *pProgId)
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetLastPlayedProg)
    XSTATUS ret_stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "(void)");

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_LAST_PLAYED_PROG, (XULONG*)pProgId);

    XDEBUG_HIGH_REPORT_1(0u, "%4d \n",  *pProgId);
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XPROGRAM_ID*:%d)", ret_stat, *pProgId);	
    return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetXTVVersionID(_in_ XUCHAR VersionID)
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetXTVVersionID)

    XSTATUS ret_stat = X_OK;

#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();

    if (ret_stat == X_OK)
        Setupdata.data.VersionID = VersionID;

    XDEBUG_HIGH_REPORT_1(0u, "%4x \n", Setupdata.data.VersionID);

    if (ret_stat == X_OK)	{
        ret_stat = XSETUP_WriteFile ();
    }

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropData(
			E_XSETUP_PROP_VERSION_ID, (XUCHAR*)(&VersionID),1);

    XDEBUG_HIGH_REPORT_1(0u, "%4x \n", VersionID);

	return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetXTVVersionID(_out_ XUCHAR *pVersionID)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetXTVVersionID)

    XSTATUS ret_stat = X_OK;
    XULONG size=1;

	if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropData(
			E_XSETUP_PROP_VERSION_ID, (XUCHAR*)pVersionID,&size);

    XDEBUG_HIGH_REPORT_1(0u, "%4x \n",   *pVersionID);

    return ret_stat ;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetReviewBufferDuration (_in_ XDURATION duration)
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetReviewBufferDuration)
    XSTATUS ret_stat = X_OK;
#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif

	XDEBUG_EAPIENTER_1(0u, "(XDURATION:%d)", duration);

	XSETUP_CHECK_PVR_STATUS
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

#ifdef XSETUP_CONFIG_FILE_UPDATE

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.ReviewBufferLimit = duration;

    XDEBUG_HIGH_REPORT_1(0u, "%4d msec \n",  Setupdata.data.ReviewBufferLimit);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile ();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_REVIEW_BUFFER_LIMIT, (XULONG)duration);

    XDEBUG_HIGH_REPORT_1(0u, "%4d msec \n", duration);
	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetReviewBufferDuration (_out_ XDURATION *pDuration)
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetReviewBufferDuration)
    XSTATUS ret_stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "void)");

    XSETUP_CHECK_PVR_STATUS

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_REVIEW_BUFFER_LIMIT, (XULONG*)pDuration);

    XDEBUG_HIGH_REPORT_1(0u, "%4d msec \n", *pDuration);
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDURATION*:%d)", ret_stat, *pDuration);
    return X_OK ;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetTimeBeforeReminder (_in_ XDURATION duration)
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetTimeBeforeReminder)
    XSTATUS ret_stat = X_OK;

#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif

	XDEBUG_EAPIENTER_1(0u, "(XDURATION:%d)", duration);

	XSETUP_CHECK_PVR_STATUS
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

#ifdef XSETUP_CONFIG_FILE_UPDATE

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.TimeBeforeTune = duration;

    XDEBUG_HIGH_REPORT_1(0u, "%4d sec \n", Setupdata.data.TimeBeforeTune);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile ();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_TIME_BEFORE_TUNE, (XULONG)duration);

    XDEBUG_HIGH_REPORT_1(0u, "%4d sec \n", duration);
	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetTimeBeforeReminder (_out_ XDURATION *pDuration)
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetTimeBeforeReminder)
    XSTATUS ret_stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "void)");

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_TIME_BEFORE_TUNE, (XULONG*)pDuration);

    XDEBUG_HIGH_REPORT_1(0u, "%4d sec \n", *pDuration);
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDURATION*:%d)", ret_stat, *pDuration);
    return ret_stat ;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDiskWarningTimeBeforeRecord (_in_ XDURATION duration)
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetDiskWarningTimeBeforeRecord)

    XSTATUS ret_stat = X_OK;

#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;

	XSETUP_CHECK_PVR_STATUS
		
     /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.DiskTimeBeforeRecord = duration;

    XDEBUG_HIGH_REPORT_1(0u, "%4d sec \n", Setupdata.data.DiskTimeBeforeRecord);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile ();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_DISK_TIME_BEFORE_RECORD, (XULONG)duration);

    /*FOR QC*/
    XDEBUG_HIGH_REPORT_2(0u, "duration:%d,status:0x%x\n", duration, ret_stat);

    return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDiskWarningTimeBeforeRecord (_out_ XDURATION *pDuration)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetDiskWarningTimeBeforeRecord)

    XSTATUS ret_stat = X_OK;

	XSETUP_CHECK_PVR_STATUS

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_DISK_TIME_BEFORE_RECORD, (XULONG*)pDuration);

	XDEBUG_HIGH_REPORT_1(0u, "%4d sec \n", *pDuration);

    return ret_stat ;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetFavoriteAudioLanguage(_in_ XDATA *pLangs )
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetFavoriteAudioLanguage)
    XSTATUS ret_stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

	XDEBUG_EAPIENTER_1(0u, "(XDATA*:[data:-, length:%d])", pLangs->length);
	XSETUP_CHECK_PVR_STATUS

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

     /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }

#ifdef XSETUP_CONFIG_FILE_UPDATE
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();

    if (ret_stat == X_OK)
	{
        memcpy ((char *)Setupdata.data.lang.name, (char *)(pLangs->data), 3);
        memcpy (&(Setupdata.data.lang.code), pLangs->data + 3, 4);
    }

    XDEBUG_HIGH_REPORT_4(0u, "lang=%d,[%c,%c,%c]\n",
                 Setupdata.data.lang.code,
                 Setupdata.data.lang.name[0],
                 Setupdata.data.lang.name[1],
                 Setupdata.data.lang.name[2]);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile ();

#endif

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropData(E_XSETUP_PROP_AUDIO_LANG_NAME, pLangs->data, pLangs->length);
	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum( E_XSETUP_PROP_AUDIO_LANG_LEN, pLangs->length);

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();

	if((lock_stat!=X_OK)&&(ret_stat == X_OK))
		ret_stat=lock_stat;
	XDEBUG_LOW_REPORT_1(0u,"ret_stat:%d", ret_stat);
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
    if (ret_stat == X_OK)
	{
        ret_stat = XMW_SETUP_SetFavoriteAudioLangs(pLangs);
#ifdef XTVSER_CONFIG_PLATFORM_STBS
		if (ret_stat != X_OK)
		{
			XDEBUG_LOW_REPORT_1(0u, "KTAL: override error code from Core, stat=%d.\n", ret_stat);
			ret_stat = X_OK;
		}
#endif
	}
#endif
	XDEBUG_LOW_REPORT_1(0u,"ret_stat:%d", ret_stat);
    /*FOR QC*/
    XDEBUG_HIGH_REPORT_4(0u, "Language was set:%c,%c,%c,status:0x%x\n",
                pLangs->data[0],
                pLangs->data[1],
                pLangs->data[2],
                ret_stat);

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDATA*:[data:-, length:%d])", ret_stat, pLangs->length);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetFavoriteSubtitleLanguage (
				_in_ XDATA *pLangs )
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetFavoriteSubtitleLanguage)

    XSTATUS ret_stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	XSETUP_CHECK_PVR_STATUS
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropData(E_XSETUP_PROP_SUBTITLE_LANG_NAME, pLangs->data, pLangs->length);

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_SUBTITLE_LANG_LEN, pLangs->length);


	if(lock_stat == X_OK)
	{
        lock_stat = XSETUP_unlock();
	}
	if((lock_stat!=X_OK)&&(ret_stat == X_OK))
		ret_stat=lock_stat;
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
    if (ret_stat == X_OK)
	{
        ret_stat = XMW_SETUP_SetFavoriteSubtitleLangs(pLangs);
#ifdef XTVSER_CONFIG_PLATFORM_STBS
		if (ret_stat != X_OK)
		{
			XDEBUG_LOW_REPORT_1(0u, "KTAL: override error code from Core, stat=%d.\n", ret_stat);
			ret_stat = X_OK;
		}
#endif
	}
#endif

    return ret_stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetFavoriteAudioLanguage (
			_out_ XDATA *pLangs )
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetFavoriteAudioLanguage)
    XSTATUS ret_stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XULONG tmp_var;

	XDEBUG_EAPIENTER_1(0u, "(XDATA*:[data:-, length:%d])", pLangs->length);

	XSETUP_CHECK_PVR_STATUS
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK)
	{
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(E_XSETUP_PROP_AUDIO_LANG_LEN, &tmp_var);
	if(ret_stat == X_OK)
	{
        ret_stat=XSETUP_GetPropData(E_XSETUP_PROP_AUDIO_LANG_NAME, pLangs->data, &tmp_var);
		pLangs->length=(XUSHORT)tmp_var;
	}
	if(lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
	if((lock_stat!=X_OK)&&(ret_stat == X_OK))
		ret_stat=lock_stat;

    XDEBUG_HIGH_REPORT_3(0u, "lang=[%c,%c,%c]\n",
                 pLangs->data[0],
                 pLangs->data[1],
                 pLangs->data[2]);

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDATA*:[data:-, length:%d])", ret_stat, pLangs->length);
    return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetFavoriteSubtitleLanguage (
				_out_ XDATA *pLangs )
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetFavoriteSubtitleLanguage)

    XSTATUS ret_stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XULONG tmp_var;

	XSETUP_CHECK_PVR_STATUS
    if (ret_stat == X_OK)
	{
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(E_XSETUP_PROP_SUBTITLE_LANG_LEN, &tmp_var);
	if(ret_stat == X_OK)
	{
        ret_stat=XSETUP_GetPropData(E_XSETUP_PROP_SUBTITLE_LANG_NAME, pLangs->data,&tmp_var);
		pLangs->length=(XUSHORT)tmp_var;
	}
	if(lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
	if((lock_stat!=X_OK)&&(ret_stat == X_OK))
		ret_stat=lock_stat;

    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetClosedCaptions (
				_in_ XBOOL on )
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetClosedCaptions)
    XSTATUS ret_stat = X_OK;
	XUCHAR flags;
	XULONG size=sizeof(flags);
	XSTATUS lock_stat = X_ERROR;
	
	XDEBUG_EAPIENTER_1(0u, "(XBOOL:%d)", on);

	XSETUP_CHECK_PVR_STATUS
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK)
	{
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropData(E_XSETUP_PROP_FLAGS, &flags, &(size));

	if(ret_stat == X_OK)
	{
		if(on)
			X_SET_BIT(flags,E_XSETUP_CLOSED_CAPTIONS)
		else
			X_CLR_BIT(flags,E_XSETUP_CLOSED_CAPTIONS)

        ret_stat=XSETUP_SetPropData(E_XSETUP_PROP_FLAGS, &flags, size);
	}
	if(lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
	if((lock_stat!=X_OK)&&(ret_stat == X_OK))
		ret_stat=lock_stat;

    if (ret_stat == X_OK)
	{
        ret_stat = XMW_SETUP_SetClosedCaptions(on);
		if (ret_stat != X_OK)
		{
			XDEBUG_LOW_REPORT_1(0u, "KTAL: override error code from Core, stat=%d.\n", ret_stat);
			ret_stat = X_OK;
		}
	}

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetClosedCaptions (
				_out_  XBOOL *pOn )
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetClosedCaptions)
    XSTATUS ret_stat = X_OK;
	XUCHAR flags;
	XULONG size=sizeof(flags);

	XDEBUG_EAPIENTER_0(0u, "(void)");

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropData(E_XSETUP_PROP_FLAGS, &flags, &(size));
	if(ret_stat == X_OK)
		*pOn=X_IS_BIT_SET(flags,E_XSETUP_CLOSED_CAPTIONS) ? XTRUE : XFALSE;

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XBOOL*:%d)", ret_stat, *pOn);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetShowRedundantSubtitle (
				_in_ XBOOL show )
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetShowRedundantSubtitle)
    XSTATUS ret_stat = X_OK;
	XUCHAR flags;
	XULONG size=sizeof(flags);
	XSTATUS lock_stat = X_ERROR;

	XDEBUG_EAPIENTER_1(0u, "(XBOOL:%d)", show);

	XSETUP_CHECK_PVR_STATUS

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK)
	{
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropData(E_XSETUP_PROP_FLAGS, &flags, &(size));

	if(ret_stat == X_OK)
	{
		if(show)
			X_SET_BIT(flags,E_XSETUP_REDUNDANT_SUBTITLES)
		else
			X_CLR_BIT(flags,E_XSETUP_REDUNDANT_SUBTITLES)

        ret_stat=XSETUP_SetPropData(E_XSETUP_PROP_FLAGS, &flags, size);
	}
	if(lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
	if((lock_stat!=X_OK)&&(ret_stat == X_OK))
		ret_stat=lock_stat;

    if (ret_stat == X_OK)
	{
        ret_stat = XMW_SETUP_SetShowRedundantSubtitle(show);
		if (ret_stat != X_OK)
		{
			XDEBUG_LOW_REPORT_1(0u, "KTAL: override error code from Core, stat=%d.\n", ret_stat);
			ret_stat = X_OK;
		}
	}

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetShowRedundantSubtitle (
				_out_ XBOOL *pShow )
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetShowRedundantSubtitle)
    XSTATUS ret_stat = X_OK;
	XUCHAR flags;
	XULONG size=sizeof(flags);

	XDEBUG_EAPIENTER_0(0u, "(void)");

	XSETUP_CHECK_PVR_STATUS

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropData(E_XSETUP_PROP_FLAGS, &flags, &(size));
	if(ret_stat == X_OK)
		*pShow=X_IS_BIT_SET(flags,E_XSETUP_REDUNDANT_SUBTITLES) ? XTRUE : XFALSE;

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XBOOL*:%d)", ret_stat, *pShow);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetSingleTuner (
				_in_ XBOOL singleTuner )
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetSingleTuner)
    XSTATUS ret_stat = X_OK;
	XUCHAR flags;
	XULONG size=sizeof(flags);
	XSTATUS lock_stat = X_ERROR;

	XDEBUG_EAPIENTER_1(0u, "(XBOOL:%d)", singleTuner);

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

    if (ret_stat == X_OK)
	{
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropData(E_XSETUP_PROP_FLAGS, &flags, &(size));

	if(ret_stat == X_OK)
	{
		if(singleTuner)
			X_SET_BIT(flags,E_XSETUP_SINGLE_TUNER)
		else
			X_CLR_BIT(flags,E_XSETUP_SINGLE_TUNER)

        ret_stat=XSETUP_SetPropData(E_XSETUP_PROP_FLAGS, &flags, size);
	}
	if(lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
	if((lock_stat!=X_OK)&&(ret_stat == X_OK))
		ret_stat=lock_stat;

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetSingleTuner (
				_out_  XBOOL *singleTuner )
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetSingleTuner)
    XSTATUS ret_stat = X_OK;
	XUCHAR flags;
	XULONG size=sizeof(flags);

	XDEBUG_EAPIENTER_0(0u, "(void)");

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropData(E_XSETUP_PROP_FLAGS, &flags, &(size));
	if(ret_stat == X_OK)
		*singleTuner=X_IS_BIT_SET(flags,E_XSETUP_SINGLE_TUNER) ? XTRUE : XFALSE;

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XBOOL*:%d)", ret_stat, *singleTuner);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetGracePeriod (
				_in_ XDURATION duration)
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetGracePeriod)
    XSTATUS ret_stat = X_OK;

	XDEBUG_EAPIENTER_1(0u, "(XDURATION:%d)", duration);

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_GRACE_PERIOD, duration);

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
    return ret_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetGracePeriod (
				_out_ XDURATION *pDuration)
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetGracePeriod)
    XSTATUS ret_stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "(void)");

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(E_XSETUP_PROP_GRACE_PERIOD, (XULONG*) pDuration);

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDURATION*:%d)", ret_stat, *pDuration);
    return ret_stat;
}

/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_SetTimeZoneParam (
				_in_ XDURATION TimeZone)
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetTimeZoneParam)

    XSTATUS ret_stat = X_OK;

#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif /* XSETUP_CONFIG_FILE_UPDATE */

	XSETUP_CHECK_PVR_STATUS
	
#ifdef XSETUP_CONFIG_FILE_UPDATE

    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.TimeZone = TimeZone;

    XDEBUG_HIGH_REPORT_1(0u, "%d\n", Setupdata.data.TimeZone);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile ();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();
#endif

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_TIME_ZONE, (XULONG)TimeZone);

    XDEBUG_HIGH_REPORT_1(0u, "%d\n", TimeZone);

    return ret_stat;
}


/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_GetTimeZoneParam (
			_out_ XDURATION *pTimeZone)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetTimeZoneParam)

    XSTATUS ret_stat = X_OK;

	XSETUP_CHECK_PVR_STATUS
		
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_TIME_ZONE, (XULONG*)pTimeZone);

    XDEBUG_HIGH_REPORT_1(0u, "%d \n",*pTimeZone);

    return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetCleanUpProcessAttempts (
            _in_ XULONG attempts)
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetCleanUpProcessAttempts)

    XSTATUS ret_stat = X_OK;
#ifdef XSETUP_CONFIG_FILE_UPDATE
    XSTATUS lock_stat = X_ERROR;
#endif /* XSETUP_CONFIG_FILE_UPDATE */

   XSETUP_CHECK_PVR_STATUS

#ifdef XSETUP_CONFIG_FILE_UPDATE
    /* Lock setup DB */
    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
    if (ret_stat == X_OK)
        ret_stat = XSETUP_validateSetupData ();
    if (ret_stat == X_OK)
        Setupdata.data.cleanup_attempts = (XUCHAR)attempts;

    XDEBUG_HIGH_REPORT_1(0u, "CleanUp Attempts%d\n", Setupdata.data.cleanup_attempts);

    if (ret_stat == X_OK)
        ret_stat = XSETUP_WriteFile ();

    /* unlock setup db */
    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();

#endif

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_SetPropNum(
            E_XSETUP_PROP_CLEANUP_ATTEMPTS, (XULONG)attempts);

    XDEBUG_HIGH_REPORT_2(0u, "Number of Disk CleanUp Attemps was set:attempts:%d,status:0x%x\n",
                attempts, ret_stat);

    return ret_stat;
}

PUBFUNC XSTATUS XSETUP_ResetEPG_CRASH_COUNTER(void)
{	
	XDEBUG_DEFINE_FUNC(XSETUP_ResetEPG_CRASH_COUNTER)
	
    XSTATUS ret_stat = X_OK;
	XULONG	zero = 0;
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}
	
	if(ret_stat == X_OK){
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_EPG_CRASH_COUNTER, zero);
	}
	
    return ret_stat ;
}

PUBFUNC XSTATUS XSETUP_GetEPG_CRASH_COUNTER(_out_ XULONG *pCounter)
{	
	XDEBUG_DEFINE_FUNC(XSETUP_GetEPG_CRASH_COUNTER)
	
    XSTATUS ret_stat = X_OK;
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}
	
	if(ret_stat == X_OK){
        ret_stat=XSETUP_GetPropNum(E_XSETUP_PROP_EPG_CRASH_COUNTER, pCounter);
	}
	
    return ret_stat ;
}

PUBFUNC XSTATUS XSETUP_IncrementEPG_CRASH_COUNTER(void)
{	
	XDEBUG_DEFINE_FUNC(XSETUP_IncrementEPG_CRASH_COUNTER)
	
    XSTATUS ret_stat = X_OK;
	XULONG counter = 0;
	
    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}
	
	if(ret_stat == X_OK){
        ret_stat=XSETUP_GetPropNum(E_XSETUP_PROP_EPG_CRASH_COUNTER, &counter);
	}

	counter++;
	if(ret_stat == X_OK){
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_EPG_CRASH_COUNTER, counter);
	}
	
    return ret_stat ;

}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetCleanUpProcessAttempts (
            _out_ XULONG *pAttempts)
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetCleanUpProcessAttempts)

    XSTATUS ret_stat = X_OK;

   XSETUP_CHECK_PVR_STATUS

    if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
        ret_stat=XSETUP_GetPropNum(
            E_XSETUP_PROP_CLEANUP_ATTEMPTS, pAttempts);

    XDEBUG_HIGH_REPORT_1(0u, "Get Number Disk CleanUp Attemps: %d \n",*pAttempts);

    return ret_stat ;

}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetLastSuccesfulCleanupTime( _out_ XDURATION *pDuration)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetLastSuccesfulCleanupTime)

	XSTATUS ret_stat = X_OK;

	XSETUP_CHECK_PVR_STATUS
		
	if (ret_stat == X_OK) {
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
		ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_LAST_SUCCESSFUL_CLEANUP_TIME, (XULONG*)pDuration);

	XDEBUG_HIGH_REPORT_1 (0u, "%4d \n", *pDuration);

	return ret_stat ;

}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetLastSuccesfulCleanupTime( _in_ XDURATION duration)
{

	XDEBUG_DEFINE_FUNC(XSETUP_SetLastSuccesfulCleanupTime)

	XSTATUS ret_stat = X_OK;

	XSETUP_CHECK_PVR_STATUS

	if (ret_stat == X_OK) {
	ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
	ret_stat=XSETUP_SetPropNum(
	E_XSETUP_PROP_LAST_SUCCESSFUL_CLEANUP_TIME, (XULONG)duration);

	/*FOR QC*/
	XDEBUG_HIGH_REPORT_2 (0u, "set:duration:%d,status:0x%x\n", duration, ret_stat);

	return ret_stat;

}
/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetMaxSR(_in_ XULONG max_sr)
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetMaxSR)

	XSTATUS ret_stat = X_OK;
	XLONG   front_end_index = 0;
	XULONG   frontend_max_sr[XLAST_FRONTEND] = {0,};
	XBOOL param_error = XFALSE;


	if(Is_XSetupDB_Active)
	{
		for(front_end_index = XCABLE_FRONTEND; front_end_index < XLAST_FRONTEND;front_end_index++)
		{
			ret_stat = XSETUP_GetMaxSRforFrontEnd(front_end_index,&frontend_max_sr[front_end_index]);
			if(XSTATUS_NOT_INITIALIZED == ret_stat)
			{
				continue;
			}
			XERR_GO(X_OK == ret_stat);
			/*the below condition check is required because always MAX SR is greater
			than FE SR*/
			if(frontend_max_sr[front_end_index] > max_sr)
			{
				ret_stat = XSTATUS_PARAM_ERROR;
				param_error = XTRUE;
				break; 
			}
		}
		if(param_error  == XFALSE)
		{
			ret_stat = XSETUP_GetFatalError();
		}

		XERR_GO(X_OK == ret_stat);

		ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_MAX_SR, (XULONG)max_sr);
	}
	/*if the PVR is not enable we need to save the values in global variables 
	and on PVR enabled it will be set to XDB*/
	else
	{
		for(front_end_index = XCABLE_FRONTEND; front_end_index < XLAST_FRONTEND;front_end_index++)
		{
			if((gFrontEndMaxSr[front_end_index] != DEFAULT_SR_VALUE) &&  (gFrontEndMaxSr[front_end_index] > max_sr))
			{
				XDEBUG_HIGH_REPORT_3(0u,"param error fi = %d, fe sr = %d, max sr  = %d \n",front_end_index,gFrontEndMaxSr[front_end_index],max_sr);
				ret_stat = XSTATUS_PARAM_ERROR;
				break;
			}
		}
		if(X_OK == ret_stat)
		{
			gMaxSr = max_sr;      
		}
	}

	XDEBUG_HIGH_REPORT_2 (0u, "set:Max SR:%d,status:0x%x\n", max_sr, ret_stat);

	XDEBUG_EXIT_POINT;    

	return ret_stat;  
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetMaxSR(_out_ XULONG *max_sr)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetMaxSR)

	XSTATUS ret_stat = X_OK;

	XSETUP_CHECK_PVR_STATUS
		
	XERR_CHECK_RAISE((max_sr != XNULL),ret_stat, XSTATUS_PARAM_ERROR);		

	if (ret_stat == X_OK) 
	{
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
	{
		ret_stat=XSETUP_GetPropNum(
			E_XSETUP_PROP_MAX_SR, (XULONG*)max_sr);
	}

	XDEBUG_HIGH_REPORT_2 (0u, "XSETUP_GetMaxSR %4d , stat = 0x%x\n", *max_sr,ret_stat);

	XDEBUG_EXIT_POINT;
	return ret_stat ;

}
/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetMaxSRforFrontEnd(_in_ XFRONTEND_TYPE type, 
                                            _in_ XULONG frontend_max_sr)
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetMaxSRforFrontEnd)

	XSTATUS ret_stat = X_OK;
	XULONG   max_sr = 0;
	E_XSETUP_PROP		FE_prop[XLAST_FRONTEND] = XSETUP_PROP_FOR_FE_TYPE;

	/*Need to check whether max_sr was initialized before front SR initialization*/
	if(Is_XSetupDB_Active)
	{
		ret_stat = XSETUP_GetMaxSR(&max_sr);

		if(frontend_max_sr > max_sr)
		{
			ret_stat = XSTATUS_PARAM_ERROR;
		}
		
		if(ret_stat ==  X_OK)
		{
			ret_stat = XSETUP_GetFatalError();
			
			if(ret_stat == X_OK)
			{
				if((type < XLAST_FRONTEND) && (FE_prop[type] != INVALID_SR_PROPERTY))
				{
					ret_stat = XSETUP_SetPropNum(FE_prop[type],frontend_max_sr);
				}
				else
				{
					ret_stat = XSTATUS_PARAM_ERROR;
				}
			}
		}
	}
	/*if the PVR is not enable we need to save the values in global variables 
	and on PVR enabled it will be set to XDB*/
	else
	{
		if((gMaxSr == DEFAULT_SR_VALUE) || (frontend_max_sr > gMaxSr))
		{
			XDEBUG_HIGH_REPORT_2 (0u,"param error  fe sr = %d, max sr  = %d \n",frontend_max_sr,max_sr);
			ret_stat = XSTATUS_PARAM_ERROR;
		}
		else
		{
			gFrontEndMaxSr[type] = frontend_max_sr;
		}
	}
	XDEBUG_HIGH_REPORT_1 (0u, "XSETUP_SetMaxSRforFrontEnd status:0x%x\n",ret_stat);

	return ret_stat;  
}
/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetMaxSRforFrontEnd (_in_ XFRONTEND_TYPE type,
											_out_ XULONG *frontend_max_sr)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetMaxSRforFrontEnd)

	XSTATUS ret_stat = X_OK;
	E_XSETUP_PROP		FE_prop[XLAST_FRONTEND] = XSETUP_PROP_FOR_FE_TYPE;

	XSETUP_CHECK_PVR_STATUS

	XERR_CHECK_RAISE((frontend_max_sr != XNULL),ret_stat, XSTATUS_PARAM_ERROR);		

	if (ret_stat == X_OK) 
	{
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
	{
		if((type < XLAST_FRONTEND) && (FE_prop[type] != INVALID_SR_PROPERTY))
		{
			ret_stat = XSETUP_GetPropNum(FE_prop[type],frontend_max_sr);
		}
		else
		{
			ret_stat = XSTATUS_PARAM_ERROR;
		}
	}

	XDEBUG_HIGH_REPORT_2 (0u, "XSETUP_GetMaxSRforFrontEnd%4d stat = 0x%x\n", *frontend_max_sr,ret_stat);

	XDEBUG_EXIT_POINT;
	return ret_stat ;
}

PUBFUNC XSTATUS XSETUP_SetPDLDurartionConversionDone(void)
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetPDLDurartionConversionDone)
	XSTATUS ret_stat = X_ERROR;	
	
	ret_stat = XSETUP_GetFatalError();

	if((Is_XSetupDB_Active)&&(ret_stat == X_OK))
	{
	  ret_stat = XSETUP_SetPropNum(E_XSETUP_PROP_PDL_DURATION_CONVERSION,(XULONG)PDL_CONVERSION_DONE); 
	}		
	
	XDEBUG_HIGH_REPORT_1(0u,"XSETUP_SetPDLDurartionConversionDone: stat[%d]",ret_stat);
	return ret_stat ;
	
}

/*
  Output
/ result - XTRUE   : conversion is not done
/ result - XFALSE  : conversion is already done

*/
PUBFUNC XSTATUS XSETUP_GetPDLConversionRequired(_out_ XBOOL* result )
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetPDLConversionRequired)
	XSTATUS ret_stat = XSTATUS_OK;
	XULONG  converstionState=0;

	ret_stat = XSETUP_GetFatalError();

	if((Is_XSetupDB_Active)&& (ret_stat == X_OK))
	{
	  ret_stat=XSETUP_GetPropNum(E_XSETUP_PROP_PDL_DURATION_CONVERSION, (XULONG*)&converstionState);
	  if(ret_stat == XSTATUS_NOT_INITIALIZED )
	  {
	  	 /* the first time the property is being accessed before being initialised then the conversion is required */
		 *result=XTRUE;
		 ret_stat = XSTATUS_OK;
	  }
	  else
	  {
    	  if(ret_stat == XSTATUS_OK )
    	  {
    	   if(converstionState == PDL_CONVERSION_DONE )
    	   {
    	    *result=XFALSE;
    	   }
		   else
		   {
		   	 *result=XTRUE;
		   }
	  	  }
	  }
	  
	}/* xsetup DB active */
	else
	{
	 ret_stat=X_ERROR;
	}
	return(ret_stat);

}

/*===========================================================================*/

PUBFUNC XSTATUS XSETUP_SetXferThreshold (_in_ XULONG xfer_threshold )
{

	XDEBUG_DEFINE_FUNC(XSETUP_SetXferThreshold)

	XSTATUS ret_stat = X_OK;

	XSETUP_CHECK_PVR_STATUS

	if (ret_stat == X_OK) 
	{
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
	{
		ret_stat = XSETUP_SetPropNum( E_XSETUP_PROP_XFER_THRESHOLD, xfer_threshold);
	}	

	XDEBUG_HIGH_REPORT_1 (0u, "xfer_threshold %d\n", xfer_threshold);

	return ret_stat;

}
/*===========================================================================*/

PUBFUNC XSTATUS XSETUP_GetXferThreshold(_out_ XULONG *pxferThreshold )
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetXferThreshold)

	XSTATUS ret_stat = X_OK;

	XSETUP_CHECK_PVR_STATUS

	if ( pxferThreshold == XNULL )
	{
		return XSTATUS_NULL_POINTER;
	}
	if (ret_stat == X_OK) 
	{
		ret_stat = XSETUP_GetFatalError();
	}

	if(ret_stat == X_OK)
	{
		ret_stat=XSETUP_GetPropNum(
						E_XSETUP_PROP_XFER_THRESHOLD, pxferThreshold);
	}	

	XDEBUG_HIGH_REPORT_1 (0u, "xfer_threshold %d\n", *pxferThreshold);

	return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetEntitlement (_in_ XSETUP_FEATURE feature, _in_ XBOOL isEntitled )
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetEntitlement)
	XSTATUS ret_stat = X_OK;
	XULONG	featureBits = 0;

	XSETUP_CHECK_PVR_STATUS

	if ( feature == XSETUP_FEATURE_NONE )
	{
		return XSTATUS_INVALID_PARAMS;
	}
	
	ret_stat = XSETUP_GetFatalError();

	if ( ret_stat == X_OK )
	{
		/*Read the prop to set/reset that particular feature bit */
		ret_stat= XSETUP_GetPropNum(E_XSETUP_PROP_FEATURE_SET_BITS, &featureBits);

		/* 
		 * If this is the first time prop is set, then Get prop fails with
		 * statuc 'Not initialized'. So in Such case also set the value
		 *
		 */	
		if ( ( ret_stat == X_OK ) || ( ret_stat == XSTATUS_NOT_INITIALIZED ) )
		{
			if ( XTRUE == isEntitled )
			{
				featureBits |= ((XULONG)feature);	/* Set the bit correspoding to the feature */
			}	
			else
			{
				featureBits &= (~(XULONG)feature);	/* Reset the bit correspoding to the feature */
			}	
			ret_stat= XSETUP_SetPropNum(E_XSETUP_PROP_FEATURE_SET_BITS, featureBits);
		}	
	}	

	return ret_stat;
}
/*===========================================================================*/

PUBFUNC XSTATUS XSETUP_GetEntitlement (_in_ XSETUP_FEATURE feature, _out_ XBOOL *isEntitled )
{

	XDEBUG_DEFINE_FUNC(XSETUP_SetEntitlement)
	XSTATUS ret_stat = X_OK;
	XULONG	featureBits = 0;

	XSETUP_CHECK_PVR_STATUS

	if ( (feature == XSETUP_FEATURE_NONE ) || ( isEntitled == XNULL ) )
	{
		return XSTATUS_INVALID_PARAMS;
	}
	
	ret_stat = XSETUP_GetFatalError();

	if ( ret_stat == X_OK )
	{
		
		ret_stat= XSETUP_GetPropNum(E_XSETUP_PROP_FEATURE_SET_BITS, &featureBits);

		if ( ret_stat == X_OK )
		{
			*isEntitled = XFALSE;
			
			if ( (featureBits & feature) == 1 )
			{
				*isEntitled = XTRUE;
			}
		}	
	}	
	return ret_stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_IsXTVVersionChanged(_out_ XUCHAR *pCurrentVersion,
										   _out_ XUCHAR *pPrevVersion,
										   _out_ XBOOL *pIs_changed )
{
    XDEBUG_DEFINE_FUNC(XSETUP_IsXTVVersionChanged)
    XSTATUS stat = X_OK;

    if (stat == X_OK) {
		stat = XSETUP_GetFatalError();
	}

    if( stat == X_OK )
	{
        stat = XSETUP_GetXTVVersionID( pPrevVersion );
	}

    if( stat == X_OK )
	{
		*pCurrentVersion = XTV_VERSION_NUMBER;
	}

    XDEBUG_HIGH_REPORT_1(0u,  "XTV PREV VERSION= %d", *pPrevVersion );
    XDEBUG_HIGH_REPORT_1(0u,  "XTV CURR VERSION= %d", *pCurrentVersion );

    if( stat == X_OK )
	{
		*pIs_changed = ( (*pPrevVersion) != (*pCurrentVersion) ) ? XTRUE : XFALSE;
	}

	return stat;
}

#ifdef XSETUP_CONFIG_FILE_UPDATE
/*---------------------------------------------------------------------------*/
PRVFUNC XULONG XSETUP_calcchecksum (
            _in_ XCHAR  *pBuffer,
            _in_ XUCHAR numbytes)
/*!<
  \Description: calculate the checksum
  \Parameters:
      \- pBuffer :
      \- numbytes :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_calcchecksum)

	XULONG lv_csum;
    XUCHAR lv_index;

    for (lv_csum = 0, lv_index = 0; lv_index < numbytes; lv_index++)
        lv_csum += ((XULONG) pBuffer [lv_index] + 1);

    return lv_csum;
}

/*---------------------------------------------------------------------------*/
#endif

PRVFUNC XSTATUS XSETUP_lock(void)
/*!<
  \Description: Lock setup data
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_lock)

	XSTATUS stat = X_OK;

    if (stat == X_OK)
	{
    	stat = XDB_WriteLock(XsetupDbClient);   /* NEW DB */
	}


    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_unlock(void)
/*!<
  \Description: Unlock setup data
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_unlock)

	XSTATUS stat = X_OK;

    if (stat == X_OK)
	{
    	stat = XDB_WriteUnlock(XsetupDbClient);   /* NEW DB */
	}

    return stat;
}



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_manual_setup (void)
/*!<
  \Description: Sets default settings to database
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_manual_setup)
	XSTATUS ret_stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XUCHAR version_ID;

#ifdef XSETUP_CONFIG_FILE_UPDATE
	XULONG lv_CSum;
	XULONG lang_size=XLANGUAGE_LEN+sizeof(XULONG);
	XUCHAR lang_data[XLANGUAGE_LEN+sizeof(XULONG)];
	XULONG lang_code=0;
#else
	XULONG lang_size=XLANGUAGE_LEN;
	XUCHAR lang_data[XLANGUAGE_LEN + 1];
#endif
	XUCHAR flags=0;

	/* fill in database manually field by field */

    if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
        ret_stat = lock_stat;
    }
	if(ret_stat==X_OK)
	{
		strcpy((char*)lang_data,"eng");

#ifdef XSETUP_CONFIG_FILE_UPDATE
		memcpy(lang_data+XLANGUAGE_LEN,&lang_code,sizeof(XULONG));
#endif
        ret_stat=XSETUP_SetPropData(E_XSETUP_PROP_AUDIO_LANG_NAME, lang_data,lang_size);
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_AUDIO_LANG_LEN,    lang_size);
	}
	if(ret_stat==X_OK)
	{
		lang_size = XLANGUAGE_LEN;
        ret_stat=XSETUP_SetPropData(E_XSETUP_PROP_SUBTITLE_LANG_NAME, lang_data,lang_size);
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_SUBTITLE_LANG_LEN, lang_size);
	}
	if(ret_stat==X_OK)
	{
		/* set E_XSETUP_CLOSED_CAPTIONS and E_XSETUP_REDUNDANT_SUBTITLES flags to XFALSE */
        ret_stat=XSETUP_SetPropData(E_XSETUP_PROP_FLAGS,&flags,1);
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_GRACE_PERIOD, EXPIRATION_GRACE_PERIOD);
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_LED_MODE,
			(XULONG)E_XLED_MODE_NORMAL);
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_DEL_MODE,
			(XULONG)E_XDEL_MODE_MANUAL);
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_TIME_ZONE, (XULONG)-1);
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_TIME_BEFORE_RECORD,(XULONG)0);
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_REVIEW_BUFFER_LIMIT,
			(XULONG)(DEFAULT_RB_LIMIT));
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_TIME_BEFORE_TUNE, (XULONG)0);
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_START_RECORD_GUARD_TIME,
			(XULONG)(START_RECORD_GUARD_TIME));
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_END_RECORD_GUARD_TIME,
			(XULONG)(END_RECORD_GUARD_TIME));
	}
	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_DISK_TIME_BEFORE_RECORD,
			(XULONG)(MILI_PER_MIN));
	}
	if(ret_stat==X_OK)

        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_MAX_BITRATE,
			(XULONG)DEFAULT_MAX_BITRATE);

	if(ret_stat==X_OK)

        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_AVG_BITRATE,
			(XULONG)DEFAULT_AVG_BITRATE);
	
	if(ret_stat==X_OK)

        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_DISK_SIZE_LIMIT,
			(XULONG)(SEC_PER_MIN * 5));

	if(ret_stat==X_OK)

        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_ALLOWED_LATENCY,
			(XULONG)(MILI_PER_MIN * 2));

	if(ret_stat==X_OK)
	{
#ifdef MW_MAX_TUNERS 
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_NUM_TUNERS,
			(XULONG)(MW_MAX_TUNERS));
#else
        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_NUM_TUNERS,
			(XULONG)(2));
#endif
	}
	if(ret_stat==X_OK)
		version_ID=XTV_VERSION_NUMBER;
        ret_stat=XSETUP_SetPropData(
			E_XSETUP_PROP_VERSION_ID,
			(XUCHAR*)(&version_ID),1);

	if(ret_stat==X_OK)

        ret_stat=XSETUP_SetPropNum(
			E_XSETUP_PROP_LAST_PLAYED_PROG,
			(XULONG)(XPROGRAM_ID_ILLEGAL));

	if (ret_stat == X_OK)
	{
		ret_stat = XSETUP_SetPropNum(E_XSETUP_PROP_CLEANUP_ATTEMPTS, (XULONG)0);
	}

	if(ret_stat==X_OK)
	{
        ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_LAST_SUCCESSFUL_CLEANUP_TIME, (XULONG)0);
	}

	if(lock_stat==X_OK)
	{
        lock_stat=XSETUP_unlock();
	}
	if(ret_stat==X_OK)
		ret_stat=lock_stat;

#ifdef XSETUP_CONFIG_FILE_UPDATE

    /* fill in Setupdata maunually field by field */
    Setupdata.data.lang.code = 0; /*supposedly english */
    strcpy ((char *)Setupdata.data.lang.name, "eng");

    Setupdata.data.led_mode = E_XLED_MODE_NORMAL;
    Setupdata.data.del_mode = E_XDEL_MODE_MANUAL;
    Setupdata.data.TimeZone = -1;

#ifdef MW_MAX_TUNERS 
    Setupdata.data.Num_Tuners = MW_MAX_TUNERS;
#else
    Setupdata.data.Num_Tuners = 2;
#endif

    Setupdata.data.VersionID    = XTV_VERSION_NUMBER;
    Setupdata.data.cleanup_attempts     = 0;
    Setupdata.data.delay        = 300;
    Setupdata.data.ReviewBufferLimit    = DEFAULT_RB_LIMIT; //NEW_RB
    Setupdata.data.TimeBeforeTune       = 0;
    Setupdata.data.TimeBeforeRecord     = 0;
    Setupdata.data.StartRecordGuardTime = START_RECORD_GUARD_TIME;
    Setupdata.data.EndRecordGuardTime   = END_RECORD_GUARD_TIME;
    Setupdata.data.DiskTimeBeforeRecord = MILI_PER_MIN * 1; /* 1 minute*/
    Setupdata.data.allowed_latency      = MILI_PER_MIN * 2; /* 2 minutes*/
    Setupdata.data.DiskSizeLimit        = SEC_PER_MIN * 5;  /* 5 minutes -value  in seconds*/
    Setupdata.data.max_bitrate          = 5 * BYTE_PER_MEGA + 1;    /* bit per second*/
    Setupdata.data.avg_bitrate          = 5 * BYTE_PER_MEGA;         /* bit per second*/
    Setupdata.StrChecksum               = 0;
    Setupdata.data.last_played_prog     = XPROGRAM_ID_ILLEGAL;

    /* calculate the structure checksum except the struct checksum itself */
    lv_CSum = XSETUP_calcchecksum ( ((XCHAR *) & Setupdata.data),
                                    (XUCHAR) (sizeof (SETUPDB_init)));

    /* copy the calculate checksum into struct checksum &&
       last checksum */
    Setupdata. StrChecksum = lv_CSum;

	if(Disk_EXISTS){
		if(ret_stat==X_OK)
		{
            lock_stat=XSETUP_lock();
			ret_stat=lock_stat;
		}

		if(ret_stat==X_OK)
            ret_stat=XSETUP_WriteFile();

		if(lock_stat==X_OK)
		{
            lock_stat=XSETUP_unlock();
		}
		if(ret_stat==X_OK)
			ret_stat=lock_stat;
	}
#endif

	return ret_stat;
}

#ifdef XSETUP_CONFIG_FILE_UPDATE
/*---------------------------------------------------------------------------*/
PRVFUNC XTVFSSTATUS XSETUP_OpenSetupFile (xtvfsFile *pSetupfilemode)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_OpenSetupFile)

	XTVFSSTATUS lvret = XTVFS_ERROR ; /* start with error */

    /* first check if disk exists ????? */
    if (Disk_EXISTS) {
        lvret = XTVFS_Open ((char *)Setupfname,
                            XFS_MODE_RDWR,
                            0,
                            pSetupfilemode) ;

        if (lvret != XTVFS_SUCCEED) {
            lvret = XTVFS_GetLastError ();
            if (lvret == XTVFS_E_NOENT) {
                lvret = XTVFS_Open ((char *)Setupfname,
                                    XFS_MODE_CREATE | XFS_MODE_RDWR ,
                                    0,
                                    pSetupfilemode) ;
            }
        }

        if (lvret == XTVFS_SUCCEED)
            lvret = XTVFS_Seek (*pSetupfilemode, 0L, SEEK_SET, 0);
       if (lvret != XTVFS_SUCCEED)
            lvret = XTVFS_GetLastError ();
    } /* disk exists */
    return lvret;

}
#endif

#ifdef XSETUP_CONFIG_FILE_UPDATE
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_validateDiskData(void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_validateDiskData)

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
	XULONG  i;
    XUSHORT num;
    XBOOL   found = XFALSE;
    XULONG   tmpID;
	XULONG tempVar=0;

	if(stat == X_OK)
	{
        lock_stat = XSETUP_lock();
		stat = lock_stat;
	}

	if (stat == X_OK)
		stat = XDB_IndexGetNumItems(XsetupDbCursor, &num);

	/*loop for looking for particular configuration(for multi config)
	currently we have only one record in DB*/
	for (i = 0; i < num && !found && !stat; i++) {

		stat = XDB_IndexSetItem(XsetupDbCursor, (XUSHORT)i);

		/* in multi-configuration version have to compare CfgID with tmpID*/
		if (stat == X_OK)

			stat = XDB_GetSetNumProp(XsetupDbCursor, E_XSETUP_PROP_ID,0, &tmpID,
				XFALSE);

		/* in multi-configuration version have to compare CfgID with tmpID*/
		if ((stat == X_OK) /*&& (CfgID == tmpID)*/){

			/*get all properties from DB*/

			if (stat == X_OK)
				stat = XDB_GetSetNumProp(XsetupDbCursor, E_XSETUP_PROP_AUDIO_LANG_LEN,
					0, &tempVar,XFALSE);

			if (stat == X_OK)
			{
				stat = XDB_GetSetProp(XsetupDbCursor, E_XSETUP_PROP_AUDIO_LANG_NAME,
					0, &(Setupdiskdata.data.lang.name),tempVar,XFALSE);
			}
			if (stat == X_OK)
			{
				memcpy(&(Setupdiskdata.data.lang.code),
					&(Setupdiskdata.data.lang.name)+XLANGUAGE_LEN,sizeof(XULONG));
			}

			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_LED_MODE,0, &tempVar, XFALSE);
				if (stat == X_OK)
					Setupdiskdata.data.led_mode=(XLED_MODE)tempVar;
			}
			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_DEL_MODE,0, &tempVar, XFALSE);
				if (stat == X_OK)
					Setupdiskdata.data.del_mode=(XDEL_MODE)tempVar;
			}

			if (stat == X_OK)
			{

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_TIME_ZONE,0,
					&(tempVar), XFALSE);
				if(stat==X_OK)
					Setupdiskdata.data.TimeZone=(XDURATION)tempVar;
			}
			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_TIME_BEFORE_RECORD, 0,
					&(tempVar), XFALSE);

				if(stat==X_OK)
					Setupdiskdata.data.TimeBeforeRecord=(XDURATION)tempVar;
			}
			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_REVIEW_BUFFER_LIMIT, 0,
					&(tempVar), XFALSE);

				if(stat==X_OK)
					Setupdiskdata.data.ReviewBufferLimit=(XDURATION)tempVar;
			}
			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_TIME_BEFORE_TUNE, 0,
					&(tempVar), XFALSE);

				if(stat==X_OK)
					Setupdiskdata.data.TimeBeforeTune=(XDURATION)tempVar;
			}
			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_START_RECORD_GUARD_TIME, 0,
					&(tempVar), XFALSE);

				if(stat==X_OK)
					Setupdiskdata.data.StartRecordGuardTime=(XDURATION)tempVar;
			}
			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_END_RECORD_GUARD_TIME, 0,
					&(tempVar), XFALSE);

				if(stat==X_OK)
					Setupdiskdata.data.EndRecordGuardTime=(XDURATION)tempVar;
			}
			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_DISK_TIME_BEFORE_RECORD, 0,
					&(tempVar), XFALSE);

				if(stat==X_OK)
					Setupdiskdata.data.DiskTimeBeforeRecord=(XDURATION)tempVar;
			}
			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_DISK_SIZE_LIMIT, 0,
					&(tempVar), XFALSE);

				if(stat==X_OK)
					Setupdiskdata.data.DiskSizeLimit=(XLONG)tempVar;
			}
			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_ALLOWED_LATENCY, 0,
					&(tempVar), XFALSE);

				if(stat==X_OK)
					Setupdiskdata.data.allowed_latency=(XDURATION)tempVar;
			}
			if (stat == X_OK)

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_MAX_BITRATE, 0,
					&(Setupdiskdata.data.max_bitrate), XFALSE);

			if (stat == X_OK)

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_AVG_BITRATE, 0,
					&(Setupdiskdata.data.avg_bitrate), XFALSE);

			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_NUM_TUNERS, 0,
					&(tempVar), XFALSE);

				if(stat==X_OK)
					Setupdiskdata.data.Num_Tuners=(XUSHORT)tempVar;
			}
			if (stat == X_OK)
			{
				Setupdiskdata.data.delay=300;
			}

			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_VERSION_ID, 0,
					&(tempVar), XFALSE);

				if(stat==X_OK)
					Setupdiskdata.data.VersionID=(XUCHAR)tempVar;
			}

			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
					E_XSETUP_PROP_LAST_PLAYED_PROG, 0,
					&(tempVar), XFALSE);
				if(stat==X_OK)
					Setupdiskdata.data.last_played_prog=(XPROGRAM_ID)tempVar;
			}

			if (stat == X_OK){

				stat = XDB_GetSetNumProp(XsetupDbCursor,
                    E_XSETUP_PROP_CLEANUP_ATTEMPTS, 0,
					&(tempVar), XFALSE);

				if(stat==X_OK)
                    Setupdiskdata.data.cleanup_attempts=(XUCHAR)tempVar;
			}


			Setupdiskdata.StrChecksum =
				XSETUP_calcchecksum ( ((XCHAR *) & (Setupdiskdata.data)),
				(XUCHAR) (sizeof (SETUPDB_init)));

			found = XTRUE;
		}
	}

	XDEBUG_ASSERT(stat != XSTATUS_NOT_INITIALIZED);

	if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();

	if (stat == X_OK)
		stat = lock_stat;

    XDEBUG_HIGH_REPORT_1(0u, "validate db data stat= %d\n", stat);
	return stat;
}
#endif

#ifdef XSETUP_CONFIG_FILE_UPDATE
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_validateDiskData_Old(void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_validateDiskData_Old)

	XSTATUS     ret_stat = X_ERROR;   /* start with fail */
    XTVFSSTATUS lvret;
    XULONG      lv_scum;
	xtvfsFile setupfilemode = 0;

    if (Disk_EXISTS) {
        lvret = XSETUP_OpenSetupFile (&setupfilemode);
        ret_stat = (XSTATUS) lvret;

        if (ret_stat == X_OK) {
            lvret = XTVFS_Read (setupfilemode,
                                ((char *) & Setupdiskdata),
                                (int) (sizeof (SETUPDB)) );
            ret_stat = (XSTATUS) lvret;
        }
        if (ret_stat == (int) (sizeof (SETUPDB)) ) {
            lv_scum = XSETUP_calcchecksum ( ((XCHAR *) & (Setupdiskdata.data)),

                                            (XUCHAR) (sizeof (SETUPDB_init)));

            if (lv_scum == Setupdiskdata.StrChecksum)
                ret_stat = X_OK;
        }
        else
            ret_stat = X_ERROR;

        XDEBUG_HIGH_REPORT_1(0u, "validate disk data 1 ret_stat= %d\n", ret_stat);
        lvret = XTVFS_Close (setupfilemode);
		setupfilemode = 0;
        if (ret_stat == X_OK)
            ret_stat = (XSTATUS) lvret;
    } /* disk exists */

    XDEBUG_HIGH_REPORT_1(0u, "validate disk data 2 ret_stat= %d\n", ret_stat);

    return ret_stat;
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_AppendRec (void)
/*!<
  \Description: Appends empty record to XSETUP DB
  \Parameters:
		In:
  \Returns:
		X_OK if record was added succesfully.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_AppendRec)

	XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    if (stat == X_OK) {
        lock_stat = XSETUP_lock();
        stat = lock_stat;
    }

    /* create new record */
	if (stat == X_OK) {
		stat = XDB_AllocRec( XsetupDbCursor );   /* NEW DB */
	}

    if (lock_stat == X_OK)
        lock_stat = XSETUP_unlock();

    if (stat == X_OK)
        stat = lock_stat;

    return stat;
}

#ifdef XSETUP_CONFIG_FILE_UPDATE
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_WriteFile (void)
/*!<
  \Description: Write the setup information to the disk
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_WriteFile)

	XSTATUS     ret_stat = X_OK;
	xtvfsFile setupfilemode;

	XTVFSSTATUS lvret;

	XBOOL bIsDiskPowerOn;

    /*Calculate check sum to save it in DB*/
	Setupdata.StrChecksum =
        XSETUP_calcchecksum ( ((XCHAR *) & Setupdata.data),
                              (XUCHAR) (sizeof (SETUPDB_init)));
	bIsDiskPowerOn=DISKMON_IsDiskPowerOn();
	if (!bIsDiskPowerOn)
		ret_stat=DISKMON_SetDiskPower(XTRUE);

    if (Disk_EXISTS) {
		/* save changes in old style config file*/
		if (ret_stat == X_OK)
		{
	        lvret = XSETUP_OpenSetupFile (&setupfilemode);
		    ret_stat = (XSTATUS) lvret;
		}

        if (ret_stat == X_OK) {
            lvret = XTVFS_Write (setupfilemode,
                                 (char *) &Setupdata,
                                 (int)sizeof(SETUPDB),
                                 (XTVFS_Trans) -1);

            ret_stat = (XSTATUS) lvret;
            if (ret_stat == (int) (sizeof (SETUPDB)) )
                ret_stat = X_OK;
        }

        lvret = XTVFS_Close (setupfilemode);
		setupfilemode = 0;
    } /* disk exists */

	if ((ret_stat == X_OK) && (!bIsDiskPowerOn))
		DISKMON_SetDiskPower(XFALSE);

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_WriteDB (void)
/*!<
  \Description: Write the setup information to the DB
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_WriteDB)

	XSTATUS     ret_stat = X_OK;
	XULONG  i;
    XUSHORT num;
    XBOOL   found = XFALSE;
    XULONG   tmpID;
	XULONG tempVar;

	XSTATUS lock_stat = X_ERROR;

	XUCHAR lang_data[XLANGUAGE_LEN+sizeof(XULONG)];
	XULONG lang_size=XLANGUAGE_LEN+sizeof(XULONG);
	XUCHAR flags=0;

    /*Calculate check sum to save it in DB*/
	Setupdata.StrChecksum =
        XSETUP_calcchecksum ( ((XCHAR *) & Setupdata.data),
                              (XUCHAR) (sizeof (SETUPDB_init)));

    if (Disk_EXISTS)
	{
		if (ret_stat == X_OK)
		{
            lock_stat = XSETUP_lock();
			ret_stat = lock_stat;
		}

		if (ret_stat == X_OK)
		{
			ret_stat = XDB_IndexGetNumItems(XsetupDbCursor, &num);
		}

		/*loop for looking for particular configuration(for multi config)
		currently we have only one record in DB*/
		for (i = 0; i < num && !found && !ret_stat; i++)
		{

			ret_stat = XDB_IndexSetItem(XsetupDbCursor, (XUSHORT)i);

			/* in multi-configuration version
			have to compare CfgID with tmpID*/
			if (ret_stat == X_OK)

				ret_stat = XDB_GetSetNumProp(XsetupDbCursor, E_XSETUP_PROP_ID,0,
					&tmpID, XFALSE);

			/* in multi-configuration version have to compare CfgID with tmpID*/
			if ((ret_stat == X_OK) /*&& (CfgID == tmpID)*/)
			{
				/*save Setupdata structure and default values for new properties to a database*/
				strcpy((char*)lang_data, (char*)(Setupdata.data.lang.name));

				memcpy(lang_data+XLANGUAGE_LEN,&(Setupdata.data.lang.code),sizeof(XULONG));
                ret_stat=XSETUP_SetPropData(E_XSETUP_PROP_AUDIO_LANG_NAME, lang_data,lang_size);

				if(ret_stat==X_OK)
				{
                    ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_AUDIO_LANG_LEN,    lang_size);
				}
				if(ret_stat==X_OK)
				{
					lang_size = XLANGUAGE_LEN;
                    ret_stat=XSETUP_SetPropData(E_XSETUP_PROP_SUBTITLE_LANG_NAME, lang_data,lang_size);
				}
				if(ret_stat==X_OK)
				{
                    ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_SUBTITLE_LANG_LEN, lang_size);
				}
				if(ret_stat==X_OK)
				{
					/* set E_XSETUP_CLOSED_CAPTIONS and E_XSETUP_REDUNDANT_SUBTITLES flags to XFALSE */
                    ret_stat=XSETUP_SetPropData(E_XSETUP_PROP_FLAGS,&flags,1);
				}
				if(ret_stat==X_OK)
				{
                    ret_stat=XSETUP_SetPropNum(E_XSETUP_PROP_GRACE_PERIOD, EXPIRATION_GRACE_PERIOD);
				}

				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.led_mode;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_LED_MODE,0,
						&(tempVar), XTRUE);
				}
				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.del_mode;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_DEL_MODE,0,
						&(tempVar), XTRUE);
				}

				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.TimeZone;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_TIME_ZONE,0,
						&(tempVar), XTRUE);
				}

				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.TimeBeforeRecord;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_TIME_BEFORE_RECORD, 0,
						&(tempVar), XTRUE);
				}

				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.ReviewBufferLimit;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_REVIEW_BUFFER_LIMIT, 0,
						&(tempVar), XTRUE);
				}

				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.TimeBeforeTune;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_TIME_BEFORE_TUNE, 0,
						&(tempVar), XTRUE);
				}
				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.StartRecordGuardTime;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_START_RECORD_GUARD_TIME, 0,
						&(tempVar), XTRUE);
				}
				if (ret_stat == X_OK)
				{
					tempVar=Setupdata.data.EndRecordGuardTime;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_END_RECORD_GUARD_TIME, 0,
						&(tempVar), XTRUE);
				}
				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.DiskTimeBeforeRecord;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_DISK_TIME_BEFORE_RECORD, 0,
						&(tempVar), XTRUE);
				}

				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.DiskSizeLimit;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_DISK_SIZE_LIMIT, 0,
						&(tempVar), XTRUE);
				}
				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.allowed_latency;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_ALLOWED_LATENCY, 0,
						&(tempVar), XTRUE);
				}
				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.max_bitrate;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_MAX_BITRATE, 0,
						&(tempVar), XTRUE);
				}
				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.avg_bitrate;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_AVG_BITRATE, 0,
						&(tempVar), XTRUE);
				}
				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.Num_Tuners;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_NUM_TUNERS, 0,
						&(tempVar), XTRUE);
				}
				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.VersionID;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_VERSION_ID, 0,
						&(tempVar), XTRUE);
				}
				if (ret_stat == X_OK)
				{
					tempVar=(XULONG)Setupdata.data.last_played_prog;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
						E_XSETUP_PROP_LAST_PLAYED_PROG, 0,
						&(tempVar), XTRUE);
				}
				if (ret_stat == X_OK)
				{
                    tempVar=(XULONG)Setupdata.data.cleanup_attempts;
					ret_stat = XDB_GetSetNumProp(XsetupDbCursor,
                        E_XSETUP_PROP_CLEANUP_ATTEMPTS, 0,
						&(tempVar), XTRUE);
				}

				found = XTRUE;
			}
		}

		XDEBUG_ASSERT(ret_stat != XSTATUS_NOT_INITIALIZED);

		if (lock_stat == X_OK)
            lock_stat = XSETUP_unlock();

		if (ret_stat == X_OK)
			ret_stat = lock_stat;

    } /* disk exists */

    return ret_stat;
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_SetPropNum(_in_ E_XSETUP_PROP prop_num,
								  _in_ const XULONG val)
/*!<
  \Description: Sets numeric property to database
  \Parameters:
      \- prop_num : defines which property we want to set
      \- val :		value, that we want to set
  \Returns:
		X_OK if success, otherwise not X_OK
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetPropNum)

	XSTATUS ret_stat=X_OK;
	XSTATUS lock_stat=X_OK;
	XUSHORT i;
	XUSHORT num=0;
	XULONG tmpCfgID=0;
	XBOOL isAlloc=XFALSE;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

	if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
		ret_stat = lock_stat;
	}

	if (ret_stat == X_OK) {
		ret_stat = XDB_IndexGetNumItems(XsetupDbCursor, &num);
	}
	for (i=0;i<num;i++)
	{
		if (ret_stat == X_OK) {
			ret_stat = XDB_IndexSetItem(XsetupDbCursor, i);
		}

		if (ret_stat == X_OK) {
			ret_stat = XDB_IsAlloc(XsetupDbCursor, &isAlloc);
		}

		if ((ret_stat == X_OK) && (isAlloc == XTRUE)) {

			ret_stat = XDB_GetSetNumProp(XsetupDbCursor, E_XSETUP_PROP_ID,
				0, &tmpCfgID, XFALSE);

			if ((ret_stat == X_OK) && (tmpCfgID==CfgID)){

				ret_stat = XDB_GetSetNumProp(XsetupDbCursor, prop_num, 0,
					(XULONG*)(&val), XTRUE);
				break;
			}
		}
	}

	/* UnLock XSETUP DB */
	if (lock_stat == X_OK) {
        lock_stat = XSETUP_unlock();
	}

	/* Notify to all clients about the property change */
	if((ret_stat == X_OK) )
	{
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		ret_stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
			E_XSETUP_NOTIFY_VALUE_CHANGED, prop_num, 0, &notify_filter_data);
	}

	if (ret_stat == X_OK)
		ret_stat = lock_stat;

	return ret_stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_GetPropNum(_in_ E_XSETUP_PROP prop_num,
								  _out_ XULONG *pVal)
/*!<
  \Description: gts numeric property from database
  \Parameters:
      \- prop_num : defines which property we want to get
      \- pVal :		variable, to which we will get the property
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetPropNum)

	XSTATUS ret_stat=X_OK;
	XSTATUS lock_stat=X_OK;
	XUSHORT i;
	XUSHORT num=0;
	XULONG tmpCfgID=0;
	XBOOL isAlloc=XFALSE;

	if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
		ret_stat = lock_stat;
	}

	if (ret_stat == X_OK) {
		ret_stat = XDB_IndexGetNumItems(XsetupDbCursor, &num);
	}
	for (i=0;i<num;i++)
	{
		if (ret_stat == X_OK) {
			ret_stat = XDB_IndexSetItem(XsetupDbCursor, i);
		}

		if (ret_stat == X_OK) {
			ret_stat = XDB_IsAlloc(XsetupDbCursor, &isAlloc);
		}

		if ((ret_stat == X_OK) && (isAlloc == XTRUE)) {

			ret_stat = XDB_GetSetNumProp(XsetupDbCursor, E_XSETUP_PROP_ID,
				0, &tmpCfgID, XFALSE);

			if ((ret_stat == X_OK) && (tmpCfgID==CfgID)){

				ret_stat = XDB_GetSetNumProp(XsetupDbCursor, prop_num, 0,
					pVal, XFALSE);
				break;
			}
		}
	}

/* commenting it, because for usb dtt XSTATUS_NOT_INITIALIZED is expected 
    XDEBUG_ASSERT(ret_stat != XSTATUS_NOT_INITIALIZED);*/

	/* UnLock XSETUP DB */
	if (lock_stat == X_OK) {
        lock_stat = XSETUP_unlock();
	}

	if (ret_stat == X_OK)
		ret_stat = lock_stat;

	return ret_stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_SetPropData(_in_ E_XSETUP_PROP prop_num,
								   _in_ const XUCHAR *propVal,
								   _in_ const XULONG propLen)
/*!<
  \Description: Stores array of UCHARS in database
  \Parameters:
      \- prop_num : Property that we want to set
      \- propVal :	Data to set
      \- propLen :  Length of data (in UCHARS) to set
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetPropData)

	XSTATUS ret_stat=X_OK;
	XSTATUS lock_stat=X_OK;
	XUSHORT i;
	XUSHORT num=0;
	XULONG tmpCfgID=0;
	XBOOL isAlloc=XFALSE;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

	if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
		ret_stat = lock_stat;
	}


	if (ret_stat == X_OK) {
		ret_stat = XDB_IndexGetNumItems(XsetupDbCursor, &num);
	}
	for (i=0;i<num;i++)
	{
		if (ret_stat == X_OK) {
			ret_stat = XDB_IndexSetItem(XsetupDbCursor, i);
		}

		if (ret_stat == X_OK) {
			ret_stat = XDB_IsAlloc(XsetupDbCursor, &isAlloc);
		}

		if ((ret_stat == X_OK) && (isAlloc == XTRUE)) {

			ret_stat = XDB_GetSetNumProp(XsetupDbCursor, E_XSETUP_PROP_ID,
				0, &tmpCfgID, XFALSE);

			if ((ret_stat == X_OK) && (tmpCfgID==CfgID)){

				ret_stat = XDB_GetSetProp(XsetupDbCursor, prop_num,
					0, (XUCHAR*)propVal, propLen, XTRUE);
				break;
			}
		}
	}

	/* UnLock XSETUP DB */
	if (lock_stat == X_OK) {
        lock_stat = XSETUP_unlock();
	}

	/* Notify to all clients about the property change */
	if(ret_stat == X_OK)
	{
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		ret_stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
			E_XSETUP_NOTIFY_VALUE_CHANGED, prop_num, 0, &notify_filter_data);
	}
	if (ret_stat == X_OK)
		ret_stat = lock_stat;

	return ret_stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_GetPropData(_in_ E_XSETUP_PROP prop_num,
								   _in_ XUCHAR *propVal,
								   _in_ XULONG *propLen)
/*!<
  \Description: Gets array of UCHARS from database
  \Parameters:
      \- prop_num : Property that we want to get
      \- propVal :	variable, to which we will get the data
      \- propLen :	varaible, to which we will get a length of the data
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetPropData)

	XSTATUS ret_stat=X_OK;
	XSTATUS lock_stat=X_OK;
	XUSHORT i;
	XUSHORT num=0;
	XULONG tmpCfgID=0;
	XBOOL isAlloc=XFALSE;

	if (ret_stat == X_OK) {
        lock_stat = XSETUP_lock();
		ret_stat = lock_stat;
	}

	if (ret_stat == X_OK) {
		ret_stat = XDB_IndexGetNumItems(XsetupDbCursor, &num);
	}
	for (i=0;i<num;i++)
	{
		if (ret_stat == X_OK) {
			ret_stat = XDB_IndexSetItem(XsetupDbCursor, i);
		}

		if (ret_stat == X_OK) {
			ret_stat = XDB_IsAlloc(XsetupDbCursor, &isAlloc);
		}

		if ((ret_stat == X_OK) && (isAlloc == XTRUE)) {


			ret_stat = XDB_GetSetNumProp(XsetupDbCursor, E_XSETUP_PROP_ID,
				0, &tmpCfgID, XFALSE);

			if ((ret_stat == X_OK) && (tmpCfgID==CfgID)){

				ret_stat = XDB_GetSetProp(XsetupDbCursor, prop_num,
					0, propVal, *propLen, XFALSE);
				break;
			}
		}
	}

	XDEBUG_ASSERT(ret_stat != XSTATUS_NOT_INITIALIZED);

	/* UnLock XSETUP DB */
	if (lock_stat == X_OK) {
        lock_stat = XSETUP_unlock();
	}

	if (ret_stat == X_OK)
		ret_stat = lock_stat;

	return ret_stat;


}

#ifdef XSETUP_CONFIG_FILE_UPDATE
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_validateSetupData (void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_validateSetupData)

	XULONG  lv_csum;
    XSTATUS disk_stat;
    XSTATUS ret_stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	/* if (memory checksum fail)
             if (disk checksum ok)
                 copy diskdata to memory data
             if (disk_checksum fail)
                 call manual setup  */

    lv_csum = XSETUP_calcchecksum ( ((XCHAR *) & Setupdata.data),
                                    (XUCHAR) (sizeof (SETUPDB_init)));

    if (lv_csum != Setupdata.StrChecksum) {
        disk_stat = XSETUP_validateDiskData_Old();

        if (disk_stat == X_OK)
            memcpy (&Setupdata , &Setupdiskdata
                    , ((XUCHAR) (sizeof (SETUPDB))) );
        else
            ret_stat = XSETUP_manual_setup ();

		if (ret_stat == X_OK) {
            lock_stat = XSETUP_lock();
			ret_stat = lock_stat;
		}
        ret_stat = XSETUP_WriteFile ();
		if (lock_stat == X_OK) {
            lock_stat = XSETUP_unlock();
			ret_stat = lock_stat;
		}

    }
    return X_OK;
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_Print (void)
/*!<
  \Description:
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSETUP_Print)

    XDATA           lang;
    XUCHAR lang_data[XLANGUAGES_MAX_LEN];
    XLED_MODE       led_mode;
    XDEL_MODE       del_mode;
    XLONG           timeZone;
    XULONG			num_Tuners;
    XUCHAR			versionID;
	XDURATION       duration;
	XLONG           diskSizeLimit;
    XULONG          bitrate;
    XPROGRAM_ID      prog;
    XULONG          attempts;
	XULONG			epg_crash_counter;
	XULONG			i;

	XSTATUS ret_stat=X_OK;
	XSTATUS lock_stat = X_ERROR;

	lang.data=lang_data;
	lang.length=XLANGUAGES_MAX_LEN;

	if (ret_stat == X_OK)
	{
        lock_stat = XSETUP_lock();
		ret_stat = lock_stat;
	}
	if(ret_stat==X_OK)
        ret_stat=XSETUP_GetFavoriteAudioLanguage (&lang);

	if(ret_stat==X_OK)
	{
		XDEBUG_HIGH_REPORT_0(0u, "lang.name= ");

		for(i=0;i<XLANGUAGES_MAX_LEN;i++)
		{
			XDEBUG_HIGH_REPORT_1(0u, "%c", lang.data[i]);
		}
		XDEBUG_HIGH_REPORT_0(0u, "\n");

        ret_stat=XSETUP_GetFavoriteSubtitleLanguage (&lang);
	}

	if(ret_stat==X_OK)
	{
		XDEBUG_HIGH_REPORT_0(0u, "lang.name= ");

		for(i=0;i<XLANGUAGES_MAX_LEN;i++)
		{
			XDEBUG_HIGH_REPORT_1(0u, "%c", lang.data[i]);
		}
		XDEBUG_HIGH_REPORT_0(0u, "\n");

        ret_stat=XSETUP_GetLedMode(&led_mode);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "led_mode= %d\n", led_mode);

        ret_stat=XSETUP_GetDeletionMode(&del_mode);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "del_mode= %d\n", del_mode);

        ret_stat=XSETUP_GetTimeZoneParam(&timeZone);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "timeZone= %d\n", timeZone);

		ret_stat=XSETUP_GetNumAvailableTuners(&num_Tuners);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "num_Tuners= %d\n", num_Tuners);

        ret_stat=XSETUP_GetXTVVersionID(&versionID);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "versionID= %d\n", versionID);

        ret_stat=XSETUP_GetReviewBufferDuration (&duration);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "ReviewBufferLimit= %d\n", duration);

        ret_stat=XSETUP_GetTimeBeforeReminder (&duration);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "TimeBeforeTune= %d\n", duration);

        ret_stat=XSETUP_GetTimeBeforeRecord(&duration);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "TimeBeforeRecord= %d\n",duration);

        ret_stat=XSETUP_GetStartRecordGuardTime(
			&duration);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "StartRecordGuardTime= %d\n", duration);

        ret_stat=XSETUP_GetEndRecordGuardTime(
			&duration);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "EndRecordGuardTime= %d\n", duration);

        ret_stat=XSETUP_GetDiskWarningTimeBeforeRecord(
			&duration);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "DiskTimeBeforeRecord= %d\n", duration);

        ret_stat=XSETUP_GetAllowedLatency(&duration);
	}

	if(ret_stat==X_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u, "allowed_latency= %d\n", duration);

        ret_stat=XSETUP_GetDiskSizeLimit(
			&diskSizeLimit);
	}

	if(ret_stat==X_OK)
	{
	    XDEBUG_HIGH_REPORT_1(0u, "diskSizeLimit= %d\n", diskSizeLimit);

        ret_stat=XSETUP_GetDefaultMaxBitrate(&bitrate);
	}

	if(ret_stat==X_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u, "max_bitrate= %d\n", bitrate);

        ret_stat=XSETUP_GetDefaultAverageBitrate(
			&bitrate);
	}

	if(ret_stat==X_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u, "avg_bitrate= %d\n", bitrate);

        ret_stat=XSETUP_GetLastPlayedProg(&prog);
	}

	if(ret_stat==X_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u, "last_played_prog= %d\n", prog);

        ret_stat=XSETUP_GetCleanUpProcessAttempts(&attempts);
	}

	if(ret_stat==X_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u, "Get Number Disk CleanUp Attemps: %d \n", attempts);
		
        ret_stat=XSETUP_GetEPG_CRASH_COUNTER(&epg_crash_counter);
	}
	
	if(ret_stat==X_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u, "Get num of epg crashes: %d \n", epg_crash_counter);
		
	}

	if(lock_stat == X_OK)
        XSETUP_unlock();
	if(ret_stat == X_OK)
		ret_stat = lock_stat;

    return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_SetFatalErrorInfo (XSTATUS fatal_stat)
/*!<
  \Description: set fatal error status
  \Parameters:
		stat - status code of fatal error.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetFatalErrorInfo)

    XSTATUS stat = X_OK;
    /*same state*/
    if (Xsetup_fatal_stat == fatal_stat)
        return stat;
    /*another fatal error*/
    if ((Xsetup_fatal_stat != X_OK) && (fatal_stat != X_OK)) {
        XDEBUG_ERROR_1(0u, "MORE-FATAL-ERROR:[0x%x]\n", fatal_stat);
        return stat;
    }

    if (fatal_stat != X_OK) {
        Xsetup_fatal_stat = fatal_stat;
        XDEBUG_ERROR_1(0u, "QC:FATAL-ERROR:[0x%x]\n", fatal_stat);
		stat = XUTIL_SetFatalErrorInfo (fatal_stat, (XUCHAR *)"XSETUP FATAL");
    }
    else {
        Xsetup_fatal_stat = X_OK;
        XDEBUG_LOW_REPORT_1(0u, "FATAL-SOLVED:[%d]\n", fatal_stat);
    }
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSETUP_GetFatalError (void)
/*!<
  \Description: Returns fatal error status.
  \Parameters:
		- void.
  \Returns: status of fatal error if exist , or X_OK
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetFatalError)

    if (Xsetup_fatal_stat != X_OK) {
        XDEBUG_ERROR_2(0u, "XSETUP IN FATAL ERROR:[%d=0x%x]\n", Xsetup_fatal_stat, Xsetup_fatal_stat);
    }
    return Xsetup_fatal_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetFavoriteEPGLanguage (_in_ XUSHORT lang_index)
{
	XDEBUG_DEFINE_FUNC(XSETUP_SetFavoriteEPGLanguage)
	/* Stub function*/
	XDEBUG_EAPIENTER_1(0u, "(XUSHORT:%d)", lang_index);
	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", X_ERROR);	
	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetFavoriteEPGLanguage (_out_ XUSHORT *lang_index)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetFavoriteEPGLanguage)
	/* Stub function*/
	XDEBUG_EAPIENTER_0(0u, "(void)");
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XUSHORT*:%d)", X_ERROR, *lang_index);		
	return X_ERROR;
}
/*===========================================================================*/
#ifdef XTVSER_FEATURE_DECODER_CONFIG

#define XSETUP_DECODER_CONFIG_FILE                                          "decoder_config.cfg"
#define XSETUP_DECODER_CONFIG_SECTION_NAME                                  "DECODER_CONFIG"
#define XSETUP_DECODER_CONFIG_MAX_DECODERS                                  "MAX_NUM_OF_DECODERS"
#define XSETUP_DECODER_CONFIG_RESERVED_DECODERS                             "DECODERS_RESERVED_FOR_LOCAL_LIVE"
#define XSETUP_DECODER_CONFIG_NO_OF_DECODERS_FOR_TRANSCODING_ACTIVITY       "DECODERS_RESERVED_FOR_TRANSCODING"


PUBFUNC XSTATUS XSETUP_GetMaxNumOfDecoders(_out_ XULONG *p_max_num_of_decoders)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetMaxNumOfDecoders)

	XSTATUS                 ret_stat = X_OK;
    SYSTEMCONFIG_HANDLE     config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    
    /*init system config*/
    if (SYSTEMCONFIG_Init() != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u, "Error: Cannot Init System config ");
        ret_stat = XSTATUS_ERROR;
    }
    /* open the file decoder_config.cfg */
    else if (SYSTEMCONFIG_OpenFile(XSETUP_DECODER_CONFIG_FILE, &config_handle) != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u, "Error: Cannot open systemcommon config file ");
        ret_stat = XSTATUS_ERROR;
    }
    /*read the max decoders value*/
    else if (SYSTEMCONFIG_GetIntegerValue(
                        config_handle,
                        XSETUP_DECODER_CONFIG_SECTION_NAME,
                        XSETUP_DECODER_CONFIG_MAX_DECODERS,
                        (uint32_t*)p_max_num_of_decoders) != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u, "Error: Cannot read max decoders");
        ret_stat = XSTATUS_ERROR;
    }
    
    if (SYSTEMCONFIG_HANDLE_INVALID != config_handle)
    {   /*close the file decoder_config.cfg if it was successfully opened*/
        if (SYSTEMCONFIG_CloseFile(config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            XDEBUG_LOW_REPORT_0(0u, "Error: Cannot close systemcommon config file ");
            ret_stat = XSTATUS_ERROR;
        }
    }
    /*terminate system config*/
    SYSTEMCONFIG_Term();

    XDEBUG_LOW_REPORT_1(0u, "Max decoders = %d \n",*p_max_num_of_decoders);

return ret_stat;      
}
/*===========================================================================*/


PUBFUNC XSTATUS XSETUP_GetNumOfDecodersReservedForLocalLive(_out_ XULONG *p_num_of_reserved_decoders)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetNumOfDecodersReservedForLocalLive)

    XSTATUS                 ret_stat = X_OK;
    SYSTEMCONFIG_HANDLE     config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    
    /*init system config*/
    if (SYSTEMCONFIG_Init() != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u, "Error: Cannot Init System config ");
        ret_stat = XSTATUS_ERROR;
    }
    /* open the file decoder_config.cfg */
    else if (SYSTEMCONFIG_OpenFile(XSETUP_DECODER_CONFIG_FILE, &config_handle) != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u, "Error: Cannot open systemcommon config file ");
        ret_stat = XSTATUS_ERROR;
    }
    /*read the reserved decoders value*/
    else if (SYSTEMCONFIG_GetIntegerValue(
                        config_handle,
                        XSETUP_DECODER_CONFIG_SECTION_NAME,
                        XSETUP_DECODER_CONFIG_RESERVED_DECODERS,
                        (uint32_t*)p_num_of_reserved_decoders) != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u, "Error: Cannot read reserved decoders");
        ret_stat = XSTATUS_ERROR;
    }
    
    if (SYSTEMCONFIG_HANDLE_INVALID != config_handle)
    {   /*close the file decoder_config.cfg if it was successfully opened*/
        if (SYSTEMCONFIG_CloseFile(config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            XDEBUG_LOW_REPORT_0(0u, "Error: Cannot close systemcommon config file ");
            ret_stat = XSTATUS_ERROR;
        }
    }
    /*terminate system config*/
    SYSTEMCONFIG_Term();
    XDEBUG_LOW_REPORT_1(0u, "Reserved decoders = %d \n",*p_num_of_reserved_decoders);

return ret_stat;      
}
/*===========================================================================*/


PUBFUNC XSTATUS XSETUP_GetNumOfDecodersForTranscodingActivity(_out_ XULONG *p_num_of_decoders)
{
	XDEBUG_DEFINE_FUNC(XSETUP_GetNumOfDecodersForTranscodingActivity)

    XSTATUS                 ret_stat = X_OK;
    SYSTEMCONFIG_HANDLE     config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    
    /*init system config*/
    if (SYSTEMCONFIG_Init() != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u, "Error: Cannot Init System config ");
        ret_stat = XSTATUS_ERROR;
    }
    /* open the file decoder_config.cfg */
    else if (SYSTEMCONFIG_OpenFile(XSETUP_DECODER_CONFIG_FILE, &config_handle) != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u, "Error: Cannot open systemcommon config file ");
        ret_stat = XSTATUS_ERROR;
    }
    /*read the decoders for transcoding activity value*/
    else if (SYSTEMCONFIG_GetIntegerValue(
                        config_handle,
                        XSETUP_DECODER_CONFIG_SECTION_NAME,
                        XSETUP_DECODER_CONFIG_NO_OF_DECODERS_FOR_TRANSCODING_ACTIVITY,
                        (uint32_t*)p_num_of_decoders) != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u, "Error: Cannot read decoders for transcoding activity");
        ret_stat = XSTATUS_ERROR;
    }
    
    if (SYSTEMCONFIG_HANDLE_INVALID != config_handle)
    {   /*close the file decoder_config.cfg if it was successfully opened*/
        if (SYSTEMCONFIG_CloseFile(config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            XDEBUG_LOW_REPORT_0(0u, "Error: Cannot close systemcommon config file ");
            ret_stat = XSTATUS_ERROR;
        }
    }
    /*terminate system config*/
    SYSTEMCONFIG_Term();
    XDEBUG_LOW_REPORT_1(0u, "Reserved decoders = %d \n",*p_num_of_decoders);

return ret_stat;      
}
#endif /*XTVSER_FEATURE_DECODER_CONFIG*/
/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetConflictIntervalTime(_in_ XDURATION duration )
{
    XDEBUG_DEFINE_FUNC(XSETUP_SetConflictIntervalTime)

    /* Stub function*/
    XDEBUG_EAPIENTER_0(0u, "(void)");
    XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", X_ERROR);		
    return X_ERROR;   /* returns XERROR as this function is used as dummy to 
    			 support for NGB-H for SCTV Zapper project only 
    			(may be implemented properly in future for 
    			 other projects) */
}
 
/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetConflictIntervalTime(_out_ XDURATION *duration )
{
    XDEBUG_DEFINE_FUNC(XSETUP_GetConflictIntervalTime)

    /* Stub function*/
    XDEBUG_EAPIENTER_0(0u, "(void)");
    XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XDURATION*:%d)", X_ERROR, *duration);	
    return X_ERROR;   /* returns XERROR as this function is used as dummy to 
    			 support for NGB-H for SCTV Zapper project only 
    			(may be implemented properly in future for 
    			 other projects) */

}
/*===========================================================================*/

PUBFUNC XSTATUS XSETUP_GetTunerReservedForLive(_out_ XBOOL *is_tuner_reserved) {
   XDEBUG_DEFINE_FUNC(XSETUP_GetTunerReservedForLive)
   XSTATUS ret_stat = X_ERROR;

   XDEBUG_EAPIENTER_0(0u, "(void)");

   if(is_tuner_reserved)
   {
       *is_tuner_reserved = gs_live_tuner_reserved;
       ret_stat           = X_OK;
   }

   XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XBOOL*:%d)", ret_stat, *is_tuner_reserved);
   return ret_stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS XSETUP_SetTunerReservedForLive(_in_ XBOOL is_tuner_reserved) {
   XDEBUG_DEFINE_FUNC(XSETUP_SetTunerReservedForLive)
   XSTATUS ret_stat  = X_OK;

   XDEBUG_EAPIENTER_1(0u, "(XBOOL:%d)", is_tuner_reserved);

   gs_live_tuner_reserved = is_tuner_reserved;

   XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", ret_stat);
   return ret_stat;
}

