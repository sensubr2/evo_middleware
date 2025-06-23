/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  StreamManager.java    								*
 *  Author              :  Santosh K	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with content streams and presentation	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 ****************************************************************************** */

package com.nds.epg.stream;

import com.nds.core.epg.stream.StreamManagerImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.XTVEventLocator;
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//	
import com.nds.epg.si.DataNotAvailableException;
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//

/**
 * <p>
 * StreamManager class is a singleton class that manages the viewing of program
 * content, which is represented by {@link com.nds.epg.si.event.Event}.
 * StreamManager allows tuning to a live stream or to do the playback of stored
 * content from the hard disk. The {@link StreamManager#getStream()} method
 * provides a way to get the currently active (decoding) stream for trick mode
 * operations or for manipulating different components of the stream like audio
 * and subtitles. Notifications for stream state, speed and position can be
 * obtained by registering the relevant type of listeners with the
 * StreamManager. StreamMonitor provided by StreamManager is used for monitoring
 * progressive playback of program content downloaded over IP.
 * </p>
 * 
 * <p>
 * <h4>Application need to follow below steps for perform live tune
 * <li>Application need to create {@link TuneParams}.</li>
 * <li>Set some property for TuneParams object Eg force tune.</li>
 * <li>Application need to create {@link AddOnRequest}.</li>
 * <li> Set some property for AddOnRequest Eg Swith Back config </li>
 * <li>Application shall start the live tune i.e.
 * {@link StreamManager#tune(Locator locator, TuneParams tuneParams, AddOnRequest addOnRequest)}</li>
 * <li>Engine will notify application about the stream tune state once the
 * Successful tuning is done. </ol>
 * </h4>
 * </p>
 * 
 * <pre>
 * // If application want to Switch over notification , then it should explicitly add switch back configuration 
 * //  {@link SwitchBackAttribute} in AddonRequest object   
 * // register switch back Listener with Middle ware 
 * (StreamManager.getInstance()).addSwitchBackListener(SwitchBackListener listener);
 * TuneParams tuneParams = new TuneParams();
 * //If application want force tune ,then it should enable explicitly 
 * tuneParams.enableForceTune();
 * AddOnRequest addOnRequest = new AddOnRequest();
 * SwitchBackAttribute switchBackAttribute = new SwitchBackAttribute();
 * // get the service locator for for tune.  
 * switchBackAttribute.setServiceLocator(locator);
 * addOnRequest.setAttributes(AddOnRequest.ATTRIBUTE_TYPE_SWITCH_BACK, switchBackAttribute);
 * //Application need to call tune method to watch a service and wait tune state notification
 * int tune = (StreamManager.getInstance()).tune(loc,tuneParams,addOnRequest);
 * 
 * // Once tuning is successful , Engine notifies EPG with the tune state.
 * StreamTuneStateListener.tuneStateChanged(StreamManager#TUNE_INITIATED);
 * 
 * //Engine notifies once when Switch over event is lapsed 
 * listener.notifySwitchBack(SwitchOverDataEvent switchbackDataEvent);
 * 
 * </pre>
 * */
 
public abstract class StreamManager {
	/**
	 * This field is used to specify the stop mode of video decoding in which
	 * the last decoded frame will remain on screen.
	 *
	 */
	public static final int VIDEO_STOP_MODE_FREEZE = 0;

	/**
	 * This field is used to specify the stop mode of video decoding in which
	 * the screen will be blanked out.
	 *
	 */
	public static final int VIDEO_STOP_MODE_BLACK = 1;

	/**
	 * This field is used to specify the default stop mode of video decoding,
	 * which is dependent on the STB specification.
	 *
	 */
	public static final int VIDEO_STOP_MODE_DEFAULT = 2;

	/**
	 * Indicates all the streams will be enabled/disabled.
	 */
	public static final int ENABLED_TYPE_ALL = 1;

	/**
	 * Indicates all the streams except Live will be enabled/disabled.
	 */
	public static final int ENABLED_TYPE_RECORD_PLAY = 2;

	/**
	 * Indicates that the Tune request is successfully initiated.
	 */
	public static final byte TUNE_INITIATED = 1;

	/**
	 * Indicates that the Tune request to the MiddleWare is pending.
	 */
	public static final byte TUNE_PENDING = 2;

	/**
	 * Indicates that Tuning is skipped in fast channel change mode.
	 */
	public static final byte TUNE_SKIPPED = 3;

	/**
	 * Indicates that Tuning is not supported on the given service.
	 */
	public static final byte TUNE_NOT_SUPPORTED = 4;

	/**
	 * Indicates that TS not found to tune.
	 */
	public static final byte TUNE_TS_NOT_FOUND = 5;
	/**
	 * Disable the Subtitle/CC Preference setting.
	 */
	public static final int PREFERENCE_NONE = 0x00;

