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
*  Project Name        :  XTV signup list
*  Task/Module Name    :
*  File Name           :  XPUSH
*  Author              :
*  Originated          :  8/21/01 17:50
*
*  Description         : XPUSH main include file
*					   :
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 9 $$Author: Mfriedma $$Date: 10/04/04 12:24p $
*
******************************************************************************\
*  \PURPOSE: 	
*
*
\*****************************************************************************/
#ifndef XPUSH_TYPES_H
#define XPUSH_TYPES_H
/******************************************************************************\
\Include Files 
\******************************************************************************/
#include "xtvtypes.h"
/******************************************************************************\
\Definitions
\******************************************************************************/


/*----sky family----*/
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
#define XPUSH_CONFIG_SKY_FAMILY				/*sky family*/
#define XPUSH_CONFIG_PVOD					/*pvod project*/
#define XPUSH_CONFIG_PATCH_4_SKEVT_CORUPPTION	/*support skevt data corruption-name, duration etc...*/
/*#define XPUSH_CONFIG_PVOD_TESTING_FUNCS	testing functions*/


#elif defined XTVSER_CONFIG_PROJECT_FOXTEL
#define XPUSH_CONFIG_SKY_FAMILY				/*sky family*/
#define XPUSH_CONFIG_PVOD					/*pvod project*/
#define XPUSH_CONFIG_PATCH_4_SKEVT_CORUPPTION	/*support skevt data corruption-name, duration etc...*/


#elif defined XTVSER_CONFIG_PROJECT_SKYIT
#define XPUSH_CONFIG_SKY_FAMILY				/*sky family*/
#define XPUSH_CONFIG_PVOD

/*----directtv family----*/

#elif defined XTVSER_CONFIG_PROJECT_DIRECTV
#define XPUSH_CONFIG_DIRECTTV_FAMILY		/* dtv family behvaiour								  */
#define XPUSH_CONFIG_SUPPORT_HISTORY		/* is history state supported						  */
#define XPUSH_CONFIG_MANREC					/* manual recording via xpush						  */
#define XPUSH_CONFIG_RECORD_EXTENSIONS		/* recording extensions for signups recordings		  */
#define XPUSH_CONFIG_SUPPORT_MATERIAL_ID    /* CR77 remote deletion/update for material_id		  */
											/* we shall consider replacing this DTV project		  */
											/* specific naming to apply to other projects		  */
#define CRIDRES_SCHDEDEPTH_SUPPORT			/* CRID Resolver SetScheduleDepthThreshold API support*/

#elif defined XTVSER_CONFIG_PROJECT_MOR
#define XPUSH_CONFIG_MOR_FAMILY				/*dirtect tv family of behaviour*/

#elif defined XTVSER_CONFIG_PROJECT_SKYLA
#define XPUSH_CONFIG_MOR_FAMILY				/*dirtect tv family of behaviour*/
#define XPUSH_CONFIG_MANREC					/*manual recording via xpush*/
#endif /*XTVSER_CONFIG_PROJECT*/

/*---families---*/
/*sky family definitions*/
#ifdef XPUSH_CONFIG_SKY_FAMILY	
#define XPUSH_CONFIG_BRIDGE					/*bridge required*/
#define XPUSH_CONFIG_XPUSHOGLUE				/*support xpush glue for bridge*/		
#define XPUSH_CONFIG_SYNCH_RESOLUTION		/*is resolution made in cridres task*/
#define XPUSH_CONFIG_USE_GT					/*there is guard time in the system*/
#endif /*SKY_FAMILY*/


/*directtv family definitions*/
#ifdef XPUSH_CONFIG_DIRECTTV_FAMILY	
#define XPUSH_CONFIG_SPLITTING_DELETE
#define XPUSH_CONFIG_SUPPORT_NO_UCRIDS		/*support case of results with no ucrids*/
#define XPUSH_CONFIG_PRIORITIZER			/*prioirtzer screen*/
#define XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS	/*limt future bookigs to specific number*/
#define XPUSH_CONFIG_PULL_CONFLICT_RULES	/* content conflict rules                     */
#define XPUSH_CONFIG_OLD_XDEBUG	            /* TODO:SHALL BE REMOVED WHEN NEW XDEBUG IS PORTED */

#endif /*XPUSH_CONFIG_DIRECTTV_FAMILY*/

#ifdef XPUSH_CONFIG_MOR_FAMILY	
#define XPUSH_CONFIG_SPLITTING_DELETE
#define XPUSH_CONFIG_SUPPORT_NO_UCRIDS		/*support case of results with no ucrids*/
#define XPUSH_CONFIG_PRIORITIZER			/*prioirtzer screen*/
#define XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS	/*limt future bookigs to specific number*/
#define XPUSH_CONFIG_PULL_CONFLICT_RULES	/* content conflict rules                     */
#define XPUSH_CONFIG_OLD_XDEBUG	            /* TODO:SHALL BE REMOVED WHEN NEW XDEBUG IS PORTED */
#define XPUSH_CONFIG_UCRIDS_EXPIRATION_ON	/*ucrids can expire*/
#define XPUSH_CONFIG_USE_GT					/*there is guard time in the system*/
#define XPUSH_CONFIG_ARCHIVE_EXPIRED_CRIDS	/*archive expire crids with expiration date*/
#define XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER/*support special del filter*/
#define XPUSH_CONFIG_RESTORE_UCRIDS			/*restore ucrid if avaiable */
#define XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY	   /* support xpush priority in catalog       */
#endif /*XPUSH_CONFIG_MOR_FAMILY*/

