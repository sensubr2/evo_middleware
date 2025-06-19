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
 *  Task/Module Name    :  com.nds.core.epg.stream								*
 *  File Name           :  StreamEventImpl.java    								*
 *  Author              :  Santosh K	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.stream;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.ServiceEvent;
import com.nds.core.epg.si.event.DVBEventImpl;
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.Stream;
//[FEATURE_USER_PRIVATE_DATA_SUPPORT_START]//
import com.nds.epg.stream.StreamComponentType;
import com.nds.epg.stream.StreamContentInfo;
//[FEATURE_USER_PRIVATE_DATA_SUPPORT_END]//
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamPositionOrigin;
import com.nds.epg.stream.StreamType;
import com.nds.epg.stream.StreamVideoCompInfo;
import com.nds.epg.stream.SubtitleTrackFilter;
import com.nds.epg.stream.TrackList;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * Implementation of the Stream interface
 * 
 */
public class StreamImpl implements Stream {

	/**
	 * Type of Stream Event, whether LIVE or PLAYBACK or REVIEWBUFFER etc.
	 */
	private int type;

	/**
	 * Identifier that isdirectly mapped to the Xconnection in the native layer
	 */
	private int xConnection;

	public static final boolean featureEnabled = true;

	/**
	 * This field is used to specify that, smart card is not inserted for
	 * scrambled service
	 */
	public static final int CARD_NOT_INSERTED = -62;

	/**
	 * This field is used to specify that, smart card is not paired for
	 * scrambled service
	 */
	public static final int CARD_NOT_PAIRED = -63;

	/**
	 * This field is used to specify that, smart card doesn't support XTV
	 * operations for scrambled service
	 */
	public static final int CARD_XTV_NOT_SUPPORTED = -64;

	/**
	 * Constructs a StreamEvent object from the given filter
	 * 
	 * @param streamEventFilter
	 * @throws StreamException
	 */

	public StreamImpl() throws StreamException {

		if (JNI.ERROR == natGetStream(this)) {
			throw new StreamException(StreamException.GET_FAILED);
		}
	}

	/**
	 * Sets the current playback speed.
	 * 
	 * @param streamSpeed
	 *            the playback speed
	 * @see com.nds.epg.stream.StreamSpeed
	 * @throws InvalidParameterException
	 *             if the stream speed is invalid
	 * @throws StreamException
	 *             if the operation failed
	 */
	public void setSpeed(final int streamSpeed) throws InvalidParameterException,
			StreamException {
		int ret = JNI.ERROR;
		ret = natSetSpeed(this.xConnection, streamSpeed);
		throwStreamExceptionFromReturnStatus(ret);
	}

	private void throwStreamExceptionFromReturnStatus(final int ret)
			throws StreamException {
		switch (ret) {
		case JNI.ERROR:
			throw new StreamException(StreamException.SET_FAILED);

		case CARD_NOT_INSERTED:
			throw new StreamException(StreamException.CARD_NOT_INSERTED);

		case CARD_NOT_PAIRED:
			throw new StreamException(StreamException.CARD_NOT_PAIRED);

		case CARD_XTV_NOT_SUPPORTED:
			throw new StreamException(StreamException.CARD_XTV_NOT_SUPPORTED);

		case StreamManagerImpl.CONTEXT_SWAP_IN_PROGRESS:
			throw new StreamException(StreamException.CONTEXT_SWAP_IN_PROGRESS);

		default:
			break;
		}
	}

	/**
	 * Gets the current playback speed
	 * 
	 * @return the playback speed
	 * @throws StreamException
	 *             if the get operation failed
	 */
	public int getSpeed() throws StreamException {

		final Integer streamSpeed = new Integer(0);

		if (natGetSpeed(this.xConnection, streamSpeed) == JNI.ERROR) {
			throw new StreamException(StreamException.GET_FAILED);
		}
		return streamSpeed.intValue();
	}

