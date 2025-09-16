/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
******************************************************************************/

#ifndef API_INIT_INCLUDED
#define API_INIT_INCLUDED

/*! \file apiinit.h
 *  \brief API for GUI
 *
 *
 *
 */

/*! \ingroup apiinit_typedefs
 * @{
 */

/*! \brief  typedef for event Callback Function pointer*/
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
typedef STATUS (*FP_SEND_CORE_EVENT_TO_APPLICATION) (ULONG event, void *payload, USHORT payload_len);
#else
typedef STATUS (*FP_SEND_CORE_EVENT_TO_APPLICATION) (ULONG event, void *payload);
#endif

/*! \brief  typedef for event Callback Function pointer for content straming */
typedef STATUS (*FP_CORE_NOTIFICATION_HANDLER_CB) (ULONG event, void *payload);


typedef STATUS (*FP_SYSTEM_UPDATE_NOTIFICATION_CB) (ULONG event, void *payload, USHORT payload_len);





/**************
 *  Protos    *
 **************/

/*! \ingroup apiinit_functions
 * @{
 */

/* Functions called by core into application at startup */
void InitApplication(void);
/* the application shall fill in the base address of its stack area and the size */
STATUS GetApplicationStack(void **base_addr, ULONG *size);


/* Functions allowed to be called by application during before startup event */
STATUS InitHandlerList(const EVENTHDL *initial_handler);

/*! \brief  Functions to set handler lists */
/****************************************************************************
 *
 *  Function Name : APISetHandlerList
 *
 ******************************************************************************/
/*!
 *  \brief         	 This function communicates the start address of the applications event handler list to core.
 *
 *  \param[in]        *h   			 pointer to the start address of the event handler list.
 *  \return             STATUS		 OK
 *
 ******************************************************************************/
STATUS APISetHandlerList(const EVENTHDL *h);
/****************************************************************************
 *
 *  Function Name : APISetDefaultHandlerList
 *
 ******************************************************************************/
/*!
 *  \brief       		       This function communicates the start address of the applications default event handler list to core.
 *
 *  \param[in]              *h   			 pointer to the start address of the default event handler list.
 * \return 			STATUS		  OK
 *
 ******************************************************************************/
STATUS APISetDefaultHandlerList(const EVENTHDL *h);

/****************************************************************************
 *
 *  Function Name : APISendSelfEvent
 ******************************************************************************/
/*!
 *  \brief 			 This funtion will post an event to App task
 *
 *
 *  \param[]		event
 *  \param[]		*payload         	 	  Pointer to payload
 *  \param[]           payload_length  		  Length of payload.
 *
 *
 *  \return	       STATUS
 *                  		OK                			  On successful
 *                  		ILLEGAL_PARAMETER 	  if payload is null or payload
 *                                    			    	  length > OS_MAX_PAYLOAD_SIZE
 *                  		NOT_OK             		  On failure
 *
 ******************************************************************************/
STATUS APISendSelfEvent (ULONG event, void *payload, int payload_length);

/****************************************************************************
 *
 *  Function Name : APIIsAppEventQueueEmpty
 ******************************************************************************/
/*!
 *  \brief   		 This funtion will heck if the AppEventQueue is Empty or filled with Event
 *
 *
 *  \param[out]	*pQueueStatus 		 gets the queue empty status
 *
 *
 *  \return      		 STATUS
 *                  		OK                 		  On successful
 *                  		NOT_OK          		  On failure
 *
 ******************************************************************************/
STATUS APIIsAppEventQueueEmpty(BOOLEAN *pQueueStatus);

/****************************************************************************
 *
 *  Function Name : APISetMarkerEvent
 *
 ******************************************************************************/
/*!
 *  \brief         	 This function posta a 'marker' event to hte applications event queue.
 *
 *  \param[in]        marker			the event marker to be placed in the event payload
 *  \return             STATUS			OK, ERROR
 *
 ******************************************************************************/

/*! @} */
STATUS APISetMarkerEvent(ULONG marker);