	/**
	 * Set the Subtitle/CC preference as Subtitle.
	 */
	public static final int PREFERENCE_SUBTITLE = 0x01;

	/**
	 * Set the Subtitle/CC preference as Closed Caption.
	 */
	public static final int PREFERENCE_CC = 0x02;

	/**
	 * Set the Subtitle/CC preference as both. Based on the stream availability
	 * and project preference either subtitle or CC will be selected.
	 */
	public static final int PREFERENCE_SUBTITLE_AND_CC = 0x03;

	/**
	 * Set the Subtitle type preference as Normal preferred. If stream has both
	 * Normal/Hard of Hearing subtitles for the preferred language then the
	 * Normal subtitle will be selected else Hard of Hearing subtitle will be
	 * selected.
	 */
	public static final int SUBTITLE_TYPE_PRFERENCE_NORMAL_PREFERRED = 0x01;

	/**
	 * Set the Subtitle type preference as Hard of Hearing preferred. If stream
	 * has both Normal/Hard of Hearing subtitle for the preferred language then
	 * the Hearing subtitle will be selected else Normal subtitle will be
	 * selected.
	 */
	public static final int SUBTITLE_TYPE_PRFERENCE_HARD_OF_HEARING_PREFERRED = 0x02;

	/**
	 * Set the Subtitle type preference as Normal ONLY. If stream has Normal
	 * subtitle for the preferred language then the Normal subtitle will be
	 * selected else it will look for subtitles from other languages.
	 */
	public static final int SUBTITLE_TYPE_PRFERENCE_NORMAL_ONLY = 0x03;

	/**
	 * Set the Subtitle type preference as Hard of Hearing ONLY. If the stream
	 * has Hard of Hearing subtitle for the preferred language then the Hearing
	 * subtitle will be selected else it will look for subtitles from other
	 * languages.
	 */
	public static final int SUBTITLE_TYPE_PRFERENCE_HARD_OF_HEARING_ONLY = 0x04;

	/**
	 * Set the Subtitle type preference as NOT SET. So, the preference won't
	 * apply for the subtitle type.
	 */
	public static final int SUBTITLE_TYPE_PREFERRENCE_NOT_SET = 0xFF;

	/**
	 * Language code mapping for EIA-CC-608 type CC1. Can be used with
	 * {@link com.nds.epg.system.VideoControl#setSubtitleLanguage()}
	 */
	public static final String CC1_LANGUAGE_CODE = "CC1";

	/**
	 * Language code mapping for EIA-CC-608 type CC2. Can be used with
	 * {@link com.nds.epg.system.VideoControl#setSubtitleLanguage()}
	 */
	public static final String CC2_LANGUAGE_CODE = "CC2";

	/**
	 * Language code mapping for EIA-CC-608 type CC3. Can be used with
	 * {@link com.nds.epg.system.VideoControl#setSubtitleLanguage()}
	 */
	public static final String CC3_LANGUAGE_CODE = "CC3";

	/**
	 * Language code mapping for EIA-CC-608 type CC4. Can be used with
	 * {@link com.nds.epg.system.VideoControl#setSubtitleLanguage()}
	 */
	public static final String CC4_LANGUAGE_CODE = "CC4";

	private static StreamManager instance = null;

	/**
	 * This is used to retrieve the one-and-only StreamManager implementation.
	 *
	 * @return the instance of the StreamManager. Note: subsequent calls to this
	 *         method will return the same instance
	 */
	public static StreamManager getInstance() {
		if (instance == null) {
			instance = new StreamManagerImpl();
		}
		return instance;
	}

	/**
	 * Returns true if event is currently being watched. Technically 'showing'
	 * refers to the state whereby the event is being decoded.
	 *
	 * @return true if the event is showing otherwise false
	 * @throws InvalidLocatorException
	 *             if the locator object is invalid
	 */
	public abstract boolean isShowing(Locator locator)
			throws InvalidLocatorException;

	/**
	 * This method tunes to live event or plays back a recorded program. If the
	 * locator is a playback event, the method initiates the playback from the
	 * beginning of the stream (position Origin BEGIN, with Position offset 0).
	 * The actual tuning to the Locator is performed asynchronously and will be
	 * notified through <code>StreamStateListener </code> after this method has
	 * returned successfully. If the tune status returned is TUNE_PENDING, the
	 * application must wait to be notified through
	 * {@link com.nds.epg.stream.StreamTuneStateListener} for TUNE_INITIATED
	 * status before proceeding further.
	 *
	 * @param locator
	 *            the Service locator or Event Locator or XTVEventLocator.
	 *
	 * @return Tune status (TUNE_INITIATED/TUNE_PENDING/TUNE_SKIPPED)
	 *
	 * @throws InvalidLocatorException
	 *             if the locator object is invalid
	 * @throws StreamException
	 *             if unable to tune to the stream
	 * @see com.nds.epg.stream.StreamManager#TUNE_INITIATED
	 * @see com.nds.epg.stream.StreamManager#TUNE_PENDING
	 * @see com.nds.epg.stream.StreamManager#TUNE_SKIPPED
	 */
	public abstract int tune(Locator locator) throws InvalidLocatorException,
			StreamException;

