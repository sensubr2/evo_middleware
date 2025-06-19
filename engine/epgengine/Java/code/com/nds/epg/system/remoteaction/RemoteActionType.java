/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.system.remoteAction						*
 *  File Name           :  RemoteActionType.java    						    *
 *  Author              :  Ashwin N	                                    	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface containing all remote actions              *
 *  						which needs to be handled      			            *
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.remoteaction;

/**
 * The <code>RemoteActionType</code> constants are the different types of remote
 * actions which the Panorama agent or Companion Device requests for.
 * 
 */
public interface RemoteActionType {

	/**
	 * Perform reboot.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will not get any associated data object(application will get a null
	 * object), only reboot has to be performed.
	 * </p>
	 */
	public static final int PERFORM_REBOOT = 1;

	/**
	 * Perform factory reset.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will not get any associated data object(application will get a null
	 * object), only factory reset has to be performed.
	 * </p>
	 */
	public static final int PERFORM_FACTORY_RESET = 2;

	/**
	 * Perform formatting of hard disk.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will not get any associated data object(application will get a null
	 * object), formatting of hard disk needs to be done.
	 * </p>
	 */
	public static final int PERFORM_FORMAT_HARD_DISK = 3;

	/**
	 * Set the audio delay with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the audio delay to be
	 * set in milliseconds.
	 * </p>
	 */
	public static final int SET_AUDIO_DELAY = 101;

	/**
	 * Set the audio(enable/disable) status with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Boolean} object, which contains the audio status to be
	 * set with STB. If the value is true, audio has to be enabled, if false,
	 * audio has to be disabled.
	 * </p>
	 */
	public static final int SET_AUDIO_STATUS = 102;

	/**
	 * Set the primary audio language with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link String} object, which contains the ISO code of the
	 * language.
	 * </p>
	 */
	public static final int SET_PRIMARY_AUDIO_LANGUAGE = 103;

	/**
	 * Set the secondary audio language with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link String} object, which contains the ISO code of the
	 * language.
	 * </p>
	 */
	public static final int SET_SECONDARY_AUDIO_LANGUAGE = 104;

	/**
	 * Set the scart TV video output with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains one of the video format
	 * needs to be set, which will be the one defined in
	 * {@link com.nds.epg.system.ScartControl}
	 * </p>
	 */
	public static final int SET_SCART_TV_VIDEO_OUTPUT_FORMAT = 105;

	/**
	 * Set the record start guard time with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the start guard time in
	 * seconds, which needs to be set
	 * </p>
	 */
	public static final int SET_RECORD_START_GUARD_TIME = 106;

	/**
	 * Set the record end guard time with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the end guard time in
	 * seconds, which needs to be set
	 * </p>
	 */
	public static final int SET_RECORD_END_GUARD_TIME = 107;

	/**
	 * Set the disk space management mode with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the disk space
	 * management mode, which will be the one defined in
	 * {@link com.nds.epg.system.DiskControl}
	 * </p>
	 */
	public static final int SET_DISK_MANAGEMENT_MODE = 108;

	/**
	 * Set the Review buffer depth with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the review buffer depth
	 * in seconds, which needs to be set
	 * </p>
	 */
	public static final int SET_REVIEW_BUFFER_DEPTH = 109;

	/**
	 * Set the primary subtitle language with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link String} object, which contains the ISO code of the
	 * language.
	 * </p>
	 */
	public static final int SET_PRIMARY_SUBTITLE_LANGUAGE = 110;

	/**
	 * Set the secondary subtitle language with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link String} object, which contains the ISO code of the
	 * language.
	 * </p>
	 */
	public static final int SET_SECONDARY_SUBTITLE_LANGUAGE = 111;

	/**
	 * Set the subtitle(enable/disable) status with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Boolean} object, which contains the subtitle status to
	 * be set with STB. If the value is true, subtitle has to be enabled, if
	 * false, subtitle has to be disabled.
	 * </p>
	 */
	public static final int SET_SUBTITLE_STATUS = 112;

