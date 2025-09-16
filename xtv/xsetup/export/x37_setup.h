/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Setup part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_SETUP_H_
#define _X37_SETUP_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "x37_common.h"  /* Common 37 API definitions */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************/
/** @addtogroup x37_module_error_values */
/* @{ */
/* Module-specific error codes section */

#define XSETUP_ERR_INVALID_PARAMS	X_ERR_CREATE(_COMP_ID_XSETUP,XSTATUS_INVALID_PARAMS,"")  /*!< @brief The setup function failed because
																										of invalid parameters */
/* @} */


/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */
#define 	E_XSETUP_NOTIFY_VALUE_CHANGED ((XNOTIFY_TYPE)385)		/*!< @brief A setup property has been changed.
													 @id The number of the property that has changed.
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_XSETUP_EVENTS  */
/* @} */

/*****************************************************************************/
/* XSETUP definitions section */

/** @addtogroup x37_setup */
/* @{ */

/* Version string */
#define X37_SETUP_VERSION "X37_SETUP (A) 1.0.1"  /*!< @brief API version string. Can be used by clients in their "what.com" strings so that integrators can
								verify compatibility.*/


/** @brief Deletion modes used by the application in case of a disk conflict. */
typedef enum XDEL_MODE_ {
	E_XDEL_MODE_AUTO=0,  /*!< @brief Automatic deletion in which the viewer is not warned of the deletion. */
	E_XDEL_MODE_WARN,    /*!< @brief Automatic deletion in which the viewer is warned of the deletion, and given a chance to stop the recording program a short time before the deletion occurs. */
	E_XDEL_MODE_MANUAL,  /*!< @brief No automatic deletion. The viewer is given the option to delete a program a short time before the recording is stopped. */
	/* Customer specific */

	E_XDEL_MODE_LAST	 /* dummy - last enum value */
} XDEL_MODE;

/** @brief Feature Bits for usage for various features.Each bit is for toggling particular feature */
typedef enum XSETUP_FEATURE_
{
	XSETUP_FEATURE_NONE = 0x00,
	XSETUP_FEATURE_EHDD_ENTITLEMENT = 0x01 /*!< @brief eHDD entitlement. i.e Hard disk can be allowed to be extended or not  */
} XSETUP_FEATURE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************/

