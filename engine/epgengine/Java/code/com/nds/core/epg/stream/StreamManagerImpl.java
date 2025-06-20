/** ******************************************************************************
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
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  StreamEventImpl.java    								*
 *  Author              :  Santosh K	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.stream;

import java.util.Vector;

import com.nds.core.EngineManagerRepository;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.IEngineManager;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.stream.TuneParams;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.stream.AddOnRequest;
import com.nds.epg.stream.ChannelInfo;
import com.nds.epg.stream.LanguageOverrideFilter;
import com.nds.epg.stream.NDSMusicEventInfo;
import com.nds.epg.stream.PPBConfig;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamComponentType;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamFollowMeInfo;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamMonitor;
import com.nds.epg.stream.StreamMonitorListener;
import com.nds.epg.stream.StreamPositionListener;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamStateListenerEx;
import com.nds.epg.stream.StreamUpdateListener;
import com.nds.epg.stream.TuneRequestNotificationListener;
import com.nds.epg.xtvsi.RecordReasonCode;
import com.nds.epg.stream.StreamTuneStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
import com.nds.epg.stream.SwitchBackDataEvent;
import com.nds.epg.stream.SwitchBackListener;
import com.nds.epg.si.DataNotAvailableException;
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//
import com.nds.epg.stream.StreamOffsetListener;
import com.nds.core.epg.stream.StreamOffsetReachedEventImpl;

/**
 * <p>
 * StreamManager Implementation class
 * </p>
 *
 */
public class StreamManagerImpl extends StreamManager implements IEngineManager  {

	/* KirtiK PPC Change Start */
	/**
	 * This field is used to specify the prog_id is doesn't exist.
	 *
	 */
	public static final int NO_SUCH_EVENT = -21;

	/**
	 * This field is used to specify the handle is not valid.
	 *
	 */
	public static final int INVALID_HANDLE = -42;

	/**
	 * This field is used to specify the Monitor list is full.
	 *
	 */
	public static final int MONITOR_LIST_FULL = -53;

	/**
	 * This field is used to specify that, this is not a PDL item.
	 *
	 */
	public static final int NOT_DOWNLOAD_EVENT = -43;

	/**
	 * This field is used to specify that, there is already enough content to
	 * play.
	 *
	 */
	public static final int ENOUGH_CONTENT_TO_PLAY = -109;

       /**
       * This field is used to specify that, Private Delivery Descriptor could not
   * be found for selected region.
   */
   public static final int NO_DELIVERY_DESC_FOR_REGION = 0xFFF5;

	/**
	* This field is used to specify that, Transport Stream could not
	* be found in the network.
	*/
	public static final int TS_NOT_FOUND_IN_NETWORK = 0xFFEC;

	/**
	 * This exception will be thrown when the playback event if in start guard time
	 * and part of review buffer. since the xtv failed to playback due to some
	 * limitation in xtv component, engine does the validation.
	 */
	public static final int EVENT_RECORD_STATUS_NOT_STARTED = -61;

	/**
	 * This exception will be thrown when the event failed to playback.
	 */
	public static final int EVENT_PLAYBACK_STATUS_FAILED = -65;

	/**
	 * Return status when context swap is in progress
	 */
	protected static final int CONTEXT_SWAP_IN_PROGRESS = -59;

	/**
	 * This field is used to specify when required data not available in yet.
	 */
	protected static final int DATA_NOT_AVAILABLE = -4;

	/**
	 * This error will happen if External HDD bit is not enabled
	 * when we request for playback from External HDD
	 */
	protected static final int EVENT_PLAYBACK_EHDD_NOT_ENABLED = -66;

	/**
	 *This error will occur when the user tries to playback an XTV event
	 * whose stream contents are not present in the disk.
	*/
	protected static final int CONTENT_NOT_AVAILABLE = -67;

	/**
	 * Handler to notify stream position change related events
	 */
	private StreamPositionHandler streamPositionHandler = null;

	/**
	 * Handler to notify stream state change related events
	 */
	private StreamStateHandler streamStateHandler = null;

	/**
	 * Handler to notify stream speed related events
	 */
	private StreamSpeedHandler streamSpeedHandler = null;

	/**
	 * Handler to notify stream speed related events
	 */
	private StreamRBHandler streamRBHandler = null;

	/**
	 * Handler to notify stream download monitor events.
	 */
	private StreamMonitorHandler streamMonitorHandler = null;

	/*
	 * Handler to receive notification when a tune request initiated from lower
	 * layers
	 */
	private TuneRequestNotifictionEventHandler tuneRequestEventHandler = null;

	/**
	 * Handler to notify tune initiated.
	 */
	private StreamTuneStateHandler streamTuneStateHandler = null;

	/**
	 * Handler to notify stream update events like network timeout.
	 */
	private StreamUpdateHandler streamUpdateHandler = null;

//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
	/*
	 * Handler to notify switch back events
	 */
	private SwitchBackHandler switchBackHandler =null;
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//

	/**
	 * Handler to notify stream offset reached event.
	 */
	private StreamOffsetHandler streamOffsetHandler = null;

	/**
	 * Public constructor
	 */
	public StreamManagerImpl() {

//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
		switchBackHandler = new SwitchBackHandler();
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//

		EngineManagerRepository.getInstance().add(this);
		tuneRequestEventHandler = new TuneRequestNotifictionEventHandler();
	}

	/* KirtiK PPC Change END */
	/**
	 * Returns true if event is currently showing, i.e. is being watched.
	 * Technically 'showing' refers to the state whereby the event is being
	 * decoded.
	 *
	 * @return true if the event is showing otherwise false
	 */
	public boolean isShowing(final Locator locator) throws InvalidLocatorException {

		final Integer showing = new Integer(0);

		if (locator == null) {
			throw new InvalidLocatorException(0, "Null Locator Object");
		}

		if (JNI.ERROR == natIsShowing(locator, showing)) {
			throw new InvalidLocatorException(1, "invalid Locator");
		}

		return (JNI.OK == showing.intValue()) ? false : true;
	}

    /**
    * This method tunes to live or playsback. If the locator is a playback
    * event, the method initiates the playback from the beginning of the stream
    * (position Origin BEGIN, with Position offset 0). The actual tuning to the
    * Locator is performed asynchronously and will be notified through
    * <code>StreamStateListener </code> after this method has returned
    * succesfully.
    *
    * @param Locator
    *            the Service locator or Event Loctor.
    * @throws InvalidLocatorException
    * @throws StreamException
    */

	public int tune(final Locator locator) throws InvalidLocatorException,
			StreamException {
		return tune(locator, false);
	}

	public int tune(final Locator locator, final boolean forceTune)
			throws InvalidLocatorException, StreamException {
		if (locator == null) {
			throw new InvalidLocatorException(0, "Invalid Locator");
		}

		final TuneParams tuneParams = new TuneParams();
		if (forceTune) {
			tuneParams.enableForceTune();
		}
		final AddOnRequest addOnRequest = new AddOnRequest();

		return tune(locator, tuneParams, addOnRequest);
	}

