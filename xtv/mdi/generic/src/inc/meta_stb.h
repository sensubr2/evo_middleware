/*===========================================================================*/
/** @mainpage  meta_stb.h -- XTV Services (Metadata) STB-specific include file
 *
 *  This file contains all definitions required for access to the XTV Services
 *  (Metadata) STB-specific services.
 *
 *  Copyright (C) 2000 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 31-07-03
 *
 * @image html nds_color.jpg
 */
/*===========================================================================*/

/******************** TYPE DEFINITIONS ****************************************/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*
  Memory pool and the maximal number of contexts that may be active at once
  definitions.
  VER_MAX_RECORD_CONTEXTS and VER_MAX_PLAY_CONTEXTS are the maximum number of
  simultaneous record and playbacks that are allowed from MDI point of view.
  In meta_ver.c the master and play contexts are independent.
  In the metadata manager each master context has its play context and each
  play context has its master context and thus their maximal number is the same.
 */

#ifdef XTVSER_FEATURE_NSR
	#define MEM_POOL_PER_RECORD 				20000 	/*20KB need per record connection*/
	#define MEM_POOL_LARGE_PMT 					20000  	/*20KB*/
	#define MEM_POOL_PER_PLAY  					68000	/*68KB*/
	#define MEM_POOL_4K_DRIVE_PER_CONTEXT       12500   /*12.5KB*/
	#define META_CONTEXT_PER_RECORD 			2
#ifdef META_PDL
 	#define MEM_POOL_PER_PDL					5000    /*5KB*/
#else
 	#define MEM_POOL_PER_PDL					0    /*0KB*/
#endif /*META_PDL*/
#endif /*XTVSER_FEATURE_NSR*/