	/**
	 * Stops the playback or live viewing of the event currently being shown.
	 * Note : the action taken is dependent on the type of the event, i.e
	 * playback/live/RB
	 * 
	 * @throws StreamException
	 */
	public void stop() throws StreamException {

		if (JNI.ERROR == natStopStreaming(this.xConnection)) {
			throw new StreamException(StreamException.SET_FAILED);
		}
	}

	public void setVideoStopMode(final int videoStopMode)
			throws IllegalArgumentException, StreamException {

		if (videoStopMode < StreamManager.VIDEO_STOP_MODE_FREEZE
				|| videoStopMode > StreamManager.VIDEO_STOP_MODE_DEFAULT) {
			throw new IllegalArgumentException("Invalid Video Mode");
		}

		final int ret = natSetVideoStopMode(this.xConnection, videoStopMode);

		if (ret == JNI.ERROR) {
			throw new StreamException(StreamException.SET_FAILED, "Set Failed");
		}
	}

	/**
	 * Sets the current playback position in the stream.
	 * 
	 * @param positionOrigin
	 *            the reference from which the positionOffset needs to be set
	 * @param positionOffset
	 *            duration in millisecs from the positionOrigin
	 * @throws InvalidParameterException
	 *             if offset or the duration is invalid
	 * @throws StreamException
	 *             if the operation failed
	 */
	public void setPosition(final int positionOrigin, final int positionOffset)
			throws InvalidParameterException, StreamException {

		// validate offset tp be set
		if ((positionOrigin < StreamPositionOrigin.BEGINING)
				|| (positionOrigin > StreamPositionOrigin.CURRENT)) {
			throw new InvalidParameterException(0, "Invalid Offset");
		}

		// attempt at setting the position and offset
		final int ret = natSetPosition(positionOrigin, positionOffset,
				xConnection);
		if (JNI.ERROR == ret) {
			throw new StreamException(StreamException.SET_FAILED,
					"Unable to set streaming position");
		} else if (StreamManagerImpl.CONTEXT_SWAP_IN_PROGRESS == ret) {
			throw new StreamException(StreamException.CONTEXT_SWAP_IN_PROGRESS);
		}
	}

	/**
	 * Returns the streaming position offset from the BEGIN origin
	 * 
	 * @deprecated continue to use this api for all functionalities except ott restart
	 * 			   deprecated as per design. new api {@link #int getPosition(int positionOrigin)}		
	 * @return the duration in millisecs from the beginning
	 * @throws StreamException
	 */
	public int getPosition() throws StreamException {

		final Integer streamPos = new Integer(0);
		if (natGetPosition(xConnection, streamPos) == JNI.ERROR) {
			throw new StreamException(StreamException.GET_FAILED,
					"Unable to get Stream Position");
		}
		return streamPos.intValue();
	}

	/**
	 * Returns the streaming position from the specified streaming point
	 * Right now to be used only for ott restart.
	 * @param positionOrigin the reference for the position
	 * @return the duration in millisecs from the beginning
	 * @throws StreamException
	 */
	public int getPosition(final int positionOrigin) throws StreamException {

		final Integer streamPos = Integer.valueOf("0");
		if (positionOrigin >= 0 && positionOrigin <= StreamPositionOrigin.CURRENT) {
			
			if (natGetPositionEX(xConnection, positionOrigin,streamPos) == JNI.ERROR) {
			throw new StreamException(StreamException.GET_FAILED,
					"Unable to get Stream Position");
			}
		}
		else{
			throw new StreamException(StreamException.INVALID_DATA,
					"Invalid data passed");
		}
			
		return streamPos.intValue();
	}
	/**
	 * Gets the type of the stream
	 * 
	 * @return one of the several com.nds.stream.StreamType
	 */
	public int getType() {
		return type;
	}