	public int tune(final Locator locator,final TuneParams tuneParams, final AddOnRequest addOnRequest)
	throws InvalidLocatorException, StreamException{
		int retValue = JNI.ERROR;

		if ((locator == null) || (tuneParams == null)|| (addOnRequest == null)){
			throw new IllegalArgumentException();
		}

		if (((DVBServiceLocator) locator).getServiceId() == 0
				&& ((DVBServiceLocator) locator).getTransportStreamId() == 0
				&& ((DVBServiceLocator) locator).getOriginalNetworkId() == 0) {
			throw new InvalidLocatorException(0, "Invalid Locator");
		}
		final Integer conflictHandle = new Integer(0);
		final Integer tuneStatus = new Integer(0);
				retValue = natTune(locator, conflictHandle, tuneParams, tuneStatus, addOnRequest);
		if (retValue == JNI.PARAM_ERROR) {
			throw new StreamException(
					StreamException.SERVICE_TYPE_NOT_SUPPORTED);
		} else if (retValue != JNI.OK) {
			if (retValue == NO_DELIVERY_DESC_FOR_REGION) {
				// Throw exception if delivery descriptor is not found.
				throw new StreamException(
						StreamException.NO_DELIVERY_DESC_FOR_REGION);
			}
			if (conflictHandle.intValue() != ResourceConflictManager.INVALID_CONFLICT_IDENTIFER) {
				/* if conflict handle is valid, conflict exists */
				throw new StreamException(StreamException.TUNER_NOT_AVAILABLE);
			} else if (retValue == EVENT_RECORD_STATUS_NOT_STARTED) {
				throw new StreamException(StreamException.EVENT_NOT_STARTED);
			} else if (retValue == TS_NOT_FOUND_IN_NETWORK) {
				throw new StreamException(
						StreamException.TS_NOT_FOUND_IN_NETWORK);
			} else if (retValue == EVENT_PLAYBACK_STATUS_FAILED) {
				throw new StreamException(StreamException.PLAYBACK_FAILED);
			} else if (retValue == CONTEXT_SWAP_IN_PROGRESS) {
				throw new StreamException(StreamException.CONTEXT_SWAP_IN_PROGRESS);
			} else if (retValue == CONTENT_NOT_AVAILABLE)  {
				throw new StreamException(StreamException.CONTENT_NOT_AVAILABLE_IN_DISK);
			} else {
				throw new StreamException(StreamException.PVR_SERVICES_FAILED,
						"Unable to tune to locator");
			}
		}
		return tuneStatus.intValue();
	}


//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//

	public void addSwitchBackListener(final SwitchBackListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		switchBackHandler.registerSwitchBackListener(listener);
	}

	public void removeSwitchBackListener(final SwitchBackListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		switchBackHandler.deRegisterSwitchBackListener(listener);
	}

	public SwitchBackDataEvent getSwitchBackInfo()
			throws DataNotAvailableException {
		SwitchBackDataEventImpl switchbackInfo = null;

		if (natIsSwitchBackValid()) {
			switchbackInfo = new SwitchBackDataEventImpl();
		} else {
			throw new DataNotAvailableException(0,
					"Unable to retrive Switch back information");
		}
		return switchbackInfo;
	}