	/**
	 * This method tunes to live event or plays back a recorded program. If the
	 * locator is a playback event, the method initiates the playback from the
	 * beginning of the stream (position Origin BEGIN, with Position offset 0).
	 * The actual tuning to the Locator is performed asynchronously and will be
	 * notified through <code>StreamStateListener </code> after this method has
	 * returned successfully. If the tune status returned is TUNE_PENDING, the
	 * application must wait to be notified through
	 * {@link com.nds.epg.stream.StreamTuneStateListener} for TUNE_INITIATED
	 * status before proceeding further.
	 *
	 * @param locator
	 *            the Service locator or Event Locator or XTVEventLocator.
	 * @param forceTune
	 *            if this is true, the service will be forcefully tuned, even if
	 *            request is made to tune to the already tuned service.
	 *
	 * @return Tune status (TUNE_INITIATED/TUNE_PENDING/TUNE_SKIPPED)
	 *
	 * @throws InvalidLocatorException
	 *             if the locator object is invalid
	 * @throws StreamException
	 *             if unable to tune to the stream or if context swap is in
	 *             progress
	 * @see com.nds.epg.stream.StreamManager#TUNE_INITIATED
	 * @see com.nds.epg.stream.StreamManager#TUNE_PENDING
	 * @see com.nds.epg.stream.StreamManager#TUNE_SKIPPED
	 * @see com.nds.epg.stream.StreamException#CONTEXT_SWAP_IN_PROGRESS
	 */
	public abstract int tune(Locator locator, boolean forceTune)
			throws InvalidLocatorException, StreamException;

	/**
	 * This method tunes to live event or plays back a recorded program. If the
	 * locator is a playback event, the method initiates the playback from the
	 * beginning of the stream (position Origin BEGIN, with Position offset 0).
	 * The actual tuning to the Locator is performed asynchronously and will be
	 * notified through <code>StreamStateListener </code> after this method has
	 * returned successfully. If the tune status returned is TUNE_PENDING, the
	 * application must wait to be notified through
	 * {@link com.nds.epg.stream.StreamTuneStateListener} for TUNE_INITIATED
	 * status before proceeding further. AddOnRequest should be only used ,
	 * Application need to done handle extra request along wit tune.
	 * 
	 * @param locator
	 *            the Service locator or Event Locator or XTVEventLocator.
	 * 
	 * @param tuneParams
	 *            Tune property(force tune) need to set for service tune.
	 * 
	 * @param addOnRequest
	 *            Additional request to be handle along with the tune.
	 * 
	 * @return Tune status (TUNE_INITIATED/TUNE_PENDING/TUNE_SKIPPED)
	 * 
	 * @throws InvalidLocatorException
	 *             if the locator object is invalid
	 * @throws StreamException
	 *             if unable to tune to the stream or if context swap is in
	 *             progress
	 *  @throws IllegalArgument 
	 *  		if the input parameters are null 
	 *  
	 * @see com.nds.epg.stream.AddOnRequest
	 * @see com.nds.epg.stream.TuneParams
	 * @see com.nds.epg.stream.StreamManager#TUNE_INITIATED
	 * @see com.nds.epg.stream.StreamManager#TUNE_PENDING
	 * @see com.nds.epg.stream.StreamManager#TUNE_SKIPPED
	 * @see com.nds.epg.stream.StreamException#CONTEXT_SWAP_IN_PROGRESS
	 */
	public abstract int tune(Locator locator, TuneParams tuneParams,
			AddOnRequest addOnRequest) throws InvalidLocatorException,
			StreamException;

	/**
	 * Plays back an XTV Event or ABR(Adaptive bit rate)VOD asset from the given
	 * offset.
	 * 
	 * @param Locator
	 *            - <br>
	 *            1. {@link #XTVEventLocator} object for xtv event(Disk
	 *            event)playback.<br>
	 *            2. {@link #IPEventLocator} object for ABR VOD playback.
	 * 
	 * @param positionOffset
	 *            the offset from BEGIN position origin in seconds.
	 * @throws InvalidParameterException
	 *             1. If an invalid Locator or an invalid position is given.<br>
	 *             2. If input locator other than XTVEventLocator or
	 *             IPEventLocator locator.
	 * @throws StreamException
	 *             If an error occured <li>When playback event is in start guard
	 *             time and part of review buffer
	 *             {@link StreamException#EVENT_NOT_STARTED} will be thrown.</li>
	 *             <li>When context swap is in progress
	 *             {@link StreamException#CONTEXT_SWAP_IN_PROGRESS} will be
	 *             thrown.</li>
	 */
	public abstract void playback(Locator locator, int positionOffset)
			throws InvalidParameterException, StreamException;

