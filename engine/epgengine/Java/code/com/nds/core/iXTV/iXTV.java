/* ***************************************************************************
*  Copyright (c) 2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VMEngine
*  Task/Module Name    : com.nds.core.ixtv.iXTV
*  File Name           :  iXTV.java
*  Author              :  Alan Mardell
*  Originated          :  Alan Mardell
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   mardella  $$Date:   Mar 18 2005 15:52:38  $
*
******************************************************************************/

package com.nds.core.iXTV;
//[FEATURE_IXTV_START]//
import com.nds.core.iXTV.xtvsi.IXTVEventLocator;
import com.nds.core.util.Locator;
import com.nds.core.si.event.IEvent;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.iXTV.xtvsi.internal.IXTVEventLocatorImpl;
import com.nds.core.iXTV.xtvsi.internal.IXTVEventImpl;
import com.nds.core.stream.internal.TrackListImpl;
import com.nds.core.stream.TrackList;
import com.nds.core.stream.StreamException;

/**
 * The <code>iXTV</code> is used to control all the XTV functionalities related
 * to an interactive application
 */
public final class iXTV {
	/*
	 * IMPORTANT: DO NOT CHANGE THE ORDER OF THESE STATIC CLASS FIELDS AS THE
	 * NATIVE CODE RELIES ON THIS TO ACCESS THE FIELDS NAMED RETURN*. STATIC
	 * CLASS OBJECT FIELDS WILL ALWAYS APPEAR BEFORE ANY OTHER STATIC CLASS
	 * FIELD TYPES IN THE ACCESS STRUCTURE USED BY NATIVE CODE REGARDLESS OF THE
	 * ORDERING OF FIELDS HERE. HOWEVER THE ORDERING HERE REFLECTS THE ACTUAL
	 * LAYOUT IN THE NATIVE STRUCTURE.
	 */

	private static iXTVEventListener eventListener = null;
	private static EventHandler handler = null;

	private static IXTVStreamStateListener streamstateListener = null;
	private static StreamStateHandler streamstatehandler = null;

	private static IXTVEventStatusListener eventStatusListener = null;
	private static EventStatusHandler eventStatusHandler = null;
	
	/* These static class fields are set by native */
	private static int nativeInt;

	/* Internal iXTV command identifiers */
	private static final int IXTV_COMMAND_SET_SPEED = 0;
	private static final int IXTV_COMMAND_SET_POSITION = 1;
	private static final int IXTV_COMMAND_PLAYBACK_STOP = 2;

	/*
	 * Internal event identifiers. These values must match the beginning of file
	 * and end of file event identifiers defined by the Application Manager.
	 */
	private static final int IXTV_EVENT_GET_SPEED = 0x00010002;
	private static final int IXTV_EVENT_GET_POSITION = 0x00010004;
	private static final int IXTV_EVENT_BOF = 0x00010005;
	private static final int IXTV_EVENT_EOF = 0x00010006;
	private static final int IXTV_EVENT_STREAM_STARTED = 0x00010008;
	private static final int IXTV_EVENT_STREAM_STOPPED = 0x00010009;
	private static final int IXTV_EVENT_STREAM_START_FAILED = 0x0001000A;

	/**
	 * Return code of native functions. native function returned with successful
	 * operation.
	 */
	private static final int JNI_OK = 0;

	/**
	 * Return code of native functions. native function returned with an error.
	 */
	private static final int JNI_ERROR = -1;

	/*
	 * It is used to validate the retunr status
	 */
	private static final int IXTV_INVALID_RETURN = -1;
	private static final int IXTV_INVALID_POSITION = 0x7FFFFFFF;

	/* Native PVR command interface */
	private static native void setCallback(EventHandler e);

	private static native void setStreamStateCallback(StreamStateHandler e);

	private static native int doCmd(int id, int param);

	private static native int[] natGetSupportedSpeeds();

	private static native int natGetPlayBackPosition();

	private static native int natGetPlayBackSpeed();

	private static native int natGetPlayBackDuration();

	private static native int natSetPosition(int position, int offset);

	private static native void natiXTVListenerFinalizer(EventHandler e);

	private native static int natPlayback(IXTVEventLocator xtvEventLocator,
			int playbackPosition);

	private static native int natGetCurrentDecoderLocator(Locator eventlocator);

	private static native void setEventStatusCallback(
			EventStatusHandler eventStatusHandler);
			
	/**
	 * Position origin pointing to the beginning of the stream.
	 */
	public static final int STREAM_OFFET_START = 0;