	/**
	 * Set the SD video aspect ration with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the aspect ratio, which
	 * will be one defined in {@link com.nds.epg.system.VideoOutputGroup}
	 * </p>
	 */
	public static final int SET_SD_VIDEO_ASPECT_RATIO = 113;

	/**
	 * Set the HD video aspect ration with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the aspect ratio, which
	 * will be one of the aspect ratio defined in
	 * {@link com.nds.epg.system.VideoOutputGroup}
	 * </p>
	 */
	public static final int SET_HD_VIDEO_ASPECT_RATIO = 114;

	/**
	 * Set the SD video conversion setting with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the video conversion
	 * setting, which will be one of the display format defined in
	 * {@link com.nds.epg.system.DisplayFormatType}
	 * </p>
	 */
	public static final int SET_SD_VIDEO_CONVERSION_SETTING = 115;

	/**
	 * Set the HD video conversion setting with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the video conversion
	 * setting, which will be one of the display format defined in
	 * {@link com.nds.epg.system.DisplayFormatType}
	 * </p>
	 */
	public static final int SET_HD_VIDEO_CONVERSION_SETTING = 116;

	/**
	 * Set standby/normal mode
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Boolean} object. If the value is true, go to standby,
	 * else come out of standby
	 * </p>
	 */
	public static final int SET_STANDBY_STATUS = 117;

	/**
	 * Enable/disable HDMI output.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Boolean} object. If the value is true, enable HDMI
	 * output, else disable HDMI output.
	 * </p>
	 */
	public static final int SET_HDMI_OUTPUT_STATUS = 118;

	/**
	 * Set the HDMI video output resolution.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link HDResInfo} object, which contains the HDMI video output
	 * resolution & refresh rate to be set, which will be one of the values define
	 * in {@link com.nds.epg.system.hd.HDConstant}. If HDResInfo.refresh_rate 
	 * is RF_RATE_AUTO, then application can consider resolution and ignores 
	 * refresh rate.
	 * </p>
	 */
	public static final int SET_HDMI_VIDEO_OUTPUT_RESOLUTION = 119;

	/**
	 * Set the scart VCR video output format with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains one of the video format
	 * needs to be set, which will be the one defined in
	 * {@link com.nds.epg.system.ScartControl}
	 * </p>
	 */
	public static final int SET_SCART_VCR_VIDEO_OUTPUT_FORMAT = 120;

	/**
	 * Set the urgent messages icon(enable/disable) status with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Boolean} object, which contains the urgent messages
	 * icon status to be set with STB. If the value is true, icon has to be
	 * enabled, if false, icon has to be disabled.
	 * </p>
	 */
	public static final int SET_URGENT_MESSAGES_ICON_ENABLE_STATUS = 121;

	/**
	 * Set the reminder notification time with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the reminder
	 * notification time in seconds
	 * </p>
	 */
	public static final int SET_REMINDER_NOTIFICATION_TIME = 122;

	/**
	 * Set the reminder auto tune status with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the reminder auto tune
	 * option defined in {@link com.nds.epg.system.VideoControl}
	 * </p>
	 */
	public static final int SET_REMINDER_AUTO_TUNE_STATUS = 123;

	/**
	 * Set the banner banner timeout with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the banner timeout in
	 * seconds
	 * </p>
	 */
	public static final int SET_CHANNEL_BANNER_TIMEOUT = 124;

	/**
	 * Set the EPG language with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link String} object, which contains the ISO code of the
	 * language.
	 * </p>
	 */
	public static final int SET_EPG_LANGUAGE = 125;

	/**
	 * Set the parental level with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the parental level to
	 * be set
	 * </p>
	 */
	public static final int SET_PARENTAL_LEVEL = 126;

	/**
	 * Set the auto standby status(enable/disable) with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Booelan} object. If the value is true, auto standby has
	 * to be enabled, if false, auto standby has to be disabled.
	 * </p>
	 */
	public static final int SET_AUTO_STANDBY_STATUS = 127;

	/**
	 * Set the HDMI audio format with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains one of the value of
	 * audio format defined in {@link com.nds.epg.system.DolbyDigitalConstant}
	 * </p>
	 */
	public static final int SET_HDMI_DIGITAL_AUDIO_FORMAT = 128;