	/**
	 * Plays back an XTV Event or ABR(Adaptive bit rate)VOD asset using the
	 * Playback configuration parameters. It gives EPG the flexibility to set
	 * the configuration parameters such as speed, position, offset, preview
	 * mode with EPG. The values are set only for one Play back session.<br>
	 * <strong>Note: </strong> In case of ABR VOD playback, application needs to
	 * set additional data i.e. offerId using <code>PlaybackConfig</code> object
	 * methods {@link PlaybackConfig#setOfferId(int)}.
	 * 
	 * 
	 * @param Locator
	 *            - <br>
	 *            1. {@link #XTVEventLocator} object for xtv event(Disk
	 *            event)playback.<br>
	 *            2. {@link #IPEventLocator} object for ABR VOD playback.
	 * 
	 * 
	 * @param playbackConfig
	 *            The object contains the Playback configuration . The
	 *            configuration is valid for only one Play back session
	 * @see PlaybackConfig
	 * @throws InvalidParameterException
	 *             - if input locator other than XTVEventLocator or
	 *             IPEventLocator locator.
	 * @throws StreamException
	 *             If an error occurred <li>When playback event is in start
	 *             guard time and part of review buffer
	 *             {@link StreamException#EVENT_NOT_STARTED} will be thrown.</li>
	 *             <li>When context swap is in progress
	 *             {@link StreamException#CONTEXT_SWAP_IN_PROGRESS} will be
	 *             thrown.</li>
	 */
	public abstract void playback(Locator locator, PlaybackConfig playbackConfig)
			throws InvalidParameterException, StreamException;

	/**
	 * This method registers a listener with the StreamManager for Stream
	 * related changes. If there is any change in the state of a Stream (state,
	 * speed or position) the corresponding listener will be called. The
	 * different listeners that the application can register are listeners for
	 * Speed, Position and State.
	 *
	 * @see com.nds.epg.stream.StreamListener for more information on the
	 *      listeners
	 *
	 * @param streamListenerType
	 *            identifier of the listener,
	 * @see com.nds.epg.stream.StreamListener for different possible values
	 * @param listener
	 *            StreamListener object
	 */
	public abstract void registerListener(int streamListenerType,
			StreamListener listener) throws InvalidParameterException;

	/**
	 * This method unregisters a listener for Stream related Changes from the
	 * Manager. The different listeners that the application can register are
	 * listeners for Speed, Position and State.
	 *
	 * @param streamListenerType
	 *            identifier of the listener,
	 * @see com.nds.epg.stream.StreamListener for different possible values
	 * @param listener
	 *            StreamListener object
	 */
	public abstract void deRegisterListener(int streamListenerType,
			StreamListener listener) throws InvalidParameterException;

	/**
	 * Gets the active viewing stream (currently decoding stream). The active
	 * stream could be of type LIVE, PLAYBACK, or REVIEW_BUFFER_PLAYBACK. NOTE:
	 * Application should call this method to get a new instance of the stream
	 * subsequent to receiving a
	 * {@link com.nds.epg.stream.StreamStateListener#STREAM_STARTED}
	 * notification.
	 *
	 * @return the currently viewing stream object
	 * @throws StreamException
	 *             when getting the stream has failed
	 */
	public abstract Stream getStream() throws StreamException;

	/**
	 * Stop the Audio and Video decoding for the current active stream.User
	 * should explicitly call start decoding when desired. Channel change,
	 * playback etc. would not implicitly start decoding.
	 *
	 * @param videoStopMode
	 *            video stop mode, either VIDEO_STOP_MODE_FREEZE,
	 *            VIDEO_STOP_MODE_BLACK or VIDEO_STOP_MODE_DEFAULT.
	 * @throws StreamException
	 *             If there is no current active stream
	 */
	public abstract void stopAVDecoding(int videoStopMode)
			throws StreamException;

	/**
	 * Start the Audio and Video decoding for the current active stream.
	 *
	 * @throws StreamException
	 *             If there is no current active stream
	 */
	public abstract void startAVDecoding() throws StreamException;

	/**
	 * @deprecated use the new method {@link #setSubtitlePreference(int type)}
	 *
	 *             Enables or Disables the subtitles for the current stream.
	 *
	 * @param enable
	 *            true - to enable the subtitles, false - to disable subtitles
	 * @throws StreamException
	 *             if the operation failed
	 */
	public abstract void enableSubtitles(boolean enable) throws StreamException;