	/**
	 * Position origin pointing to the end of the stream
	 */
	public static final int STREAM_OFFET_END = 1;

	/**
	 * Position origin pointing to the current play position of the stream.
	 */
	public static final int STREAM_OFFET_CURRENT = 2;

	/**
	 * @deprecated Rewind3 playback speed For supported speeds can be refereed
	 *             to {@link #getSupportedSpeeds()}
	 */
	public static final int SPEED_REW_X30 = -30000;

	/**
	 * @deprecated Rewind2 playback speed
	 */
	public static final int SPEED_REW_X12 = -12000;

	/**
	 * @deprecated Rewind1 playback speed
	 */
	public static final int SPEED_REW_X2 = -2000;

	/**
	 * @deprecated Back playback speed
	 */
	public static final int SPEED_BACK = -1000;

	/**
	 * @deprecated Slow rewind3 playback speed
	 */
	public static final int SPEED_SLOW_REW_POINT5 = -500;

	/**
	 * @deprecated Slow rewind2 playback speed
	 */
	public static final int SPEED_SLOW_REW_POINT25 = -250;

	/**
	 * @deprecated Slow rewind1 playback speed
	 */
	public static final int SPEED_SLOW_REW_POINT1 = -100;

	/**
	 * @deprecated Pause playback speed
	 */
	public static final int SPEED_PAUSE = 0;

	/**
	 * @deprecated Slow fast forward1 playback speed
	 */
	public static final int SPEED_SLOW_FWD_POINT1 = 100;

	/**
	 * @deprecated Slow fast forward2 playback speed
	 */
	public static final int SPEED_SLOW_FWD_POINT25 = 250;

	/**
	 * @deprecated Slow fast forward3 playback speed
	 */
	public static final int SPEED_SLOW_FWD_POINT5 = 500;

	/**
	 * @deprecated Play playback speed
	 */
	public static final int SPEED_PLAY = 1000;

	/**
	 * @deprecated Fast forward1 playback speed
	 */
	public static final int SPEED_FF_X2 = 2000;

	/**
	 * @deprecated Fast forward2 playback speed
	 */
	public static final int SPEED_FF_X12 = 12000;

	/**
	 * @deprecated Fast forward3 playback speed
	 */
	public static final int SPEED_FF_X30 = 30000;

	/**
	 * Mask for getting event booking notification.
	 */
	public static final int XTV_NOTIFY_BOOKED_MASK = 0x0001;

	/**
	 * Mask for getting event cancellation notification.
	 */
	public static final int XTV_NOTIFY_CANCELED_MASK = 0x0002;

	/**
	 * Mask for getting event Update(property) notification.
	 */
	public static final int XTV_NOTIFY_UPDATED_MASK = 0x0004;

	/**
	 * Mask for getting all event notification.
	 */
	public static final int XTV_NOTIFY_ALL_MASK = 0xffff;

	/***************************************************/
	/**** Start of playback event handler mechanism ****/
	/***************************************************/
	static class EventHandler {
		/*
		 * This method must be the first method in this class to enable the
		 * event handling mechanism to work.
		 */
		void playbackEvent(int whichEvent, int parameter) {
			if (eventListener != null) {
				switch (whichEvent) {
				/* Start of file event */
				case IXTV_EVENT_BOF:
					eventListener.beginOfFile();
					break;

				/* End of file event */
				case IXTV_EVENT_EOF:
					eventListener.endOfFile();
					break;

				/* Change in speed of the playback */
				case IXTV_EVENT_GET_SPEED:
					eventListener.speedUpdate(parameter);
					break;

				/* Change in position of the playback */
				case IXTV_EVENT_GET_POSITION:
					eventListener.positionUpdate(parameter);
					break;

				default:
					break;
				}
			}
		}

		/*
		 * Empty constructor just to keep the magic event handling mechanism
		 * working - otherwise we cannot invoke the method above from native
		 */
		EventHandler() {
			/* Default Constructor */
		}

		protected void finalize() {
			natiXTVListenerFinalizer(this);
		}
	}

	/**
	 * Install a listener to handle playback events. This will handle start of
	 * file, end of file, speed and position change events during video clip
	 * playback.
	 * 
	 * @param listener
	 *            Listener to install
	 * 
	 * @return <CODE>true</CODE> if this listener replaces a previously
	 *         installed listener or <CODE>false</CODE> otherwise
	 */
	public static boolean installEventHandler(iXTVEventListener listener) {
		boolean rc = false;

		if (listener == null) {
			/* Remove the Handler from Native */
			setCallback(null);
			handler = null;
		} else {
			/* Register the Handler in Native */
			if (handler == null) {
				handler = new EventHandler();
				setCallback(handler);
			}
		}

		if (eventListener != null) {
			rc = true;
		}
		eventListener = listener;

		return rc;
	}

