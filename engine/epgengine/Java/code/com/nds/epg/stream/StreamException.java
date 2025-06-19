/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.stream
 *  File Name           :  StreamException.java
 *  Author              :  Latish Gianchandani
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.stream;

import com.nds.buildconfig.BuildConfig;

/**
 * StreamException is thrown whenever we get an exception from the PSC.
 */
public class StreamException extends Exception {

	/**
	 * Indicates the stream type is invalid
	 */
	public static final int INVALID_STREAM_TYPE = 0;

	/**
	 * Indicates the PVR services is failed
	 */
	public static final int PVR_SERVICES_FAILED = 1;

	/**
	 * Indicates that stream selection has failed
	 */
	public static final int STREAM_SELECT_FAILED = 2;

	/**
	 * Indicates the data is invalid
	 */
	public static final int INVALID_DATA = 3;

	/**
	 * Indicates retrieve data has failed
	 */
	public static final int GET_FAILED = 4;

	/**
	 * Indicates set the data has failed
	 */
	public static final int SET_FAILED = 5;

	/**
	 * Indicates list is empty
	 */
	public static final int LIST_EMPTY = 6;

	/**
	 * Indicates that the event is not booked
	 */
	public static final int EVENT_NOT_BOOKED = 7;

	/**
	 * Indicates that the event is not recorded
	 */
	public static final int EVENT_NOT_RECORDED = 8;

	/**
	 * Indicates that the event is already playing
	 */
	public static final int EVENT_ALREADY_PLAYING = 9;

	/**
	 * Indicates that creation of subtitle track list has failed
	 */
	public static final int SUBTITLE_TRACKLIST_CREATION_FAILED = 10;

	/**
	 * Indicates that creation of audio track list has failed
	 */
	public static final int AUDIO_TRACKLIST_CREATION_FAILED = 11;

	/**
	 * Indicates that setting the audio track has failed
	 */
	public static final int AUDIO_TRACK_SET_FAILED = 12;

	/**
	 * Indicates that setting of the subtitle track has failed
	 */
	public static final int SUBTITLE_TRACK_SET_FAILED = 13;

	/**
	 * Indicates that enabling the PVR has failed
	 */
	public static final int PVR_ENABLE_FAILED = 14;

	/**
	 * Indicates that checking the status of PVR has failed
	 */
	public static final int PVR_STATUS_CHECK_FAILED = 15;

	/**
	 * Indicates that the TUNER is not available for tuning request
	 */
	public static final int TUNER_NOT_AVAILABLE = 16;

	

	/**
	 * Indicates that monitor could not be creating for monitoring a downloading event.
	 */
	public static final int STREAM_MONITOR_CREATE_FAILED = 17;

	/**
	 * Indicates that the system wasunable to find the prog ID so failed to create
	 * monitor. 
	 */
	public static final int STREAM_MONITOR_NO_SUCH_EVENT = 18;

	/**
	 * Indicates that there are already maximum monitors created,so unable to create new monitor.
	 * 
	 */
	public static final int STREAM_MONITOR_LIST_FULL = 19;

	/**
	 * Indicates that the enough content is available to play and there is no need 
         * to create monitor
	 */
	public static final int STREAM_MONITOR_ENOUGH_CONTENT_TO_PLAY = 20;

	/**
	 * Indicates that system failed to destroy the monitor.
	 */
	public static final int STREAM_MONITOR_DESTROY_FAILED = 21;

	/**
	 * Indicates that monitor creation is failed as it is not a PDL event.
	 */
	public static final int STREAM_MONITOR_NOT_DOWNLOAD_EVENT = 22;

	/**
	* Indicates that Private Delivery Descriptor for the selected region is not found. 
	*/
	public static final int NO_DELIVERY_DESC_FOR_REGION = 23;

    	/**
	* Indicates that tuning is not supported for this Service type. 
	*/
	public static final int SERVICE_TYPE_NOT_SUPPORTED = 24;   

	/**
	 * This exception will be thrown when the playback event if in start guard time 
	 * and part of review buffer. since the xtv failed to playback due to some 
	 * limitation in xtv component, engine does the validation.
	 */
	public static final int EVENT_NOT_STARTED = 25;
	
	/**
	*This exception is thrown if card is not inserted for scrambled service when
	*RB playback is performed  
	*Note: This exception is thrown exclusively for card less feature
	*/
	public static final int CARD_NOT_INSERTED = 26;

	/**
	*This exception is thrown if card is not paired with box for scrambled service when
	*RB playback is performed  
	*Note: This exception is thrown exclusively for card less feature
	*/
	public static final int CARD_NOT_PAIRED = 27;

	/**
	*This exception is thrown if card doesn't support XTV operations with box for 
	*scrambled service when RB playback is performed  
	* Note: This exception is thrown exclusively for card less feature
	*/
	public static final int CARD_XTV_NOT_SUPPORTED = 28;

	/**
	 * Indicates that Transport stream not found in network.
	 */
	public static final int TS_NOT_FOUND_IN_NETWORK = 29;

	/**
	 * Indicates that tried enable/disable PVR when PVR is already in
	 * enabled/disabled state.
	 */
	public static final int PVR_IN_SAME_STATE = 30;

	/**
	*This exception is thrown if theplayback fails.
	*/
	public static final int PLAYBACK_FAILED = 31;

	/**
	 * Indicates that required data are not yet available in the STB.
	 */
	public static final int DATA_NOT_AVAILABLE = 32;
	