	/**
	 * Gets the parent service of the event
	 * 
	 * @return Service Object
	 * @throws StreamException
	 *             if the service information was unable to be retireved
	 */
	public Service getService() throws StreamException {

		// Get service is valid only for Stream type LIVE or LIVEPAUSE
		if (!((type == StreamType.LIVE) || (type == StreamType.RB_PLAYBACK))) {
			throw new StreamException(StreamException.INVALID_STREAM_TYPE,
					"Stream Type should be LIVE or LIVEPAUSE");
		}

		final DVBServiceLocatorImpl locator = new DVBServiceLocatorImpl();
		DVBServiceImpl dvbService = null;

		// Get the Service Locator for the given xconnection
		if (JNI.ERROR == natGetServiceLocator(this.xConnection, locator)) {
			throw new StreamException(StreamException.GET_FAILED);
		}

		// Use this service locator to get the DVB Service object
		try {
			dvbService = new DVBServiceImpl((ServiceLocator) locator);
		} catch (InvalidLocatorException e) {
			throw new StreamException(StreamException.INVALID_DATA,
					"Invalid Locator");
		} catch (ServiceNotFoundException e) {
			throw new StreamException(StreamException.INVALID_DATA,
					"Unable to find Service");
		}

		return dvbService;
	}

	/* Returns the last tune requested service or current decoding service */
	public Service getLastTuneRequestedService() throws StreamException {

		/* Get service is valid only for Stream type LIVE or LIVEPAUSE */
		if (!((type == StreamType.LIVE) || (type == StreamType.RB_PLAYBACK))) {
			throw new StreamException(StreamException.INVALID_STREAM_TYPE,
					"Stream Type should be LIVE or LIVEPAUSE");
		}

		final DVBServiceLocatorImpl servicelocator = new DVBServiceLocatorImpl();
		DVBServiceImpl dvbService = null;

		/*
		 * Get the Last tune requested or current decoding Service Locator for
		 * the given xconnection
		 */
		if (JNI.ERROR == natGetLastTuneRequestedServiceLocator(
				this.xConnection, servicelocator)) {
			throw new StreamException(StreamException.GET_FAILED);
		}

		/* Use this service locator to get the DVB Service object */
		try {
			dvbService = new DVBServiceImpl((ServiceLocator) servicelocator);
		} catch (InvalidLocatorException e) {
			throw new StreamException(StreamException.INVALID_DATA,
					"Invalid Locator");
		} catch (ServiceNotFoundException e) {
			throw new StreamException(StreamException.INVALID_DATA,
					"Unable to find Service");
		}

		return dvbService;
	}

	/**
	 * Gets the parent service Locator of the event
	 * 
	 * @return Service Locator Object
	 * @throws StreamException
	 *             This exception is thrown if service locator information
	 *             retrieval fails.
	 */
	public ServiceLocator getServiceLocator() throws StreamException {

		/* Get service is valid only for Stream type LIVE or LIVEPAUSE */
		if (!((type == StreamType.LIVE) || (type == StreamType.RB_PLAYBACK))) {
			throw new StreamException(StreamException.INVALID_STREAM_TYPE,
					"Stream Type should be LIVE or LIVEPAUSE");
		}
		final DVBServiceLocatorImpl locator = new DVBServiceLocatorImpl();
		/* Get the Service Locator for the given xconnection */
		if (JNI.ERROR == natGetServiceLocator(this.xConnection, locator)) {
			throw new StreamException(StreamException.GET_FAILED);
		}
		return locator;
	}

	/**
	 * Used to retrieve the accurate time when the event started as opposed to
	 * the scheduled start time.
	 * 
	 * @see ServiceEvent
	 * @return the accurate start time
	 * 
	 */
	public int getStartTime() {
		final Integer startTime = new Integer(0);

		if (type == StreamType.RB_PLAYBACK || type == StreamType.PLAYBACK) {

			natGetStartTime(this.xConnection, startTime);
		}
		return startTime.intValue();

	}