	/*************************************************/
	/**** End of playback event handler mechanism ****/
	/*************************************************/

	/**
	 * The <code>StreamStateHandler</code> handles all registrations and
	 * deregistrations with the Native for callbacks related change in the
	 * stream state.
	 */
	static class StreamStateHandler {
		/*
		 * This method must be the first method in this class to enable the
		 * event handling mechanism to work.
		 */
		public void streamStateEvent(int whichEvent, int newState) {
			if (streamstateListener != null) {
				switch (whichEvent) {
				case IXTV_EVENT_STREAM_STARTED:
				case IXTV_EVENT_STREAM_STOPPED:
				case IXTV_EVENT_STREAM_START_FAILED:
					streamstateListener.streamStateChanged(newState);
					break;

				default:
					break;
				}
			}
		}

		StreamStateHandler() {
			/* Default Constructor */
		}

	}

	/**
	 * Install the IXTVStreamStateListener listener which handles stream state
	 * change events like started, stopped or failed.
	 * 
	 * @param listener
	 *            Listener to install
	 * 
	 * @return <CODE>true</CODE> if this listener replaces a previously
	 *         installed listener or <CODE>false</CODE> otherwise
	 */
	public static boolean installStreamStateHandler(
			IXTVStreamStateListener listener) {
		boolean rc = false;

		if (listener == null) {
			/* Remove the Handler from Native */
			setStreamStateCallback(null);
			streamstatehandler = null;
		} else {
			/* Register the Handler in Native */
			if (streamstatehandler == null) {
				streamstatehandler = new StreamStateHandler();
				setStreamStateCallback(streamstatehandler);
			}
		}

		if (streamstateListener != null) {
			rc = true;
		}
		streamstateListener = listener;

		return rc;
	}

	/**
	 * The <code>EventStatusHandler</code> handles all registrations and de
	 * registrations with the Native for callbacks related to the change in the
	 * Event status.
	 */
	static class EventStatusHandler {
		private int xtvNotificatioGroupMask = 0;

		/*
		 * This method must be the first method in this class to enable the
		 * event handling mechanism to work.
		 */
		public void xtvEventStatusEvent(int xtvProgramId, int eventType,
				int property) {
			final int mask = getEventStatusNotifyMask(eventType);
			if ((xtvNotificatioGroupMask & mask) == mask) {
				final IXTVEventStatusEvent notifyEvent = new IXTVEventStatusEventImpl(
						xtvProgramId, eventType, property);
				eventStatusListener.notifyXTVEventStatus(notifyEvent);
			}
		}

		/**
		 * Parameterized constructor to have the EPG given mask value stored in
		 * the object.
		 */
		EventStatusHandler(int mask) {
			xtvNotificatioGroupMask = mask;
		}

		private int getEventStatusNotifyMask(final int eventType) {
			int mask = XTV_NOTIFY_ALL_MASK;
			switch (eventType) {
			case IXTVEventNotificationType.BOOKED:
				mask = XTV_NOTIFY_BOOKED_MASK;
				break;
			case IXTVEventNotificationType.CANCELED:
				mask = XTV_NOTIFY_CANCELED_MASK;
				break;
			case IXTVEventNotificationType.UPDATED:
				mask = XTV_NOTIFY_UPDATED_MASK;
				break;
			default:
				break;
			}
			return mask;
		}
	}

	/**
	 * Install the IXTVEventStatusListener listener which handles xtv event
	 * status events like booked, canceled and updated.
	 * 
	 * @param xtvNotificatioGroupMask
	 *            Mask specifies the events on which the application is
	 *            interested in. This mask value would be the combination of any
	 *            of {@link iXTV#XTV_NOTIFY_BOOKED_MASK},
	 *            {@link iXTV#XTV_NOTIFY_CANCELED_MASK},
	 *            {@link iXTV#XTV_NOTIFY_UPDATED_MASK},
	 *            {@link#XTV_NOTIFY_ALL_MASK}.
	 * 
	 * @param listener
	 *            Listener to install
	 * 
	 * @return <CODE>true</CODE> if this listener replaces a previously
	 *         installed listener or <CODE>false</CODE> otherwise
	 */
	public static boolean requestEventStatus(final int xtvNotificatioGroupMask,
			final IXTVEventStatusListener listener) {
		boolean ret = false;

		if (listener == null) {
			setEventStatusCallback(null);
			eventStatusHandler = null;
		} else {
			if (eventStatusHandler == null) {
				eventStatusHandler = new EventStatusHandler(
						xtvNotificatioGroupMask);
				setEventStatusCallback(eventStatusHandler);
			}
		}
		if (eventStatusListener != null) {
			ret = true;
		}
		eventStatusListener = listener;

		return ret;
	}

