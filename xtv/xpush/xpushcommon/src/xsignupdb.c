/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  criddb
*  Author              :
*  Originated          :  01/02/02 5:50p
*
*  Description         : CRID Database API
*					   :
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 33 $$Author: Mfriedma $$Date: 10/04/04 12:21p $
*
******************************************************************************/


/****************************************************************
Notes:
1-#ifdef XSIGNUP_CURSOR_PER_INDEX - if we need few indexes then its better be done same as psc.
if only one filter / sort - use just one index.
 */


#include "xpushcommon_common.h"

#ifdef XTVSER_FEATURE_EMD_SUPPORT
#include "system_common.h"
#include "type.h"
#include "dp_api.h"
#include "apitype.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"


#endif


#define SIGNUP_BOOLS_SIZE       (4)		/*size of bytes for booleans properties= 4 (bits per byte)*this size*/

/*old
-the ram size and the crid size might have changed-but-since all properties names changed-don't know how to relate to it
*/
/*old manrec projects have manrec properties before*/
#ifdef XPUSH_CONFIG_DIRECTTV_FAMILY
#define XPUSH_CONFIG_OLD_MANREC_PROJECTS
#elif defined XTVSER_CONFIG_PROJECT_SKYLA
#define XPUSH_CONFIG_OLD_MANREC_PROJECTS
#endif


typedef enum {
		E_XSIGNUP_INTERNAL_PROP_AUTO_ID,
		E_XSIGNUP_INTERNAL_PROP_BIT_MASK,
		E_XSIGNUP_INTERNAL_PROP_BOOKING_TIME,
		E_XSIGNUP_INTERNAL_PROP_EXPIRE_TIME_OLD,
		E_XSIGNUP_INTERNAL_PROP_BRANDING_ID,
		E_XSIGNUP_INTERNAL_PROP_RESERVED,
		E_XSIGNUP_INTERNAL_PROP_START_EXT,
		E_XSIGNUP_INTERNAL_PROP_END_EXT,
		E_XSIGNUP_INTERNAL_PROP_DISK_QUOTA,
		E_XSIGNUP_INTERNAL_PROP_NUM_CONTENT,
		E_XSIGNUP_INTERNAL_PROP_PRIV_DATA_DISK,

		E_XSIGNUP_INTERNAL_PROP_CRID,
		E_XSIGNUP_INTERNAL_PROP_HASHED_CRID,
		E_XSIGNUP_INTERNAL_PROP_SHORT_NAME,
		E_XSIGNUP_INTERNAL_PROP_BOOKING_DELETION_CRITERIA,
		E_XSIGNUP_INTERNAL_PROP_PLANNER_VISIBILITY,
		E_XSIGNUP_INTERNAL_PROP_DELETION_ACTION,
		E_XSIGNUP_INTERNAL_PROP_SIGNUP_VISIBILITY_FLAGS,
		E_XSIGNUP_INTERNAL_PROP_BOOKING_PLAY_FLAGS,
		E_XSIGNUP_INTERNAL_PROP_DONT_BOOK_CRITERIA,
		E_XSIGNUP_INTERNAL_PROP_TYPE,
		E_XSIGNUP_INTERNAL_PROP_BOOKING_PRIORITY,
		E_XSIGNUP_INTERNAL_PROP_BOOKING_STRATEGY,
		E_XSIGNUP_INTERNAL_PROP_BOOKING_SAVE,
		E_XSIGNUP_INTERNAL_PROP_HISTORY_STATE,
#ifdef XPUSH_CONFIG_OLD_MANREC_PROJECTS
		E_XSIGNUP_INTERNAL_PROP_MANREC_TIME,
		E_XSIGNUP_INTERNAL_PROP_MANREC_DURATION,
		E_XSIGNUP_INTERNAL_PROP_MANREC_LOCATOR,
		E_XSIGNUP_INTERNAL_PROP_MANREC_REOCCUR,
#endif /*XPUSH_CONFIG_OLD_MANREC_PROJECTS*/
		E_XSIGNUP_INTERNAL_PROP_CRIDRES_STATE,
		E_XSIGNUP_INTERNAL_PROP_BOOLS,
		E_XSIGNUP_INTERNAL_PROP_PRIV_DATA_RAM,
		E_XSIGNUP_INTERNAL_PROP_LONG_NAME,
		E_XSIGNUP_INTERNAL_PROP_SIGNUP_DELETION_FLAGS,
#ifndef XPUSH_CONFIG_OLD_MANREC_PROJECTS
		E_XSIGNUP_INTERNAL_PROP_MANREC_TIME,
		E_XSIGNUP_INTERNAL_PROP_MANREC_DURATION,
		E_XSIGNUP_INTERNAL_PROP_MANREC_LOCATOR,
		E_XSIGNUP_INTERNAL_PROP_MANREC_REOCCUR,
#endif/*XPUSH_CONFIG_OLD_MANREC_PROJECTS*/
		E_XSIGNUP_INTERNAL_PROP_EXPIRE_TIME,
		E_XSIGNUP_INTERNAL_PROP_SUPPORTED_FEATURES,
		E_XSIGNUP_INTERNAL_PROP_DELETION_ACTION_ON_ROLLBACK,
		E_XSIGNUP_INTERNAL_PROP_MANREC_RES_UL1,
		E_XSIGNUP_INTERNAL_PROP_MANREC_RES_UL2,
		E_XSIGNUP_INTERNAL_PROP_MANREC_RES_UL3,
		E_XSIGNUP_INTERNAL_PROP_MANREC_RES_UL4,
		E_XSIGNUP_INTERNAL_PROP_MANREC_REOCCUR_SELECT_DAYS,
		E_XSIGNUP_INTERNAL_PROP_MANREC_RES2,
		E_XSIGNUP_INTERNAL_PROP_MANREC_RES3,
		E_XSIGNUP_INTERNAL_PROP_MANREC_RES4,
		E_XSIGNUP_INTERNAL_PROP_MANREC_RES5,
		E_XSIGNUP_INTERNAL_PROP_MANREC_RES6,
		E_XSIGNUP_INTERNAL_PROP_MANREC_RES7,
		E_XSIGNUP_INTERNAL_PROP_MANREC_RES8,
		/*NA@added for PR7*/
		E_XSIGNUP_INTERNAL_PROP_REMOVE_GENRE,
		/* -- End of change -- */
		E_XSIGNUP_INTERNAL_PROP_UTC_OFFSET_LAST_BOOK,
		E_XSIGNUP_INTERNAL_PROP_PARTIAL_CHUNK_POLICY,
		E_XSIGNUP_INTERNAL_PROP_XTAG_HANDLE,
		E_XSIGNUP_INTERNAL_PROP_TRANSCODE_PROFILES,
        E_XSIGNUP_INTERNAL_PROP_EPISODE_START_TIME,
        E_XSIGNUP_INTERNAL_PROP_MEDIA_URL,
		E_XSIGNUP_INTERNAL_PROP_LAST
} E_XSIGNUP_INTERNAL_PROP;

static 	XDB_PROP props[] = {
		{ E_XSIGNUP_INTERNAL_PROP_AUTO_ID,								XDB_PROP_ULONG  | XDB_PROP_SEQ | XDB_PROP_PRIMARY		,	1 },
	/*!!!!!!!NOT IMLEMENTED YET mika:this will cause a problem when passing real null map to new because it was ulong on size 1*/
		{ E_XSIGNUP_INTERNAL_PROP_BIT_MASK,								XDB_PROP_ULONG  | XDB_PROP_NULLMAP | XDB_PROP_PRIMARY	,	2 },
		{ E_XSIGNUP_INTERNAL_PROP_BOOKING_TIME,							XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		/*[MF@NDS, 30/03/08] added for MOR - to avoid adding manrec crids to cridres when doing rollback*/
		{ E_XSIGNUP_INTERNAL_PROP_EXPIRE_TIME_OLD,						XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_BRANDING_ID,							XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_RESERVED,								XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_START_EXT,							XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_END_EXT,								XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_DISK_QUOTA,							XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1},
		{ E_XSIGNUP_INTERNAL_PROP_NUM_CONTENT,							XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1},
		{ E_XSIGNUP_INTERNAL_PROP_PRIV_DATA_DISK,						XDB_PROP_UCHAR							,  XSIGNUP_PRIV_DISK_SIZE },
#ifdef XPUSH_CONFIG_SKY_FAMILY
		{ E_XSIGNUP_INTERNAL_PROP_CRID,									XDB_PROP_UCHAR	| XDB_PROP_STRING  | XDB_PROP_PRIMARY	, CRID_BUF_DB_SIZE},
#else
		{ E_XSIGNUP_INTERNAL_PROP_CRID,									XDB_PROP_UCHAR	| XDB_PROP_STRING  	, CRID_BUF_DB_SIZE},
#endif
		{ E_XSIGNUP_INTERNAL_PROP_HASHED_CRID,							XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },

		{ E_XSIGNUP_INTERNAL_PROP_SHORT_NAME,							XDB_PROP_UCHAR	| XDB_PROP_STRING | XDB_PROP_PRIMARY	, SIGNUP_SHORT_NAME_SIZE},
		{ E_XSIGNUP_INTERNAL_PROP_BOOKING_DELETION_CRITERIA,			XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_PLANNER_VISIBILITY,					XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_DELETION_ACTION,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_SIGNUP_VISIBILITY_FLAGS,				XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_BOOKING_PLAY_FLAGS,					XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },

		{ E_XSIGNUP_INTERNAL_PROP_DONT_BOOK_CRITERIA,					XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },

		{ E_XSIGNUP_INTERNAL_PROP_TYPE,									XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_BOOKING_PRIORITY,						XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,   1 },
		{ E_XSIGNUP_INTERNAL_PROP_BOOKING_STRATEGY,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_BOOKING_SAVE,							XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_HISTORY_STATE,						XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },

#ifdef XPUSH_CONFIG_OLD_MANREC_PROJECTS
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_TIME,							XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,   1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_DURATION,						XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,   1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_LOCATOR,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,   SIGNUP_XLOCATOR_SIZE },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_REOCCUR,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,   MANREC_REOCCUR_SIZE },
#endif /*XPUSH_CONFIG_OLD_MANREC_PROJECTS*/
		{ E_XSIGNUP_INTERNAL_PROP_CRIDRES_STATE,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1},
		{ E_XSIGNUP_INTERNAL_PROP_BOOLS,								XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						, SIGNUP_BOOLS_SIZE },
		{ E_XSIGNUP_INTERNAL_PROP_PRIV_DATA_RAM,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						, XSIGNUP_PRIV_RAM_SIZE },
		{ E_XSIGNUP_INTERNAL_PROP_LONG_NAME,							XDB_PROP_UCHAR	| XDB_PROP_STRING						, SIGNUP_LONG_NAME_SIZE},
		{ E_XSIGNUP_INTERNAL_PROP_SIGNUP_DELETION_FLAGS,				XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },

#ifndef XPUSH_CONFIG_OLD_MANREC_PROJECTS
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_TIME,							XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,   1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_DURATION,						XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,   1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_LOCATOR,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,   SIGNUP_XLOCATOR_SIZE },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_REOCCUR,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,   MANREC_REOCCUR_SIZE },
#endif /*XPUSH_CONFIG_OLD_MANREC_PROJECTS*/
		{ E_XSIGNUP_INTERNAL_PROP_EXPIRE_TIME,							XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_SUPPORTED_FEATURES,					XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_DELETION_ACTION_ON_ROLLBACK,			XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },

		{ E_XSIGNUP_INTERNAL_PROP_MANREC_RES_UL1,					XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_RES_UL2,					XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_RES_UL3,					XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_RES_UL4,					XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },

		{ E_XSIGNUP_INTERNAL_PROP_MANREC_REOCCUR_SELECT_DAYS,		XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_RES2,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_RES3,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_RES4,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_RES5,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_RES6,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_RES7,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_MANREC_RES8,						XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	1 },
		/*NA@added for PR7*/
       	{ E_XSIGNUP_INTERNAL_PROP_REMOVE_GENRE,                     XDB_PROP_UCHAR	| XDB_PROP_PRIMARY                      ,	1 },