/*===========================================================================*/
/** @brief Sets the preferred audio languages.
    @param[in,out] pLangs  The preferred language codes (in the middleware standard).
        The length field of the #XDATA* parameter that is passed in is the length of *data.
        The API passes back the length of the data that has been stored.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetFavoriteAudioLanguage(), XSETUP_SetFavoriteSubtitleLanguage(),
  	  XSETUP_SetClosedCaptions(), XSETUP_SetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_SetFavoriteAudioLanguage (_in_out_ XDATA *pLangs             /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the preferred audio languages.
    @param[in,out] pLangs  The preferred language codes (according to the middleware standard).
        The length field of the #XDATA* parameter that is passed in is the maximum available space for data.
        The API passes back the length of the data loaded into pLangs->data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetFavoriteAudioLanguage(), XSETUP_GetFavoriteSubtitleLanguage(),
  	  XSETUP_GetClosedCaptions(), XSETUP_GetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_GetFavoriteAudioLanguage (_in_out_ XDATA *pLangs             /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the preferred subtitle languages.
    @param[in,out] pLangs  The preferred language codes (in the middleware standard).
        The length field of the #XDATA* parameter that is passed in is the length of *data.
        The API passes back the length of the data that has been stored.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetFavoriteSubtitleLanguage(), XSETUP_SetFavoriteAudioLanguage()
  	  XSETUP_SetClosedCaptions(), XSETUP_SetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_SetFavoriteSubtitleLanguage (_in_out_ XDATA *pLangs           /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the preferred subtitle languages.
    @param[in,out] pLangs  The preferred language codes (in the middleware standard).
        The length field of the #XDATA* parameter that is passed in is the maximum available space for data.
        The API passes back the length of the data loaded into pLangs->data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetFavoriteSubtitleLanguage(), XSETUP_GetFavoriteAudioLanguage(),
  	  XSETUP_GetClosedCaptions(), XSETUP_GetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_GetFavoriteSubtitleLanguage (_in_out_ XDATA *pLangs          /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets closed captions for the system.
    @param[in] on Determines whether closed captions are on.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetClosedCaptions(), XSETUP_SetFavoriteAudioLanguage()
  	  XSETUP_SetFavoriteSubtitleLanguage(), XSETUP_SetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_SetClosedCaptions( _in_ XBOOL on );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns if closed captions are set for the system.
    @param[out] pOn  Indicates whether closed captions are on.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetClosedCaptions(), XSETUP_GetFavoriteAudioLanguage(),
  	  XSETUP_GetFavoriteSubtitleLanguage(), XSETUP_GetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_GetClosedCaptions (_out_  XBOOL *pOn                      /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets whether subtitles of the same language as the
                audio language will be shown.
    @param[in] show  Determines whether redundant subtitles will be shown.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetShowRedundantSubtitle(), XSETUP_SetFavoriteAudioLanguage()
  	  XSETUP_SetFavoriteSubtitleLanguage(), XSETUP_SetClosedCaptions()
*/
PUBFUNC XSTATUS XSETUP_SetShowRedundantSubtitle( _in_ XBOOL show );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns whether subtitles of the same language as the
                audio language will be shown.
    @param[out] pShow  Indicates whether redundant subtitles will be shown.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetShowRedundantSubtitle(), XSETUP_GetFavoriteAudioLanguage(),
  	  XSETUP_GetFavoriteSubtitleLanguage(), XSETUP_GetClosedCaptions()