	private static void CheckIXTVError(int code)
			throws iXTVActionFailedException {
		if (code != 0) {
			throw new iXTVActionFailedException();
		}
	}

	/**
	 * Stop the currently selected video clip and exit the application based on
	 * the given parameter.
	 * 
	 * @param exitApplication
	 *            true - Exit the application along with stop
	 *            playback.(Recommended) <br>
	 *            false - stops the playback and application will not be killed.
	 * 
	 * @throws iXTVActionFailedException
	 *             If an error occurred while stopping the playback.
	 */
	public static void stop(boolean exitApplication)
			throws iXTVActionFailedException {

		if (exitApplication == true) {
			CheckIXTVError(doCmd(IXTV_COMMAND_PLAYBACK_STOP, 1));
		} else {
			CheckIXTVError(doCmd(IXTV_COMMAND_PLAYBACK_STOP, 0));
		}
	}

	/**
	 * Set the playback speed of the currently selected video clip. Trick modes
	 * has the dependency on platform <br>
	 * The set speed is asynchronous, so on success will be notified via
	 * {@link com.nds.core.iXTV.iXTVEventListener}
	 * 
	 * @param speed
	 *            Playback speed. This must be a value between -30000 and 30000.
	 *            A value of 0 is pause and a value of 1000 is normal forward
	 *            playback speed. For supported speeds can be refereed to
	 *            {@link #getSupportedSpeeds()}
	 * 
	 * @throws iXTVActionFailedException
	 *             If an error occurred in changing the speed.
	 * 
	 * @see #getSupportedSpeeds()
	 * @see #getSpeed()
	 * 
	 */
	public static void setSpeed(int speed) throws iXTVActionFailedException {

		CheckIXTVError(doCmd(IXTV_COMMAND_SET_SPEED, speed));
	}

	/**
	 * Set the playback position of the currently selected video clip.<br>
	 * The set position is asynchronous, so on success will be notified via
	 * {@link com.nds.core.iXTV.iXTVEventListener}
	 * 
	 * @param position
	 *            playback position in milliseconds from the beginning of the
	 *            file.
	 * 
	 * @throws iXTVActionFailedException
	 *             If an error occurred in changing the position.
	 * 
	 * @see #setPosition(int position, int offset)
	 * 
	 */
	public static void setPosition(int position)
			throws iXTVActionFailedException {

		CheckIXTVError(doCmd(IXTV_COMMAND_SET_POSITION, position));
	}

	/**
	 * Method to set the playback position with the given value with respect to
	 * the given offset. The time should be in milliseconds. This API throws
	 * exception if the API failed to set position. If the given time is greater
	 * the remaining playback time, then the position will be set at the EOF. <br>
	 * The set position is asynchronous, so on success will be notified via
	 * {@link com.nds.core.iXTV.iXTVEventListener}
	 * 
	 * @param position
	 *            -playback position in milliseconds from the given offset file.
	 * @param offset
	 *            value can be <br> {@link #STREAM_OFFET_START}<br>
	 * <br> {@link #STREAM_OFFET_END}<br>
	 * <br> {@link #STREAM_OFFET_CURRENT}<br>
	 * @throws iXTVActionFailedException
	 *             If an error occurred in changing the position.
	 * 
	 * @see #setPosition(int position)
	 * 
	 */
	public static void setPosition(int position, int offset)
			throws iXTVActionFailedException {

		int ret = IXTV_INVALID_RETURN;

		if ((offset < STREAM_OFFET_START) && (offset > STREAM_OFFET_CURRENT)) {
			throw new IllegalArgumentException(
					"Invalid playback position parameters");
		}
		ret = natSetPosition(position, offset);
		if (ret == IXTV_INVALID_RETURN) {
			throw new iXTVActionFailedException();
		}
	}