/* -- End of change -- */
		{ E_XSIGNUP_INTERNAL_PROP_UTC_OFFSET_LAST_BOOK, 			XDB_PROP_LONG	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_PARTIAL_CHUNK_POLICY,				XDB_PROP_USHORT	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_XTAG_HANDLE,						XDB_PROP_USHORT	| XDB_PROP_PRIMARY						,	1 },
		{ E_XSIGNUP_INTERNAL_PROP_TRANSCODE_PROFILES,				XDB_PROP_UCHAR	| XDB_PROP_PRIMARY						,	MAX_TRANSCODE_PROFILES * sizeof(XULONG) },
        { E_XSIGNUP_INTERNAL_PROP_EPISODE_START_TIME,               XDB_PROP_ULONG  | XDB_PROP_PRIMARY                      ,   1 },
        { E_XSIGNUP_INTERNAL_PROP_MEDIA_URL,                        XDB_PROP_UCHAR  | XDB_PROP_STRING                      ,   SIGNUP_MEDIA_URL_SIZE },
	};

/*tables*/
static XDB_TABLE_INIT tbl_init[] = {
		{
			TBL_XSIGNUP,			/* XUSHORT		index;			*/
			XSIGNUP_DB_VERSION,		/* XULONG		schema;			*/
			"signup.dbf",			/* XSTRING		filename;		*/
			XELEMENTS(props),		/* XUCHAR		num_props;		*/
			props,					/* TBL_PROP		*props;			*/
			XSIGNUP_DB_MAX_RECORDS,	/* XSHORT		max_records;	*/
			6,						/* XSHORT		max_cached;		*/
			0,
			XSIGNUP_DB_MAX_CLIENTS,	/* XUCHAR		max_listeners;	*/
			XTRUE,
			  XDB_TYPE_FLAT
		}
	};

/* the following are commented out for warning removal*/
/*static	char sort1[] = {'P' ,E_XSIGNUP_INTERNAL_PROP_BOOKING_PRIORITY,0};*/
/*static	char sort2[] = {'P' ,E_XSIGNUP_INTERNAL_PROP_AUTO_ID,	0};*/

static	XDB_INDEX_INIT Index_init [XSIGNUP_DB_MAX_INDEXES] ;
static	XBOOL IndexFreeList       [XSIGNUP_DB_MAX_INDEXES];



static	XDB_INIT Db_init	= {
		XDB_SIGNUP,				/* XUSHORT		id;			    */
		0,						/* XULONG		version;		*/
		tbl_init,				/* TBL_INIT		*Db_inits;		*/
		XELEMENTS(tbl_init),	/* XUSHORT		num_tables;		*/
		Index_init,				/* INDEX_INIT	*Index_inits;	*/
		XELEMENTS(Index_init),	/* XUSHORT		num_indexes;	*/
		XSIGNUP_DB_MAX_CURSORS,	/* XUSHORT		num_cursors;	*/
		XSIGNUP_DB_MAX_CLIENTS,	/* XUSHORT		num_clients;	*/
		NULL,					/* TRANS_INIT	trans_init;		*/
		XSIGNUP_DB_MAX_LOCK,	/* XLONG		max_lock_milli; */
		XSIGNUP_DB_FLUSH		/* XLONG		flush_milli;    */
};

typedef enum _E_XSIGNUP_BOOL_PROP {
	E_XSIGNUP_BOOL_PROP_NONE=0,
	E_XSIGNUP_BOOL_PROP_TEMP=E_XSIGNUP_BOOL_PROP_NONE,
	E_XSIGNUP_BOOL_PROP_RESOLVE,
	E_XSIGNUP_BOOL_PROP_DELETED,
#ifdef XPUSH_CONFIG_OLD_MANREC_PROJECTS
	E_XSIGNUP_BOOL_PROP_MANREC,
#endif /*XPUSH_CONFIG_OLD_MANREC_PROJECTS*/
	E_XSIGNUP_BOOL_PROP_IS_GUARD_TIME_ON,			/* XBOOL - is GuardTime used*/
	E_XSIGNUP_BOOL_PROP_IS_GT_AUTOMATIC_MODE_ON,		/* XBOOL -is automatic mode of GT is used*/
	E_XSIGNUP_BOOL_PROP_IS_RECORD_LED_ON,			/* XBOOL -is record led on when contnent is recorded*/
	E_XSIGNUP_BOOL_PROP_IS_ACTIVE,/* XBOOL -Reserved for future use*/
#ifndef XPUSH_CONFIG_OLD_MANREC_PROJECTS
	E_XSIGNUP_BOOL_PROP_MANREC,
#endif /*XPUSH_CONFIG_OLD_MANREC_PROJECTS*/
	E_XSIGNUP_BOOL_PROP_REPLACE_SUSPENDED_POLICY,
	E_XSIGNUP_BOOL_PROP_REDUCED_RESOLUTION_WINDOW,
	E_XSIGNUP_BOOL_PROP_IS_PARENTAL_LOCK,
	E_XSIGNUP_BOOL_PROP_IS_TRANSCODE,			/* XBOOL - TRUE means signup is transcode */
	E_XSIGNUP_BOOL_PROP_IS_TEMP_TRANSCODE_ADD,  /* XBOOL - TRUE means signup is in addition of transcode items*/
	E_XSIGNUP_BOOL_PROP_IS_TEMP_TRANSCODE_DEL, /* XBOOL - TRUE means signup is in deletion of transcode items*/
	E_XSIGNUP_BOOL_PROP_LAST
}E_XSIGNUP_BOOL_PROP;

typedef struct _SIGNUP_BOOL_PROP_INFO {
	E_XSIGNUP_PROP			prop;
	E_XSIGNUP_BOOL_PROP		bool_prop;
} SIGNUP_BOOL_PROP_INFO;

typedef struct _SIGNUP_PROP_INFO {
	E_XSIGNUP_PROP			prop;
	E_XSIGNUP_INTERNAL_PROP	int_prop;
} SIGNUP_PROP_INFO;


#define SIGNUP_BOOL_PROP_LIST_SIZE   (E_XSIGNUP_BOOL_PROP_LAST)
static SIGNUP_BOOL_PROP_INFO bool_prop_list [SIGNUP_BOOL_PROP_LIST_SIZE]={
	{ E_XSIGNUP_PACK_PROP_TEMP,				E_XSIGNUP_BOOL_PROP_TEMP},
	{ E_XSIGNUP_PROP_RESOLVE,				E_XSIGNUP_BOOL_PROP_RESOLVE},
	{ E_XSIGNUP_PACK_PROP_DELETED,			E_XSIGNUP_BOOL_PROP_DELETED},
	{ E_XSIGNUP_PACK_PROP_MANREC,			E_XSIGNUP_BOOL_PROP_MANREC},
	{ E_XSIGNUP_PROP_IS_GUARD_TIME_ON,			E_XSIGNUP_BOOL_PROP_IS_GUARD_TIME_ON},
	{ E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON,	E_XSIGNUP_BOOL_PROP_IS_GT_AUTOMATIC_MODE_ON},
	{E_XSIGNUP_PROP_IS_RECORD_LED_ON,			E_XSIGNUP_BOOL_PROP_IS_RECORD_LED_ON},
	{E_XSIGNUP_PROP_IS_ACTIVE,					E_XSIGNUP_BOOL_PROP_IS_ACTIVE},
	{E_XSIGNUP_PROP_REPLACE_SUSPENDED_POLICY,	E_XSIGNUP_BOOL_PROP_REPLACE_SUSPENDED_POLICY},
	{E_XSIGNUP_PROP_REDUCED_RESOLUTION_WINDOW,  E_XSIGNUP_BOOL_PROP_REDUCED_RESOLUTION_WINDOW},
	{E_XSIGNUP_PROP_IS_PARENTAL_LOCK,			E_XSIGNUP_BOOL_PROP_IS_PARENTAL_LOCK},
	{E_XSIGNUP_PROP_IS_TRANSCODE,				E_XSIGNUP_BOOL_PROP_IS_TRANSCODE},
	{E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_ADD, 		E_XSIGNUP_BOOL_PROP_IS_TEMP_TRANSCODE_ADD},
	{E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_DEL,		E_XSIGNUP_BOOL_PROP_IS_TEMP_TRANSCODE_DEL}
};