	//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.stream.StreamManager#playback(com.nds.epg.appbase.Locator,
	 * int)
	 */
	public void playback(final Locator locator, final int positionOffset)
			throws InvalidParameterException, StreamException {

		if ((locator == null) || (positionOffset < 0)) {
			throw new InvalidParameterException(0, "Invalid Parameter");
		}

		if ((locator.getType() != Locator.LOCATOR_TYPE_XTV_EVENT)
				&& (locator.getType() != Locator.LOCATOR_TYPE_IP_EVENT)) {
			throw new InvalidParameterException(0, "Invalid Parameter");
		}

		final PlaybackConfig playbackConfig = new PlaybackConfigImpl();
		playbackConfig.setPosition(positionOffset);

		playback(locator, playbackConfig);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.stream.StreamManager#playback(com.nds.epg.appbase.Locator,
	 * com.nds.epg.stream.PlaybackConfig)
	 */
	public void playback(final Locator locator,
			final PlaybackConfig playbackConfig)
			throws InvalidParameterException, StreamException {

		int retValue = JNI.OK;

		if ((locator == null) || playbackConfig == null) {
			throw new InvalidParameterException(0, "Invalid Parameter");
		}

		if ((locator.getType() != Locator.LOCATOR_TYPE_XTV_EVENT)
				&& (locator.getType() != Locator.LOCATOR_TYPE_IP_EVENT)) {
			throw new InvalidParameterException(0, "Invalid Parameter");
		}
		retValue = natPlaybackConfig(locator, playbackConfig);
		if (retValue != JNI.OK) {
			if (retValue == EVENT_RECORD_STATUS_NOT_STARTED) {
				throw new StreamException(StreamException.EVENT_NOT_STARTED);
			} else if (retValue == EVENT_PLAYBACK_STATUS_FAILED) {
				throw new StreamException(StreamException.PLAYBACK_FAILED);
			} else if (retValue == CONTEXT_SWAP_IN_PROGRESS) {
				throw new StreamException(
						StreamException.CONTEXT_SWAP_IN_PROGRESS);
			} else if (retValue == EVENT_PLAYBACK_EHDD_NOT_ENABLED) {
				throw new StreamException(
						StreamException.EHDD_NOT_ENABLED);
			} else if (retValue == CONTENT_NOT_AVAILABLE)  {
				throw new StreamException(StreamException.CONTENT_NOT_AVAILABLE_IN_DISK);
			} else {
				throw new StreamException(StreamException.PVR_SERVICES_FAILED,
						"Unable to playback");
			}
		}
	}

	/**
	 * This method registers a listener with the StreamManager for StreamEvent
	 * related changes. If there is any change in the state a StreamEvent the
	 * corresponding listener will be called. The different listeners that the
	 * application can register are listeners for Speed, Signal locking and
	 * quality, Position and Stream Event.
	 *
	 * @see com.nds.epg.StreamListener for more information on the listeners
	 *
	 * @param listenerID
	 *            identifier of the listener
	 * @param listener
	 *            listener object
	 */
	 public void registerListener(final int listenerID, final StreamListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}

		// Based on the listener ID register for notification
		switch (listenerID) {

		case StreamListener.STREAM_POSITION_LISTENER:

			// Stream position change notification registration
			if (streamPositionHandler == null) {
				streamPositionHandler = new StreamPositionHandler();
			}
			streamPositionHandler
					.addStreamPositionListener((StreamPositionListener) listener);
			break;

		case StreamListener.STREAM_SPEED_LISTENER:

			// Stream speed change notification registration
			if (streamSpeedHandler == null) {
				streamSpeedHandler = new StreamSpeedHandler();
			}
			streamSpeedHandler
					.addStreamSpeedListener((StreamSpeedListener) listener);
			break;

		case StreamListener.STREAM_STATE_LISTENER:

			// Stream state change notification registration
			if (streamStateHandler == null) {
				streamStateHandler = new StreamStateHandler();
			}
			streamStateHandler
					.addStreamStateListener((StreamStateListener) listener);
			break;

		case StreamListener.RB_LISTENER:

			// Stream state change notification registration
			if (streamRBHandler == null) {
				streamRBHandler = new StreamRBHandler();
			}
			streamRBHandler.addStreamRBListener((StreamRBListener) listener);
			break;

		/* Latish G - PDL changes */
		case StreamListener.STREAM_MONITOR_LISTENER:
			if (streamMonitorHandler == null) {
				streamMonitorHandler = new StreamMonitorHandler();
			}
			streamMonitorHandler
					.addStreamMonitorListener((StreamMonitorListener) listener);
			break;
		/* Latish G - PDL changes - END */

		case StreamListener.STREAM_TUNE_STATE_LISTENER:
			if (streamTuneStateHandler == null) {
				streamTuneStateHandler = new StreamTuneStateHandler();
			}
			streamTuneStateHandler.addStreamTuneStateListener((StreamTuneStateListener) listener);
			break;

		case StreamListener.STREAM_STATE_LISTENER_EX:

			// Stream status change notification registration
			if (streamStateHandler == null) {
				streamStateHandler = new StreamStateHandler();
			}
			streamStateHandler
					.addStreamStateListenerEx((StreamStateListenerEx) listener);
			break;

		case StreamListener.STREAM_UPDATE_LISTENER:

			// Stream status change notification registration
			if (streamUpdateHandler == null) {
				streamUpdateHandler = new StreamUpdateHandler();
			}
			streamUpdateHandler
					.addStreamUpdateListener((StreamUpdateListener) listener);
			break;

		case StreamListener.STREAM_OFFSET_LISTENER:

			// Stream offset reached notification registration
			if (streamOffsetHandler == null) {
				streamOffsetHandler = new StreamOffsetHandler();
			}
			streamOffsetHandler
					.addStreamOffsetListener((StreamOffsetListener) listener);
			break;


		default:
			throw new InvalidParameterException(0,
					"Invalid listener Identifier");
		}
	}

	/**
	 * This method removes the registration of a listener for StreamServiceEvent
	 * Changes from the ServiceManager.
	 *
	 * @param listenerID
	 *            identifier of the listener
	 * @param listener
	 *            listener object
	 */
	public void deRegisterListener(final int listenerID, final StreamListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}

		// Based on the listener ID register for notification
		switch (listenerID) {

		case StreamListener.STREAM_POSITION_LISTENER:

			// Stream position change notification deregistration
			if (streamPositionHandler != null) {
				streamPositionHandler
						.removeStreamPositionListener((StreamPositionListener) listener);
			}
			break;

		case StreamListener.STREAM_SPEED_LISTENER:

			// Stream speed change notification deregistration
			if (streamSpeedHandler != null) {
				streamSpeedHandler
						.removeStreamSpeedListener((StreamSpeedListener) listener);
			}

			break;

		case StreamListener.STREAM_STATE_LISTENER:

			// Stream state change notification deregistration
			if (streamStateHandler != null) {
				streamStateHandler
						.removeStreamStateListener((StreamStateListener) listener);
			}
			break;

		case StreamListener.RB_LISTENER:

			// Stream state change notification registration
			if (streamRBHandler == null) {
				streamRBHandler = new StreamRBHandler();
			}
			streamRBHandler.removeStreamRBListener((StreamRBListener) listener);

			break;

		/* Latish G - PDL changes */
		case StreamListener.STREAM_MONITOR_LISTENER:
			if (streamMonitorHandler != null) {
				streamMonitorHandler
						.removeStreamMonitorListener((StreamMonitorListener) listener);

			}
			break;
		/* Latish G - PDL changes - END */

		case StreamListener.STREAM_TUNE_STATE_LISTENER:
			if (streamTuneStateHandler != null) {
				streamTuneStateHandler.removeStreamTuneStateListener((StreamTuneStateListener) listener);
			}
			break;

		case StreamListener.STREAM_STATE_LISTENER_EX:

			// Stream status change notification deregistration
			if (streamStateHandler != null) {
				streamStateHandler
						.removeStreamStateListenerEx((StreamStateListenerEx) listener);
			}
			break;

		case StreamListener.STREAM_UPDATE_LISTENER:

			// Stream update notification deregistration
			if (streamUpdateHandler != null) {
				streamUpdateHandler
						.removeStreamUpdateListener((StreamUpdateListener) listener);
			}
			break;

		case StreamListener.STREAM_OFFSET_LISTENER:

			// Stream offset notification deregistration
			if (streamOffsetHandler != null) {
				streamOffsetHandler
						.removeStreamOffsetListener((StreamOffsetListener) listener);
			}
			break;

		default:
			throw new InvalidParameterException(0,
					"Invalid listener Identifier");
		}
	}

	/**
	 * Gets the active viewing stream (currently decoding stream). The active
	 * stream could be LIVE, PLAYBACK, or REVIEW_BUFFER_PLAYBACK. NOTE: It is
	 * suggested that the application calls this method to get a new instance of
	 * the stream upon receiving a STREAM_STARTED notification.
	 *
	 * @return
	 */
	public Stream getStream() throws StreamException {
		return new StreamImpl();
	}

	/**
	 * Stop the Audio and Video decoding for the current active stream
	 *
	 * @param videoStopMode
	 *            video stop mode, either VIDEO_STOP_MODE_FREEZE,
	 *            VIDEO_STOP_MODE_BLACK or VIDEO_STOP_MODE_DEFAULT.
	 */
	public void stopAVDecoding(final int videoStopMode) throws StreamException {

		final int ret = natStopAVDecoding(videoStopMode);

		if (ret == JNI.ERROR) {
			throw new StreamException(StreamException.INVALID_STREAM_TYPE,
					"Invalid Stream");
		}
	}

	/**
	 * Start the Audio and Video decoding for the current active stream
	 */
	public void startAVDecoding() throws StreamException {

		final int ret = natStartAVDecoding();

		if (ret == JNI.ERROR) {
			throw new StreamException(StreamException.INVALID_STREAM_TYPE,
					"Invalid Stream");
		}
	}

	public void overrideActiveLanguageInAdvance(final int streamComponentType,
			final int nextStreamType, final LanguageOverrideFilter langFilter, final boolean clear)
			throws StreamException {
		int status = JNI.ERROR;

		if ((langFilter == null)
				|| ((streamComponentType != StreamComponentType.AUDIO_MASK) && (streamComponentType != StreamComponentType.SUBTITLE_MASK))
				|| ((nextStreamType < StreamType.LIVE) && (nextStreamType > StreamType.ALL))) {
			throw new IllegalArgumentException();
		}

		status = natSelectOverrideLanguageInAdvance(streamComponentType,
				nextStreamType, langFilter, clear);
		if (status != JNI.OK) {
			throw new StreamException(StreamException.SET_FAILED);
		}
	}

	public StreamFollowMeInfo getStreamFollowMeInfo(Locator locator)
			throws StreamException {
		//[FEATURE_MEDIA_GATEWAY_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			int ret = JNI.ERROR;

			if ((locator == null)
					|| (locator.getType() != Locator.LOCATOR_TYPE_DVB_SERVICE)) {
				throw new IllegalArgumentException();
			}

			StreamFollowMeInfo info = new StreamFollowMeInfoImpl();

			ret = natGetStreamFollowMeInfo(locator, info);
			if (JNI.ERROR == ret) {
				throw new StreamException(StreamException.GET_FAILED);
			}
			return info;
		} else
		//[FEATURE_MEDIA_GATEWAY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_MEDIA_GATEWAY);
		}
	}

	/**
	 * Enables or Disables the subtitles for the current stream.
	 *
	 * @param enable
	 *            true - to enable the subtitles, false - to disable subtitles
	 * @throws StreamException
	 *             if the operation failed
	 */
	public void enableSubtitles(final boolean enable) throws StreamException {

	//[FEATURE_ALL_SUBTITLING_SERVICES_START]//
		if(FeatureNotSupportedException.featureEnabled) {
			int ret = JNI.ERROR;
			ret = natDisplaySubtitles(enable);

			if(ret == JNI.ERROR) {
				throw new StreamException(StreamException.SET_FAILED,"Unable to enable/disable Subtitle");
			}
		} else
	//[FEATURE_ALL_SUBTITLING_SERVICES_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_ALL_SUBTITLING_SERVICES);
		}

	}

	public void setSubtitlePreference(final int type) throws PersistentStoreException {
		if ((type != PREFERENCE_NONE) && (type != PREFERENCE_SUBTITLE) &&
			(type != PREFERENCE_CC) && (type != PREFERENCE_SUBTITLE_AND_CC)) {
			throw new IllegalArgumentException();
		}

		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setSubtitlePreference(type);
	}

	public int getSubtitlePreference() throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.getSubtitlePreference();
	}

	public void setSubtitleTypePreference(final int type)
			throws PersistentStoreException {
		if ((type != SUBTITLE_TYPE_PREFERRENCE_NOT_SET) &&
			(type != SUBTITLE_TYPE_PRFERENCE_NORMAL_PREFERRED) &&
			(type != SUBTITLE_TYPE_PRFERENCE_HARD_OF_HEARING_PREFERRED) &&
			(type != SUBTITLE_TYPE_PRFERENCE_NORMAL_ONLY) &&
			(type != SUBTITLE_TYPE_PRFERENCE_HARD_OF_HEARING_ONLY)) {
			throw new IllegalArgumentException();
		}
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setSubtitleTypePreference(type);
	}

	public int getSubtitleTypePreference() throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.getSubtitleTypePreference();
	}
	/**
	 * Enable or disable the required component in the Stream.
	 */
	public void enableComponent(int componentType, boolean enable)
			throws StreamException {
		if (natEnableComponent(componentType, enable) != JNI.OK) {
			throw new StreamException(StreamException.SET_FAILED);
		}
	}
	/**
	 * Update the required component in the Stream.
	 */
	public void updateComponent(int componentType, boolean enable)
			throws StreamException {
		if (natUpdateComponent(componentType, enable) != JNI.OK) {
			throw new StreamException(StreamException.SET_FAILED);
		}
	}
	/* ******************************************************* */
	/* Stream Speed Handler */
	/* ******************************************************* */

	/**
	 * The <code>StreamSpeedHandler</code> handles all registrations and
	 * deregistrations with the Native for callbacks related change in the
	 * stream speed.
	 */
	private class StreamSpeedHandler {

		/**
		 * Vector that maintains the notifications for stream speed events
		 */
		private Vector notifyStreamSpeedEventList = null;

		/**
		 * call back method for the native layer. Called when stream speed event
		 * is received
		 */
		public void streamSpeedEvent(final int streamType, final int newSpeed) {

			for (int i = 0; i < notifyStreamSpeedEventList.size(); i++) {

				// Notification to state that the stream speed has been changed
				((StreamSpeedListener) (notifyStreamSpeedEventList.elementAt(i)))
						.streamSpeedChanged(streamType, newSpeed);
			}
		}

		/**
		 * Constructor that constructs a stream speed handle object
		 */
		public StreamSpeedHandler() {
			notifyStreamSpeedEventList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for handling stream speed events.
		 */
		public void addStreamSpeedListener(final StreamSpeedListener listener) {

			if (notifyStreamSpeedEventList.size() == 0) {
				natSetStreamSpeedCallback(this);
			}
			// add listener object to the list of listeners registered
			if (!notifyStreamSpeedEventList.contains(listener)) {
				notifyStreamSpeedEventList.addElement(listener);
			}
		}

		/**
		 * Method to deregister the listener for handling stream speed events
		 *
		 */
		public void removeStreamSpeedListener(final StreamSpeedListener listener) {

			if (notifyStreamSpeedEventList.size() > 0) {

				// remove listener object from the list of listeners registered
				if (notifyStreamSpeedEventList.contains(listener)) {
					notifyStreamSpeedEventList.removeElement(listener);
				}
				if (notifyStreamSpeedEventList.size() == 0) {
					natSetStreamSpeedCallback(null);
				}
			}
		}
		
		/**
		 * this API remove all the EPG listener registration from the collection & 
		 * remove the registration from Core as well
		 */
		private void clean(){
			 streamSpeedHandler.notifyStreamSpeedEventList.removeAllElements();
			 natSetStreamSpeedCallback(null);
		}
	}

	/* ******************************************************* */
	/* Stream Position Handler */
	/* ******************************************************* */

	/**
	 * The <code>StreamPositionHandler</code> handles all registrations and
	 * deregistrations with the Native for callbacks related change in the
	 * stream position.
	 */
	private class StreamPositionHandler {

		/**
		 * Vector that maintains the notifications for stream position events
		 */
		private Vector notifyStreamPositionEventList = null;

		/**
		 * call back method for the native layer. Called when stream position
		 * event is received. Notification to state that the stream position has
		 * been changed
		 *
		 * @param positionOrigin
		 *            The point from which the positionOffset is derived
		 * @see com.nds.epg.stream.StreamPositionOrigin for different possible
		 *      positions
		 * @param positionOffset
		 *            The new position in millisecs for the playback from
		 *            positionOrigin
		 */
		public void streamPositionEvent(final int positionOrigin, final int positionOffset) {
			for (int i = 0; i < notifyStreamPositionEventList.size(); i++) {
				// Notification to state that the stream position has been
				// changed
				((StreamPositionListener) notifyStreamPositionEventList
						.elementAt(i)).streamPositionChanged(positionOrigin,
						positionOffset);
			}
		}

		/**
		 * Constructor that constructs a stream position handle object
		 */
		public StreamPositionHandler() {
			notifyStreamPositionEventList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for handling stream position events.
		 */
		public void addStreamPositionListener(final StreamPositionListener listener) {

			if (notifyStreamPositionEventList.size() == 0) {
				natSetStreamPositionCallback(this);
			}

			// add listener object to the list of listeners registered
			if (!notifyStreamPositionEventList.contains(listener)) {
				notifyStreamPositionEventList.addElement(listener);
			}
		}

		/**
		 * Method to deregister the listener for handling stream position events
		 *
		 */
		public void removeStreamPositionListener(final StreamPositionListener listener) {

			if (notifyStreamPositionEventList.size() > 0) {

				// remove listener object from the list of listeners registered
				if (notifyStreamPositionEventList.contains(listener)) {
					notifyStreamPositionEventList.removeElement(listener);
				}

				if (notifyStreamPositionEventList.size() == 0) {
					natSetStreamPositionCallback(null);
				}
			}
		}
		
		/**
		 * this API remove all the EPG listener registration from the collection & 
		 * remove the registration from Core as well
		 */
		private void clean(){
			streamPositionHandler.notifyStreamPositionEventList.removeAllElements();
			natSetStreamPositionCallback(null);
		
		}
	}

	/* ******************************************************* */
	/* Stream State Handler */
	/* ******************************************************* */

	/**
	 * The <code>StreamStateHandler</code> handles all registrations and
	 * deregistrations with the Native for callbacks related change in the
	 * stream state.
	 */
	public class StreamStateHandler {

		/**
		 * Vector that maintains the notifications for stream state events
		 */
		private Vector notifyStreamStateEventList = null;

		/**
		 * Vector that maintains the notifications for stream status events
		 */
		private Vector notifyStreamStateEventExList = null;

		/**
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/**
		 * call back method for the native layer. Called when stream state event
		 * is received. Notification whenever there is a change in the stream
		 * state. For e.g, a new stream has just been started or stopped. NOTE:
		 * The application MUST get a new instance of the stream from the
		 * StreamManager upon receiving STREAM_STARTED notification.
		 *
		 * STREAM_STARTED notification is sent, when: - LIVE StreamType is
		 * started as a result of the succesfull call to StreamManager.tune -
		 * PLAYBACK StreamType is started as a result of the succesfull call to
		 * StreamManager.tune or StreamManager.playback - RB_PLAYBACK StreamType
		 * is started as a result of a succesfull call to StreamManager.tune or
		 * Stream.setSpeed
		 *
		 *
		 * @param streamType
		 *            type of the stream (LIVE or PLAYBACK or RB_PLAYBACK)
		 * @param newState
		 *            the new state of the stream (STARTED or STOPPED)
		 * @param reasonCode
		 *            Reason for the state change.
		 */
		public void streamStateEvent(final int streamType, final int newState,
				final int reasonCode) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			for (int i = 0; i < notifyStreamStateEventList.size(); i++) {

				// Notify the EPG only if the listener state is STATE_ALIVE
				if (((AbstractListener) (notifyStreamStateEventList
						.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
					// Notification to state that the stream state has been
					// changed
					(((StreamStateListener) ((AbstractListener) (notifyStreamStateEventList
							.elementAt(i))).getListener())).streamStateChanged(
							streamType, newState);
				}
			}

			for (int i = 0; i < notifyStreamStateEventExList.size(); i++) {
				/* Notify the EPG only if the listener state is STATE_ALIVE*/
				if (((AbstractListener) (notifyStreamStateEventExList
						.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
					/* Notification to state that the stream Status has been
					   changed*/
					(((StreamStateListenerEx) ((AbstractListener) (notifyStreamStateEventExList
							.elementAt(i))).getListener()))
							.streamStateChangedEx(new StreamStateEventImpl(
									streamType, newState, reasonCode));
				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(notifyStreamStateEventList);
				AbstractListenerUtil.synchronize(notifyStreamStateEventExList);

				if ((notifyStreamStateEventList.size() == 0)
						&& (notifyStreamStateEventExList.size() == 0)) {
					natSetStreamStateCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;

		}

		/**
		 * Constructor that constructs a stream state handle object
		 */
		public StreamStateHandler() {
			notifyStreamStateEventList = new Vector(0, 5);
			notifyStreamStateEventExList = new Vector(0,5);
		}

		/**
		 * Method to register the listener for handling stream state events.
		 */
		public void addStreamStateListener(final StreamStateListener listener) {
			AbstractListener abstractListenerObj = null;

			if ((notifyStreamStateEventList.size() == 0)
					&& (notifyStreamStateEventExList.size() == 0)) {
				natSetStreamStateCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				// If a listener is added in same notification callback contest
				// mark the state as STATE_TO_ADD
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add abstract listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					notifyStreamStateEventList, listener))) {
				notifyStreamStateEventList.addElement(abstractListenerObj);
			}
		}

		/**
		 * Method to deregister the listener for handling stream state events
		 *
		 */
		public void removeStreamStateListener(final StreamStateListener listener) {

			if (notifyStreamStateEventList.size() > 0) {

				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(notifyStreamStateEventList,
								listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						// If a should not be removed in same notification
						// callback contest. It will be removed only after the
						// notification is over
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners
						// registered
						notifyStreamStateEventList.removeElement(obj);
					}
				}

				if ((notifyStreamStateEventList.size() == 0) &&
						(notifyStreamStateEventExList.size() == 0)){
					natSetStreamStateCallback(null);
				}
			}
		}

		/**
		 * Method to register the listener for handling stream status events.
		 */
		public void addStreamStateListenerEx(final StreamStateListenerEx listener) {
			AbstractListener abstractListenerObj = null;
			if ((notifyStreamStateEventExList.size() == 0)
					&& (notifyStreamStateEventList.size() == 0)) {
				natSetStreamStateCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				/*
				 * If a listener is added in same notification callback contest
				 * mark the sate as STATE_TO_ADD
				 */
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			/* add abstract listener object to the list of listeners registered */
			if (null == (AbstractListenerUtil.getAbstractListener(
					notifyStreamStateEventExList, listener))) {
				notifyStreamStateEventExList.addElement(abstractListenerObj);
			}
		}

		/**
		 * Method to deregister the listener for handling stream status events
		 *
		 */
		public void removeStreamStateListenerEx(final StreamStateListenerEx listener) {

			if (notifyStreamStateEventExList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(notifyStreamStateEventExList,
								listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						/*
						 * If a should not be removed in same notification
						 * callback contest. It will be removed only after the
						 * notification is over
						 */
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;

					} else {
						/*
						 * remove listener object from the list of listeners
						 * registered
						 */
						notifyStreamStateEventExList.removeElement(obj);
					}
				}

				if ((notifyStreamStateEventExList.size() == 0)
						&& (notifyStreamStateEventList.size() == 0)) {
					natSetStreamStateCallback(null);
				}
			}
		}
		
		/**
		 * this API remove all the EPG listener registration from the collection & 
		 * remove the registration from Core as well
		 */
		private void clean(){
			streamStateHandler.notifyStreamStateEventList.removeAllElements();
			streamStateHandler.notifyStreamStateEventExList.removeAllElements();
			natSetStreamStateCallback(null);
		}
	}

	/* ******************************************************* */
	/* Review Buffer State Change Handler */
	/* ******************************************************* */

	/**
	 * The <code>StreamRBHandler</code> handles all registrations and
	 * deregistrations with the Native for callbacks related change in the
	 * review buffer state.
	 */
	private class StreamRBHandler {

		/**
		 * Vector that maintains the notifications for stream state events
		 */
		private Vector notifyStreamRBEventList = null;

		/**
		 * call back method for the native layer. Called when RB state event is
		 * received. Notification whenever there is a change in the RB state.
		 *
		 * RB_STARTED notification is sent, when Review buffer has been started.
		 * This ideally happens while entering the RBPB state or when the
		 * timeout of RB record defer start time happens after tuning to a
		 * channel. RB_STOPPED notification is sent, when Review buffer has been
		 * stopped.
		 *
		 *
		 * @param streamType
		 *            type of the stream (LIVE or PLAYBACK or RB_PLAYBACK)
		 * @param newState
		 *            the new state of the stream (STARTED or STOPPED)
		 */
		public void streamRBEvent(final int newState) {

			for (int i = 0; i < notifyStreamRBEventList.size(); i++) {

				// Notification to state that the RB state has been changed
				((StreamRBListener) (notifyStreamRBEventList.elementAt(i)))
						.rbStateChanged(newState);
			}
		}

		/**
		 * Constructor that constructs a RB state handle object
		 */
		public StreamRBHandler() {
			notifyStreamRBEventList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for handling RB state change events.
		 */
		public void addStreamRBListener(final StreamRBListener listener) {

			if (notifyStreamRBEventList.size() == 0) {
				natSetRBCallback(this);
			}

			// add listener object to the list of listeners registered
			if (!notifyStreamRBEventList.contains(listener)) {
				notifyStreamRBEventList.addElement(listener);
			}
		}

		/**
		 * Method to deregister the listener for handling RB state change events
		 *
		 */
		public void removeStreamRBListener(final StreamRBListener listener) {

			if (notifyStreamRBEventList.size() > 0) {

				// remove listener object from the list of listeners registered
				if (notifyStreamRBEventList.contains(listener)) {
					notifyStreamRBEventList.removeElement(listener);
				}

				if (notifyStreamRBEventList.size() == 0) {
					natSetRBCallback(null);
				}
			}
		}

		/**
		 * this API remove all the EPG listener registration from the collection & 
		 * remove the registration from Core as well
		 */
		private void clean() {
			streamRBHandler.notifyStreamRBEventList.removeAllElements();
			natSetRBCallback(null);
		}
	}

	/* Latish G - PDL changes */

	/* ******************************************************* */
	/* PPC State Change Handler */
	/* ******************************************************* */

	/**
	 * The <code>StreamMonitorListener</code> handles all registrations and
	 * deregistrations with the Native for callbacks related to stream download
	 * monitoring.
	 */
	private class StreamMonitorHandler {

		/**
		 * Vector that maintains the notifications for stream monitoring events
		 */
		private Vector notifyPPCStatusList = null;

		/**
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/**
		 * call back method for the native layer. Called when Stream monitor
		 * (ready-to-play) event is received.
		 *
		 * @param monitorID
		 * @param programID
		 */
		public void event(final int monitorID, final int programID, final int ppcState) {

			final StreamMonitor monitor = new StreamMonitorImpl(monitorID);
			final XTVEventLocator locator = new XTVEventLocatorImpl(programID);

			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			for (int i = 0; i < notifyPPCStatusList.size(); i++) {

				// Notify to EPG only if the listener state is STATE_ALIVE
				if (((AbstractListener) (notifyPPCStatusList
						.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
					// Notification to state of the stream monitor changed
					(((StreamMonitorListener) ((AbstractListener) (notifyPPCStatusList
							.elementAt(i))).getListener())).notifyPPCStatus(
							locator, monitor, ppcState);
				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(notifyPPCStatusList);

				if (notifyPPCStatusList.size() == 0) {
					natSetStreamMonitorCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/**
		 * Constructor that constructs a monitor handler object
		 */
		public StreamMonitorHandler() {
			notifyPPCStatusList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for handling download Stream monitor
		 * events.
		 */
		public void addStreamMonitorListener(final StreamMonitorListener listener) {

			AbstractListener abstractListenerObj = null;

			if (notifyPPCStatusList.size() == 0) {
				natSetStreamMonitorCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				// If a listener is added in same notification callback contest
				// mark the sate as STATE_TO_ADD
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add abstract listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					notifyPPCStatusList, listener))) {
				notifyPPCStatusList.addElement(abstractListenerObj);
			}
		}

		/**
		 * Method to deregister the listener for handling download stream
		 * monitor events
		 *
		 */
		public void removeStreamMonitorListener(final StreamMonitorListener listener) {

			if (notifyPPCStatusList.size() > 0) {

				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(notifyPPCStatusList, listener);

				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						// The listener should not be removed in same notification
						// callback contest. It will be removed only after the
						// notification is over
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners
						// registered
						notifyPPCStatusList.removeElement(obj);
					}
				}

				if (notifyPPCStatusList.size() == 0) {
					natSetStreamMonitorCallback(null);
				}
			}
		}

		/**
		 * this API remove all the EPG listener registration from the collection & 
		 * remove the registration from Core as well
		 */
		private void clean() {
			 streamMonitorHandler.notifyPPCStatusList.removeAllElements();
			 natSetStreamMonitorCallback(null);
		}

	}

	/*
	 * This private internal class handles tune request listener registration
	 * and notifies the tune request to all the registered listeners when a tune
	 * request is initiated from lower layers
	 */
	private class TuneRequestNotifictionEventHandler {

		private Vector tuneRequestListenerList = null;

		public void tuneRequestHandlerEvent(final int reason) {
			TuneRequestNotificationListener tuneRequestListener = null;
			for (int i = 0; i < tuneRequestListenerList.size(); i++) {
				tuneRequestListener = (TuneRequestNotificationListener) (tuneRequestListenerList
						.elementAt(i));
				tuneRequestListener.notifyTuneRequest(reason);
			}
		}

		public TuneRequestNotifictionEventHandler() {
			tuneRequestListenerList = new Vector(0, 5);
		}

		/*
		 * Method to register the listener for handling HybridToOTTSwitch
		 * events.
		 */
		public void addTuneRequestNotificationListner(
				final TuneRequestNotificationListener newListener) {
			TuneRequestNotificationListener tuneRequestListener = null;
			tuneRequestListener = getListener(newListener);
			if (tuneRequestListenerList.size() == 0) {
				natSetTuneRequestHandlerCallback(this);
			}
			if (tuneRequestListener == null) {
				tuneRequestListenerList.addElement(newListener);
			}

		}

		/*
		 * Method to deregister the registered listener
		 */
		public void removeTuneRequestNotificationListner(
				final TuneRequestNotificationListener newListener) {
			TuneRequestNotificationListener tuneRequestListener = null;
			if (tuneRequestListenerList.size() > 0) {
				tuneRequestListener = getListener(newListener);
				if (tuneRequestListener != null) {
					tuneRequestListenerList.removeElement(newListener);
				}
			}
			if (tuneRequestListenerList.size() == 0) {
				natSetTuneRequestHandlerCallback(null);
			}
		}

		/*
		 * Checks if the given listener is already being monitored for the
		 * @param listener
		 * @return TuneRequestNotificationListener
		 */
		private TuneRequestNotificationListener getListener(
				final TuneRequestNotificationListener newListener) {

			boolean found = false;
			TuneRequestNotificationListener tuneRequestListener = null;

			for (int i = 0; ((i < tuneRequestListenerList.size()) && (found == false)); i++) {
				tuneRequestListener = (TuneRequestNotificationListener) tuneRequestListenerList
						.elementAt(i);
				found = (tuneRequestListener == newListener);
				if (found) {
					break;
				}
			}

			if (!found) {
				tuneRequestListener = null;
			}
			return tuneRequestListener;
		}
	}

	private void checkPPBErrorStatus(final int monitorID) throws StreamException {
		switch (monitorID) {
		case JNI.ERROR:
			throw new StreamException(
					StreamException.STREAM_MONITOR_CREATE_FAILED);

		case NO_SUCH_EVENT:
			throw new StreamException(
					StreamException.STREAM_MONITOR_NO_SUCH_EVENT);

		case MONITOR_LIST_FULL:
			throw new StreamException(StreamException.STREAM_MONITOR_LIST_FULL);

		case NOT_DOWNLOAD_EVENT:
			throw new StreamException(
					StreamException.STREAM_MONITOR_NOT_DOWNLOAD_EVENT);

		case ENOUGH_CONTENT_TO_PLAY:
			throw new StreamException(
					StreamException.STREAM_MONITOR_ENOUGH_CONTENT_TO_PLAY);

		default:
			break;

		}

	}

	public StreamMonitor createMonitor(final XTVEventLocator xtvEventLocator,
			final PPBConfig ppbConfig) throws InvalidParameterException,
			StreamException {

		if (xtvEventLocator == null || ppbConfig == null) {
			throw new InvalidParameterException(0);
		}
		final int monitorID = natCreateMonitor(xtvEventLocator.getXTVEventId(),
				ppbConfig);

		/* KirtiK: PDL changes */
		checkPPBErrorStatus(monitorID);
		/* KirtiK: PDL changes - END */

		return new StreamMonitorImpl(monitorID);
	}

	public void destroyMonitor(final StreamMonitor monitor)
			throws InvalidParameterException, StreamException {

		if (monitor == null) {
			throw new InvalidParameterException(0);
		}
		final int monitorID = ((StreamMonitorImpl) monitor).getMonitorID();

		final int status = natDestoryMonitor(monitorID);

		/* KirtiK: PDL changes */
		switch (status) {
		case JNI.ERROR:
			throw new StreamException(
					StreamException.STREAM_MONITOR_DESTROY_FAILED);

		case INVALID_HANDLE:
			throw new StreamException(StreamException.INVALID_DATA);

		default:
			break;
		}
		((StreamMonitorImpl) monitor).setMonitorID(StreamMonitorImpl.INVALID_MONITOR_ID);
		/* KirtiK: PDL changes - END */
	}

	public boolean isPPBPossible(final XTVEventLocator xtvEventLocator,
			final PPBConfig ppbConfig) throws InvalidParameterException,
			StreamException {

		if (xtvEventLocator == null || ppbConfig == null) {
			throw new InvalidParameterException(0);
		}

		boolean playbackPossible = false;
		final int status = natIsPlaybackPossible(xtvEventLocator.getXTVEventId(),
				ppbConfig);

		/* KirtiK: PDL changes */
		switch (status) {
		case JNI.ERROR:
			throw new StreamException(StreamException.PVR_SERVICES_FAILED);

		case NO_SUCH_EVENT:
			/* Monitor Exception for prog_id not found */
			throw new StreamException(
					StreamException.STREAM_MONITOR_NO_SUCH_EVENT);

		case NOT_DOWNLOAD_EVENT:
			throw new StreamException(
					StreamException.STREAM_MONITOR_NOT_DOWNLOAD_EVENT);

		case JNI.TRUE:
			playbackPossible = true;
			break;

		default:
			break;
		/* KirtiK: PDL changes */
		}

		return playbackPossible;
	}
	/* Latish G - PDL changes END */

	/**
	 * Gets the ChannelInfo object
	 *
	 * @return the ChannelInfo object
	 * @throws StreamException when getting the ChannelInfo object has failed
	 */
	public ChannelInfo getCurrentDecodingChannelInfo() throws StreamException {
		final ChannelInfoImpl chinfoimpl = new ChannelInfoImpl();
		chinfoimpl.getInfo();
		return chinfoimpl;
		}

	/**
	 * @see StreamManager#enableStreams(boolean, int, int) for more information
	 */
	public void enableStreams(final boolean enable, final int recordReasonCode,
			final int functionalityType) throws InvalidParameterException {
		if (recordReasonCode < RecordReasonCode.OK) {
			throw new InvalidParameterException(0, "Invalid Record reason code");
		}
		natEnableStreams(enable, recordReasonCode, functionalityType);
	}

    /**
     * @see StreamManager#enableStream(boolean, int, int) for more information
     */
    public void enableStream(final boolean enable, final int recordReasonCode,
    		final int functionalityType) throws IllegalArgumentException, StreamException {
		int retValue = JNI.ERROR;
		if (((functionalityType != StreamManager.ENABLED_TYPE_RECORD_PLAY) && (functionalityType != StreamManager.ENABLED_TYPE_ALL))
				|| (recordReasonCode < RecordReasonCode.OK)) {
			throw new IllegalArgumentException();
		}
		retValue = natEnableStreams(enable, recordReasonCode, functionalityType);
		if (retValue != JNI.OK) {
			if (retValue == StreamException.PVR_IN_SAME_STATE) {
				throw new StreamException(
						StreamException.PVR_IN_SAME_STATE);
			} else {
				throw new StreamException(StreamException.PVR_ENABLE_FAILED);
			}
		}
	}

	/*
	 * This method is used to register for a tune request initiated from lower
	 * layers
	 * @param TuneRequestNotificationListener
	 */
	public void registerTuneRequestListener(
			TuneRequestNotificationListener listener){
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (listener != null) {
			tuneRequestEventHandler.addTuneRequestNotificationListner(listener);
		}
	}

	/*
	 * This method is used to de-register the listener which was registered for
	 * the tune request notification
	 * @param TuneRequestNotificationListener
	 */
	public void deRegisterTuneRequestListener(
			TuneRequestNotificationListener listener){
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (listener != null) {
			tuneRequestEventHandler
					.removeTuneRequestNotificationListner(listener);
		}
	}

	/**
	* Get the Music Information
	*
	* @return NDSMusicEventInfo Object that contains Music Information
	* @throws StreamException when getting the NDSMusicEventInfo object has failed
	*/
	public NDSMusicEventInfo getMusicEventInfo() throws StreamException {

		final NDSMusicEventInfo musicEventInfo = new NDSMusicEventInfo();
		final int status = natGetMusicEventInfo(musicEventInfo);

		switch (status) {
		case JNI.ERROR:
			throw new StreamException(StreamException.GET_FAILED);

		case JNI.OK:
			break;

		default:
			break;
		}
		return musicEventInfo;
	}

	/*
	 * Gets the tune status from Engine (holds good even if tune is initiated
	 * from interactive application)
	 *
	 * @return Tune status (TUNE_NONE/TUNE_INITIATED/TUNE_PENDING/TUNE_SKIPPED)
	 *
	 * @see com.nds.epg.stream.StreamManager.TUNE_NONE
	 *
	 * @see com.nds.epg.stream.StreamManager.TUNE_INITIATED
	 *
	 * @see com.nds.epg.stream.StreamManager.TUNE_PENDING
	 *
	 * @see com.nds.epg.stream.StreamManager.TUNE_SKIPPED
	 */
	public int getTuneStatus() throws StreamException {

		final int tuneStatus = natGetTuneStatus();

		if (tuneStatus == JNI.ERROR) {
			throw new StreamException(StreamException.GET_FAILED);
		}
		return tuneStatus;

	}

	/*
	 * Gets the current stream state.
	 *
	 * @return one of the possible values of stream states in
	 *         com.nds.epg.stream.StreamState
	 * @see com.nds.epg.stream.StreamState
	 */
	public int getCurrentStreamState() {

		final int currentStreamState = natGetCurrentStreamState();

	    return currentStreamState;
	}

	/******* StreamTuneStateListener *******/
	/**
	 * The <code>StreamMonitorListener</code> handles all registrations and
	 * deregistrations with the Native for callbacks related to stream download
	 * monitoring.
	 */
	private class StreamTuneStateHandler {
		/**
		 * Vector that maintains the notifications for stream tune initiated events
		 */
		private Vector notifyTuneStateListnerList = null;

		/**
		 * call back method for the native layer.
		 *
		 */
		public void StreamTuneStateNotify(final int tuneState) {

			for (int i = 0; i < notifyTuneStateListnerList.size(); i++) {
				((StreamTuneStateListener) (notifyTuneStateListnerList.elementAt(i)))
						.tuneStateChanged(tuneState);
			}
		}

		/**
		 * Constructor that constructs a tune state handler object
		 */
		public StreamTuneStateHandler() {
			notifyTuneStateListnerList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for Tune Initiated
		 * events.
		 */
		public void addStreamTuneStateListener(final StreamTuneStateListener listener) {

			if (notifyTuneStateListnerList.size() == 0) {
				natSetStreamTuneStateCallback(this);
			}

			// add listener object to the list of listeners registered
			if (!notifyTuneStateListnerList.contains(listener)) {
				notifyTuneStateListnerList.addElement(listener);
			}
		}

		/**
		 * Method to deregister the listener for Tune Initiated
		 * events
		 */
		public void removeStreamTuneStateListener(final StreamTuneStateListener listener) {

			if (notifyTuneStateListnerList.size() > 0) {

				// remove listener object from the list of listeners registered
				if (notifyTuneStateListnerList.contains(listener)) {
					notifyTuneStateListnerList.removeElement(listener);
				}

				if (notifyTuneStateListnerList.size() == 0) {
					natSetStreamTuneStateCallback(null);
				}
			}
		}

		/**
		 * this API remove all the EPG listener registration from the collection & 
		 * remove the registration from Core as well
		 */
		private void clean() {
			streamTuneStateHandler.notifyTuneStateListnerList.removeAllElements();
			natSetStreamTuneStateCallback(null);
		}
	} /* End StreamTuneStateHandler */

	/**
	 * The <code>StreamUpdateHandler</code> handles all registrations and
	 * deregistrations with the Native for callbacks related to any updates
	 * related to the stream. Currently, it is used to notify network timeout in
	 * MRDVR remote playback scenarios.
	 */
	public class StreamUpdateHandler {

		/**
		 * Vector that maintains the notifications for stream update events
		 */
		private Vector notifyStreamUpdateEventList = null;

		/**
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/**
		 * Call back method for the native layer. Called when stream update
		 * event is received whenever there is an update in the stream state.
		 * Currently this is used whenever there is a network timeout error
		 * during remote playback (MRDVR scenario). The application will be
		 * notified of the stream type & the reason code associated with the
		 * update. For network timeout error, REASON_CODE_HTTP_REQUEST_TIMED_OUT
		 * is returned.
		 *
		 * @param streamType
		 *            type of the stream (PLAYBACK)
		 * @param reasonCode
		 *            The error code associated with the stream update.
		 */
		public void streamUpdateEvent(final int streamType, final int reasonCode) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			for (int i = 0; i < notifyStreamUpdateEventList.size(); i++) {

				/* Notify the EPG only if the listener state is STATE_ALIVE*/
				if (((AbstractListener) (notifyStreamUpdateEventList
						.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
					/* Notification to state that the stream Status has been
					   changed */
					(((StreamUpdateListener) ((AbstractListener) (notifyStreamUpdateEventList
							.elementAt(i))).getListener()))
							.streamUpdated(new StreamUpdateEventImpl(
									streamType, reasonCode));
				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(notifyStreamUpdateEventList);
				if (notifyStreamUpdateEventList.size() == 0) {
					natSetStreamUpdateCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;

		}

		/**
		 * Constructor that constructs a stream update handle object
		 */
		public StreamUpdateHandler() {
			notifyStreamUpdateEventList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for handling stream update events.
		 */
		public void addStreamUpdateListener(final StreamUpdateListener listener) {
			AbstractListener abstractListenerObj = null;

			if (notifyStreamUpdateEventList.size() == 0) {
				natSetStreamUpdateCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				/* If a listener is added in same notification callback contest
				   mark the sate as STATE_TO_ADD*/
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			/* add abstract listener object to the list of listeners registered */
			if (null == (AbstractListenerUtil.getAbstractListener(
					notifyStreamUpdateEventList, listener))) {
				notifyStreamUpdateEventList.addElement(abstractListenerObj);
			}
		}

		/**
		 * Method to deregister the listener for handling stream update events
		 *
		 */
		public void removeStreamUpdateListener(final StreamUpdateListener listener) {
			if (notifyStreamUpdateEventList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(notifyStreamUpdateEventList,
								listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						/* If a should not be removed in same notification
						   callback contest. It will be removed only after the
						   notification is over */
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						/* remove listener object from the list of listeners
						   registered */
						notifyStreamUpdateEventList.removeElement(obj);
					}
				}

				if (notifyStreamUpdateEventList.size() == 0) {
					natSetStreamUpdateCallback(null);
				}
			}
		}
		
		/**
		 * this API remove all the EPG listener registration from the collection & 
		 * remove the registration from Core as well
		 */
		private void clean() {
			 streamUpdateHandler.notifyStreamUpdateEventList.removeAllElements();
			 natSetStreamUpdateCallback(null);
		}
	}

//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//

	/* private internal class to notify Switch back. */
	private class SwitchBackHandler {

		/*
		 * Vector for switch back listener.
		 */
		private Vector switchBackListenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * call back method for the native layer
		 */
		public void notifySwitchBack() {

			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			final SwitchBackDataEvent switchBackInfo = new SwitchBackDataEventImpl();
			for (int i = 0; i < switchBackListenerList.size(); i++) {

				// Notify the EPG only if the listener state is STATE_ALIVE

				if (((AbstractListener) (switchBackListenerList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					((SwitchBackListener) ((AbstractListener) (switchBackListenerList
							.elementAt(i))).getListener())
							.notifySwitchBack(switchBackInfo);

				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(switchBackListenerList);

				if (switchBackListenerList.size() == 0) {
					natSetSwitchBackCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Default constructor.
		 * 
		 */
		public SwitchBackHandler() {
			switchBackListenerList = new Vector(0, 5);
		}

		/*
		 * Method to register the listener for Switch Back notification.
		 */
		public void registerSwitchBackListener(final SwitchBackListener listener) {
			AbstractListener abstractListenerObj = null;

			if (!switchBackListenerList.contains(listener)) {
				if (switchBackListenerList.size() == 0) {
					natSetSwitchBackCallback(switchBackHandler);
				}
				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
					// If a listener is added in same notification callback
					// contest
					// mark the sate as STATE_TO_ADD
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_TO_ADD);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_ALIVE);
				}

				if (null == (AbstractListenerUtil.getAbstractListener(
						switchBackListenerList, listener))) {
					switchBackListenerList.addElement(abstractListenerObj);
				}
			}
		}

		/*
		 * Method to de-register the listener for Switch Back notification
		 */
		public void deRegisterSwitchBackListener(final SwitchBackListener listener) {

			if (switchBackListenerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(switchBackListenerList, listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						// If a should not be removed in same notification
						// callback contest. It will be removed only after the
						// notification is over
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners
						// registered
						switchBackListenerList.removeElement(obj);
					}
				}

				if (switchBackListenerList.size() == 0) {
					natSetSwitchBackCallback(null);
				}
			}
		}

		/**
		 * this API remove all the EPG listener registration from the collection & 
		 * remove the registration from Core as well
		 */
		private void clean() {
			switchBackHandler.switchBackListenerList.removeAllElements();
			natSetSwitchBackCallback(null);
		}
	}
  //[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//


  /******* StreamOffsetListener *******/
  /**
   * The <code>StreamOffsetListener</code> handles all registrations and
   * deregistrations with the Native for callbacks related to stream offset
   * reached.
   */
  private class StreamOffsetHandler {
	  /**
	   * Vector that maintains notifications for stream offset reached events
	   */
	  private Vector notifyStreamOffsetListenerList = null;

	  /*
	   * Variable that maintains the state of the handler.
	   */
	  private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

	  /**
	   * Callback method for native layer.
	   *
	   */
	  public void StreamOffsetNotify(final int streamType, final int offsetType, final int offsetValue) {

		  for (int i = 0; i < notifyStreamOffsetListenerList.size(); i++) {
			  /* Notify the EPG only if the listener state is STATE_ALIVE*/
			  if (((AbstractListener) (notifyStreamOffsetListenerList
					  .elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
				  /* Notification to that the stream offset Status has been changed*/
				  (((StreamOffsetListener) ((AbstractListener) (notifyStreamOffsetListenerList
						  .elementAt(i))).getListener()))
						  .streamOffsetReached(new StreamOffsetReachedEventImpl(
								  streamType, offsetType, offsetValue));
			  }
		  }
	  }

	  /**
	   * Constructor that constructs a stream offset handler object
	   */
	  public StreamOffsetHandler() {
		  notifyStreamOffsetListenerList = new Vector(0, 5);
	  }

	  /**
	   * Method to register the listener for stream offset reached events.
	   */
	  public void addStreamOffsetListener(final StreamOffsetListener listener) {
		  AbstractListener abstractListenerObj = null;

		  if (notifyStreamOffsetListenerList.size() == 0) {
			  natSetStreamOffsetReachedCallback(this);
		  }

		  if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
				  || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
			  /* If a listener is added in same notification callback contest
				 mark the sate as STATE_TO_ADD*/
			  abstractListenerObj = new AbstractListener(listener,
					  AbstractListener.STATE_TO_ADD);
			  this.handlerState = AbstractListenerUtil.STATE_DIRTY;
		  } else {
			  abstractListenerObj = new AbstractListener(listener,
					  AbstractListener.STATE_ALIVE);
		  }

		  /* add abstract listener object to the list of listeners registered */
		  if (null == (AbstractListenerUtil.getAbstractListener(
				  notifyStreamOffsetListenerList, listener))) {
			  notifyStreamOffsetListenerList.addElement(abstractListenerObj);
		  }
	  }

	  /**
	   * Method to deregister the listener for Tune Initiated
	   * events
	   */
	  public void removeStreamOffsetListener(final StreamOffsetListener listener) {

		  if (notifyStreamOffsetListenerList.size() > 0) {
			  final AbstractListener obj = AbstractListenerUtil
					  .getAbstractListener(notifyStreamOffsetListenerList,
							  listener);
			  if (obj != null) {
				  if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						  || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
					  /* If a should not be removed in same notification
						 callback contest. It will be removed only after the
						 notification is over */
					  obj.setState(AbstractListener.STATE_TO_REMOVE);
					  this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				  } else {
					  /* remove listener object from the list of listeners
						 registered */
					  notifyStreamOffsetListenerList.removeElement(obj);
				  }
			  }

			  if (notifyStreamOffsetListenerList.size() == 0) {
				  natSetStreamOffsetReachedCallback(null);
			  }
		  }
	  }

	  /**
	   * This API removes all EPG listener(s) registration from the collection &
	   * remove the registration from Core as well
	   */
	  private void clean() {
		  streamOffsetHandler.notifyStreamOffsetListenerList.removeAllElements();
		  natSetStreamOffsetReachedCallback(null);
	  }
  } /* End StreamOffsetHandler */


	/* (non-Javadoc)
	 * @see com.nds.core.IEngineManager#clean()
	 */
	public void clean() {
		if(streamStateHandler!=null){
			streamStateHandler.clean();
		}
		if(streamPositionHandler!=null){
			streamPositionHandler.clean();
		}
		if(streamSpeedHandler!=null){
			streamSpeedHandler.clean();
		}
		if(streamRBHandler!=null){
			streamRBHandler.clean();
		}
		if(streamMonitorHandler!=null){
			streamMonitorHandler.clean();
		}
		if(streamUpdateHandler!=null){
			streamUpdateHandler.clean();
		}
		if(streamTuneStateHandler!=null){
			streamTuneStateHandler.clean();
		}
		//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
		if(switchBackHandler!=null){
		switchBackHandler.clean();
		}
		//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//
		if(streamOffsetHandler!=null){
			streamOffsetHandler.clean();
		}
	}


	/* ****** Native methods ******* */
	 private native static int natTune(Locator locatorObj,
			Integer conflictHandle, TuneParams tuneParams, Integer tuneStatus, AddOnRequest addOnRequest);

	 private native static int natIsShowing(Locator locator,
			Integer showing);

	 private native static int  natPlaybackConfig(Locator locator,
	 			PlaybackConfig playbackConfig);


	 private static native int natSetStreamSpeedCallback(
			StreamSpeedHandler streamSpeedHandler);

	 private static native int natSetStreamPositionCallback(
			StreamPositionHandler streamPositionHandler);

	 private static native int natSetStreamStateCallback(
			StreamStateHandler streamStateHandler);

	 private static native int natSetRBCallback(
			StreamRBHandler streamStateHandler);

	 private static native int natStartAVDecoding();

	 private static native int natStopAVDecoding(int videoMode);

//[FEATURE_ALL_SUBTITLING_SERVICES_START]//
	 private static native int natDisplaySubtitles(boolean subtitleEnable);
//[FEATURE_ALL_SUBTITLING_SERVICES_END]//

	 private static native int natSetStreamMonitorCallback(
			StreamMonitorHandler streamMonitorHandler);

	 private static native int natCreateMonitor(int programID,
			PPBConfig ppbConfig);

	private static native int natDestoryMonitor(int monitorID);

	private static native int natSetTuneRequestHandlerCallback(
			TuneRequestNotifictionEventHandler handlerObject);

	 private static native int natIsPlaybackPossible(int programID,
			PPBConfig ppbConfig);

	private static native int natEnableStreams(boolean enable,
				int recordReasonCode, int functionalityType);

	private static native int natGetMusicEventInfo(NDSMusicEventInfo musicEventInfo);

	private static native int natSetStreamTuneStateCallback(
		 			StreamTuneStateHandler streamTuneInitatedrHandler);

	private static native int natGetTuneStatus();

	private static native int natGetCurrentStreamState();

	private static native int natSetStreamUpdateCallback(
			StreamUpdateHandler streamUpdateHandler);

	private static native int natSelectOverrideLanguageInAdvance(
			int streamComponentType, int nextStreamType,
			LanguageOverrideFilter langFilter, boolean clear);
	
	private static native int natEnableComponent(int componentType, boolean enable);
	
	private static native int natUpdateComponent(int componentType, boolean enable);

//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
	private static native void natSetSwitchBackCallback(SwitchBackHandler handlerObject);
	private static native boolean natIsSwitchBackValid();
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//

//[FEATURE_MEDIA_GATEWAY_START]//
	private static native int natGetStreamFollowMeInfo(Locator locator,StreamFollowMeInfo info);
//[FEATURE_MEDIA_GATEWAY_END]//

	private static native int natSetStreamOffsetReachedCallback(
			StreamOffsetHandler streamOffsetHandler);
}