	/**
	 * To set the user preference for the Subtitle/Closed Caption.
	 *
	 * @param type
	 *            Can be any of the below. <br> {@link #PREFERENCE_NONE},<br>
	 *            {@link #PREFERENCE_SUBTITLE},<br> {@link #PREFERENCE_CC},<br>
	 *            {@link #PREFERENCE_SUBTITLE_AND_CC},
	 *
	 * @throws PersistentStoreException
	 *             if the type was unable to be saved to the persistent store
	 *
	 * @throws IllegalArgumentException
	 *             if invalid type passed.
	 */
	public abstract void setSubtitlePreference(int type)
			throws PersistentStoreException;

	/**
	 * To get the user preference for the Subtitle/Closed Caption.
	 *
	 * @return Can be any of the below. <br> {@link #PREFERENCE_NONE},<br>
	 *         {@link #PREFERENCE_SUBTITLE}, <br>{@link #PREFERENCE_CC},<br>
	 *         {@link #PREFERENCE_SUBTITLE_AND_CC},<br>
	 *
	 * @throws PersistentStoreException
	 *             if the type was unable to be saved to the persistent store
	 */
	public abstract int getSubtitlePreference() throws PersistentStoreException;

	/**
	 * To set the Subtitle Type preference.
	 *
	 * @param type
	 *            Can be any of the below. <br>
	 *            {@link #SUBTITLE_TYPE_PREFERRENCE_NOT_SET},<br>
	 *            {@link #SUBTITLE_TYPE_PRFERENCE_NORMAL_PREFERRED},<br>
	 *            {@link #SUBTITLE_TYPE_PRFERENCE_HARD_OF_HEARING_PREFERRED},<br>
	 *            {@link #SUBTITLE_TYPE_PRFERENCE_NORMAL_ONLY},<br>
	 *            {@link #SUBTITLE_TYPE_PRFERENCE_HARD_OF_HEARING_ONLY}
	 *
	 * @throws PersistentStoreException
	 *             if the type was unable to be saved to the persistent store
	 *
	 * @throws IllegalArgumentException
	 *             if invalid type passed other than the types mentioned above.
	 */
	public abstract void setSubtitleTypePreference(int type)
			throws PersistentStoreException;

	/**
	 * To get the preference set for the Subtitle type.
	 *
	 * @return Can be any of the below. <br>
	 *         {@link #SUBTITLE_TYPE_PREFERRENCE_NOT_SET},<br>
	 *         {@link #SUBTITLE_TYPE_PRFERENCE_NORMAL_PREFERRED},<br>
	 *         {@link #SUBTITLE_TYPE_PRFERENCE_HARD_OF_HEARING_PREFERRED},<br>
	 *         {@link #SUBTITLE_TYPE_PRFERENCE_NORMAL_ONLY},<br>
	 *         {@link #SUBTITLE_TYPE_PRFERENCE_HARD_OF_HEARING_ONLY}
	 *
	 * @throws PersistentStoreException
	 *             if the type was unable to be retrieved from the persistent
	 *             store
	 */
	public abstract int getSubtitleTypePreference()
			throws PersistentStoreException;

	/**
	 * Create a monitor for monitoring the current downloading event. The
	 * monitor should be destroyed when
	 * {@link StreamMonitorListener#notifyPPCStatus(XTVEventLocator, StreamMonitor, int)}
	 * notification is received.
	 *
	 *
	 * @param xtvEventLocator
	 *            - Locator of XTV event for which the monitor is to be created.
	 *
	 * @param ppbConfig
	 *            - Progressive playback Configuration that determines the
	 *            monitoring.
	 *
	 * @return StreamMonitor instance.
	 *
	 * @throws InvalidParameterException
	 *             - if invalid config or XTV event locator is passed.
	 *
	 * @throws StreamException
	 *             if failed to create monitor.
	 *
	 * @see StreamMonitor
	 */
	public abstract StreamMonitor createMonitor(
			XTVEventLocator xtvEventLocator, PPBConfig ppbConfig)
			throws InvalidParameterException, StreamException;

	/**
	 * Destroy the given monitor. Once a downloading event is ready to be
	 * played, the monitor set up for the event should be destroyed.
	 *
	 * @param monitor
	 *            - Stream monitor to be destroyed.
	 *
	 * @throws InvalidParameterException
	 *             - if invalid monitor is passed.
	 *
	 * @throws StreamException
	 *             if unable to destroy monitor.
	 */
	public abstract void destroyMonitor(StreamMonitor monitor)
			throws InvalidParameterException, StreamException;