	/**
	 * This exception is thorwn if context swap is in progress
	 */
	public static final int CONTEXT_SWAP_IN_PROGRESS = 33;
	
	/**
	 * This exception is thrown if the External HDD bit is not enabled
	 * when we request for playback from External HDD
	 */
	public static final int EHDD_NOT_ENABLED = 34;

	/**
	 * This exception is thrown when the user tries to playback an XTV event
	 * whose stream contents are not present in the currently connected disk.
	 */
	public static final int CONTENT_NOT_AVAILABLE_IN_DISK = 35;

	private int msgID;

	/**
	 * Constructs a new exception with <code>null</code> as its detail
	 * message. The cause is not initialized, and may subsequently be
	 * initialized by a call to {@link #initCause}.
	 * 
	 * @param msgID
	 *            message ID for the exception
	 */
	public StreamException(final int msgID) {
		super(getMessage(msgID));
		this.msgID = msgID;
	}

	/**
	 * Constructs a new exception with <code>msgID</code> and <code>msg</code>
	 * as the detailed message string
	 * 
	 * @param msgID
	 *            message ID for the exception
	 * @param msg
	 *            Detailed description of the exception
	 */
	public StreamException(final int msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Gets the message ID of the exception
	 * 
	 * @return message ID of the exception occurred
	 */
	public int getMessageId() {
		return msgID;
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @return the <code>String</code> corresponding the message id is
	 *         returned
	 * @see java.lang.Throwable#getMessage()
	 */
	public String getMessage() {
		return (getMessage(msgID));
	}

	/**
	 * Gets the detailed description of the exception corresponding to the
	 * exception id
	 * 
	 * @param exceptionID
	 *            is the exception identifier
	 * 
	 * @return <code>String</code> message for the exception
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case INVALID_STREAM_TYPE:
				message = "Invalid Stream Type";
				break;
			case PVR_SERVICES_FAILED:
				message = "PVR Services Failed";
				break;
			case STREAM_SELECT_FAILED:
				message = "Stream Select Failed";
				break;
			case INVALID_DATA:
				message = "Invalid Data";
				break;
			case GET_FAILED:
				message = "Unable to get";
				break;
			case SET_FAILED:
				message = "Unable to set";
				break;
			case LIST_EMPTY:
				message = "List Empty";
				break;
			case EVENT_NOT_BOOKED:
				message = "Event Not Booked";
				break;
			case EVENT_NOT_RECORDED:
				message = "Event not recorded";
				break;
			case EVENT_ALREADY_PLAYING:
				message = "Event Already Playing";
				break;
			case SUBTITLE_TRACKLIST_CREATION_FAILED:
				message = "Subtitle tracklist creation failed";
				break;
			case AUDIO_TRACKLIST_CREATION_FAILED:
				message = "Audio tracklist creation failed";
				break;
			case AUDIO_TRACK_SET_FAILED:
				message = "Audio tracklist set failed";
				break;
			case SUBTITLE_TRACK_SET_FAILED:
				message ="Subtitle track set failed";
				break;
			case PVR_ENABLE_FAILED:
				message = "PVR enable failed";
				break;
			case PVR_STATUS_CHECK_FAILED:
				message = "PVR status check failed";
				break;
			case TUNER_NOT_AVAILABLE:
				message = "Tuner is not available";
				break;
			case STREAM_MONITOR_CREATE_FAILED:
				message = "Monitor Creation Falied";
				break;
			case STREAM_MONITOR_NO_SUCH_EVENT:
				message = "No Such Event so Monitor Creation Falied";
				break;
			case STREAM_MONITOR_LIST_FULL:
				message = "Max Number of Monitors are already created so Monitor Creation Falied";
				break;
			case STREAM_MONITOR_ENOUGH_CONTENT_TO_PLAY:
				message = "Enough content to Play so Monitor Creation Falied";
				break;
			case STREAM_MONITOR_DESTROY_FAILED:
				message = "Falied to Destory Monitor";
				break;
			case STREAM_MONITOR_NOT_DOWNLOAD_EVENT:
				message = "Not a Content Download Event";
				break;
			case NO_DELIVERY_DESC_FOR_REGION:
				message = "Failed to find Private Delivery Descriptor for selected Region";
				break;
			case SERVICE_TYPE_NOT_SUPPORTED: 
				message = "service type is not supported for tuning";
				break;
			case EVENT_NOT_STARTED:
				message = "Event still in start guard time";
				break;
			case CARD_NOT_INSERTED:
				message = "Smart card is not inserted";
				break;
			case CARD_NOT_PAIRED:
				message = "Smart card is not paired with box";
				break;
			case CARD_XTV_NOT_SUPPORTED:
				message = "Smart card doesn't support XTV operations";
				break;
			case TS_NOT_FOUND_IN_NETWORK:
				message = "Failed to find Transport Stream in network";
				break;
			case DATA_NOT_AVAILABLE:
				message = "Required data is not available";
				break;

			case CONTEXT_SWAP_IN_PROGRESS:
				message = "Context Swap in progress";
				break;

			case EHDD_NOT_ENABLED:
				message = "External HDD bit not enabled";
				break;

			case CONTENT_NOT_AVAILABLE_IN_DISK:
				message = "Content for playback not available in disk";
				break;

			default:
				message = "Unknown reason";
				break;
			}
		}
		
		return message;
	}

}