#define SIGNUP_PROP_LIST_SIZE (E_XSIGNUP_PACK_PROP_LAST-SIGNUP_BOOL_PROP_LIST_SIZE)
static SIGNUP_PROP_INFO prop_list [SIGNUP_PROP_LIST_SIZE]={
	{ E_XSIGNUP_PROP_AUTO_ID,						E_XSIGNUP_INTERNAL_PROP_AUTO_ID},
	{ E_XSIGNUP_PROP_CRID,							E_XSIGNUP_INTERNAL_PROP_CRID},
	{ E_XSIGNUP_PROP_TYPE,							E_XSIGNUP_INTERNAL_PROP_TYPE},
	{ E_XSIGNUP_PROP_BRANDING_ID,					E_XSIGNUP_INTERNAL_PROP_BRANDING_ID},
	{ E_XSIGNUP_PROP_SHORT_NAME,					E_XSIGNUP_INTERNAL_PROP_SHORT_NAME},
	{ E_XSIGNUP_PROP_BOOKING_TIME,					E_XSIGNUP_INTERNAL_PROP_BOOKING_TIME},
	{ E_XSIGNUP_PROP_EXPIRE_TIME,					E_XSIGNUP_INTERNAL_PROP_EXPIRE_TIME},
	{ E_XSIGNUP_PROP_DELETION_ACTION,				E_XSIGNUP_INTERNAL_PROP_DELETION_ACTION},
	{ E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,		E_XSIGNUP_INTERNAL_PROP_BOOKING_DELETION_CRITERIA},
	{ E_XSIGNUP_PROP_BOOKING_PRIORITY,				E_XSIGNUP_INTERNAL_PROP_BOOKING_PRIORITY},
	{ E_XSIGNUP_PROP_DISK_QUOTA,					E_XSIGNUP_INTERNAL_PROP_DISK_QUOTA},
	{ E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,		E_XSIGNUP_INTERNAL_PROP_SIGNUP_VISIBILITY_FLAGS},
	{ E_XSIGNUP_PROP_PLANNER_VISIBILITY,			E_XSIGNUP_INTERNAL_PROP_PLANNER_VISIBILITY},
	{ E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,			E_XSIGNUP_INTERNAL_PROP_BOOKING_PLAY_FLAGS},
	{ E_XSIGNUP_PROP_START_EXT,						E_XSIGNUP_INTERNAL_PROP_START_EXT},
	{ E_XSIGNUP_PROP_END_EXT,						E_XSIGNUP_INTERNAL_PROP_END_EXT},
	{ E_XSIGNUP_PROP_DONT_BOOK_CRITERIA,			E_XSIGNUP_INTERNAL_PROP_DONT_BOOK_CRITERIA},
	{ E_XSIGNUP_PROP_NUM_CONTENT,					E_XSIGNUP_INTERNAL_PROP_NUM_CONTENT},
	{ E_XSIGNUP_PROP_BOOKING_STRATEGY,				E_XSIGNUP_INTERNAL_PROP_BOOKING_STRATEGY},
	{ E_XSIGNUP_PROP_BOOKING_SAVE,							E_XSIGNUP_INTERNAL_PROP_BOOKING_SAVE},
	{ E_XSIGNUP_PROP_HISTORY_STATE,					E_XSIGNUP_INTERNAL_PROP_HISTORY_STATE},
	{ E_XSIGNUP_PROP_PRIV_DATA_DISK,				E_XSIGNUP_INTERNAL_PROP_PRIV_DATA_DISK},
	{ E_XSIGNUP_PROP_PRIV_DATA_RAM,					E_XSIGNUP_INTERNAL_PROP_PRIV_DATA_RAM},
	{ E_XSIGNUP_PACK_PROP_HASHED_CRID,				E_XSIGNUP_INTERNAL_PROP_HASHED_CRID},
	{ E_XSIGNUP_PACK_PROP_MANREC_TIME,				E_XSIGNUP_INTERNAL_PROP_MANREC_TIME},
	{ E_XSIGNUP_PACK_PROP_MANREC_DURATION,			E_XSIGNUP_INTERNAL_PROP_MANREC_DURATION},
	{ E_XSIGNUP_PACK_PROP_MANREC_LOCATOR,			E_XSIGNUP_INTERNAL_PROP_MANREC_LOCATOR},
	{ E_XSIGNUP_PACK_PROP_MANREC_REOCCUR,			E_XSIGNUP_INTERNAL_PROP_MANREC_REOCCUR},

	{ E_XSIGNUP_PACK_PROP_CRIDRES_STATE,			E_XSIGNUP_INTERNAL_PROP_CRIDRES_STATE},
	{ E_XSIGNUP_PROP_LONG_NAME,						E_XSIGNUP_INTERNAL_PROP_LONG_NAME},
/* [SY@NDS, 30/06/05] Added for SkyLA */
	{E_XSIGNUP_PACK_PROP_SIGNUP_DELETION_FLAGS,	E_XSIGNUP_INTERNAL_PROP_SIGNUP_DELETION_FLAGS},
/*[MF@NDS, 30/03/08] added for MOR - to avoid adding manrec crids to cridres when doing rollback*/
	{E_XSIGNUP_PACK_PROP_EXPIRE_TIME_OLD,			E_XSIGNUP_INTERNAL_PROP_EXPIRE_TIME_OLD},
	{ E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK,		E_XSIGNUP_INTERNAL_PROP_UTC_OFFSET_LAST_BOOK},
	{E_XSIGNUP_PROP_SUPPORTED_FEATURES,				E_XSIGNUP_INTERNAL_PROP_SUPPORTED_FEATURES},
	{E_XSIGNUP_PROP_DELETION_ACTION_ON_ROLLBACK,	E_XSIGNUP_INTERNAL_PROP_DELETION_ACTION_ON_ROLLBACK},
	{E_XSIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS,		E_XSIGNUP_INTERNAL_PROP_MANREC_REOCCUR_SELECT_DAYS},

	{E_XSIGNUP_PROP_PARTIAL_CHUNK_POLICY,			E_XSIGNUP_INTERNAL_PROP_PARTIAL_CHUNK_POLICY},
	{E_XSIGNUP_PROP_XTAG_HANDLE,					E_XSIGNUP_INTERNAL_PROP_XTAG_HANDLE},
	{E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,		E_XSIGNUP_INTERNAL_PROP_TRANSCODE_PROFILES},
	{E_XSIGNUP_PROP_EPISODE_START_TIME,			    E_XSIGNUP_INTERNAL_PROP_EPISODE_START_TIME},
	{E_XSIGNUP_PROP_MEDIA_URL,			            E_XSIGNUP_INTERNAL_PROP_MEDIA_URL}
};

/*warning removal - variable not in use*/
/*static XDB_CLIENT *this_client;*/ /*currentlly-the only client of the xsignup db*/

/* [SY@NDS, 30/06/05] Added for SkyLA */
/*****************************************************************************\
\Extern Functions
\*****************************************************************************/
/* TODO: This declaration shall be removed once these functions are exported to
* the XTVSer/inc library */
/*---------------------------------------------------------------------------*/
extern XSTATUS XDB_IndexSetFirst( XDB_CURSOR *cursor );
/*---------------------------------------------------------------------------*/
extern XSTATUS XDB_IndexSetLast( XDB_CURSOR *cursor );
/*---------------------------------------------------------------------------*/

/*****************************************************************************\
\Functions Declarations
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
XSTATUS XSIGNUP_DB_ConvertBoolProp (E_XSIGNUP_PROP ext_prop,E_XSIGNUP_BOOL_PROP *in_prop);
/*---------------------------------------------------------------------------*/
XSTATUS XSIGNUP_DB_ConvertProp (E_XSIGNUP_PROP ext_prop,E_XSIGNUP_INTERNAL_PROP *in_prop);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_DB_FreeIndex(XUSHORT xindex);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_DB_AllocIndex(XUSHORT *xindex);
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_DB_Set_Filter_Sort(XSIGNUP_DB_CURSOR db_cursor,
									  XSIGNUP_LIST_FILTER_FUNC filter,
									  XSIGNUP_LIST_SORT_FUNC sort);
/*---------------------------------------------------------------------------*/
XSTATUS XSIGNUP_DB_SetRamPrivBit ( XSIGNUP_DB_CURSOR signup_list_cursor,
							 XULONG bitnum,
							 XBOOL val);
/*---------------------------------------------------------------------------*/
XSTATUS XSIGNUP_DB_GetRamPrivBit ( XSIGNUP_DB_CURSOR signup_list_cursor,
							 	  XULONG bitnum,
								  XBOOL *val);
/*---------------------------------------------------------------------------*/

#define XSIGNUP_DB_ILLEGAL			((XSIGNUP_DB_CURSOR)-1)

#define CHECK_SIGNUP_HANDLE(x)	if ((x.row==XSIGNUP_ILLEGAL_ROW)||(x.id==XSIGNUP_ILLEGAL_ID)) return (W_XDB_INVALID_INDEX);

#define FIX_XSIGNUP_HANDLE(x)		if (stat!=X_OK) {(x->row)=XSIGNUP_ILLEGAL_ROW;(x->id)=XSIGNUP_ILLEGAL_ID;}

/*warning removal - variable not in use*/
/*static XDB_CLIENT *this_client;*/ /*currentlly-the only client of the xsignup db*/

static void	*Xsignup_db_sem = NULL;		// semaphore for access to XINFO globals


static XBOOL		IndexFreeList[XSIGNUP_DB_MAX_INDEXES];

#define XSIGNUP_DB_CURSOR_CAST (XDB_CURSOR *)db_cursor

#ifdef XTVSER_FEATURE_EMD_SUPPORT
/*PVRDB session handle*/
XULONG  PVRDB_SignUpSessionHandle = DBP_INVALID_SESSION_HANDLE ;

PUBFUNC XSTATUS XSIGNUP_GetDP_SessionHandle(XULONG *sessionHdl);
PRVFUNC XSTATUS XSIGNUP_PropertyUpdateSignupDB ( _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
 _in_ E_XSIGNUP_PROP	ext_prop,
		void* data);
#endif

XDEBUG_DEFINE_FILE(__FILE__, XPSH)

/*=====================================================================
CRIDDB Functions
=============================================================*/
/*---------------------------
lock db
-------------------------*/
XSTATUS XSIGNUP_DB_ReadLock (_in_ XSIGNUP_DB_CLIENT client){
	XSTATUS stat=X_OK;
	/*Not using read lock since read lcok calls another semaphore
	every time we do get/set prop*/
	//stat=XDB_ReadLock (client);
	stat=XSIGNUP_DB_WriteLock (client);
	return stat;
}
/*---------------------------
unlock db
-------------------------*/
XSTATUS XSIGNUP_DB_ReadUnlock (_in_ XSIGNUP_DB_CLIENT client){
	XSTATUS stat=X_OK;
	/*Not using read lock since read lcok calls another semaphore
	evry time we do get/set prop*/
	//stat=XDB_ReadUnlock (client);
	stat=XSIGNUP_DB_WriteUnlock (client);
	return stat;
}
/*---------------------------
lock db
-------------------------*/
XSTATUS XSIGNUP_DB_WriteLock (_in_ XSIGNUP_DB_CLIENT client){

	XSTATUS stat=X_OK;
	XSIGNUP_OBJ *this;   	    /* this object */
	this = XSIGNUP_GetThis ();

#ifdef XTVSER_FEATURE_EMD_SUPPORT
	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_WriteLock)
	XSTATUS pvrDbSessionStat = X_OK;
	XBOOL lock_stat ;
	XBOOL modified_lock_stat ;
#endif

	/* [YS@NDS, 24/07/06]CQ 101451.
	* The signup database should use the same lock as the PSC catalog:
	* There have been several cases of deadlock in the box because the EPGE locked
	* the PSC catalog and then tried to lock the SIGNUP database, whereas XPUSH always
	* locks XSIGNUP first and then XCATALOG. However, there is no good reason for having
	* two separate locks in the first place. There isn't any case where anyone locks
	* XSIGNUP alone for any significant amount of time.
	* Also, these are logically two tables in one database
	*/
	stat = XCATALOG_Lock(this->pvr_xpush_client_handle);
	if (stat == X_OK)
	{
#ifdef XTVSER_FEATURE_EMD_SUPPORT
		stat = XDB_GetClientLockStatus (client,&lock_stat);
#endif
	stat=XDB_WriteLock (client);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
		/*lock is newly acquired.*/
		/*Start a session with DP*/
		stat = XDB_GetClientLockStatus (client,&modified_lock_stat);
		if (lock_stat != modified_lock_stat)
		{
			/*external client locked the database*/
			/*Create the session with ppvr for ppvr updation of properties*/
            if ( PVRDB_SignUpSessionHandle == DBP_INVALID_SESSION_HANDLE )
            {
			    pvrDbSessionStat =	DBP_CreateSession(PVRDB_DB_TYPE_SIGNUP,&PVRDB_SignUpSessionHandle);
			    XDEBUG_LOW_REPORT_2(0,"DBP_CreateSession for signup  status %d ,session handle =%d\n",pvrDbSessionStat, PVRDB_SignUpSessionHandle);
			    if (X_OK != pvrDbSessionStat )
				    PVRDB_SignUpSessionHandle = DBP_INVALID_SESSION_HANDLE;
                }
		}
#endif
	}


	return stat;
}
/*---------------------------
unlock db
-------------------------*/
XSTATUS XSIGNUP_DB_WriteUnlock (_in_ XSIGNUP_DB_CLIENT client){
	XSTATUS stat=X_OK;
	XSIGNUP_OBJ *this;   	    /* this object */
#ifdef XTVSER_FEATURE_EMD_SUPPORT
	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_WriteUnlock)
	XSTATUS pvrDbSessionStat = X_OK;
	XBOOL lock_count ;