	/**
	 * This method checks whether progressive playback is possible for a given
	 * downloading event.
	 *
	 * @param xtvEventLocator
	 * @return true if there is enough content already downloaded on hard disk
	 *         to be played back else false.
	 */
	public abstract boolean isPPBPossible(XTVEventLocator xtvEventLocator,
			PPBConfig ppbConfig) throws InvalidParameterException,
			StreamException;

	/**
	 * Gets the ChannelInfo object. ChannelInfo gives information about
	 * component PIDS.
	 *
	 * @return the ChannelInfo object
	 * @throws StreamException
	 *             when getting the ChannelInfo object has failed
	 */
	public abstract ChannelInfo getCurrentDecodingChannelInfo()
			throws StreamException;

	/**
	 * Method can be called to enable /disable streams. It can stop all the
	 * active streams and prevents further creation of stream, if enable =
	 * false. This API has to be used with enable = false before starting any
	 * network scan. Once scan is stopped, the streams can be re-enabled using
	 * this API.This API will be deprecated by new API public abstract void
	 * enableStream(boolean enable, int recordReasonCode, int functionalityType)
	 * throws IllegalArgumentException, StreamException
	 *
	 * @param enable
	 *            True - to Enable the stream creation.
	 *            <p>
	 *            False - to stop all the active streams and stop any streams
	 *            from being created further.
	 *            </p>
	 * @param recordReasonCode
	 *            This reason code is used as the reason for stopping the
	 *            recordings.
	 *            <p>
	 *            This parameter is not used while enabling live.
	 *            </p>
	 *            <p>
	 * @see com.nds.epg.xtvsi.RecordReasonCode for reason code values
	 *      </p>
	 * @param functionalityType
	 *            functionality Type ENABLED_TYPE_ALL or
	 *            ENABLED_TYPE_RECORD_PLAY <br>
	 *            Note: In degraded mode engine could process only Functionality
	 *            type - ENABLED_TYPE_ALL since only live will be active.So
	 *            engine cannot process ENABLED_TYPE_RECORD_PLAY &
	 *            streamStatusChange() will not be notified if EPG passes
	 *            functionality type as ENABLED_TYPE_RECORD_PLAY in degraded
	 *            mode
	 * @throws InvalidParameterException
	 *             if invalid reason code is passed.
	 *
	 */
	public abstract void enableStreams(boolean enable, int recordReasonCode,
			int functionalityType) throws InvalidParameterException;

	/**
	 * This method registers a listener with the StreamManager to listen to tune
	 * action requested by lower layers. When the application is in a
	 * situation(only special cases like PIP video with OTT and main service
	 * tries to switch from hybrid instance to OTT instance and only single
	 * instance of OTT allowed) in which it wants to be notified if the lower
	 * layer tries to tune to a service, then the application registers itself
	 * as a listener using this method. When the lower layer proceeds to tune to
	 * a service and finds that there is a listener registered, then it notifies
	 * the registered listener with appropriate reason and does not proceed
	 * tune. This tune notification is notified ONLY is special situations like
	 * mentioned above.
	 * @see com.nds.epg.stream.TuneRequestNotificationListener
	 * @param listener
	 *            TuneRequestNotificationListener
	 * @throws IllegalArgumentException
	 *             if null listener is passed.
	 */
	public abstract void registerTuneRequestListener(
			TuneRequestNotificationListener listener);

	/**
	 * This method is used to de-register the listener registered for the tune
	 * request notifications. When application is a state where it no longer
	 * needs to be notified about the tune initiated from lower layers then it
	 * can deregister itself using this method. When lower layer finds that
	 * there is no listener registered, then the lower layer will continue the
	 * tune action in lower layer itself
	 * @see com.nds.epg.stream.TuneRequestNotificationListener
	 * @param listener
	 *            TuneRequestNotificationListener
	 * @throws IllegalArgumentException
	 *             if null listener is passed.
	 */
	public abstract void deRegisterTuneRequestListener(
			TuneRequestNotificationListener listener);