#ifdef  XPUSH_CONFIG_PVOD					/*pvod project*/
#define XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY	   /* support xpush priority in catalog       */
#define XPUSH_CONFIG_SUPPORT_XQUOTA_IS_PRESENT /* XQUOTA_IsPresent function is implemented in XT-T037 */
#endif /*XPUSH_CONFIG_PVOD*/

/* xpushoglue needs client trace*/
#ifdef XPUSH_CONFIG_XPUSHOGLUE				/*support xpush glue for bridge*/		
#define XPUSH_CONFIG_CLNTTRC_ON				/*to support bridge we must support client trace*/
#endif /*XPUSH_CONFIG_XPUSHOGLUE*/

/*limit future bookings require todo list filter*/
#ifdef  XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS	/*limt future bookigs to specific number*/
#define XPUSH_CONFIG_TODO_LIST				/* filters for todo and sems   */

#ifdef CRIDRES_SCHDEDEPTH_SUPPORT
#define XPUSH_CONFIG_SCHEDDEPTH_SUPPORT		/* Support CRID Resolver SetScheduleDepthThreshold API*/
#endif  /*CRIDRES_SCHDEDEPTH_SUPPORT*/

#endif /*XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS*/

#ifdef XDEBUG_MILESTONES
#define XPUSH_CONFIG_MILESTONE_DEBUG		/*milestone debug support*/
#endif /* XDEBUG_MILESTONES */

#ifdef XTVSER_CONFIG_BGTASK_ON
#define XPUSH_CONFIG_NO_PUSH_TASK
#endif /*XTVSER_CONFIG_BGTASK_ON*/

#ifdef XPUSH_CONFIG_SKY_FAMILY
#define XPUSH_MAX_XSIGNUPS	50
#elif defined  XPUSH_CONFIG_DIRECTTV_FAMILY
#define XPUSH_MAX_XSIGNUPS	250
#elif defined  XPUSH_CONFIG_MOR_FAMILY

#ifdef XTVSER_FEATURE_USE_TMPFS
#define XPUSH_MAX_XSIGNUPS    5
#else
#define XPUSH_MAX_XSIGNUPS    250
#endif /*XTVSER_FEATURE_USE_TMPFS*/

#endif /*XTVSER_CONFIG_PROJECT*/
	
typedef XULONG					XSIGNUP_ID;		/*signup id in db*/

typedef XUSHORT					XSIGNUP_ROW;	/*signup row*/

typedef struct _XSIGNUP_HANDLE {
	XSIGNUP_ID id;
	XSIGNUP_ROW row;
} XSIGNUP_HANDLE;
#define XSIGNUP_HANDLE_SIZE (sizeof (XSIGNUP_HANDLE))

typedef struct _XSIGNUP_HANDLE	XCRID_HANDLE ;

#define SERIES_XCLIENT_NAME		"XVOD"
#define EPG_XCLIENT_NAME		"EPG"
#define XPUSH_XCLIENT_NAME		"XPUSH"

#define CRID_DEF_ID "0000"

#ifdef XPUSH_CONFIG_SKY_FAMILY
#define XPUSH_CRID_BUF_SIZE (8+8+ 1)	/*should be at least 8+8+1 -do we want ti bigger?*/
#else
#define XPUSH_CRID_BUF_SIZE (256 + 1) 
#define CRID_BUF_SIZE XPUSH_CRID_BUF_SIZE 
#endif

#define XPUSH_CRID_EXPIRE_DATE_NEVER (0x0) /* CRID never expires */

/* [SY@NDS, 30/06/05] Added for SkyLA */
#define XPUSH_MAX_LOCATOR_STRING_LEN 60 
#define XPUSH_LOCATOR_EXPIRATION_RANGE (MILI_PER_DAY)
#define XPUSH_INVALID_LOCATOR_EXPIRATION_RANGE 0
/* -- End of change --*/
/*----------------------------------------------------------------------------*/
typedef struct _XPUSH_CRID {
	XUCHAR buf 	 [XPUSH_CRID_BUF_SIZE];
}XPUSH_CRID;


/*#define GCRID_BUF_SIZE XPUSH_CRID_BUF_SIZE*/

/*typedef struct XPUSH_CRID	XPUSH_GCRID;*/ /*ucrid is a number*/

/* [SY@NDS, 30/06/05] Commented out as xpush does not use it and it is already defined in series/xvod */
/*typedef struct _XCRID	XCRID_ID;*/