	/**
	 * Used to retrieve the accurate duration of the event as opposed to the
	 * scheduled duration.
	 * 
	 * @throws StreamException
	 * 
	 * @see ServiceEvent
	 * @return the accurate duration
	 */
	public int getDuration() throws StreamException {

		final Integer streamDuration = new Integer(0);
		if (type == StreamType.RB_PLAYBACK || type == StreamType.PLAYBACK) {

			if (natGetDuration(xConnection, streamDuration) == JNI.ERROR) {
				throw new StreamException(StreamException.GET_FAILED,
						"Duration Getting failed");
			}
		}
		return streamDuration.intValue();
	}

	/**
	 * The offset into the stream of the accurate event start offset. Used to
	 * determine the start of the event for a scheduled booking with a start
	 * record extension greater then zero
	 * 
	 * @return the offset
	 */
	public int getStartOffset() {
		final Integer offset = new Integer(0);

		if (type == StreamType.RB_PLAYBACK || type == StreamType.PLAYBACK) {
			natGetStartOffset(this.xConnection, offset);
		}

		return offset.intValue();
	}

	/**
	 * The offset into the stream of the accurate event end offset. Used to
	 * determine the end of the event for a scheduled booking with a end record
	 * extension greater then zero
	 * 
	 * @return the offset
	 * @throws StreamException
	 */
	public int getEndOffset() throws StreamException {

		final Integer offset = new Integer(0);
		if (type == StreamType.RB_PLAYBACK) {

			if (natGetEndOffset(xConnection, offset) == JNI.ERROR) {
				throw new StreamException(StreamException.GET_FAILED,
						"End Offset Getting failed");
			}
		}
		return offset.intValue();
	}

	/**
	 * Checks to see if the event is in the depth of the review buffer <I>Note:
	 * valid only on events of type LIVEPAUSE</I>
	 * 
	 * @return true if the event is within the depth of the review buffer
	 *         otherwise false
	 * @throws StreamException
	 */
	public boolean isInReviewBufferDepth() throws StreamException {

		final Boolean isInRBDepth = new Boolean(false);

		if (JNI.ERROR == natIsInRBDepth(this.xConnection, isInRBDepth)) {
			throw new StreamException(StreamException.PVR_SERVICES_FAILED);
		}
		return isInRBDepth.booleanValue();
	}

	/**
	 * Used to access information on, and use, the audio tracks available for
	 * the current, playing stream. The current stream may be live or it may be
	 * playing from disk.
	 * 
	 * @return AudioTracks - list of AudioTracks.
	 */
	public TrackList getAudioTrackList() throws StreamException {
		return new AudioTrackListImpl(xConnection);
	}