#endif
	this = XSIGNUP_GetThis ();

	/* [YS@NDS, 24/07/06]CQ 101451.
	* The signup database should use the same lock as the PSC catalog:
	* There have been several cases of deadlock in the box because the EPGE locked
	* the PSC catalog and then tried to lock the SIGNUP database, whereas XPUSH always
	* locks XSIGNUP first and then XCATALOG. However, there is no good reason for having
	* two separate locks in the first place. There isn't any case where anyone locks
	* XSIGNUP alone for any significant amount of time.
	* Also, these are logically two tables in one database
	*/
    /*stat = XDB_GetClientLockStatus (client,&lock_stat);*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
	lock_count= XDB_GetSignupLockReleaseCount ( client);

	if ( (stat==X_OK) && (lock_count == XTRUE) )
	{
		/*save the session handle in a local variable*/
        if ( PVRDB_SignUpSessionHandle != DBP_INVALID_SESSION_HANDLE )
        {
    		pvrDbSessionStat = DBP_CloseSession(PVRDB_SignUpSessionHandle, XTRUE);
    		/*close session return value is ignored*/
    		XDEBUG_LOW_REPORT_2(0," DBP_CloseSession in signup  status %d ,session handle =%x\n",pvrDbSessionStat,PVRDB_SignUpSessionHandle);

    		PVRDB_SignUpSessionHandle = DBP_INVALID_SESSION_HANDLE ;
        }
	}
#endif

	stat=XDB_WriteUnlock (client);
	if (stat == X_OK)
	{
		stat = XCATALOG_Unlock(this->pvr_xpush_client_handle);
	}

	return stat;
}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS XSIGNUP_GetDP_SessionHandle(XULONG *sessionHdl)
{

    XDEBUG_DEFINE_FUNC(XSIGNUP_GetDP_SessionHandle)
	*sessionHdl = PVRDB_SignUpSessionHandle;
	XDEBUG_LOW_REPORT_1(0,"SEssion handle received is  %d \n",*sessionHdl);

	return X_OK;

}

#endif
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_DB_Init (void){
/*!<
  \Description: create db at boot time
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Init)
	XSTATUS stat=X_OK;
	int os_stat= X_NDS_OS_STATUS_OK;
	int i;
	// Initialize the database(s)


	if (!Xsignup_db_sem) {


#ifndef SEM_DEBUG
		os_stat=X_NDS_OS_CreateSemaphore(&(Xsignup_db_sem), 1);
#else
		os_stat=X_NDS_OS_CreateSemaphore(&(Xsignup_db_sem), 1,"XSIGNUP_DB::Xsignup_db_sem");
#endif
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	} /*only if semaphore is not created, recreate it*/
#endif

		if (os_stat==X_NDS_OS_STATUS_OK){
			os_stat= X_NDS_OS_RequestSemaphore (Xsignup_db_sem);
		}
		if ((stat==X_OK)&&(os_stat !=X_NDS_OS_STATUS_OK)){
			stat=X_ERROR;
		}
		/*incase request failed in an error,
		"free" semaphore"*/
		if (os_stat !=X_NDS_OS_STATUS_OK){
			Xsignup_db_sem=NULL;
		}
		if (stat==X_OK){
			for (i=0; i<XSIGNUP_DB_MAX_INDEXES; i++) {
				memset(Index_init+i,0,sizeof(XDB_INDEX_INIT));
				Index_init[i].filter = NULL;
				Index_init[i].flags = INDEX_MANUAL;
				Index_init[i].id = i;
				Index_init[i].max_clients = 1;
				Index_init[i].table_id = TBL_XSIGNUP;
				IndexFreeList[i]=XTRUE;
				Index_init[i].linked_db_id =XDB_NO_LINK;
			}
		}
		if (stat==X_OK){
			stat = XDB_Init();
		}
		if (stat==X_OK){
			stat = XDB_DBInit(&Db_init);
		}
		if (os_stat==X_OK){
			os_stat=(XSTATUS) X_NDS_OS_ReleaseSemaphore (Xsignup_db_sem);
		}
		if ((stat==X_OK)&&(os_stat !=X_NDS_OS_STATUS_OK)){
			stat=X_ERROR;
		}

#ifndef XTVSER_FEATURE_SAFE_REMOVAL
     }/*if semaphore not exist*/
#endif
	if (stat==X_OK){
		XDEBUG_LOW_REPORT_2(0u, "old version:%d,new version%d\n",Db_init.tbl_inits [0].schema,XSIGNUP_DB_VERSION);
		Db_init.version=XSIGNUP_DB_VERSION;
		Db_init.tbl_inits [0].schema=XSIGNUP_DB_VERSION;
	}

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_Term(void)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Term)	XSTATUS stat=X_OK;

	if (Xsignup_db_sem ){
		stat = XDB_DBTerm(Db_init.id);
		if (stat != X_OK){
			XDEBUG_LOW_REPORT_0(0u, "XPUSH Database failed to terminate session! \n");
		}
		/*NOTE: there is no real destructor to semaphore*/
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
	    Xsignup_db_sem = NULL;
#endif
	}
	return (X_OK);
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_Open(XSIGNUP_DB_CURSOR *db_cursor)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Open)
	XSTATUS			stat;
	XUSHORT			xindex;
	XSIGNUP_DB_CLIENT		client;
	XDB_CURSOR		*cursor;

	// Initialize the client

	stat = XSIGNUP_DB_ClientAdd(&client);

	if (stat==X_OK)
		stat = XDB_CursorAdd ( client, &cursor );

	if (stat==X_OK)
		stat = XDB_CursorSetTable ( cursor, TBL_XSIGNUP );

	if (stat==X_OK)
		stat = XSIGNUP_DB_AllocIndex ( &xindex );

	if (stat==X_OK)
		stat = XDB_CursorSetIndex ( cursor, xindex );

	if (stat==X_OK)
	{
		if(db_cursor != NULL) {
			*db_cursor = (XSIGNUP_DB_CURSOR)cursor;
		}
	}

	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_Close(XSIGNUP_DB_CURSOR db_cursor)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Close)
	XSTATUS			stat;
	XUSHORT			xindex;

	// !! Clean the filters for this index since XDB does not really
	// support closing indexes so index will continue to update

	stat = XSIGNUP_DB_Clean_Filter(XSIGNUP_DB_CURSOR_CAST, XTRUE, XTRUE);

	if (stat==X_OK)
		stat = XDB_CursorGetIndex(XSIGNUP_DB_CURSOR_CAST, &xindex );

	if (stat==X_OK)
		stat = XSIGNUP_DB_FreeIndex(xindex);



	if (stat==X_OK)
		stat = XDB_CursorRemove (db_cursor);



	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_Simple_Refresh(XSIGNUP_DB_CURSOR db_cursor)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Simple_Refresh)
	return (XDB_IndexRefresh(XSIGNUP_DB_CURSOR_CAST));
}

/*===========================================================================*/
/*PUBFUNC XSTATUS XSIGNUP_DB_Refresh(XSIGNUP_DB_CURSOR db_cursor)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Refresh)
	return (XSIGNUP_DB_Simple_Refresh(db_cursor));
}
*/
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_Clever_Refresh(XSIGNUP_DB_CURSOR db_cursor,
									 XSIGNUP_HANDLE signup_handle)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Clever_Refresh)
	XSTATUS stat = X_OK;

	stat=XSIGNUP_DB_CheckHandle(signup_handle);

	if (stat==X_OK){
		stat = XDB_CursorSetRecord(XSIGNUP_DB_CURSOR_CAST, signup_handle.row);
	}
	if(stat == X_OK){
		stat = _XDB_IndexRepositionAll(XSIGNUP_DB_CURSOR_CAST);
	}
	return (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_Clean_Filter(XSIGNUP_DB_CURSOR db_cursor,
								   XBOOL f,
								   XBOOL s)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Clean_Filter)
	XSTATUS stat = X_OK;

	if (f)
		stat = _XDB_IndexSetFilter(XSIGNUP_DB_CURSOR_CAST, NULL);

	if (stat==X_OK && s)
		stat = _XDB_IndexSetSort(XSIGNUP_DB_CURSOR_CAST, NULL);

	if (stat==X_OK)
		stat = XDB_IndexRefresh(XSIGNUP_DB_CURSOR_CAST);

    return (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_Filter_Sort(XSIGNUP_DB_CURSOR db_cursor,
								  XSIGNUP_LIST_FILTER_FUNC filter,
								  XSIGNUP_LIST_SORT_FUNC sort)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Filter_Sort)
	XSTATUS stat=X_OK;

	stat = _XDB_IndexSetFilter(XSIGNUP_DB_CURSOR_CAST, (XDB_FILTER) filter);

	if (stat==X_OK){
	    stat = _XDB_IndexSetSort(XSIGNUP_DB_CURSOR_CAST, (XDB_SORT) sort);
	}
	    if (stat==X_OK){
		stat = XDB_IndexRefresh(XSIGNUP_DB_CURSOR_CAST);
	    }
	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_Get_Filter_Sort(XSIGNUP_DB_CURSOR db_cursor,
									  XSIGNUP_LIST_FILTER_FUNC *filter,
									  XSIGNUP_LIST_SORT_FUNC *sort)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Get_Filter_Sort)
	XSTATUS stat = X_OK;

	if (filter)
	    stat = _XDB_IndexGetFilter(XSIGNUP_DB_CURSOR_CAST, (XDB_FILTER *) filter);

	if (stat==X_OK && sort)
	    stat = _XDB_IndexGetSort(XSIGNUP_DB_CURSOR_CAST, (XDB_SORT *) sort);

	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_Set_Filter_Sort(XSIGNUP_DB_CURSOR db_cursor,
									  XSIGNUP_LIST_FILTER_FUNC filter,
									  XSIGNUP_LIST_SORT_FUNC sort)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Set_Filter_Sort)
	XSTATUS stat=X_OK;

	stat = _XDB_IndexSetFilter(XSIGNUP_DB_CURSOR_CAST, (XDB_FILTER) filter);

	if (stat==X_OK)
		stat = _XDB_IndexSetSort(XSIGNUP_DB_CURSOR_CAST, (XDB_SORT) sort);

	return (stat);
}

