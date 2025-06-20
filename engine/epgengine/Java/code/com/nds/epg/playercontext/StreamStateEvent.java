/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  PiP                                                  *
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  StreamStateEvent.java                                *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with stream state                  *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * PlayerStateEvent provides the application with a listener for receiving
 * notifications related to the changes in the decoding stream for the context.
 * 
 */
public interface StreamStateEvent extends PlayerContextEvent {

    /**
     * Stream Type LIVE - Determines that the stream being viewed is live
     */
    public static final int STREAM_TYPE_LIVE = 0x001;
    /**
     * Stream Type PLAYBACK - Determines that the stream is being played back.
     */
    public static final int STREAM_TYPE_PLAYBACK = 0x004;
    /**
     * Stream Type RB_PLAYBACK - Determines that the stream is being played back
     * from the Review Buffer
     */
    public static final int STREAM_TYPE_REVIEW_BUFFER_PLAYBACK = 0x008;
    /**
     * Stream Type RB_PLAYBACK - Determines that the stream is being played back
     * from the Network
     */
    public static final int STREAM_TYPE_NETWORK_PLAYBACK = 0x010;

    /**
     * Stream State - Current decoding of the stream has started
     */
    public static final int STREAM_STATE_STARTED = 0;
    /**
     * Stream State - Current decoding of the stream has stopped
     */
    public static final int STREAM_STATE_STOPPED = 1;
    /**
     * Stream State - Current decoding of the stream has failed to start
     */
    public static final int STREAM_STATE_START_FAILED = 2;
    /**
     * Stream State - Current decoding of the stream is in process of starting
     */
    public static final int STREAM_STATE_STARTING = 3;
    /**
     * Stream State - The current decoding of the stream is configured to start,
     * but has not yet started.
     * <p>
     * NOTE: This state is currently not supported and is for future use.
     * </p>
     * 
     */
    public static final int STREAM_STATE_CREATED = 4;
    /**
     * Stream State - Current decoding of the stream is in process of stopping
     */
    public static final int STREAM_STATE_STOPPING = 5;
    /**
     * Stream State - Current decoding of the stream has failed to stop
     */
    public static final int STREAM_STATE_STOP_FAILED = 6;

    /**
     * Stream State - Current decoding of the stream has been paused
     */
    public static final int STREAM_STATE_PAUSED = 7;
    /**
     * Stream State - There is no active stream
     */
    public static final int STREAM_STATE_NONE = 15;

    /**
     * Returns the new state of the player that is changed.
     * 
     * @return StreamState
     * @see StreamStateEvent#STREAM_STATE_STARTED etc StreamStateEvent for the
     *      values
     */
    public int getState();

    /**
     * Gets the type of the stream for which the state change notification has
     * arrived
     * 
     * @return stream type - one of the values in
     *         {@link com.nds.epg.playercontext.StreamStateEvent#LIVE}
     *         {@link com.nds.epg.playercontext.StreamStateEvent#PLAYBACK}
     *         {@link com.nds.epg.playercontext.StreamStateEvent#REVIEW_BUFFER_PLAYBACK}
     *         {@link com.nds.epg.playercontext.StreamStateEvent#NETWORK_PLAYBACK}
     */
    public int getStreamType();
}