	/**
	 * Set the audio volume with STB.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the audio volume
	 * percentage to be set with STB.
	 * </p>
	 */
	public static final int SET_AUDIO_VOLUME = 129;

	/**
	 * Set the SPDIF Audio Format
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the SPDIF Audio
	 * format to be set with STB.
	 * Dolby Digital Or PCM
	 */
	public static final int SET_SPDIF_AUDIO_FORMAT = 130;

	/**
	 * Set the SPDIF Audio Status
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Boolean} object. If the value is true, SPDIF audio has
	 * to be enabled, if false, SPDIF audio has to be disabled.
	 * Value On or Off
	 */
	public static final int SET_SPDIF_AUDIO_STATUS = 131;

	/**
	 * Set the SPDIF Audio Delay
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the HDMI Audio
	 * delay to be set with STB.
	 */
	public static final int SET_HDMI_AUDIO_DELAY = 132;

	/**
	 * Set the RCU Protocol
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the RCU Protocol
	 * value to be set with STB.
	 * NEC Or XMP
	 */
	public static final int SET_REMOTE_PROTOCOL = 133;

	/**
	 * Set the PDL PlayBack start Mode
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link Integer} object, which contains the PDL play back mode
	 * value to be set with STB.
	 * Values are Wait | Auto | Remind
	 */
	public static final int SET_PDL_PLAYSTART_MODE = 134;

	/**
	 * Remote action type to perform a stream start. <br>
	 * The stream start can be for all allowed stream types.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link RemoteActionStreamPlayData} object, which contains the
	 * <br>
	 * 1. {@link com.nds.epg.si.service.ServiceLocator} for live tune <br>
	 * 2. {@link com.nds.epg.xtvsi.XTVEventLocator} &
	 * {@link com.nds.epg.stream.PlaybackConfig} for Playback.
	 * </p>
	 */
	public static final int PERFORM_STREAM_PLAY_START = 201;

	/**
	 * Remote action type to perform a stream Stop.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link RemoteActionStreamPlayData} object, which contains the
	 * <br>
	 * 1. {@link com.nds.epg.xtvsi.XTVEventLocator} of current Playback. 2.
	 * {@link com.nds.epg.si.service.ServiceLocator} for RBPB <br>
	 * </p>
	 * 
	 */
	public static final int PERFORM_STREAM_PLAY_STOP = 202;

	/**
	 * Apply Pause/Trick modes on already playing recorded/review buffer
	 * content.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link RemoteActionStreamPlayData} object, which contains the
	 * locator and speed be set on the playback/RBplayback
	 * </p>
	 */
	public static final int PERFORM_STREAM_PLAY_SET_SPEED = 203;

	/**
	 * Apply Jump command on already playing recorded/review buffer content.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link RemoteActionStreamPlayData} object, which contains the
	 * locator and jump position to be set on the playback/RBplayback.
	 * </p>
	 */
	public static final int PERFORM_STREAM_PLAY_SET_POSITION = 204;

	/**
	 * Command to do PDL booking.
	 * <p>
	 * Whenever application gets a notification for a remote action, application
	 * will get a {@link IPEventLocator} object. EPG will book the corresponding
	 * asset for download.
	 * </p>
	 * 
	 * @deprecated Use new constant {@link #PDL_EVENT_BOOKING_EX}.
	 * 
	 */
	public static final int PDL_EVENT_BOOKING = 301;

	/**
	 * Command to do PDL booking.
	 * <p>
	 * Whenever application gets a notification for this remote action,
	 * application gets an object of {@link RemoteActionPDLData}. Application
	 * has to validate purchase required
	 * {@link RemoteActionPDLData#isPurchaseRequired()} and do a temporary
	 * booking {@link com.nds.epg.xtvsi.XTVManager#addEventBooking} if the asset
	 * is a purchasable asset else application has to commit
	 * {@link com.nds.epg.xtvsi.XTVManager#commitEventBooking} the booking as
	 * well i.e. when asset is free asset.<br>
	 * 
	 * <strong>NOTE:</strong> Application can use the
	 * {@link RemoteActionPDLData#getOfferId()} if available to check specific
	 * offer for purchase.
	 * </p>
	 */
	public static final int PDL_EVENT_BOOKING_EX = 302;