	/**
	 * Method gets the current position with respect to the start of the file of
	 * the currently playing event.
	 * 
	 * @return the current play position of the file in milli seconds
	 * 
	 * @throws iXTVActionFailedException
	 *             If an error occurred in getting the value or if there is no
	 *             playback of file in progress.
	 * 
	 * @see #setPosition(int position)
	 * @see #setPosition(int position, int offset)
	 */
	public static int getPosition() throws iXTVActionFailedException {

		int ret = IXTV_INVALID_POSITION;

		ret = natGetPlayBackPosition();
		if (ret == IXTV_INVALID_POSITION) {
			throw new iXTVActionFailedException();
		}
		return ret;
	}

	/**
	 * Method gives the current speed on which the event is being played back.
	 * 
	 * @return int -returns the current play speed
	 * 
	 * @throws iXTVActionFailedException
	 *             If an error occurred in getting the value or if there is no
	 *             playback of file in progress.
	 * 
	 * @see #setSpeed(int)
	 */
	public static int getSpeed() throws iXTVActionFailedException {

		int ret = IXTV_INVALID_RETURN;

		ret = natGetPlayBackSpeed();
		if (ret == IXTV_INVALID_RETURN) {
			throw new iXTVActionFailedException();
		}
		return ret;
	}

	/**
	 * Method gives the total recorded event duration of the playback event.
	 * 
	 * @return int - returns the total recorded duration of the event on disk in
	 *         milli seconds.
	 * 
	 * @throws iXTVActionFailedException
	 *             If an error occurred in getting the value or if there is no
	 *             playback of file in progress.
	 */
	public static int getDuration() throws iXTVActionFailedException {

		int ret = IXTV_INVALID_RETURN;

		ret = natGetPlayBackDuration();
		if (ret == IXTV_INVALID_RETURN) {
			throw new iXTVActionFailedException();
		}
		return ret;
	}

	/**
	 * Method to get the supported trick mode speeds for currently playing
	 * recorded content on which it is queried. This gives array of supported
	 * speeds based on platform.
	 * 
	 * @return int[]- An array containing the list of the supported speeds based
	 *         on platform.
	 * 
	 * @see #setSpeed(int)
	 */
	public static int[] getSupportedSpeeds() {

		int[] supportedSpeed = null;

		supportedSpeed = natGetSupportedSpeeds();

		return supportedSpeed;
	}

	/**
	 * Method fetches an instance of TrackList in the current service.
	 * 
	 * @param trackListType
	 *            The type of TrackList to be fetched from the stream.
	 * @see TrackList#TRACKLIST_AUDIO
	 * @throws StreamException
	 *             If TrackList is not available.
	 */

	public static TrackList getTrackList(int trackListType)
			throws StreamException {
		return (TrackList) new TrackListImpl(trackListType);
	}

	/**
	 * Plays back an XTV Event from the given position.
	 * 
	 * @param xtvEventLocator
	 *            xtvEvent Locator to playback
	 * @param positionOffset
	 *            the position offset in milliseconds from the beginning which
	 *            the event should be played back from
	 * @throws iXTVActionFailedException
	 *             in case of playback failure or invalid params.
	 */
	public static void playback(IXTVEventLocator xtvEventLocator,
			int positionOffset) throws iXTVActionFailedException {

		int retValue = JNI_ERROR;

		if ((xtvEventLocator == null) || (positionOffset < 0)) {
			throw new iXTVActionFailedException();
		}

		retValue = natPlayback(xtvEventLocator, positionOffset);

		if (retValue != JNI_OK) {
			throw new iXTVActionFailedException();
		}
	}

	/**
	 * To access the event info/metadata of currently playing iXTV event
	 * 
	 * @return {@link com.nds.core.si.event.IEvent} object representing the
	 *         currently playing iXTV event
	 * 
	 * @throws iXTVActionFailedException
	 *             in case of failure to retrieve event information
	 */
	public static IEvent getCurrentEvent() throws iXTVActionFailedException {
		IEventLocator currentEventlocator = null;
		IEvent currentEvent = null;

		try {
			currentEventlocator = new IXTVEventLocatorImpl();
			if (JNI_ERROR == natGetCurrentDecoderLocator(currentEventlocator)) {
				throw new iXTVActionFailedException(
						"natGetCurrentDecoderLocator failed");
			}
			currentEvent = new IXTVEventImpl(currentEventlocator);
		} catch (Exception e) {
			throw new iXTVActionFailedException("Exception:" + e.toString());
		}

		return currentEvent;
	}

}
//[FEATURE_IXTV_END]//