/*this definition should come from PSC*/

typedef XULONG XPUSH_UCRID;

/*NA@NDS add ESPN series support 7/8/2005*/
typedef struct _XPUSH_CONTENT_REF 
{
	XPUSH_UCRID ucrid;
	XTIME      ucrid_exp;    
	XLOCATOR   locator;
	XTIME      locator_exp; 
#ifdef XTVSER_FEATURE_BDL
    XULONG     bdl_content_last_transmission_time ; /* time in UTC till when the content can be transmitted */
#endif
} XPUSH_CONTENT_REF;
/*End of change*/

#define XPUSH_NO_UCRID NO_UCRID /*NA@NDS add ESPN series support 7/8/2005*/

#define XPUSH_UNSPECIFIED_MID			(0)   /* unspecified material_id     */
#define XPUSH_UNSPECIFIED_VERSION       (0)   /* unspecified material_id ver */

#ifdef XTVSER_FEATURE_XADS
/*Added for Dynamic*/
#define MAX_LENGTH_TARGET_PROFILE (256)
#endif

/*the following sizes may need to be under network definitions h file*/
/*#ifdef XPUSH_CONFIG_SKY_FAMILY or DIRECTTV*/

#define CRID_META_SIZE		4			/*max size of crid metadata*/
#define UCRID_META_SIZE		4			/*max size of ucrid metadata*/
#define LOCATOR_META_SIZE	4			/*max size of locator metadata*/

#define MAX_LOCATORS_PER_UCRID	1		/*max locators for a ucrid*/
/*#endif*/


typedef struct _XCRID_INFO{
	XCRID_HANDLE	handle;					/*handle to crid*/
	XTIME exp_time;							/*expiration time*/
	XDATA metadata ;						/*metadata*/
}XCRID_INFO;

typedef struct _XUCRID_INFO{
	XPUSH_UCRID ucrid;						/*ucrid*/
	XTIME exp_time;							/*expiration time*/
	XDATA metadata ;						/*metadata*/
}XUCRID_INFO;

typedef struct _XLOCATOR_INFO{
	XLOCATOR	locator;					/*event locator*/
	XTIME		start_time;					/*event start time*/
	XDURATION	duration;					/*event duration in milli seconds*/
	XTIME		visibility_time;			/*when should event becomes visible*/
	XULONG		branding_id;				/*id for event display. in DirectTV:channel object id*/
    XUSHORT     display_order;              /*mika added 21/12/01 display order to define in which order to show content*/
	XUSHORT		sub_group_order;			/*[CR63] the sub-group position that this event will be displayed */	
	XUSHORT		material_id;			    /*[CR35] a numeric ID for this piece of content  */
	XUCHAR      version;					/*[CR35] version for the content identified by material_id */
    XDATA       metadata ;                  /*metadata*/
	#ifdef XTVSER_FEATURE_BDL
	XBOOL       is_bdl;                     /*indicate whether if this is a BDL event or a regular one*/
    	XULONG      bdl_ce_position_in_te;      /*The position in broadcast order of CE within TE, 0 will be the first CE*/
    	XULONG      bdl_content_size_msword;    /*expect size of a BDL content in units of 1024*/
    	XULONG      bdl_content_size_lsword;    /*expect size of a BDL content in bytes modulo 1024*/
	XULONG      bdl_content_last_transmission_time ; /* time in UTC till when the content can be transmitted */
	XULONG      bdl_asset_exp_time;	/* BDL Asset Expiration time */
	#endif
	#ifdef XTVSER_FEATURE_XADS
	 XBOOL       is_xad;                     /*indicate whether this an ad event - added for Dynamic*/
    	XAD_INFO    ad_info;                    /*Ad information - added for Dynamic*/
	#endif
}XLOCATOR_INFO;

typedef struct _XCONTENT_INFO{
	XUCRID_INFO		ucrid_info;
	XLOCATOR_INFO	loc_info [MAX_LOCATORS_PER_UCRID];
	XUSHORT			loc_info_size;	/*how many locators*/
}XCONTENT_INFO;

/*option 1:
for phase1 - no hirarchy*/

typedef struct _XRESOLVE_INFO
{
	XCRID_INFO crid;
	XCONTENT_INFO result;
} XRESOLVE_INFO;

typedef XULONG XCRIDRES_HANDLE;

#ifdef XTVSER_FEATURE_XADS

/*XAD_INFO, BDL_INFO, BDL_TYPE, was added for Dynamic*/
typedef struct _XAD_INFO {
	XULONG ad_id;		/* NDS AdId */
	XULONG ad_instance_id; /* NDS AdInstance Id */
	XULONG encoding_profile; /* encoding profile of an AdInstance */
	XUCHAR target_profile[MAX_LENGTH_TARGET_PROFILE]; /* profile expression */
	XUCHAR target_profile_length; /* length of the profile expression */
} XAD_INFO; 

#endif


#endif /* XPUSH_TYPES_H*/