/* Various initialisation functions */
STATUS InitRequestNVRAM(USHORT number_bytes);
STATUS InitFavChannels(UBYTE *no_of_fav_channels, UBYTE size_of_private_data);

/* db manager initialisation */
STATUS InitSdtMode(TABLE_TYPE mode);
STATUS InitEitServices(ULONG num_services, UBYTE *num_days);
/*! @} */


/**************
 *  typedefs    *
 **************/

/*!\brief  OOB configuration parameters*/
typedef struct oob_config_param
{
    ULONG        oct_region_id;
    ULONG        reserved1;
    ULONG        reserved2;
    BOOLEAN      dhcp_enable;
    BOOLEAN      oct_over_satellite;
}OOB_CONFIG_PARAM;


/*! \ingroup apiinit_types
 * @{
 */

/*!\brief  details about audio preferences*/
typedef enum
{
    AUDIO_LANGUAGE_PREFERRED_OVER_TYPE,
    AUDIO_TYPE_PREFERRED_OVER_LANGUAGE
}AUDIO_PREFERENCE;

/*!\brief  details about audio preferences*/
typedef enum
{
    NO_LANGUAGE_PREFERENCE,
    AUDIO_LANGUAGE_PREFERRED_OVER_SUBTITLE,
    SUBTITLE_LANGUAGE_PREFERRED_OVER_AUDIO
}COMPONENT_REC_PREFERENCES;

/*!\brief Config data to be passed by EPGE while using SET_SATELLITE_GENERIC_TUNING */
typedef enum
{
    ENABLE_SAT_GENERIC_TUNING_WITHOUT_LNB, /* For projects that don't use LNB, but have Sat_Generic Tuning */
    ENABLE_SAT_GENERIC_TUNING_WITH_LNB,    /* For projects that use LNB and have Sat_Generic Tuning */
    DISABLE_SAT_GENERIC_TUNING             /* To disable Sat_Generic Tuning. This will be the default case */
}SAT_GENERIC_TUNING_MODE;

/*!\brief config data to be passed by EPGE while using PF_SCHEDULING_MODE_FOR_PSEUDO_PF_ENABLED*/
typedef enum
{
    ENABLE_EITPF_BASED_ON_SDT_FLAG, /* This will be the default option for Projects with PSEUDO_PF */
    DISABLE_EITPF_SCHEDULING, /* For IPMDU, PF will not be transmitted.so always generate pseudo PF without scheduling for PF*/
    ENABLE_EITPF_SCHEDULING_ALWAYS /* For TC, SDT values are not reliable. Always schedule, on timeout generate Pseudo PF */
}EITPF_SCHEDULING_MODE;

/*!\brief Different tables which can request for unsubscribing table acquisition notification: to be used as masks. */
typedef enum _unsubscribe_table_acq_notification_mask_
{
    UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_NONE  = 0x00000000,
    UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_EITSC = 0x00000001,
    UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_SDT   = 0x00000002
    /* In future, if application doesn't want the notifications for any
       other tables, add new enum members. */
}UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_MASK;