	/**
	 * Method can be called to enable /disable streams. It can stop all the
	 * active streams and prevents further creation of stream, if enable =
	 * false. This API has to be used with enable = false before starting any
	 * network scan. Once scan is stopped, the streams can be re-enabled using
	 * this API.
	 *
	 * @param enable
	 *            True - to Enable the stream creation.
	 *            <p>
	 *            False - to stop all the active streams and stop any streams
	 *            from being created further.
	 *            </p>
	 * @param recordReasonCode
	 *            This reason code is used as the reason for stopping the
	 *            recordings.
	 *            <p>
	 *            This parameter is not used while enabling live.
	 *            </p>
	 *            <p>
	 * @see com.nds.epg.xtvsi.RecordReasonCode for reason code values
	 *      </p>
	 * @param functionalityType
	 *            functionality Type ENABLED_TYPE_ALL or
	 *            ENABLED_TYPE_RECORD_PLAY <br>
	 *            Note: In degraded mode engine could process only Functionality
	 *            type - ENABLED_TYPE_ALL since only live will be active.So
	 *            engine cannot process ENABLED_TYPE_RECORD_PLAY &
	 *            streamStatusChange() will not be notified if EPG passes
	 *            functionality type as ENABLED_TYPE_RECORD_PLAY in degraded
	 *            mode
	 * @throws IllegalArgumentException
	 *             if invalid reason code or invalid streamtype is passed.
	 * @throws StreamException
	 *             If the operation returns PVR_IN_SAME_STATE
	 *             {@link StreamException#PVR_IN_SAME_STATE} will be
	 *             thrown.</li> If the operation returns other ERRORS
	 *             {@link StreamException#PVR_ENABLE_FAILED} will be
	 *             thrown.</li>
	 *
	 */
	public abstract void enableStream(boolean enable, int recordReasonCode,
			int functionalityType) throws IllegalArgumentException,
			StreamException;

	/**
	 * Get the Music Information
	 *
	 * @return NDSMusicEventInfo Object that contains Music Information
	 * @throws StreamException
	 *             when getting the NDSMusicEventInfo object has failed
	 */
	public abstract NDSMusicEventInfo getMusicEventInfo()
			throws StreamException;

	/**
	 * Gets the tune status from Engine (holds good even if tune is initiated
	 * from interactive application)
	 *
	 * @return Tune status (TUNE_NONE/TUNE_INITIATED/TUNE_PENDING/TUNE_SKIPPED)
	 *
	 * @see com.nds.epg.stream.StreamManager.TUNE_NONE
	 * @see com.nds.epg.stream.StreamManager.TUNE_INITIATED
	 * @see com.nds.epg.stream.StreamManager.TUNE_PENDING
	 * @see com.nds.epg.stream.StreamManager.TUNE_SKIPPED
	 */
	public abstract int getTuneStatus() throws StreamException;

	/**
	 * Gets the current stream state.
	 * <p>
	 * Listed below are possible return values of this method based on the
	 * different stages of a stream transition:
	 * </p>
	 * 1. When stream transition is complete: STREAM_STATE_STARTED when the
	 * stream has successfully started, STREAM_STATE_STOPPED when the stream has
	 * successfully stopped
	 * <p>
	 * 2. When stream transition is in progress: STREAM_STATE_STOPPING if the
	 * current stream has not yet stopped, STREAM_STATE_STARTING or
	 * STREAM_STATE_CREATED if the new stream has not yet started
	 * </p>
	 * 3. When there is no active stream running: STREAM_STATE_NONE if no stream
	 * start request has been made since box boot-up, STREAM_STATE_STOPPED if
	 * the stream has successfully stopped
	 * <p>
	 * 4. When the stream start request has failed: STREAM_STATE_START_FAILED
	 *
	 * @return one of the possible values of stream states as mentioned above
	 *         from com.nds.epg.stream.StreamState
	 *
	 * @see com.nds.epg.stream.StreamState
	 */
	public abstract int getCurrentStreamState();
	
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//	
	/**
	 * Method to register Switch back Listener.
	 * <p>
	 * Blackout is the feature where broadcast will block the event 
	 * for a certain region. And Box tunes to alternate service during
	 * black out.Once blackout period is over, Box tunes back to
     * original service. This is known as Switch Back. 
	 * </p>
	 * 
	 * <p>
	 * if <code>switchBackAttribute</code> is set with AddOnRequest object and STB
	 * tune to switch over service . Middle ware initiates the timer for current
	 * event duration. STB tune back to original service once timer is expired.
	 * </p>
	 * 
	 * {@link SwitchBackEvent}
	 * <p>
	 * Switch back notification is context based.<br>
	 * <code> SwitchBackListener </code> should be used only when Application is
	 * not context complaint. Once Application has moved context based approach,
	 * then Application should use <code>SwitchBackEvent</code> instead of
	 * <code>SwitchBackListener</code>.
	 * </p>
	 * 
	 * @param listener
	 *            {@link SwitchBackListener}
	 * 
	 * @throws IllegalArgumentException
	 *             if listener is not valid.
	 * 
	 */
	public abstract void addSwitchBackListener(SwitchBackListener listener);

	/**
	 * Method to de-register Switch back Listener.
	 * 
	 * @param listener
	 *            {@link SwitchBackListener}
	 * 
	 * @throws IllegalArgumentException
	 *             if listener is not valid.
	 * 
	 */

	public abstract void removeSwitchBackListener(SwitchBackListener listener);