	/**
	 * Used to access information on, and use, the audio tracks available for
	 * the current, playing stream. The current stream may be live or it may be
	 * playing from disk.
	 * 
	 * @return SubtitleTrackList - list .
	 */
	public TrackList getSubtitleTrackList() throws StreamException {
		//[FEATURE_ALL_SUBTITLING_SERVICES_START]//
		if (featureEnabled) {
			final SubtitleTrackFilter filter = SubtitleTrackFilter.getSubtitleTrackFilter();
			filter.setListType(SubtitleTrackFilter.SUBTITLE_LIST_TYPE_UNIQUE);
			filter.setTrackTypeMask(SubtitleTrackFilter.SUBTITLE_TRACK_TYPE_MASK_ALL);
			filter.setListSubTypeMask(SubtitleTrackFilter.SUBTITLE_TYPE_MASK_ALL);
			return new SubtitleTrackListImpl(xConnection, filter);
		} else
		//[FEATURE_ALL_SUBTITLING_SERVICES_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ALL_SUBTITLING_SERVICES);
		}
	}

	/**
	 * Used to access information on, and use, the audio tracks available for
	 * the current, playing stream. The current stream may be live or it may be
	 * playing from disk.
	 * 
	 * @return SubtitleTrackList - list .
	 */
	public TrackList getSubtitleTrackList(final SubtitleTrackFilter filter)
			throws StreamException {
		//[FEATURE_ALL_SUBTITLING_SERVICES_START]//
		if (featureEnabled) {
			if (filter == null) {
				throw new NullPointerException();
			}
			return new SubtitleTrackListImpl(xConnection, filter);
		} else
		//[FEATURE_ALL_SUBTITLING_SERVICES_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ALL_SUBTITLING_SERVICES);
		}
	}

	/**
	 * Used to access information of the decoded video for the current, playing
	 * stream. The current stream may be live or it may be playing from disk.
	 * 
	 * @return StreamVideoCompInfo - Video parameter.
	 */
	public StreamVideoCompInfo getStreamVideoConfig() throws StreamException {
		return new StreamVideoCompInfoImpl();
	}

	//[FEATURE_USER_PRIVATE_DATA_SUPPORT_START]//
	/**
	 * <code>StreamContentInfo</code> provides interfaces to get information
	 * related to current playing metadata info such as title,
	 * artist, album, label can be extracted using this interface.
	 * The component type info should be passed as input parameter, 
	 * to get the metadta information, Currently it supports only
	 * {@link com.nds.epg.stream#StreamComponentType#AUDIO_MASK and it is
	 * supported only for {@link com.nds.epg.stream.StreamType#LIVE}
	 * @see StreamManager#StreamContentInfo
	 */
	public StreamContentInfo[] getStreamContentInfo(final int streamComponentType)
			throws StreamException {

		/*
		 * To store the number of auxillary items present for particular
		 * component
		 */
		int[] compontentAuxillaryInfoSize = new int[StreamComponentType.MAX_COMPONENT_TYPE];

		/*
		 * To store the maximum number of components supporting the auxillary
		 * info
		 */
		int[] compontentType = new int[StreamComponentType.MAX_COMPONENT_TYPE];

		/* to hold the Auxillary stream content info */
		StreamContentInfo[] streamContentInfo = null;

		int ret = 0;

		/* Maximum value of currently available auxillary components */
		final int maxValue = StreamComponentType.VIDEO_MASK
				| StreamComponentType.AUDIO_MASK
				| StreamComponentType.DATA_MASK
				| StreamComponentType.SUBTITLE_MASK
				| StreamComponentType.TELETEXT_MASK
				| StreamComponentType.DSMCC_MASK
				| StreamComponentType.TRIGGER_MASK;

		/* Check for the proper auxillary component */
		if ((streamComponentType < StreamComponentType.VIDEO_MASK)
				|| (streamComponentType > maxValue)) {
			throw new IllegalArgumentException();
		}

		/*
		 * Get the available configured number of component supporting the
		 * auxillary info
		 */
		ret = natGetStreamComponentInfoSize(streamComponentType,
				compontentAuxillaryInfoSize, compontentType);

		/*
		 * Check for number of auxillary
		 * component types available is non-zero
		 */
		if (ret <= 0){ 
			throw new StreamException(StreamException.GET_FAILED);
		}

		/*
		 * Allocate the object StreamContentInfo, for the available configured
		 * components
		 */
		streamContentInfo = new StreamContentInfo[ret];

		/*
		 * allocate the object StreamContentInfoImpl for each component type
		 * supporting the auxillary info
		 */
		 while(ret > 0){
			streamContentInfo[ret-1] = new StreamContentInfoImpl(
					compontentAuxillaryInfoSize[ret - 1], compontentType[ret - 1]);
			ret--;
		}

		/* Return the obtained auxillary data */
		return streamContentInfo;
	}
	//[FEATURE_USER_PRIVATE_DATA_SUPPORT_END]//

	/**
	 * Used to get the status of the current running component like video, audio
	 * etc.. The current stream may be live or it may be playing from disk.
	 * 
	 * @return int - the component status.
	 * 
	 * @see com.nds.epg.Stream.StreamComponentType for information about the
	 *      component type constants
	 * @see com.nds.epg.Stream.StreamComponentConstant for information about the
	 *      component status constants
	 */
	public int getCurrentComponentStatus(final int componentType)
			throws StreamException {
		final Integer componentStatus = new Integer(0);
		if (natGetCurrentComponentStatus(componentType, componentStatus) == JNI.ERROR) {
			throw new StreamException(StreamException.GET_FAILED);
		}
		return componentStatus.intValue();
	}

	/**
	 * Catchup with the Live stream.
	 * 
	 * @throws StreamException
	 *             If an error occured
	 */
	public void catchLive() throws StreamException {

		int ret = JNI.ERROR;

		if (type != StreamType.RB_PLAYBACK) {
			throw new StreamException(StreamException.INVALID_STREAM_TYPE,
					"Invalid Stream Type");
		}

		final Integer conflictIdentifer = new Integer(0);

		ret = natCatchupLive(xConnection, conflictIdentifer);

		if (ret == JNI.ERROR) {
			if (conflictIdentifer.intValue() != ResourceConflictManager.INVALID_CONFLICT_IDENTIFER) {
				throw new StreamException(StreamException.TUNER_NOT_AVAILABLE);
			} else {
				throw new StreamException(StreamException.PVR_SERVICES_FAILED,
						"Unable to catchup to live");
			}
		} else if (ret == StreamManagerImpl.CONTEXT_SWAP_IN_PROGRESS) {
			throw new StreamException(StreamException.CONTEXT_SWAP_IN_PROGRESS);
		}

	}

	public EventLocator getCurrentEvent() throws StreamException {

		final EventLocator eventlocator = new XTVEventLocatorImpl();
		if (JNI.ERROR == natGetCurrentDecoderLocator(eventlocator)) {
			throw new StreamException(StreamException.SET_FAILED,
					"Unable to get locator");
		}
		return eventlocator;
	}

	public Event getCurrentDecoderEvent() throws StreamException {
		EventLocator currentEventlocator = null;
		Event currentEvent = null;

		try {
			if (type == StreamType.LIVE) {
				currentEventlocator = new DVBEventLocatorImpl();
				if (JNI.ERROR == natGetCurrentDecoderLocator(currentEventlocator)) {
					throw new StreamException(StreamException.GET_FAILED);
				}
				currentEvent = new DVBEventImpl(currentEventlocator);
			} else if (type == StreamType.PLAYBACK
					|| type == StreamType.RB_PLAYBACK) {
				currentEventlocator = new XTVEventLocatorImpl();
				if (JNI.ERROR == natGetCurrentDecoderLocator(currentEventlocator)) {
					throw new StreamException(StreamException.GET_FAILED);
				}
				currentEvent = XTVManager.getInstance().getXTVEvent(
						currentEventlocator);
			}
		} catch (Exception e) {
			throw new StreamException(StreamException.GET_FAILED);
		}

		return currentEvent;
	}

	/**
	 * Method to know the status Review Buffer i.e. to know if Events are
	 * present in Review buffer to be saved to hard disk or not.
	 * 
	 * @return true if there are events to be saved to hard disk or else false.
	 * @throws BookingException
	 *             This exception will be thrown if unable to retrieve the data.
	 */

	public boolean isRBEventsUnsaved() throws StreamException {
		boolean rbUnsavedEventStatus = false;
		int ret = JNI.ERROR;

		if (type == StreamType.RB_PLAYBACK || type == StreamType.LIVE) {
			ret = natIsRBEventsUnsaved();
			if (ret > 0) {
				rbUnsavedEventStatus = true;
			} else if (ret == JNI.ERROR) {
				throw new StreamException(StreamException.GET_FAILED);
			}
		} else {
			throw new StreamException(StreamException.INVALID_STREAM_TYPE);
		}
		return rbUnsavedEventStatus;
	}

	/**
	 * Returns true if MacroVision is enabled
	 * 
	 * @return true if MacroVision is enabled otherwise false
	 * @throws StreamException
	 *             if getting MacroVision enabled status fails
	 */
	public boolean isMacroVisionEnabled() throws StreamException {

		boolean mvenabled = false;

		final int ret = natIsMacroVisionEnabled();

		if (ret == JNI.ERROR) {
			throw new StreamException(StreamException.GET_FAILED);
		}

		if (ret == JNI.TRUE) {
			mvenabled = true;
		}
		return mvenabled;
	}

	public int getContentDeliveryType() throws StreamException {
		int ret = JNI.ERROR;

		ret = natGetContentDeliveryType(this.xConnection);
		if (JNI.ERROR == ret) {
			throwStreamExceptionFromReturnStatus(ret);
		}
		return ret;
	}

	public void initiateStreamFollowMe() throws StreamException {
		//[FEATURE_MEDIA_GATEWAY_START]//
		if (featureEnabled) {
			int ret = JNI.ERROR;
			if (!((type == StreamType.LIVE) || (type == StreamType.RB_PLAYBACK))) {
				throw new StreamException(StreamException.INVALID_STREAM_TYPE,
						"Stream Type should be LIVE or RB_PLAYBACK");
			}
			ret = natInitiateStreamFollowMe(this.xConnection);
			if (JNI.ERROR == ret) {
				throw new StreamException(StreamException.SET_FAILED);
			}
		} else
		//[FEATURE_MEDIA_GATEWAY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_MEDIA_GATEWAY);
		}
	}
	

	//[FEATURE_USB_CAM_START]//
	public boolean isCAMServiceTuned() throws StreamException {
		boolean isCAMServiceTuned = false;
		final int ret = natIsCAMServiceTuned();
		if (ret == JNI.ERROR) {
			throw new StreamException(StreamException.GET_FAILED);
		}
		if (ret == JNI.TRUE) {
			isCAMServiceTuned = true;
		}
		return isCAMServiceTuned;
	}
	//[FEATURE_USB_CAM_END]//
	
	/* ****** Native methods ******* */

	private static native int natGetStream(StreamImpl stream);

	private static native int natSetSpeed(int xConnection, int streamSpeed);

	private static native int natGetSpeed(int xConnection, Integer streamSpeed);

	private static native int natStopStreaming(int xConnection);

	private static native int natSetVideoStopMode(int xConnection,
			int videoStopMode);

	private static native int natSetPosition(int offset, int positionMilliSecs,
			int xConnection);

	private static native int natIsInRBDepth(int xConnection,
			Boolean isInRBDepth);

	private static native int natGetServiceLocator(int xConnection,
			DVBServiceLocatorImpl locator);

	private static native int natGetLastTuneRequestedServiceLocator(
			int xConnection, DVBServiceLocatorImpl locator);

	private static native int natCatchupLive(int xConnection,
			Integer conflictHandle);

	private static native int natGetPosition(int xConnection, Integer streamPos);

	private static native int natGetPositionEX(int xConnection, int positionOrigin, Integer streamPos);

	private static native int natGetStartOffset(int xConnection,
			Integer startOffset);

	private static native int natGetStartTime(int xConnection, Integer startTime);

	private static native int natGetEndOffset(int xConnection, Integer endOffset);

	private static native int natGetDuration(int xConnection,
			Integer streamDuration);

	private static native int natGetCurrentDecoderLocator(Locator eventlocator);

	private static native int natGetCurrentComponentStatus(int componentType,
			Integer componentStatus);

	private static native int natIsRBEventsUnsaved();

	private static native int natIsMacroVisionEnabled();

	private static native int natGetContentDeliveryType(int xconnection);

	//[FEATURE_MEDIA_GATEWAY_START]//
	private static native int natInitiateStreamFollowMe(int xconnection);
	//[FEATURE_MEDIA_GATEWAY_END]//

	//[FEATURE_USER_PRIVATE_DATA_SUPPORT_START]//
	private static native int natGetStreamComponentInfoSize(
			int streamComponentType, int[] compontentInfoSize,
			int[] compontentType);
	//[FEATURE_USER_PRIVATE_DATA_SUPPORT_END]//
	
	//[FEATURE_USB_CAM_START]//
	private static native int natIsCAMServiceTuned();
	//[FEATURE_USB_CAM_END]//

}