/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_DB_SetFilterData(XSIGNUP_DB_CURSOR db_cursor,XULONG num)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_SetFilterData)	XULONG num2;
	XULONG *pNum;
	XSTATUS stat=X_OK;
	num2=num;
	pNum=&num2;
	stat=_XDB_IndexSetUserdata(XSIGNUP_DB_CURSOR_CAST,(void *)pNum);

	XDEBUG_HIGH_REPORT_5(0u, "n:%d,n2:%d,p:%d,%d,0x%x\n",num,num2,pNum,(*pNum),stat);
	return stat;
}
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_DB_GetFilterData(XSIGNUP_DB_CURSOR db_cursor, XULONG *num)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_GetFilterData)	XULONG num2;
	XULONG *pNum;
	XSTATUS stat=X_OK;

	pNum=&num2;
	stat=_XDB_IndexGetUserdata(XSIGNUP_DB_CURSOR_CAST,(void **)&pNum);
	num2=*pNum;
	*num=num2;

	XDEBUG_HIGH_REPORT_5(0u, "n:%d,n2:%d,p:%d,%d,0x%x\n",(*num),num2,pNum,(*pNum),stat);

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_DB_FreeIndex(XUSHORT xindex)
/*!<
  \Description:
  \Parameters:
      \- index :
  \Returns:		X_OK if successful,
				failure stat if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_FreeIndex)
	XSTATUS	stat = X_OK;

	X_NDS_OS_RequestSemaphore (Xsignup_db_sem);

	if (xindex >= XSIGNUP_DB_MAX_INDEXES) {
		stat = X_ERROR;
	} else {
		IndexFreeList[xindex] = XTRUE;
	}

	X_NDS_OS_ReleaseSemaphore (Xsignup_db_sem);

	return (stat);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_DB_AllocIndex(XUSHORT *xindex)
/*!<
  \Description:
  \Parameters:
      \- xindex :
  \Returns:		X_OK if successful,
				failure stat if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_AllocIndex)
	XSTATUS	stat = X_OK;

	X_NDS_OS_RequestSemaphore (Xsignup_db_sem);

	for (*xindex=0; ((*xindex) < XSIGNUP_DB_MAX_INDEXES) && !(IndexFreeList[(*xindex)]); (*xindex)++)
		;

	if ((*xindex) >= XSIGNUP_DB_MAX_INDEXES) {
		stat = X_ERROR;
	} else {
		IndexFreeList[(*xindex)] = XFALSE;
	}

	X_NDS_OS_ReleaseSemaphore (Xsignup_db_sem);

	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_CursorAdd(XSIGNUP_DB_CLIENT client, XSIGNUP_DB_CURSOR *cursor)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_CursorAdd)
	XSTATUS	stat;

	stat= XDB_CursorAdd(client, (XDB_CURSOR **)cursor);

	if (stat==X_OK)
		stat = XDB_CursorSetTable ( *cursor, TBL_XSIGNUP );

	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_SetIndex(XSIGNUP_DB_CURSOR cursor, XUSHORT index_id)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_SetIndex)
	return (XDB_CursorSetIndex (cursor, index_id));
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_GetIndex(XSIGNUP_DB_CURSOR cursor, XUSHORT *index_id)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_GetIndex)
	return (XDB_CursorGetIndex (cursor, index_id));
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_CursorRemove(XSIGNUP_DB_CURSOR cursor)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_CursorRemove)
	return (XDB_CursorRemove(cursor));
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_ClientAdd(XSIGNUP_DB_CLIENT *client)
{
    XDEBUG_DEFINE_FUNC(XINFO_ClientAdd)
	return (XDB_ClientAdd(XDB_SIGNUP,(XDB_CLIENT **)client, XTRUE));
}



/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DB_ClientRemove(XSIGNUP_DB_CLIENT client)
{
    XDEBUG_DEFINE_FUNC(XINFO_ClientRemove)
	return (XDB_ClientRemove(client));
}


/*---------------------------
get db versions
-------------------------*/
/*
XSTATUS XSIGNUP_DB_GetVersions (XSIGNUP_DB_CURSOR signup_list_cursor, XULONG *old_version,XULONG *new_version){


	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_GetVersions)
	*old_version=criddb_old_version;
	*new_version=criddb_new_version;
	return X_OK;
}
*/
/*-----------------------------------------------
find first
------------------------------------------------*/
XSTATUS XSIGNUP_DB_First (XSIGNUP_DB_CURSOR signup_list_cursor){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_First)
	XSTATUS stat=X_OK;						/*function stat*/
	XUSHORT num_short=0;

	if (stat==X_OK){
		stat=XDB_IndexGetNumItems (signup_list_cursor,&num_short);
	}
	if ((stat==X_OK)&&(num_short==0)){
		stat=W_XSIGNUP_NO_ITEM;
	}
	if (stat==X_OK){
		stat=XDB_IndexSetFirst (signup_list_cursor);
	}
	/*return error, if no item exist*/
	if (stat==X_ERROR){
		stat=W_XSIGNUP_NO_ITEM;
	}
	return stat;
}
/*------------------------------------------
find last in order
------------------------------------------*/
XSTATUS XSIGNUP_DB_Last  (XSIGNUP_DB_CURSOR signup_list_cursor){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Last)
	XSTATUS stat=X_OK;						/*function stat*/
	XUSHORT num_short=0;

	if (stat==X_OK){
		stat=XDB_IndexGetNumItems (signup_list_cursor,&num_short);
	}
	if ((stat==X_OK)&&(num_short==0)){
		stat=W_XSIGNUP_NO_ITEM;
	}
	/*find last and set to it*/
	if (stat==X_OK){
		stat=XDB_IndexSetLast (signup_list_cursor);
	}
	/*return error, if no item exist*/
	if (stat==X_ERROR){
		stat=W_XSIGNUP_NO_ITEM;
	}
	return stat;

}
/*------------------------------------------
find previous in order
------------------------------------------*/
XSTATUS XSIGNUP_DB_Prev (XSIGNUP_DB_CURSOR signup_list_cursor){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Prev)
	XSTATUS stat=X_OK;						/*function stat*/
	/*find current, increase if possible and set to it*/
	if (stat==X_OK)
		stat=XDB_IndexSetPrev (signup_list_cursor);
	/*return error, if no item exist*/
	if (stat==X_ERROR)
		stat=W_XSIGNUP_NO_ITEM;
	return stat;

}
/*------------------------------
get to next entry
-----------------------------*/
XSTATUS XSIGNUP_DB_Next (XSIGNUP_DB_CURSOR signup_list_cursor){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_Next)
	XSTATUS stat=X_OK;						/*function stat*/
	if (stat==X_OK)
		stat=XDB_IndexSetNext (signup_list_cursor);
	/*return error, if no item exist*/
	if (stat==X_ERROR)
		stat=W_XSIGNUP_NO_ITEM;
	return stat;
}
/*------------------------
Set sort order
---------------------*/
XSTATUS XSIGNUP_DB_SetSortOrder (XSIGNUP_DB_CURSOR signup_list_cursor){
	return X_OK;
}
/*-----------------------
add an entry
-----------------------*/
XSTATUS XSIGNUP_DB_ItemNew  (XSIGNUP_DB_CURSOR signup_list_cursor _in_) {

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_ItemNew)

#ifdef XPUSH_TEST_DESC
	XUCHAR buf [XSIGNUP_DESC_RAM_SIZE];
#endif /*XPUSH_TEST_DESC*/

	XSTATUS stat=X_OK;
	XDATA data;
	XUCHAR bitmask [SIGNUP_BOOLS_SIZE];

	if (stat==X_OK){
		stat=XDB_AllocRec (signup_list_cursor);
	}
	if (stat==X_ERROR){
		stat=W_XSIGNUP_DB_FULL;
	}
	if (stat==X_OK){
		memset (bitmask,0,SIGNUP_BOOLS_SIZE);
		data.length=SIGNUP_BOOLS_SIZE;
		data.data=bitmask;
		stat=XDB_GetSetProp (signup_list_cursor,E_XSIGNUP_INTERNAL_PROP_BOOLS,0,(XCHAR *)data.data,data.length,XTRUE);
	}
	return stat;
}
/*-----------------------
delete current entry
-----------------------*/
XSTATUS XSIGNUP_DB_ItemRemove (XSIGNUP_DB_CURSOR signup_list_cursor) {

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_ItemRemove)
	XSTATUS stat=X_OK;
	/*if need to delete immidietlly*/
	if (stat==X_OK){
		stat=XDB_FreeRec(signup_list_cursor);
	}
	return stat;
}
/*----------------------
get num of crids in table
------------------------*/
XSTATUS _XSIGNUP_DB_NumItems (XSIGNUP_DB_CURSOR signup_list_cursor _in_,
					   XULONG *num _out_){

	XDEBUG_DEFINE_FUNC(_XSIGNUP_DB_NumItems)
	XUSHORT num_short=0;
	XSTATUS stat=X_OK;

	/*get num items*/
	if (stat==X_OK){
		stat=XDB_IndexGetNumItems (signup_list_cursor,&num_short);
		*num=(XULONG) num_short;
	}
	/*unlock*/
	return stat;
}
/*==========================================
PROPERTIES
===========================================*/
/*---------------------------------------------------------------------------*/
XSTATUS XSIGNUP_DB_ConvertProp (E_XSIGNUP_PROP ext_prop,E_XSIGNUP_INTERNAL_PROP *in_prop)
/*!<
  \Description: convert props
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_ConvertProp)
	XSTATUS stat=X_OK;
	int i=0;

	*in_prop=E_XSIGNUP_INTERNAL_PROP_LAST;
	for (i=0;i<SIGNUP_PROP_LIST_SIZE;i++){
		if (prop_list[i].prop==ext_prop){
			*in_prop=prop_list[i].int_prop;
			break;
		}
	}
	XPUSH_ASSERT ((*in_prop)!=E_XSIGNUP_INTERNAL_PROP_LAST);
	return stat;
}
/*---------------------------------------------------------------------------*/
XSTATUS XSIGNUP_DB_ConvertBoolProp (E_XSIGNUP_PROP ext_prop,E_XSIGNUP_BOOL_PROP *bool_prop)
/*!<
  \Description: convert boolean properties to the boolean enum
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_ConvertBoolProp)
	XSTATUS stat=X_OK;
	int i=0;

	*bool_prop=E_XSIGNUP_BOOL_PROP_LAST;
	for (i=0;i<SIGNUP_BOOL_PROP_LIST_SIZE;i++){
		if (bool_prop_list[i].prop==ext_prop){
			*bool_prop=bool_prop_list[i].bool_prop;
			break;
		}
	}
	XPUSH_ASSERT ((*bool_prop)!=E_XSIGNUP_BOOL_PROP_LAST);
	return stat;
}
/*==================================================*/
XSTATUS XSIGNUP_DB_SetBool ( XSIGNUP_DB_CURSOR signup_list_cursor,
							  E_XSIGNUP_PROP prop,
							  XBOOL val ){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_SetBool)
	XSTATUS stat=X_OK;
	XDATA data;
	XUCHAR bitmask [SIGNUP_BOOLS_SIZE];
	E_XSIGNUP_BOOL_PROP bitnum     = E_XSIGNUP_BOOL_PROP_NONE;
	E_XSIGNUP_BOOL_PROP bitnum_div = E_XSIGNUP_BOOL_PROP_NONE;
	E_XSIGNUP_BOOL_PROP bitnum_mod = E_XSIGNUP_BOOL_PROP_NONE;

	if (stat==X_OK){
		data.length=SIGNUP_BOOLS_SIZE;
		data.data=bitmask;
		stat=XDB_GetSetProp (signup_list_cursor,E_XSIGNUP_INTERNAL_PROP_BOOLS,0,(XCHAR *)data.data,data.length,XFALSE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_ConvertBoolProp (prop,&bitnum);
	}
	if (stat==X_OK){
		bitnum_div=(E_XSIGNUP_BOOL_PROP)(bitnum/8);
		bitnum_mod=(E_XSIGNUP_BOOL_PROP)(bitnum%8);
		if (val==XTRUE){
			X_SET_BIT(bitmask[bitnum_div],bitnum_mod);
		}
		else {
			X_CLR_BIT(bitmask[bitnum_div],bitnum_mod);
		}
	}
	if (stat==X_OK){
		stat=XDB_GetSetProp (signup_list_cursor,E_XSIGNUP_INTERNAL_PROP_BOOLS,0,(XCHAR *)data.data,data.length,XTRUE);
	}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
	XSIGNUP_PropertyUpdateSignupDB (signup_list_cursor, prop, &val);
#endif
	return stat;
}
/*===================================================*/
XSTATUS XSIGNUP_DB_GetBool ( XSIGNUP_DB_CURSOR signup_list_cursor,
							  E_XSIGNUP_PROP prop,
							  XBOOL *val ){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_GetBool)
	XSTATUS stat=X_OK;
	XDATA data;
	XUCHAR bitmask [SIGNUP_BOOLS_SIZE];
	E_XSIGNUP_BOOL_PROP bitnum		= E_XSIGNUP_BOOL_PROP_NONE;
	E_XSIGNUP_BOOL_PROP bitnum_div  = E_XSIGNUP_BOOL_PROP_NONE;
	E_XSIGNUP_BOOL_PROP bitnum_mod  = E_XSIGNUP_BOOL_PROP_NONE;



	if (stat==X_OK){
		data.length=SIGNUP_BOOLS_SIZE;
		data.data=bitmask;
		stat=XDB_GetSetProp (signup_list_cursor,E_XSIGNUP_INTERNAL_PROP_BOOLS,0,(XCHAR *)data.data,data.length,XFALSE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_ConvertBoolProp (prop,&bitnum);
	}
	/*get val*/
	if (stat==X_OK){
		bitnum_div=(E_XSIGNUP_BOOL_PROP)(bitnum/8);
		bitnum_mod=(E_XSIGNUP_BOOL_PROP)(bitnum%8);
		*val=(XBOOL) (X_IS_BIT_SET(bitmask[bitnum_div],bitnum_mod));
	}
	return stat;
}