	/**
	 * Command to cancel the booking which was done on booking request
	 * {@link #PDL_EVENT_BOOKING_EX}.
	 * <p>
	 * Whenever application gets a notification for this remote action,
	 * application gets an object of {@link RemoteActionPDLData}. Application
	 * has to cancel {@link com.nds.epg.xtvsi.XTVManager#cancelXTVEvent}the
	 * corresponding asset booking.
	 * </p>
	 */
	public static final int PDL_EVENT_REMOVE_BOOKING = 303;

	/**
	 * Command to confirm/purchase the asset which was booked earlier
	 * {@link #PDL_EVENT_BOOKING_EX}.
	 * <p>
	 * Whenever application gets a notification for this remote action,
	 * application gets an object {@link RemoteActionPDLData}. Application has
	 * to commit the booking
	 * {@link com.nds.epg.xtvsi.XTVManager#commitEventBooking} and purchase
	 * {@link com.nds.epg.videoguard.VideoGuardManager#purchase} the
	 * corresponding asset.
	 * 
	 * <strong>NOTE:</strong> Application can use the
	 * {@link RemoteActionPDLData#getPIN()} if available to override PIN for
	 * purchase problems.
	 * 
	 * </p>
	 */
	public static final int PDL_EVENT_CONFIRM_BOOKING = 304;

	/**
	 * Command to update the PIN for play back.
	 *
	 * <p>
	 * When application gets a notification with this remote action, it will get
	 * a {@link byte[]}, which contains the play back pin. PIN will be received as
	 * ASCII numbers.
	 *
	 * Application can use this pin for the play back which expects PIN on
	 * Parental/Blocked use case.
	 */
	public static final int SET_PLAYBACK_PIN = 305;
	
	/**
	 * Command to get the PurchaseOption for the specific offer id.
	 * <p>
	 * Whenever application gets a notification for this remote action,
	 * application gets an object of {@link RemoteActionPDLData} with the
	 * locator and offerId.
	 * 
	 * Application get the PurchaseOption using the offerId and update
	 * PurchaseOption in
	 * {@link RemoteActionResponseEvent#setResponseData(Object)} and call via
	 * {@link RemoteActionManager#updateRemoteActionStatusEx(RemoteActionResponseEvent)}
	 * </p>
	 * 
	 * @see com.nds.epg.videoguard.PurchaseOption
	 */
	public static final int PDL_EVENT_GET_OFFER_DETAILS = 306;

	/**
	 * Command to get the device specific information from STB.
	 * <p>
	 * Whenever application gets a notification for this remote action,
	 * application gets an object of {@link RemoteActionDeviceInfo}
	 * 
	 * Application fill the requested value and update the same object via
	 * {@link RemoteActionResponseEvent#setResponseData(Object)} and call via
	 * {@link RemoteActionManager#updateRemoteActionStatusEx(RemoteActionResponseEvent)}
	 * </p>
	 */
	public static final int GET_DEVICE_INFORMATION = 307;
	
	/**
	 * Command to request for UI data from companion device.
	 * <p>
	 * When application gets a notification with this remote action, it
	 * has to revert back with the UI dialog data in {@link RemoteActionUIDialogData} 
	 * as part of the {@link RemoteActionResponseEvent}. 
	 */
	public static final int GET_UI_DIALOG = 401;
	
	/**
	* Command to request EPG to launch Netflix Application.
	* <p>
	* When application gets a notification with this remote action, it
	* will get a {@link String} object, which contains the payload.
	* Application must launch Netflix using this payload.
	*/
    public static final int LAUNCH_NETFLIX_APPLICATION  = 501;

	/**
	* Command to request EPG to Exit Netflix Application.
	* <p>
	* When application gets a notification with this remote action, it
	* will get a null object. It must exit Netflix application.
	*/
    public static final int EXIT_NETFLIX_APPLICATION  = 502;
}