#ifdef META_DUAL_DECODE
	#define META_MAX_CONTEXTS				16
	#define VER_MAX_RECORD_CONTEXTS			8
	#define VER_MAX_PLAY_CONTEXTS			4
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(622000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(442000 / sizeof(XULONG))
#endif
#elif defined (META_BUILD_HN_CLIENT)
	#define META_MAX_CONTEXTS				1
	#define VER_MAX_RECORD_CONTEXTS			0
	#define VER_MAX_PLAY_CONTEXTS			2
	#define MEM_POOL_LW				(172000 / sizeof(XULONG))
#elif defined (META_BUILD_HN) /* server */
	#define META_MAX_CONTEXTS				16
	#define VER_MAX_RECORD_CONTEXTS			8
	#define VER_MAX_PLAY_CONTEXTS			8
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(2448160 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(2268160 / sizeof(XULONG))
#endif
#elif defined (HR20)
	#define META_MAX_CONTEXTS				16
	#define VER_MAX_RECORD_CONTEXTS			8
	#define VER_MAX_PLAY_CONTEXTS			8
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(2448160 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(2268160 / sizeof(XULONG))
#endif
#elif defined (MEDIA_STREAMER) /* 10 index frames per second */
	#define META_MAX_CONTEXTS				8
	#define VER_MAX_RECORD_CONTEXTS			4
	#define VER_MAX_PLAY_CONTEXTS			2
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(370000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(270000 / sizeof(XULONG))
#endif
#elif defined (META_SUPPORT_3_TUNERS)
	#define META_MAX_CONTEXTS				10
	#define VER_MAX_RECORD_CONTEXTS			6
	#define VER_MAX_PLAY_CONTEXTS			2
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW			    (470000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW			    (330000 / sizeof(XULONG))
#endif/*end of 3 tuner*/
#elif defined (XTVSER_FEATURE_SUPPORT_4SR)/*begin of 4sr*/
	#define META_MAX_CONTEXTS				12
	#define VER_MAX_RECORD_CONTEXTS			8
	#define VER_MAX_PLAY_CONTEXTS			2
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memmory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(540000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(360000 / sizeof(XULONG))
#endif/*4sr*/
#if defined (XTVSER_FEATURE_MDI_ENLARGED_PMT) && defined (META_PDL)
	#define META_MAX_CONTEXTS				13
	#define META_MAX_PDL_CONTEXTS			1
	#define VER_MAX_RECORD_CONTEXTS			9
	#define VER_MAX_PLAY_CONTEXTS			2
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(790000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(590000 / sizeof(XULONG))
#endif//#endif /*4sr+large pmt+ PDL*/
#elif defined (XTVSER_FEATURE_MDI_ENLARGED_PMT)
	#define META_MAX_CONTEXTS				12
	#define VER_MAX_RECORD_CONTEXTS			8
	#define VER_MAX_PLAY_CONTEXTS			2
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(720000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(540000 / sizeof(XULONG))
#endif//#endif/*XTVSER_FEATURE_MDI_ENLARGED_PMT and 4sr*/
#elif defined (META_PDL)
	#define META_MAX_CONTEXTS				13
	#define META_MAX_PDL_CONTEXTS			1
	#define VER_MAX_RECORD_CONTEXTS			9
	#define VER_MAX_PLAY_CONTEXTS			2
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memmory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(570000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(370000 / sizeof(XULONG))
#endif
#endif/*4sr and PDL-End of 4sr*/
#elif defined (XTVSER_FEATURE_NSR)/*begin of nSR*/
	#define VER_MAX_PLAY_CONTEXTS			2
#if  XTVSER_FEATURE_NSR == 5
	#define VER_MAX_RECORD_CONTEXTS			10
	#define META_MAX_CONTEXTS				14
#elif  XTVSER_FEATURE_NSR == 6
	#define VER_MAX_RECORD_CONTEXTS			12
	#define META_MAX_CONTEXTS				16
#elif  XTVSER_FEATURE_NSR == 7
	#define VER_MAX_RECORD_CONTEXTS			14
	#define META_MAX_CONTEXTS				18
#elif  XTVSER_FEATURE_NSR == 8
	#define VER_MAX_RECORD_CONTEXTS			16
	#define META_MAX_CONTEXTS				20
#elif  XTVSER_FEATURE_NSR == 16
        #define VER_MAX_RECORD_CONTEXTS     32
        #define META_MAX_CONTEXTS           36
#endif

#ifdef META_PDL
	#define META_MAX_PDL_CONTEXTS			1	
#if  XTVSER_FEATURE_NSR == 5
	#define VER_MAX_RECORD_CONTEXTS			11
	#define META_MAX_CONTEXTS				15
#elif  XTVSER_FEATURE_NSR == 6
	#define VER_MAX_RECORD_CONTEXTS			13
	#define META_MAX_CONTEXTS				17
#elif  XTVSER_FEATURE_NSR == 7
	#define VER_MAX_RECORD_CONTEXTS			15
	#define META_MAX_CONTEXTS				19
#elif  XTVSER_FEATURE_NSR == 8
	#define VER_MAX_RECORD_CONTEXTS			17
	#define META_MAX_CONTEXTS				21
#endif
#endif/*META_PDL*/

/* 1 transcoding to disk : 2 VER_MAX_RECORD_CONTEXTS + 2 VER_MAX_PLAY_CONTEXTS */
/* 1 transcoding to net(RB streaming) : 2 VER_MAX_RECORD_CONTEXTS + 2 VER_MAX_PLAY_CONTEXTS */
/* 1 transcoding to net(Recorded content streaming) : 2 VER_MAX_PLAY_CONTEXTS */
/* 1 transfer to net : VER_MAX_PLAY_CONTEXTS increased by 2 */
/* Below configuration is with 2 transcoder support + Sideloading Support */
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
	#define VER_MAX_PLAY_CONTEXTS			8
#if  XTVSER_FEATURE_NSR == 5
	#define VER_MAX_RECORD_CONTEXTS			15	
	#define META_MAX_CONTEXTS				25
#elif  XTVSER_FEATURE_NSR == 6
	#define VER_MAX_RECORD_CONTEXTS			17
	#define META_MAX_CONTEXTS				27
#elif  XTVSER_FEATURE_NSR == 7
	#define VER_MAX_RECORD_CONTEXTS			19
	#define META_MAX_CONTEXTS				29
#elif  XTVSER_FEATURE_NSR == 8
	#define VER_MAX_RECORD_CONTEXTS			21
	#define META_MAX_CONTEXTS				31
#endif
#endif

#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(((MEM_POOL_PER_RECORD*VER_MAX_RECORD_CONTEXTS)+MEM_POOL_PER_PLAY+MEM_POOL_PER_PDL+(MEM_POOL_4K_DRIVE_PER_CONTEXT*META_MAX_CONTEXTS)) / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(((MEM_POOL_PER_RECORD*VER_MAX_RECORD_CONTEXTS)+MEM_POOL_PER_PLAY+MEM_POOL_PER_PDL) / sizeof(XULONG))
#endif/*4K*/
/*end of XTVSER_FEATURE_NSR*/
#else /* the default, i.e. 2SR */
	#define META_MAX_CONTEXTS				8
	#define VER_MAX_RECORD_CONTEXTS			4
	#define VER_MAX_PLAY_CONTEXTS			2
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(330000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(230000 / sizeof(XULONG))
#endif /*default 2sr*/
#if defined (XTVSER_FEATURE_MDI_ENLARGED_PMT) && defined (META_PDL)
	#define META_MAX_CONTEXTS				9
	#define META_MAX_PDL_CONTEXTS			1
	#define VER_MAX_RECORD_CONTEXTS			5
	#define VER_MAX_PLAY_CONTEXTS			2
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(490000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(370000 / sizeof(XULONG))
#endif
//#endif/*2sr+large pmt+ PDL*/
#elif defined (XTVSER_FEATURE_MDI_ENLARGED_PMT)
	#define META_MAX_CONTEXTS				8
	#define VER_MAX_RECORD_CONTEXTS			4
	#define VER_MAX_PLAY_CONTEXTS			2
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(420000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(320000 / sizeof(XULONG))
#endif
//#endif/*2sr+large pmt*/
/*	In case both PDL and BDL are defined */
#elif defined (META_PDL_FEATURE) && defined (META_BDL)
	#define META_MAX_CONTEXTS				10
	#define META_MAX_PDL_CONTEXTS			2
	#define VER_MAX_RECORD_CONTEXTS			6
	#define VER_MAX_PLAY_CONTEXTS			2
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(430000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(290000 / sizeof(XULONG))
#endif
//#endif/*2sr+pdl+bdl*/
#elif defined (XTVSER_FEATURE_STREAMING_SUPPORT) && defined (XTVSER_FEATURE_SIDELOADING_SUPPORT)&& defined (META_PDL_FEATURE)
    /* The above contexts are for 3 sr + 1 playback + 1 transcoding to disk OR transcoding to net  + 1 transfer to net + 1 PDL */
    /* This is for the 7356 STB with transcoding. For reference, this is the calculation used: */
    /* 1 recording xconnection : 2 VER_MAX_RECORD_CONTEXTS */
    /* 1 transcoding to disk : 2 VER_MAX_RECORD_CONTEXTS + 2 VER_MAX_PLAY_CONTEXTS */
    /* 1 transcoding to net : VER_MAX_PLAY_CONTEXTS increased by 2 */
    /* 1 transfer to net : VER_MAX_PLAY_CONTEXTS increased by 2 */
    /* 1 playback : VER_MAX_PLAY_CONTEXTS increased by 2 */
    #define MEM_POOL_PER_RECORD                 20000   /*20KB need per record connection*/
    #define MEM_POOL_LARGE_PMT                  20000   /*20KB*/
    #define MEM_POOL_PER_PLAY                   68000   /*68KB*/
    #define MEM_POOL_4K_DRIVE_PER_CONTEXT       12500   /*12.5KB*/
    #define MEM_POOL_PER_PDL                    5000    /*5KB*/
    
   #define META_MAX_CONTEXTS                17
   #define META_MAX_PDL_CONTEXTS            1
   #define VER_MAX_RECORD_CONTEXTS          9
   #define VER_MAX_PLAY_CONTEXTS            7

#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
   /* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
    #define MEM_POOL_LW             (((MEM_POOL_PER_RECORD*VER_MAX_RECORD_CONTEXTS)+MEM_POOL_PER_PLAY+MEM_POOL_PER_PDL+(MEM_POOL_4K_DRIVE_PER_CONTEXT*META_MAX_CONTEXTS)) / sizeof(XULONG))
#else
    #define MEM_POOL_LW             (((MEM_POOL_PER_RECORD*VER_MAX_RECORD_CONTEXTS)+MEM_POOL_PER_PLAY+MEM_POOL_PER_PDL) / sizeof(XULONG))
#endif/*4K*/

#elif defined (XTVSER_FEATURE_STREAMING_SUPPORT) && defined (XTVSER_FEATURE_SIDELOADING_SUPPORT)

	#define META_MAX_CONTEXTS				16
    #define VER_MAX_RECORD_CONTEXTS			8 
	#define VER_MAX_PLAY_CONTEXTS			7  
	
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(520000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(400000 / sizeof(XULONG))
#endif/*2sr + STREAMING + SIDELOADING */
/*	In case either PDL feature is ON Or BDL feature is ON. 
	There is no need for a separate case for BDL. BDL requires no special memory allocation
	The assumption in MDI - in case BDL is defined, we define PDL as well */
#elif defined (META_PDL_FEATURE) || defined (META_BDL)
   #define META_MAX_CONTEXTS				9
   #define META_MAX_PDL_CONTEXTS			1	
   #define VER_MAX_RECORD_CONTEXTS			5
   #define VER_MAX_PLAY_CONTEXTS			2

#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
/* assuming 20K memory increase per recording/PDL + 20K for chop / chop&save*/
	#define MEM_POOL_LW				(380000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(260000 / sizeof(XULONG))
#endif
//#endif/*2SR+PDL|BDL*/
/*	************ TBD ************ - 
	Currently assuming META_BUILD_ES_PES_INDEXING 
	means Fosh: on GRV - 6SR, on Cogeco can be up to 8SR 
*/
#elif defined (META_BUILD_ES_PES_INDEXING)
	#define META_MAX_CONTEXTS				13
	#define VER_MAX_RECORD_CONTEXTS			8 /* 8 SR is needed by Fosh, no late PECMs, no conversions, no chop and save, no real PDL */
   	#define META_MAX_PDL_CONTEXTS			1 /* in case META_PDL is defined, to avoid compilation errors */
	#define VER_MAX_PLAY_CONTEXTS			2
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
	/* assuming 20K memory increase per recording	(again, no need for chop and save/PDL) */
	#define MEM_POOL_LW				(495000 / sizeof(XULONG))
#else
	#define MEM_POOL_LW				(335000 / sizeof(XULONG))
#endif
#endif/*2sr+META_BUILD_ES_PES_INDEXING*/
#endif/*End*/

/*
  This prototype has been moved to meta_def.h, so that only that one file need
  be included in order to start the Metadata.  This file (meta_stb.h) is needed
  only by the Metadata sources, and only for debugging purposes.
META_STATUS MetaInit	(META_MESSAGE_LEVEL		messageLevel);
 */

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Print information about a recording
 *
 *   This function shows the current status of a context.  This involves showing
 *	 the current status of all of the components initialized in MetaInit.
 *
 *   @param[in] masterConHandle		Master Context number
 *
 *   @param[in] fullStat			indicates detail of status information requested
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRecordStat	(META_CONTEXT		masterConHandle,
							 int					fullStat);

/*===========================================================================*/
/** @brief Print information about a playback
 *
 *   This function shows the current status of a context.  This involves showing
 *   the current status of all of the components initialized in MetaInit.
 *
 *   @param[in] playConHandle				Context number
 *
 *   @param[in] fullStat			indicates detail of status information requested
 *
 *   @return status of functions called
 *
 */
/*===========================================================================*/
META_STATUS MetaPlayStat	(META_CONTEXT			playConHandle,
							 int					fullStat);


/** @}
    * End of group belonging
    */