/*==================================================*/
XSTATUS XSIGNUP_DB_SetNum ( XSIGNUP_DB_CURSOR signup_list_cursor,
							  E_XSIGNUP_PROP prop,
							  XULONG num ){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_SetNum)
	XSTATUS stat=X_OK;
	E_XSIGNUP_INTERNAL_PROP prop2;

	if (stat==X_OK){
		stat=XSIGNUP_DB_ConvertProp (prop,&prop2);
	}
	if (stat==X_OK){
		stat=XDB_GetSetNumProp (signup_list_cursor,(XUCHAR) prop2,0,&num,XTRUE);
	}
	/*set the value in sqlite database,using the external property name*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
	XSIGNUP_PropertyUpdateSignupDB (signup_list_cursor, prop, &num);
#endif
return stat;
}
/*===================================================*/
XSTATUS XSIGNUP_DB_GetNum ( XSIGNUP_DB_CURSOR signup_list_cursor,
							  E_XSIGNUP_PROP prop,
							  XULONG *num ){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_GetNum)
	XSTATUS stat=X_OK;
	E_XSIGNUP_INTERNAL_PROP prop2;

	if (stat==X_OK){
		stat=XSIGNUP_DB_ConvertProp (prop,&prop2);
	}
	if (stat==X_OK){
		stat=XDB_GetSetNumProp (signup_list_cursor,(XUCHAR) prop2,0,num,XFALSE);
	}
	return stat;
}
/*=====================================================*/
XSTATUS XSIGNUP_DB_SetString ( XSIGNUP_DB_CURSOR signup_list_cursor,
							  E_XSIGNUP_PROP prop,
							  XSTRING data ){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_SetString)
	XSTATUS stat=X_OK;
	E_XSIGNUP_INTERNAL_PROP prop2;

	if (stat==X_OK){
		stat=XSIGNUP_DB_ConvertProp (prop,&prop2);
	}

	if (stat==X_OK){
		stat=XDB_GetSetStringProp (signup_list_cursor,(XUCHAR) prop2, (XCHAR *)data, XTRUE);
	}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
	XSIGNUP_PropertyUpdateSignupDB (signup_list_cursor, prop, data);
#endif
	 return stat;
}
/*===================================================*/
XSTATUS XSIGNUP_DB_GetString ( XSIGNUP_DB_CURSOR signup_list_cursor,
							  E_XSIGNUP_PROP prop,
							  XSTRING data ){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_GetString)
	XSTATUS stat=X_OK;
	E_XSIGNUP_INTERNAL_PROP prop2;

	if (stat==X_OK){
		stat=XSIGNUP_DB_ConvertProp (prop,&prop2);
	}
	if (stat==X_OK){
		stat=XDB_GetSetStringProp (signup_list_cursor,(XUCHAR) prop2, (XCHAR*)data, XFALSE);
	}
	 return stat;

}
/*=====================================================*/
XSTATUS XSIGNUP_DB_SetData ( XSIGNUP_DB_CURSOR signup_list_cursor,
							  E_XSIGNUP_PROP prop,
							  XDATA data ){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_SetData)
	XSTATUS stat=X_OK;
    XUSHORT max_len = 0;
    XDB_PROP_FLAGS prop_flags = (XDB_PROP_FLAGS)0;
	E_XSIGNUP_INTERNAL_PROP prop2;

	if (stat==X_OK){
		stat=XSIGNUP_DB_ConvertProp (prop,&prop2);
	}
	if (stat==X_OK){
        stat = XDB_GetPropInfo(signup_list_cursor,(XUCHAR) prop2,&max_len,&prop_flags);

    }
    if(stat==X_OK){
        if(data.length > max_len)
        {
            stat = XSTATUS_PARAM_ERROR;
        }
        else
        {
            stat=XDB_GetSetProp (signup_list_cursor,(XUCHAR) prop2,0,(XCHAR *)data.data,data.length,XTRUE);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
            XSIGNUP_PropertyUpdateSignupDB (signup_list_cursor, prop, &data);
#endif
	}
    }

	 return stat;
}
/*===================================================*/
XSTATUS XSIGNUP_DB_GetData ( XSIGNUP_DB_CURSOR signup_list_cursor,
							  E_XSIGNUP_PROP prop,
							  XDATA *data ){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_GetData)
	XSTATUS stat=X_OK;
    XUSHORT max_prop_len=0;
    XDB_PROP_FLAGS prop_flags = (XDB_PROP_FLAGS)0;
	E_XSIGNUP_INTERNAL_PROP prop2;

	if (stat==X_OK){
		stat=XSIGNUP_DB_ConvertProp (prop,&prop2);
	}
	if (stat==X_OK){
        stat=XDB_GetPropInfo(signup_list_cursor,(XUCHAR) prop2,&max_prop_len,&prop_flags);
    }
    if(stat==X_OK)
    {
        if(data->length > max_prop_len)
        {
         stat = XSTATUS_PARAM_ERROR;
        }
        else{
		stat=XDB_GetSetProp (signup_list_cursor,(XUCHAR) prop2,0,(XCHAR*)data->data,data->length,XFALSE);
	}
    }

	 return stat;

}

/*--------------------------------------------------
set bit in private data
--------------------------------------------------*/
XSTATUS XSIGNUP_DB_SetRamPrivBit ( XSIGNUP_DB_CURSOR signup_list_cursor,
							 XULONG bitnum,
							 XBOOL val){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_SetRamPrivBit)
	XSTATUS stat=X_OK;
	XUCHAR bitmask [XSIGNUP_PRIV_RAM_SIZE];
	XULONG bitnum_div=0;
	XULONG bitnum_mod=0;
	/*get bitmask*/
	if (stat==X_OK)
		stat= XDB_GetSetProp(signup_list_cursor,E_XSIGNUP_INTERNAL_PROP_PRIV_DATA_RAM, 0, bitmask,XSIGNUP_PRIV_RAM_SIZE, XFALSE);
	/*set val*/
	if (stat==X_OK){
		bitnum_div=bitnum/8;
		bitnum_mod=bitnum%8;
		if (val==XTRUE){
			X_SET_BIT(bitmask[bitnum_div],bitnum_mod);
		}
		else {
			X_CLR_BIT(bitmask[bitnum_div],bitnum_mod);
		}
	}
	/*set bitmask*/
	if (stat==X_OK){
		stat= XDB_GetSetProp(signup_list_cursor,E_XSIGNUP_INTERNAL_PROP_PRIV_DATA_RAM, 0, bitmask,XSIGNUP_PRIV_RAM_SIZE, XTRUE);
	}
	return stat;
}
/*--------------------------------------------------
get bit in private data-ram
--------------------------------------------------*/
XSTATUS XSIGNUP_DB_GetRamPrivBit ( XSIGNUP_DB_CURSOR signup_list_cursor,
							 	  XULONG bitnum,
								  XBOOL *val){

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_GetRamPrivBit)
	XSTATUS stat=X_OK;
	XUCHAR bitmask [XSIGNUP_PRIV_RAM_SIZE];
	XULONG bitnum_div=0;
	XULONG bitnum_mod=0;
	/*get bitmask*/
	if (stat==X_OK){
		stat= XDB_GetSetProp(signup_list_cursor,E_XSIGNUP_INTERNAL_PROP_PRIV_DATA_RAM, 0, bitmask,XSIGNUP_PRIV_RAM_SIZE, XFALSE);
	}
	/*get val*/
	if (stat==X_OK){
		bitnum_div=bitnum/8;
		bitnum_mod=bitnum%8;
		*val=(XBOOL) (X_IS_BIT_SET(bitmask[bitnum_div],bitnum_mod));
	}
	return stat;

}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_RowToHandle (_in_ XSIGNUP_DB_CURSOR signup_list_cursor,
								_in_ XUSHORT row,
								_out_ XSIGNUP_HANDLE *pSignup_handle)