/*!\brief  core configuration parameters*/
typedef enum
{
    ACQUIRE_TDT,
    ACQUIRE_TOT,
    ENABLE_AMS,    /* To Enable/Disable AMS */
    ENABLE_INTERACTIVE_APPS_SUBTITLES,
    ENABLE_FPRINT_PRIORITY,
    SELECT_LNB,
    INTERACTIVE_APP_RUNNING,
    PREFFERED_SUBTITLING,
    DOWNLOAD_SPOOFING,
    CA_HOLE_SKIP_LENGTH_SECONDS,
    UNUSED1,
    UNUSED2,
        /* for unified engine the structure variable added */
    ALLOW_4_3_ON_16_9_DISPLAY,
    SET_VOLUME_BOUQUET,
    NO_SI_ACQUIRE_FOR_OTHER_NETWORK,
    ENABLE_MULTIPLE_GO_FOR_SUBTITLES,
    NDS_CARD_REQUIRED_FOR_CAM,
    OCT_SATELLITE,
    SELECT_AUDIO_PREFERENCE,
    ENABLE_TELETEXT_SUBTITLE,
    ENABLE_DVB_SUBTITLE,
    ENABLE_THIRD_PARTY_INTERACTIVE,
        /* Transperancy for teletext subtitle background.
        ** Valid rage 0-255 and Default is 128 ie., 50% */
    TELETEXT_SUBTITLE_BG_TRANSPARENCY,
        /* Transperancy for teletext magazine background.
        ** Valid rage 0-255 and Default is 255 ie., 100%(opaque) */
    TELETEXT_MAGAZINE_BG_TRANSPARENCY,
    ENABLE_HD_SUPPORT,
        /* Application preference to indicate the FEC to be used */
    FEC_AUTO_MODE_FLAG,
    SOFTWARE_DOWNLOAD_WAIT_TIME, /* Time to wait start update after going to standby */
    USER_CONFIRM_IMMEDIATE_DOWNLOAD, /* To post event to application when forced download emm is received */
    SET_SATELLITE_GENERIC_TUNING,  /* RAYSAT_TUNING_SUPPORT  Satellite Generic Tuning */
    ENABLE_SSU_BAT,
    USER_CONFIRM_DOWNLOAD, /* To post event to application when forced/normal download emm is received */
    THIRD_PARTY_NETWORK_ID, /*Third party network ID used by application*/
        /*after ts_id registeration by app, core would notify app about Pat ts_id mismatch*/
    DVB_TEXT_PREFIX, /* The Text prefix value to be inserted into SI strings. Required for OCN */
        /*OCN HE do not transmit string prefix, core is required to insert the prefix value for OCN */
    IGNORE_NDS_PRIVATE_DATA_SPECIFIER,  /* To enable or disable Private Data specifier check*/
        /*The private descriptors used in OCN which may or may not have private data specifer descriptor prefix */
        /* for all the private data specifier prefix, the check should either enable all or disable all*/
        /*When set to TRUE ignores specifer check. 3rd Party private data specifiers are also ignored */
    UNSUBSCRIBE_EIT_SCHED_NOTIFICATIONS, /* To refrain from posting EV_NEW_EIT_SCH_SUB_TABLE */
    KEEP_DISPLAY_FORMAT_IN_DOWNSCALED_VIDEO, /* To apply aspect ratio and display format in PIG window */
    FULL_SCREEN_OSD_STATE, /* To reset the timer of finger print, if on Full screen EPG */
    PF_SCHEDULING_MODE_FOR_PSEUDO_PF_ENABLED, /* To set the pf scheduling mode, for PSEUDO_PF supported projects*/
    VOD_NETWORK_ID, /* CQ859305: NetworkID assigned for VOD services by Engine. So CORE doesn't monitor SI on this */
    SELECT_SUB_CC_DISPLAY_PREFERENCE,     /* Application preference to indicate the sub and cc display pref */
    DISABLE_SUBTITLES_IN_DEFAULT_LANGUAGE, /* Disable the display of subtitles in default subtitle language */
    ENABLE_CC_VBI, /* Enable CC 608 Vbi reinsertion. */
    UNSUBSCRIBE_TABLE_ACQ_NOTIFICATIONS, /* CQ1278957: Through this interface, APP can
                             unsubscribe the table acquisition notifications from Core. */
    TUNER_LOOP_THROUGH_STATUS,/* To know the tuner loop through connection in CORE */
    SET_MAX_SR, /*CQ1493527: To set the MAX SR count to CORE and By default this value will be 2 */
    THIRD_PARTY_PURCHASE_BIT_STATUS /* CQ1719368: To know the purchase for third party bit status 1. purchase for 3rd party bit state */
}CORE_CONFIG_PARAM;

/*! @} */

/*! \ingroup apiinit_functions
 * @{
 */

/****************************************************************************
 *
 *  Function Name : APISetCoreConfigParam
 *
 ******************************************************************************/