*/
PUBFUNC XSTATUS XSETUP_GetShowRedundantSubtitle ( _out_ XBOOL *pShow                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets whether to run in single tuner mode
    @param[in] singleTuner If XTRUE will set to run in single tuner mode
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetShowRedundantSubtitle(), XSETUP_SetFavoriteAudioLanguage()
  	  XSETUP_SetFavoriteSubtitleLanguage(), XSETUP_SetClosedCaptions()
*/
PUBFUNC XSTATUS XSETUP_SetSingleTuner( _in_ XBOOL singleTuner );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns whether to run in single tuner mode
    @param[out] singleTuner If XTRUE, should run in single tuner mode
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetShowRedundantSubtitle(), XSETUP_GetFavoriteAudioLanguage(),
  	  XSETUP_GetFavoriteSubtitleLanguage(), XSETUP_GetClosedCaptions()
*/
PUBFUNC XSTATUS XSETUP_GetSingleTuner( _out_ XBOOL *singleTuner                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the time before the start of an event that XTV Services
                should send a reminder notification to the application.
    @param[in] duration  The time difference between the notification and the event.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetTimeBeforeReminder()
*/
PUBFUNC XSTATUS XSETUP_SetTimeBeforeReminder ( _in_ XDURATION duration );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the time before the start of an event start that XTV Services
                should send a reminder notification to the application.
    @param[out] pDuration  The time difference between the notification and the event.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetTimeBeforeReminder()
*/
PUBFUNC XSTATUS XSETUP_GetTimeBeforeReminder ( _out_ XDURATION *pDuration              /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the lower limit of disk free space at which XTV Services
 				should send immediate disk conflict notifications.
    @param[in] duration  The lower limit free space on the disk (in seconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetDiskSizeLimit()
*/
PUBFUNC XSTATUS XSETUP_SetDiskSizeLimit ( _in_ XDURATION duration );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the lower limit of disk free space at which XTV Services
 				should send immediate disk conflict notifications.
    @param[out] pDuration  The lower limit free space on the disk (in seconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetDiskSizeLimit()
*/
PUBFUNC XSTATUS XSETUP_GetDiskSizeLimit ( _out_ XDURATION *pDuration                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the default average bitrate.
    @param[in] bitrate  The default average bitrate (in bits per second).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetDefaultAverageBitrate()
*/
PUBFUNC XSTATUS XSETUP_SetDefaultAverageBitrate ( _in_ XULONG bitrate );
/*==========================================================================*/

/*===========================================================================*/
/**  @brief Sets how much time before event start time its processing should begin
  *
  *  NOTE: This time usualy used for tuning to record channel
  *
  *  @param[in] duration Time before event start in milliseconds
  *
  *  @see XSETUP_GetTimeBeforeRecord
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XSETUP_SetTimeBeforeRecord(
			_in_ XDURATION duration );

/*===========================================================================*/
/** @brief Returns the default average bitrate.
    @param[out] pBitrate  Pointer to the bitrate (in bits per second).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetDefaultAverageBitrate()
*/
PUBFUNC XSTATUS XSETUP_GetDefaultAverageBitrate ( _out_ XULONG *pBitrate              /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the maximum latency allowed for a recording.
    @param[in] duration  The allowed latency (in milliseconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetAllowedLatency()

 	Beyond this amount, the recording is considered a partial recording.
*/
PUBFUNC XSTATUS XSETUP_SetAllowedLatency ( _in_ XDURATION duration );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the maximum latency allowed for a recording.
    @param[out] pDuration  The allowed latency (in milliseconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetAllowedLatency()

 	Beyond this amount, the recording is considered a partial recording.
*/
PUBFUNC XSTATUS XSETUP_GetAllowedLatency ( _out_ XDURATION *pDuration                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the disk conflict application deletion mode.
    @param[in] mode  The deletion mode.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetDeletionMode()
*/
PUBFUNC XSTATUS XSETUP_SetDeletionMode ( _in_ XDEL_MODE mode);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the disk conflict application deletion mode.
    @param[out] pMode  The deletion mode.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetDeletionMode()
*/
PUBFUNC XSTATUS XSETUP_GetDeletionMode (_out_ XDEL_MODE *pMode                       /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the mode in which LEDs are displayed on the front panel.
    @param[in] mode  The display mode for the LEDs: NO LEDS (OFF), (ON), or (DEMO MODE) (see #XLED_MODE enum).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetLedMode()
*/
PUBFUNC XSTATUS XSETUP_SetLedMode (_in_ XLED_MODE mode);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the LED display mode.
    @param[out] pMode  The LED display mode.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetLedMode()
*/
PUBFUNC XSTATUS XSETUP_GetLedMode (_out_ XLED_MODE *pMode                             /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the last played item.
    @param[out] pProgId  The program ID of the last played back program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	XTV Services stores this data after every playback session with
 	the exception of "preview" play sessions. This data is stored per the entire STB,
	regardless of which application requested playback, or the
	destination of the playback.
*/
PUBFUNC XSTATUS XSETUP_GetLastPlayedProg (_out_ XPROGRAM_ID *pProgId                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the guard time to add at the end of a recording.
    @param[in] duration  The end guard time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetEndRecordGuardTime(), XSETUP_SetStartRecordGuardTime()

    @note A default value of 2 minutes is used if guard time is not set.
  	      A setting of (-1) refers to automatic guard time mode.
*/
PUBFUNC XSTATUS XSETUP_SetEndRecordGuardTime (_in_ XDURATION duration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the guard time to add at the end of a recording.
    @param[out] pDuration  The end guard time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetEndRecordGuardTime(), XSETUP_GetStartRecordGuardTime()

	@note A setting of (-1) refers to automatic guard time mode.
*/
PUBFUNC XSTATUS XSETUP_GetEndRecordGuardTime (XDURATION *pDuration                 /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the guard time to add at the beginning of a recording.
    @param[in] duration  The start guard time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetStartRecordGuardTime(), XSETUP_SetEndRecordGuardTime

	@note A default value of 2 minutes is used if guard time is not set.
  	      A setting of (-1) refers to automatic guard time mode.
*/
PUBFUNC XSTATUS XSETUP_SetStartRecordGuardTime (_in_ XDURATION duration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the guard time to add at the beginning of a recording.
    @param[out] pDuration  The start guard time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetStartRecordGuardTime(), XSETUP_GetEndRecordGuardTime

    @note A setting of (-1) refers to automatic guard time mode.
*/
PUBFUNC XSTATUS XSETUP_GetStartRecordGuardTime (_out_ XDURATION *pDuration              /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the grace period for PPV items.
    @param[in] duration  The grace period.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetGracePeriod()

    @note If the grace period is not set, the default grace period is 6 hours.
*/
PUBFUNC XSTATUS XSETUP_SetGracePeriod (_in_ XDURATION duration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the grace period for PPV items.
    @param[out] pDuration  The grace period.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetGracePeriod()
*/
PUBFUNC XSTATUS XSETUP_GetGracePeriod (_out_ XDURATION *pDuration                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the maximum duration of the review buffer file.
    @param[in] duration  The maximum duration of the review buffer file.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetReviewBufferDuration()

    @note If review buffer limit is not set, the default duration is 30 minutes.
*/
PUBFUNC XSTATUS XSETUP_SetReviewBufferDuration (_in_ XDURATION duration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the maximum duration of the review buffer file.
    @param[out] pDuration  The maximum duration of the review buffer file.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetReviewBufferDuration()
*/
PUBFUNC XSTATUS XSETUP_GetReviewBufferDuration (_out_ XDURATION *pDuration               /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the number of tuners currently available for XTV Services usage.
    @param[in] num_tuners  The number of available tuners .
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetNumAvailableTuners()
*/
PUBFUNC XSTATUS XSETUP_SetNumAvailableTuners (_in_ XULONG num_tuners);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the number of tuners currently available for XTV Services usage.
    @param[out] pNum_tuners  The number of available tuners.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetNumAvailableTuners()
*/
PUBFUNC XSTATUS XSETUP_GetNumAvailableTuners (_in_ XULONG *pNum_tuners                      /* \XRPC OUT */ );
/*==========================================================================*/
                                                                                            /* \XRPC_OFF */

/*===========================================================================*/
/** @brief Sets middleware-specific setup data.
    @param[in,out] pMWConfigData Middleware specific setup data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetMWConfig()
*/
PUBFUNC XSTATUS XSETUP_SetMWConfig (_in_out_ XDATA *pMWConfigData                                /* \XRPC IN OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves middleware-specific setup data.
    @param[in,out] pMWConfigData The middleware-specific setup data.
        The length field of the #XDATA* parameter that is passed in is the maximum available space for data.
        This function passes back the length of the data loaded into pLangs->data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetMWConfig()
*/
PUBFUNC XSTATUS XSETUP_GetMWConfig (_in_out_ XDATA *pMWConfigData                                /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the current language of the EPG.
    @param[in] lang_index  The index of the current EPG language. The list of language indexes is maintained internally by the EPG
 					with the value '0' being the default language, 1, 2, etc… for other languages. The exact details are MW-specific
					and are set in the function XSETUP_SetMWConfig().
    @return #XSTATUS_OK   Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetFavoriteEPGLanguage(), XSETUP_SetMWConfig(),  #E_XCATALOG_PROP_EVENT_NAME_EXTENDED

	This settings may be relevant to various sort and filter functions that relate to event name.
*/
PUBFUNC XSTATUS XSETUP_SetFavoriteEPGLanguage (_in_ XUSHORT lang_index );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the current language of the EPG.
    @param[out] lang_index  The index of the current EPG language. The list of language indexes is maintained internally by the EPG
 					with the value '0' being the default language, 1, 2, etc… for other languages. The exact details are MW-specific
					and are set in the function XSETUP_SetMWConfig().
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetFavoriteEPGLanguage(), XSETUP_SetMWConfig(), #E_XCATALOG_PROP_EVENT_NAME_EXTENDED

	This settings may be relevant to various sort and filter functions that relate to event name.
*/
PUBFUNC XSTATUS XSETUP_GetFavoriteEPGLanguage (_out_ XUSHORT *lang_index         /* \XRPC OUT */ );
/*==========================================================================*/

  /**  @brief Returns XTV version value from XSetup database
    *
    *  @param[in] Mximum no of simultaneous recordings supported
    *
    *  @see XSETUP_GetMaxSR
    *
    *  @return XSTATUS_OK if succeded, another status code otherwise 
    */
  PUBFUNC XSTATUS XSETUP_SetMaxSR(_in_ XULONG max_sr);
  
/*===========================================================================*/
  
  /**  @brief Returns XTV version value from XSetup database
    *
    *  @param[out] Maximum no of simultaneous recordings supported
    *
    *  @see XSETUP_SetMaxSR
    *
    *  @return XSTATUS_OK if succeded, another status code otherwise 
    */
  PUBFUNC XSTATUS XSETUP_GetMaxSR(_out_ XULONG *max_sr);
  
/*===========================================================================*/
  
  /**  @brief Returns XTV version value from XSetup database
    *
    *  @param[in] XFRONTEND_TYPE any of the defiend front end types.
    *
    *  @param[in] frontend_max_sr Max SR for the particular front end type.
    *
    *  @see XSETUP_GetMaxSRforFrontEnd 
    *
    *  @return XSTATUS_OK if succeded, another status code otherwise 
    */
  PUBFUNC XSTATUS XSETUP_SetMaxSRforFrontEnd(_in_ XFRONTEND_TYPE type, 
                                              _in_ XULONG frontend_max_sr); 
  
/*===========================================================================*/
  
  /**  @brief Returns XTV version value from XSetup database
    *
    *  @param[in] XFRONTEND_TYPE any of the defiend front end types.
    *
    *  @param[out] Maximum no of simultaneous recordings supported for the particular front end type.
    *
    *  @see XSETUP_SetMaxSRforFrontEnd
    *
    *  @return XSTATUS_OK if succeded, another status code otherwise 
    */
  PUBFUNC XSTATUS XSETUP_GetMaxSRforFrontEnd (_in_ XFRONTEND_TYPE type,
                                              _out_   XULONG * frontend_max_sr);

/*===========================================================================*/
/** @brief Sets the value in the XSetup database about the conversion done
	   *
	   *  @param[in] None
	   *
	   *  @param[out] None
	   *  @return XSTATUS_OK if succeded, another status code otherwise 
	   */
/*===========================================================================*/
  
   PUBFUNC XSTATUS XSETUP_SetPDLDurartionConversionDone(void);
  
/*===========================================================================*/
/**  @brief check if the PDL duration conversion to millisecs is already done
	*
	*  @param[in] None
	*
	*  @param[out] result
		result - XTRUE	 : conversion is not done
		  result - XFALSE  : conversion is already done
	*  @return XSTATUS_OK if succeded, another status code otherwise 
	*/
/*===========================================================================*/
  
   PUBFUNC XSTATUS XSETUP_GetPDLConversionRequired(_out_ XBOOL* result );
  
/*===========================================================================*/
 /**  @brief Stores transfer threshold, at which the transfer of content from internal HDD to external HDD starts, in XSetup DB.
  *
  *  @param[in] xfer_threshold transfer threshold at which the transfer operation should start
  *
  *  @see XSETUP_GetXferThreshold
  *
  *  @return XSTATUS_OK if succeded, other status code otherwise 
  */
  PUBFUNC XSTATUS XSETUP_SetXferThreshold (_in_ XULONG xfer_threshold );
 /*===========================================================================*/
 /**  @brief Returns transfer threshold, at which the transfer of content from internal HDD to external HDD starts, in XSetup DB.
  *
  *  @param[out] pxferThreshold transfer threshold at which the transfer operation should start
  *
  *  @see XSETUP_SetXferThreshold
  *
  *  @return XSTATUS_OK if succeded, other status code otherwise 
  */
  PUBFUNC XSTATUS XSETUP_GetXferThreshold(_out_ XULONG *pxferThreshold			/* \XRPC OUT */);
 /*===========================================================================*/
 /**  @brief Stores whether eHDD entitlement bit value in XSetup DB.
  *
  *  @param[in] XSETUP_FEATURE is for mentioning which feature bit is to be set
  *
  *  @param[in] isEntitled for eHDD entitlement feature bit to be set
  *		
  *	 @see XSETUP_SetEntitlement
  *
  *  @return XSTATUS_OK if succeded, other status code otherwise 
  */
  PUBFUNC XSTATUS XSETUP_SetEntitlement (_in_ XSETUP_FEATURE feature, _in_ XBOOL isEntitled );
 /*===========================================================================*/
 /**  @brief Returns transfer threshold, at which the transfer of content from internal HDD to external HDD starts, in XSetup DB.
  *
  *  @param[in] XSETUP_FEATURE is for mentioning which feature bit is to be retrieved
  *
  *  @param[out] isEntitled return the boolean value of the entitlement bit
  *
  *  @see XSETUP_GetEntitlement
  *
  *  @return XSTATUS_OK if succeded, other status code otherwise 
  */
  PUBFUNC XSTATUS XSETUP_GetEntitlement (_in_ XSETUP_FEATURE feature, _out_ XBOOL *isEntitled 		/* \XRPC OUT */);

      /* \XRPC_ON */
	  
/*===========================================================================*/
/**  @brief This API sets the conflict Interval time in seconds. The conflict 
			interval time should be considered during the booking type 
			conflicts when the conflict strategy specifies it.
	*
	*  @param[in] duration - Conflict Interval time (in seconds).
	*
	*  @param[out] None
	*
	*  @return XSTATUS_OK if succeeded, XSTATUS_ERROR otherwise 
	*/
/*===========================================================================*/
  
   PUBFUNC XSTATUS XSETUP_SetConflictIntervalTime(_in_ XDURATION duration );
  
/*===========================================================================*/
/**  @brief This API gets the conflict Interval time in seconds.
	*
	*  @param[in] None
	*
	*  @param[out] duration - Conflict Interval time (in seconds).
	*
	*  @return XSTATUS_OK if succeeded, XSTATUS_ERROR otherwise 
	*/
/*===========================================================================*/
  
   PUBFUNC XSTATUS XSETUP_GetConflictIntervalTime(_out_ XDURATION *duration );
  
/* @} */

/*===========================================================================*/

  /**  @brief Returns whether the tuner reserved for live
    *
    *  @param[out] boolean value whether tuner reserved for live
    *
    *  @see XSETUP_SetTunerReservedForLive
    *
    *  @return XSTATUS_OK if succeeded, XSTATUS_ERROR otherwise 
    */
PUBFUNC XSTATUS XSETUP_GetTunerReservedForLive(_out_ XBOOL *is_tuner_reserved);

/*===========================================================================*/
  /**  @brief Sets whether the tuner reserved for live
    *
    *  @param[out] boolean value whether tuner reserved for live
    *
    *  @see XSETUP_GetTunerReservedForLive
    *
    *  @return XSTATUS_OK if succeeded, XSTATUS_ERROR otherwise 
    */
PUBFUNC XSTATUS XSETUP_SetTunerReservedForLive(_in_ XBOOL is_tuner_reserved);

/*===========================================================================*/

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_SETUP_H_ */