/*!<
  \Description: check if handle to row is valid
  \Parameters:
	\signup_list_cursor-handle to db
	\row-the actual row
	\signup_handle-handle to row
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_RowToHandle)
	XSTATUS stat=X_OK;
	XSIGNUP_ID id=XSIGNUP_ILLEGAL_ID;

	if (stat==X_OK){
		stat=XDB_CursorSetRecord (signup_list_cursor,row);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_GetNum (signup_list_cursor,E_XSIGNUP_PROP_AUTO_ID,&id);
	}
	if (stat==X_OK){
		pSignup_handle->row=row;
		pSignup_handle->id=id;
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_SetHandle (XSIGNUP_DB_CURSOR signup_list_cursor,XSIGNUP_HANDLE signup_handle)
/*!<
  \Description: check if handle to row is valid
  \Parameters:
	\signup_list_cursor-handle to db
	\signup_handle-handle to row
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_SetHandle)
	XSTATUS stat=X_OK;
	XSIGNUP_ID id=XSIGNUP_ILLEGAL_ID;


	stat=XSIGNUP_DB_CheckHandle (signup_handle);
	if (stat==X_OK){
		stat=XDB_CursorSetRecord (signup_list_cursor,signup_handle.row);
	}

	if (stat==X_OK){
		stat=XSIGNUP_DB_GetNum (signup_list_cursor,E_XSIGNUP_PROP_AUTO_ID,&id);
	}

	if ((stat==X_OK)&&(id !=signup_handle.id)){
		XDEBUG_LOW_REPORT_4(0u, "%d,old:%d,new:%d,0x%x\n",signup_handle.row,id,signup_handle.id,stat);
		stat=E_XSIGNUP_INVALID_HANDLE;
	}

	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_GetHandle (XSIGNUP_DB_CURSOR signup_list_cursor,XSIGNUP_HANDLE *pSignup_handle)
/*!<
  \Description: check if handle to row is valid
  \Parameters:
	\signup_list_cursor-handle to db
	\signup_handle-handle to row
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_GetHandle)
	XSTATUS stat=X_OK;

	if (stat==X_OK){
		stat=XDB_CursorGetRecord (signup_list_cursor,&(pSignup_handle->row));
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_GetNum (signup_list_cursor,E_XSIGNUP_PROP_AUTO_ID,&(pSignup_handle->id));
	}

	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_IsInitialized (XSIGNUP_DB_CURSOR signup_list_cursor,
								 XSIGNUP_HANDLE signup_handle,
								 E_XSIGNUP_PROP prop_num,
								 XBOOL *pVal)
/*!<
  \Description: check if handle to row is valid
  \Parameters:
	\signup_list_cursor-handle to db
	\signup_handle-handle to row
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_IsInitialized)
	XSTATUS stat=X_OK;
	if (stat==X_OK){
		stat = XDB_CursorSetRecord(signup_list_cursor, signup_handle.row);
	}
	if(stat == X_OK){
		stat = XDB_IsPropSet(signup_list_cursor,(XUSHORT) prop_num, pVal);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_FindFirst  (XSIGNUP_DB_CURSOR signup_list_cursor,
								 XSIGNUP_HANDLE *pSignup_handle,
								 XSIGNUP_LIST_SORT_FUNC sort)
/*!<
  \Description: check if handle to row is valid
  \Parameters:
	\signup_list_cursor-handle to db
	\signup_handle-handle to row
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_FindFirst)
	XBOOL				is_first = XTRUE;
	XLONG				val;
	XSTATUS				stat;
	XSIGNUP_HANDLE      min_handle;
	XSIGNUP_HANDLE      current_handle;

	// search through all filter items for the smallest

	stat = XSIGNUP_DB_First (signup_list_cursor);
	if (stat==X_OK){
		stat=XSIGNUP_DB_GetHandle (signup_list_cursor,&current_handle);
	}
	while (stat==X_OK) {
		if (is_first==XTRUE){
			min_handle=current_handle;
			is_first=XFALSE;
		}
		val = sort (signup_list_cursor, current_handle.row, min_handle.row);
		if (val < 0) {
			min_handle = current_handle;
		}
		if (stat==X_OK){
			stat = XSIGNUP_DB_Next (signup_list_cursor);
		}
		if (stat==X_OK){
			stat=XSIGNUP_DB_GetHandle (signup_list_cursor,&current_handle);
		}
	}
	/*if found nothing*/
	if (is_first==XTRUE){
		stat = W_XSIGNUP_NO_ITEM;
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_GetHandle (signup_list_cursor,pSignup_handle);
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_FindNext  (XSIGNUP_DB_CURSOR signup_list_cursor,
							  XSIGNUP_HANDLE prev_signup_handle,
								XSIGNUP_HANDLE *pSignup_handle,
								 XSIGNUP_LIST_SORT_FUNC sort)
/*!<
  \Description: check if handle to row is valid
  \Parameters:
	\signup_list_cursor-handle to db
	\signup_handle-handle to row
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XSIGNUP_DB_FindNext)
	XBOOL				is_first = XFALSE;
	XLONG				val1,val2;
	XSTATUS				stat;
	XSIGNUP_HANDLE      min_handle;
	XSIGNUP_HANDLE      current_handle;

	// search through all filter items for the smallest

	stat = XSIGNUP_DB_First (signup_list_cursor);
	if (stat==X_OK){
		stat=XSIGNUP_DB_GetHandle (signup_list_cursor,&current_handle);
	}
	while (stat==X_OK) {
		/*if smaller then previous*/
		val1 = sort (signup_list_cursor, current_handle.row, prev_signup_handle.row);
		if (val1<=0){
			continue;
		}
		/*if first to be bigger then prev set to be min*/
		if (is_first==XTRUE){
			min_handle=current_handle;
			is_first=XFALSE;
		}
		else {
			val2 = sort (signup_list_cursor, current_handle.row, min_handle.row);
			if (val2 < 0) {
				min_handle = current_handle;
			}
		}
		if (stat==X_OK){
			stat = XSIGNUP_DB_Next (signup_list_cursor);
		}
		if (stat==X_OK){
			stat=XSIGNUP_DB_GetHandle (signup_list_cursor,&current_handle);
		}
	}
	/*if found nothing*/
	if (is_first==XTRUE){
		stat = W_XSIGNUP_NO_ITEM;
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_GetHandle (signup_list_cursor,pSignup_handle);
	}
	return stat;
}

/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_DB_GetPropertyInfo (
								_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ E_XSIGNUP_PROP ext_prop,
								_out_ XUSHORT *pProp_size,
								_out_ XPROP_TYPE *pProp_type)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_GetPropertyInfo)
	XSTATUS stat=X_OK;
    XDB_PROP_FLAGS prop_flags = (XDB_PROP_FLAGS)0; /* use a case as there is not
												    * illegal value defined in xdb.h */
	XBOOL is_bool=XFALSE;
	E_XSIGNUP_PROP prop_num=0;
	int i;

	/*what needs to be done:
    if the property is a boolean property, we need to ignore the db structure
	and return boolean , or return some error.
	if the property is "real" property , we need to convert it,
	and to call the db info*/

	for (i=0;i<SIGNUP_BOOL_PROP_LIST_SIZE;i++){
		if (bool_prop_list[i].prop==ext_prop){
			*pProp_type = E_XPROP_TYPE_BOOLEAN;
			*pProp_size = 1;
			is_bool=XTRUE;
			break;
		}
	}
/*if property isn't boolean-ask db*/
	if (is_bool==XFALSE){
		if (stat==X_OK){
			stat=XSIGNUP_DB_ConvertProp (ext_prop,(E_XSIGNUP_INTERNAL_PROP *)&prop_num);
		}
	    /*get prop information*/
	    if (stat == X_OK) {
	        stat = XDB_GetPropInfo(signup_list_handle,(XUCHAR) prop_num, pProp_size, &prop_flags);
	    }
	    /* convert DB flags to catalog property type enum*/
	    if (stat == X_OK) {
	        if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_CHAR) {
#ifdef XTVSER_FEATURE_EMD_SUPPORT
				if (prop_flags & XDB_PROP_STRING)
					*pProp_type  = E_XPROP_TYPE_STRING;
				else
					*pProp_type = E_XPROP_TYPE_CHAR;

#else
	            *pProp_type = E_XPROP_TYPE_CHAR;

#endif
	        }
	        if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_UCHAR) {
#ifdef XTVSER_FEATURE_EMD_SUPPORT
				if (prop_flags & XDB_PROP_STRING)
					*pProp_type = E_XPROP_TYPE_STRING;
				else
#endif
	            *pProp_type = E_XPROP_TYPE_UCHAR;
	        }
	        if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_SHORT) {
	            *pProp_type = E_XPROP_TYPE_SHORT;
	        }
	        if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_USHORT) {
	            *pProp_type = E_XPROP_TYPE_USHORT;
	        }
	        if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_LONG) {
	            *pProp_type = E_XPROP_TYPE_LONG;
	        }
	        if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_ULONG) {
	            *pProp_type = E_XPROP_TYPE_ULONG;
	        }
	    }
	}/*a non boolean prop*/
	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_CheckHandle (XSIGNUP_HANDLE signup_handle){
/*!<
  \Description: check handle is legal
  \Parameters:
      \- signup_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XSIGNUP_DB_CheckHandle)
	if ((signup_handle.row==XSIGNUP_ILLEGAL_ROW)||(signup_handle.id==XSIGNUP_ILLEGAL_ID)) {
		XDEBUG_LOW_REPORT_0(0u, "NOT XPUSH\n");
		return (E_XSIGNUP_INVALID_HANDLE);
	}
	return X_OK;
}
#ifdef XTVSER_FEATURE_EMD_SUPPORT
PRVFUNC XSTATUS XSIGNUP_PropertyUpdateSignupDB ( _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
											 _in_ E_XSIGNUP_PROP	ext_prop,
											 void* data)
{
	/*get  the session handle*/
	/*is this property part of ppvr db properties*/
	/*If the session handle is valid and the property update need to be sent to ppvrdb*/
	XDEBUG_DEFINE_FUNC(XSIGNUP_PropertyUpdateSignDB);

	XULONG sessionHdl= DBP_INVALID_SESSION_HANDLE;
	XSTATUS stat=X_OK;
	DBP_XTV_CONTENT_PROPERTY content_list;
	DBP_XTV_CONTENT_ELEMENT property_content;
	XUSHORT prop_size;
	XPROP_TYPE prop_type= E_XPROP_TYPE_UNDEF;
	XSIGNUP_HANDLE signup_handle;

	/*TODO:Initialise it correctly*/
	XSIGNUP_ID  signup_id ;
	/*to get the property type and length to parse the inupt data parameter*/

	XULONG	val_array[2]={0,0}; /*array to get the 2 XI64 longs from DB */

    /* Set the xdb flag to indicate that a commit property set is required for the signup sqlite db */
    /* printf("calling xdb_set_Emd_flag\n"); */
    stat =  XDB_Set_Emd_Flag(signup_list_handle);

    /* If the bootup synchronisation is in  progress, do not propagate property updates to signupdb */
    if(XSIGNUP_GetDPSyncInProgress() == XTRUE)
    {
        return XTRUE;
    }

	stat = XSIGNUP_DB_GetHandle(signup_list_handle,&signup_handle);

    if (stat == X_OK) {
        /* code */
	signup_id = signup_handle.id;
	XDEBUG_LOW_REPORT_1(0,"SIGNUP ID is %d \n",signup_id);
    }


	/*get the property type from xdb and fillup the right structure variable*/
	if (stat == X_OK)
		XSIGNUP_DB_GetPropertyInfo ( signup_list_handle, ext_prop, &prop_size, &prop_type);

	if (stat == X_OK)
	{
		XDEBUG_LOW_REPORT_2(0,"PROPERTY type and length to be notified to ppvr %d,length =%d \n",
				prop_type,prop_size);

		switch(prop_type)
		{

			case E_XPROP_TYPE_ULONG    :
			case E_XPROP_TYPE_LONG     :
				/*check the length of the property*/
				if (prop_size <= 1) {
					/*this is a single long/ulong property*/
					/* code */
					content_list.property_value.integer_value =*((XULONG*)data);
					XDEBUG_LOW_REPORT_1(0,"content_list.property_value.integer_value %d \n",
							content_list.property_value.integer_value);


				}
				else {
					if (prop_size == 2) {
						/*this is a 64 bit value*/
						XI64GetLong(data, (XLONG*)&val_array[0], &val_array[1]);
						content_list.property_value.dbp_xi64.val[0] =val_array[0];
						content_list.property_value.dbp_xi64.val[1] =val_array[1];

					}
					else
					{

						XDEBUG_ASSERT_ZERO("Invalid data type:ULONG/LONG type, with length greater than 2");
					}
				}

				break;

			case E_XPROP_TYPE_USHORT   :
			case E_XPROP_TYPE_SHORT    :
				/*check the length of the property*/
				if (prop_size <= 1) {
					/*this is a single long/ulong property*/
					/* code */
					content_list.property_value.integer_value =*((XUSHORT*)data);
					XDEBUG_LOW_REPORT_1(0,"content_list.property_value.integer_value %d \n",
							content_list.property_value.integer_value);


				}
				else
					XDEBUG_ASSERT_ZERO("Invalid data type: USHORT type, with length greater than 1");
				break;
			case E_XPROP_TYPE_UCHAR    :
			case E_XPROP_TYPE_CHAR     :
				if (prop_size <= 1) {
					content_list.property_value.integer_value = *((XULONG*)data);
					XDEBUG_LOW_REPORT_1(0,"UCHAR/CHAR value  %d \n",
							content_list.property_value.integer_value);

				}
				else
				{
					/*this is a data property*/
					content_list.property_value.priv_value.priv_value = (void *)((XCDATA*)data)->data;
                    content_list.property_value.priv_value.size = (XULONG)((XCDATA*)data)->length;
				}
				break;
			case E_XPROP_TYPE_STRING   :
				content_list.property_value.char_value.char_value = (XUCHAR*)data;

				break;


			case E_XPROP_TYPE_BOOLEAN:
				content_list.property_value.integer_value =*((XULONG*)data);
				XDEBUG_LOW_REPORT_1(0," Boolean value  %d \n",
						content_list.property_value.integer_value);

				break;

			default:
				XDEBUG_ASSERT_ZERO("Invalid data type");
				stat = X_ERROR;
				break;
		}
		if (stat == X_OK) {
			/*check if the session handle is valid*/
			stat =XSIGNUP_GetDP_SessionHandle(&sessionHdl);
			if (DBP_INVALID_SESSION_HANDLE  != sessionHdl)
			{
				/*fill up the property list */
				content_list.pvr_property_id = ext_prop;
				property_content.num_of_properties = 1;
				property_content.content_property = &content_list;
				DBP_UpdatePropertyInSession(sessionHdl,signup_id,&property_content);
			}
		}
	}
	return X_OK;
}