/*!
 *  \brief         	This API will be used by Application to Enable Certain Features in CORE.
 *
 *  \param[in]        param			Setting configurable parameter on CORE
 *								Selecting LNB option
 *  \param[in]        config_data		Value to set for configurable parameter
 *  \return             STATUS			NOT_OK / OK
 *
 ******************************************************************************/
STATUS APISetCoreConfigParam(CORE_CONFIG_PARAM param, TAG config_data);

/*! @} */

/****************************************************************************
 *
 *  Function Name : APISetEventCallback
 *
 ******************************************************************************/
/*!
 *  \brief         	This API will be used by Application to set the event call
 *                  back function.
 *
 *  \param[in]      fpEventCallbackFunction The function pointer of the
 *                  callback function.
 *
 *  \return         STATUS			ILLEGAL_PARAMETER / OK
 *
 ******************************************************************************/

STATUS APISetEventCallback(FP_SEND_CORE_EVENT_TO_APPLICATION fpEventCallbackFunction);

/******************************************************************************
 * Function: APIGetCommandLineArguments
 ******************************************************************************/
 /*!
 *  Function Name 		. APIGetCommandLineArguments
 *  \brief              . This API gets the command line arguments comes to nds_main function.
 *
 *  \param[in\out]      . ULONG *argc  - out - Get the command line arguments count stored in global variable
 *                        cmd_line_arg_count
 *
 *                        const UBYTE*** const argv - out - Get the command line arguments stored in global
 *                        2D pointer cmd_line_arguments
 *
 *  \return             . void
 *
 ******************************************************************************/
void APIGetCommandLineArguments(ULONG *argc, const UBYTE*** const argv);

/******************************************************************************
 * Function: APIEnableFeature
 ******************************************************************************/
 /*!
 *  Function Name 		. APIEnableFeature
 *  \brief              . This API used to control a feature runtime.
 *
 *  \param[in]      . ENUM feature  - Will decide which feature to enable/disable
 *
 *  \param[in]      BOOLEAN enabled - Flag used to enable of diable feature
 *
 *  \return             . OK - On Success
                          NOT_OK On Failure
 *
 ******************************************************************************/
STATUS APIEnableFeature(FEATURE_ID feature, BOOLEAN enabled);

/******************************************************************************
 * Function: APIRegisterNotificationHandlerCB
 ******************************************************************************/
 /*!
 *  Function Name 		. APIRegisterNotificationHandlerCB
 *  \brief              . This API will be used by Application to set the middleware
 *							notfication callback handler function.
 *
 *  \param[in]      event_mask	- events to be notified to the handler
 *					Currenlty its a "dont care".
 *					Only Content streaming related events will be notified
 *
 *  \param[in]      nofity_cb - The function pointer of the
 *                  callback function.
 *
 *
 *  \return         STATUS			ILLEGAL_FEATURE/ ILLEGAL_PARAMETER / OK

 *
 ******************************************************************************/

STATUS APIRegisterNotificationHandlerCB (ULONG event_mask, FP_CORE_NOTIFICATION_HANDLER_CB notify_cb);


/******************************************************************************
 * Function: APIRegisterNotificationHandlerCB
 ******************************************************************************/
 /*!
 *  Function Name       . APIRegisterForSystemUpdates
 *  \brief              . This API will be used to register system updates
 *                          notfication callback handler function.
 *
 *  \param[in]      event_mask  - events to be notified to the handler
 *                  Currenlty its a "dont care".
 *                  Only Sync and Go related events will be notified
 *
 *  \param[in]      nofity_cb - The function pointer of the
 *                  callback function.
 *
 *
 *  \return         STATUS          ILLEGAL_FEATURE/ ILLEGAL_PARAMETER / OK

 *
 ******************************************************************************/

STATUS APIRegisterForSystemUpdates (ULONG event_mask, FP_SYSTEM_UPDATE_NOTIFICATION_CB notify_cb);


#endif