	/**
	 * Method to get Switch back info.
	 * 
	 * <p>
	 * This method should be called only if Application has made tune request by
	 * setting <code>switchBackAttribute</code> in <code>AddOnRequest</code> object.
	 * Once the Application tunes away from Switch over service, Switch back
	 * info becomes invalid .<br>
	 * 
	 * <b>IMPORTANT:</b> This method should be called only when Application has
	 * tuned to switch over service <br>
	 * </p>
	 * 
	 * @return SwitchOverDataEvent
	 *             object of SwitchOverDataEvent
	 * 
	 * @throws DataNotAvailableException
	 *             if Switch backInfo is not valid
	 * 
	 */

	public abstract SwitchBackDataEvent getSwitchBackInfo()
			throws DataNotAvailableException;
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//
	/**
	 * This method is used to override the audio language with EPG language in
	 * advance before switching to a service.
	 * 
	 * <pre>
	 * This is specific to a requirement where-in, an audio clip will be
	 * played back along with the OSD displayed while, switching to an
	 * unauthorized service. If a service is unauthorized, then there
	 * will be a tune made internally to a replacement service which
	 * will have audio. The language in which the audio is played
	 * back should be the same as EPG language.
	 * </pre>
	 * 
	 * Example: If the EPG language is set as English, which is not same as the
	 * audio preference set, then we need to set EPG language as the override
	 * language. Now if the override language set is not present in the PMT,
	 * then audio pref1 will be considered if present else, audio pref2.<br>
	 * <br>
	 * 
	 * Interfaces available under LanguageOverrideFilter and StreamType can be
	 * called by the application to set the language override criteria and
	 * stream type respectively.<br>
	 * EPG needs to<br>
	 * 1. Create the LanguageOverrideFilter with componentOverrideSelction as
	 * NONE and set the desired Lang code in the filter using the API
	 * setLanguageCode.<br>
	 * 2. Set StreamType as LIVE for a replacement service.<br>
	 * 3. Set Clear attribute as false.<br>
	 * 4. If the tune fails EPG needs to set the clear flag as TRUE and call the
	 * same API.<br>
	 * 
	 * @param streamComponentType
	 *            - EPG needs to pass StreamComponentType.AUDIO_MASK or
	 *            StreamComponentType.SUBTITLE_MASK that needs to be overridden.<br>
	 * @param nextStreamType
	 *            - The stream type into which a transit has to be made.<br>
	 * @param langFilter
	 *            - override language filter object. Application need to create
	 *            a Language filter and has to set all the required field to
	 *            override the language.<br>
	 * @param clear
	 *            - clear the overridden language if set to TRUE.<br>
	 * @throws IllegalArgumentException
	 *             - if langFilter in null.<br>
	 *             - if nextStreamType is invalid.<br>
	 *             - if streamComponentType != StreamComponentType.AUDIO_MASK &&
	 *             StreamComponentType != StreamComponentType.SUBTITLE_MASK.<br>
	 * @throws StreamException
	 *             - if failed to override the requested language.<br>
	 * <br>
	 * 
	 *             <b>NOTE:</b> If a tune to the replacement service fails, EPG
	 *             needs to call this method with clear flag set to TRUE.
	 */
	public abstract void overrideActiveLanguageInAdvance(
			int streamComponentType, int nextStreamType,
			LanguageOverrideFilter langFilter, boolean clear)
			throws StreamException;

	/**
	 * Method to get Stream Follow me Info for request Service Locator.
	 * 
	 * @throws StreamException
	 *             If unable to get Stream Follow Me Information.
	 * @throws IllegalArgumentException
	 *             -if locator is NULL or other than Service Locator.
	 * @throws FeatureNotSupportedException
	 *             if FEATURE_MEDIA_GATEWAY is not defined.
	 * 
	 * @param locator
	 *            the Service locator.
	 * 
	 * @see com.nds.epg.stream.Stream#initiateStreamFollowMe()
	 */
	public abstract StreamFollowMeInfo getStreamFollowMeInfo(Locator locator)
			throws StreamException;
	
	/**
	 * Method to enable / disable any stream component.
	 * 
	 * @throws StreamException
	 *             If unable to enable/disable the required component.
	 * @param componentType
	 *            The component type in the stream. 
	 * @param enable
	 *            Tells whether to enable or disable.            
	 */
	public abstract void enableComponent(int componentType, boolean enable)throws StreamException;
	
	/**
	 * Method can be called to update any stream component. It can enable/disable
	 * component for specified component type. The only difference between this API
	 * and enableComponent API is context, this API updates component based on context.
	 * Currently this API is supported for audio component type.
	 * 
	 * @throws StreamException
	 *             If unable to update the required component.
	 * @param componentType
	 *            The component type in the stream.
	 * @param enable
	 *            Tells whether to enable or disable.            
	 */
	public abstract void updateComponent(int componentType, boolean enable)throws StreamException;
}