PUBFUNC XSTATUS SignupGetDataList( _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
									XULONG signup_id,
									DBP_XTV_CONTENT_ELEMENT *content_element,XUCHAR* filterquery)
{

	XDEBUG_DEFINE_FUNC(SignupGetDataList);
	XSTATUS lock_stat     = XSTATUS_ERROR;
	XULONG session_handle = DBP_INVALID_SESSION_HANDLE ;
	XSTATUS stat          = XSTATUS_OK;

	/* Only one row is expected in the result */
	XULONG	num_expected_rows = 1;

	lock_stat=XSIGNUP_ReadLock  (signup_list_handle);
	if (lock_stat == X_OK) {
		/* Get the session handle now */
		stat = XSIGNUP_GetDP_SessionHandle(&session_handle);

		if ( (stat == X_OK) && ( session_handle!= DBP_INVALID_SESSION_HANDLE) )
		{
			stat = DBP_SessionSignupGetContent(session_handle, signup_id, filterquery,&num_expected_rows,content_element);
			XDEBUG_LOW_REPORT_2(0," DBP_SessionSignupGetContent  signup_id %d, status =%d \n", signup_id,stat);
		}
	}


	/* Release the lock and close the session handle */
	if (lock_stat == X_OK) {
		XDEBUG_LOW_REPORT_1(0," DBP_SessionSignupGetContent status  %d \n", stat);
		lock_stat = XSIGNUP_ReadUnlock(signup_list_handle);
	}

	stat = (lock_stat==X_OK )?stat:lock_stat;
	XDEBUG_LOW_REPORT_1(0," DBP_SessionSignupGetContent exit status  %d \n", stat);
	return stat;
}

#ifdef XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT
PUBFUNC XSTATUS TransSignupGetDataList(
                                    XULONG trans_signup_id,
                                    DBP_XTV_CONTENT_ELEMENT *content_element,
                                    XUCHAR* filterquery)
{

    XDEBUG_DEFINE_FUNC(TransSignupGetDataList);

    XSTATUS pvrDbSessionStat = XSTATUS_ERROR;
    XSTATUS stat          = XSTATUS_OK;
    XULONG  PVRDB_TranscodeSignUpSessionHandle = DBP_INVALID_SESSION_HANDLE ;

    /* Only one row is expected in the result */
    XULONG	num_expected_rows = 1;

    pvrDbSessionStat =  DBP_CreateSession(PVRDB_DB_TYPE_TRANS_SIGNUP,&PVRDB_TranscodeSignUpSessionHandle);
    XDEBUG_LOW_REPORT_2(0,"DBP_CreateSession for transcode signup  status %d ,session handle =%ld\n",pvrDbSessionStat, PVRDB_TranscodeSignUpSessionHandle);
    if (X_OK != pvrDbSessionStat )
    {
        PVRDB_TranscodeSignUpSessionHandle = DBP_INVALID_SESSION_HANDLE;
    }
    if (pvrDbSessionStat == X_OK)
    {
        /* Get the session handle now */

        if (PVRDB_TranscodeSignUpSessionHandle != DBP_INVALID_SESSION_HANDLE)
        {
            stat = DBP_SessionSignupGetContent(PVRDB_TranscodeSignUpSessionHandle, trans_signup_id, filterquery,&num_expected_rows,content_element);
            XDEBUG_LOW_REPORT_2(0," DBP_SessionSignupGetContent  trans_signup_id %d, status =%d \n", trans_signup_id,stat);
        }

        /* close the session handle */
        DBP_CloseSession(PVRDB_TranscodeSignUpSessionHandle, XTRUE);
        /*close session return value is ignored*/
        XDEBUG_LOW_REPORT_2(0,"DBP_CloseSession for transcode signup  status %d ,session handle =%ld\n",pvrDbSessionStat,PVRDB_TranscodeSignUpSessionHandle);
        PVRDB_TranscodeSignUpSessionHandle = DBP_INVALID_SESSION_HANDLE ;

    }
    stat = (pvrDbSessionStat==X_OK )?stat:pvrDbSessionStat;
    XDEBUG_LOW_REPORT_1(0," DBP_SessionSignupGetContent exit status  %d \n", stat);
    return stat;
}

PUBFUNC XSTATUS TRANSSIGNUP_UpdateNumProperty (
                                                _in_ XSIGNUP_ID             transcode_signup_id,
                                                _in_ EMD_TRANS_SIGNUP_PROP  prop,
                                                _in_ XULONG                 pNum)
{
    /*get  the session handle*/
    /*is this property part of ppvr db properties*/
    /*If the session handle is valid and the property update need to be sent to ppvrdb*/
    XDEBUG_DEFINE_FUNC(TRANSSIGNUP_UpdateNumProperty);
    XSTATUS pvrDbSessionStat = XSTATUS_ERROR;
    XSTATUS stat=X_OK;
    XULONG  PVRDB_TranscodeSignUpSessionHandle = DBP_INVALID_SESSION_HANDLE ;
    DBP_XTV_CONTENT_PROPERTY content_list = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_XTV_CONTENT_ELEMENT property_content = INITIALIZE_DBP_CONTENT_ELEMENT;


    pvrDbSessionStat =  DBP_CreateSession(PVRDB_DB_TYPE_TRANS_SIGNUP,&PVRDB_TranscodeSignUpSessionHandle);
    XDEBUG_LOW_REPORT_2(0,"DBP_CreateSession for transcode signup  status %d ,session handle =%ld\n",pvrDbSessionStat, PVRDB_TranscodeSignUpSessionHandle);
    if (X_OK != pvrDbSessionStat )
    {
        PVRDB_TranscodeSignUpSessionHandle = DBP_INVALID_SESSION_HANDLE;
    }
    if (pvrDbSessionStat == X_OK)
    {
        /*check if the session handle is valid*/
        if (DBP_INVALID_SESSION_HANDLE  != PVRDB_TranscodeSignUpSessionHandle)
        {
            /*fill up the property list */
            content_list.pvr_property_id = prop;
            content_list.property_value.integer_value =pNum;
            property_content.num_of_properties = 1;
            property_content.content_property = &content_list;
            DBP_UpdatePropertyInSession(PVRDB_TranscodeSignUpSessionHandle,transcode_signup_id,&property_content);
        }
        /* close the session handle */
        DBP_CloseSession(PVRDB_TranscodeSignUpSessionHandle, XTRUE);
        /*close session return value is ignored*/
        XDEBUG_LOW_REPORT_2(0,"DBP_CloseSession for transcode signup  status %d ,session handle =%ld\n",pvrDbSessionStat,PVRDB_TranscodeSignUpSessionHandle);
        PVRDB_TranscodeSignUpSessionHandle = DBP_INVALID_SESSION_HANDLE ;

    }
    stat = (pvrDbSessionStat==X_OK )?stat:pvrDbSessionStat;
    XDEBUG_LOW_REPORT_1(0," DBP_SessionSignupGetContent exit status  %d \n", stat);
    return stat;
}
#endif
PUBFUNC XSTATUS SignupGetIntPropValue( DBP_XTV_CONTENT_ELEMENT *content_element,int property,XULONG *result)
{
	XDEBUG_DEFINE_FUNC(SignupGetIntPropValue);
	XULONG i;
	XSTATUS stat = 	XSTATUS_ERROR;

	/* Search in the result set for the property. */
	/* If the property is present, then retrieve the result */
	for (i = 0; i <content_element->num_of_properties ; i++)
	{
		if (content_element->content_property[i].pvr_property_id == property)
		{
			*result = content_element->content_property[i].property_value.integer_value;

			stat = XSTATUS_OK;
			break;
		}
	}

	XDEBUG_LOW_REPORT_1(0," exit status  %d \n", stat);
	return stat;
}
PUBFUNC XSTATUS SignupConstructQuery(_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
											XUCHAR* sql_query,
											 XULONG* query_length ,
											 XTV_QUERY_CONSTRUCTOR *construct)
{

	XUSHORT prop_size    = 0;
	XPROP_TYPE prop_type = E_XPROP_TYPE_UNDEF;
	XULONG value         = 0;
	XUCHAR* str          = NULL;
	XSTATUS stat         = XSTATUS_OK;
	XULONG i;
	XULONG signup_property_id;
	/* For boolean properties */
	XUCHAR bool_query[20];
	memset(bool_query,'\0',20);
	DBP_XTV_WHERE_PROP where_prop;

	for (i = 0; i < construct->num_of_properties; i++)
	{
		stat  = XSIGNUP_DB_GetPropertyInfo ( signup_list_handle, construct->prop_list[i].property_id,
				&prop_size, &prop_type);

		signup_property_id = construct->prop_list[i].property_id;

		/* Get the property type */

		if (( ( prop_type   == E_XPROP_TYPE_LONG  )|| ( prop_type == E_XPROP_TYPE_ULONG  )||
					( prop_type == E_XPROP_TYPE_USHORT  )|| ( prop_type == E_XPROP_TYPE_SHORT  )||
					( prop_type == E_XPROP_TYPE_CHAR  )|| ( prop_type == E_XPROP_TYPE_UCHAR  ))
				&& (prop_size <= 1))
		{

			value = construct->prop_list[i].property_value.integer_value;
			switch (construct->prop_list[i].query_op)
			{
				case SIGNUP_EQUAL:
					*query_length += sprintf((char *)(sql_query + *query_length),
							"%s%s=%d ",
							sqlite_connector[construct->prop_list[i].connector_type],
							DBP_GetSignupPropertyName(signup_property_id),
							value);
					break;
				case SIGNUP_AND_VALUE_EQUAL:
					*query_length += sprintf((char *)(sql_query + *query_length),
							"%s%s&%d=%d ",
							sqlite_connector[construct->prop_list[i].connector_type],
							DBP_GetSignupPropertyName(signup_property_id), value,
							value);
					break;
				default:
					printf ("Default case :TODO\n");

			}
		}
		else if (prop_type == E_XPROP_TYPE_STRING)

		{
			/* TODO */
			str = construct->prop_list[i].property_value.char_value;
			*query_length += sprintf((char *)(sql_query + *query_length),
					"%s%s like '%s'",
					sqlite_connector[construct->prop_list[i].connector_type],
					DBP_GetSignupPropertyName(signup_property_id),
					str);
		}
		else if (prop_type == E_XPROP_TYPE_BOOLEAN)
		{
			/* For boolean strings , get the string from dataprovider module */
			value = construct->prop_list[i].property_value.integer_value;
			where_prop.property_id = signup_property_id;
			where_prop.data.integer_value =value;
			DBP_SignupFormatWhereQuery(&where_prop,bool_query);
			*query_length += sprintf((char *)(sql_query + *query_length),
					"%s%s",
					sqlite_connector[construct->prop_list[i].connector_type],
					bool_query);
		}
		else
		{
			/* TODO: to handle longer data types */
			printf("longer data types:todo \n");
		}


	}
	/* printf ("string formed in the creator function is %s ,stat =%d\n",sql_query,stat); */
	return stat;

}

#endif
