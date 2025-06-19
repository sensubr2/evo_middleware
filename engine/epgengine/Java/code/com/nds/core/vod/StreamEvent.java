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
*  Project Name        :  VOD over IP
*  Task/Module Name    :  Stream
*  File Name           :  StreamEvent.java
*  Author              :  Debashish Chatterjee
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   sushovans  $$Date:   Nov 18 2005 11:50:46  $
*
******************************************************************************/

package com.nds.core.vod;

/**
 * <P> This class is used to define asynchronous stream events
 * A <CODE>StreamEvent</CODE> object is passed into all the callback methods
 * of the <CODE>StreamListener </CODE> to convey further details of the stream status.
 * The object can be used to mark the event as consumed. This is to provide a simple way
 * of conveying the fact that the event has been handled when the same object is passed
 * across multiple handlers.
 * </P>
 * For more information see {@link com.nds.core.vod.Stream}.
 */


public class StreamEvent
{

    /* TODO: check for the correct values for these error codes */

   /**
     * Code to indicate that there is no error.
     */
    public static final int STREAM_ERROR_NONE               = 0;


   /**
     * An error code to indicate that a request to start playback has
     * failed.
     */
    public static final int STREAM_ERROR_PLAY_BACK_FAILED   = 1;

   /**
     * An error code to indicate that a request to stop playback of stream
     * has failed.
     */
    public static final int STREAM_ERROR_STOP_FAILED    = 2;

    /**
     * An error code to indicate that a request to change the speed of the
     * stream has failed.
     */
    public static final int STREAM_ERROR_SPEED_CHANGE_FAILED    = 3;

    /**
     * An error code to indicate that a request to change the playback position
     * of the stream has failed.
     */
    public static final int STREAM_ERROR_POSITION_CHANGE_FAILED = 4;

   /**
     * An error code to indicate an invalid request.
     */
    public static final int STREAM_ERROR_BAD_REQUEST        = 5;

   /**
     * An error code to indicate not implemented.
     */
    public static final int STREAM_ERROR_NOT_IMPLEMENTED    = 6;

   /**
     * An error code to indicate dynamic memory allocation failure.
     */
    public static final int STREAM_ERROR_NO_MEMORY          = 7;


   /**
     * An error code to indicate that implementation limit has exceeded.
     */
    public static final int STREAM_ERROR_IMP_LIMIT          = 8;


   /**
     * An error code to indicate a transient Error..
     */
    public static final int STREAM_ERROR_TRANSIENT       = 9;


   /**
     * An error code to indicate no resources.
     */
    public static final int STREAM_ERROR_NO_RESOURCES   = 10;


   /**
     * An error code to indicate server error.
     */
    public static final int STREAM_ERROR_SERVER_ERROR   = 11;


   /**
     * An error code to indicate that server has failed.
     */
    public static final int STREAM_ERROR_SERVER_FAILURE  = 12;


   /**
     * An error code to indicate incorrect scale value.
     */
    public static final int STREAM_ERROR_BAD_SCALE      = 13;


   /**
     * An error code to indicate that stream start time does not exist.
     */
    public static final int STREAM_ERROR_BAD_START      = 14;


   /**
     * An error code to indicate that stream stop time does not exist.
     */
    public static final int STREAM_ERROR_BAD_STOP       = 15;


   /**
     * An error code to indicate inability to deliver MPEG stream.
     */
    public static final int STREAM_ERROR_MPEG_DELIVERY  = 16;

   /**
     * Code to indicate an unknown error.
     */
    public static final int STREAM_ERROR_UNKNOWN        = 17;


    ///////////////////////////////////////////
    //     private members of the class    ////
    ///////////////////////////////////////////

    private boolean consumed    = false;
    private Stream  stream      = null;
    private int     statusCode  = 0;
    private int     speedNumerator;
    private int     speedDenominator;
    private int     position;
    private int     mode;

    /**
     * Constructor
     *
     * @param   stream      The stream for which this event is being created
     * @param   code        The status code
     */
    protected StreamEvent(Stream stream, int code)
    {
        this.stream     = stream;
        this.statusCode = code;
        this.speedNumerator     = 0;
        this.speedDenominator   = 0;
        this.position           = 0;
        this.mode               = Stream.STREAM_MODE_UNKNOWN;

    }


    /**
     * Constructor
     *
     * @param   stream           The stream for which this event is being created
     * @param   code             The status code
     * @param   speedNumerator   The current speed numerator
     * @param   speedDenominator The current speed denominator.
     * @param   position         The current postion
     * @param   mode             The current mode
     */
    protected StreamEvent(Stream stream, int code, int speedNumerator, int speedDenominator, int position, int mode)
    {
        this.stream             = stream;
        this.statusCode         = code;
        this.speedNumerator     = speedNumerator;
        this.speedDenominator   = speedDenominator;
        this.position           = position;
        this.mode               = mode;
    }

    /**
     * Marks the StreamEvent as being consumed. This can be used for event handling
     * when the object is passed across multiple handlers.The handler which has consumed
     * the event can mark it as consumed and other handlers can then know that this event
     * is already consumed.
     *
     */
    public void consume()
    {
        this.consumed = true;
    }


    /**
     * Determines whether the stream event has been consumed perviously by a handler.
     * @return a boolean that to indicate if the event has been consumed.
     */
    public boolean isConsumed()
    {
        return consumed;
    }

    /**
     * Used to retrieve the status code assosiated with this Stream event.
     * @return int - status Code
     */
    public int getErrorCode()
    {
        return statusCode;
    }

    /**
     * Used to retrieve the speed at the time when this StreamEvent object was created
     * @return int[] - An array containing 2 elements which are.
     *               [0] Playback speed numerator.
     *               [1] Playback speed denominator.
     */
    public int[] getSpeed()
    {
        int[] combinedSpeed = new int[2];

        combinedSpeed[0] = speedNumerator;
        combinedSpeed[1] = speedDenominator;
        return combinedSpeed;
    }



    /**
     * Used to retrieve the playback position at the time when this StreamEvent object was created.
     * @return int - playback position
     */
    public int getPosition()
    {
        return position;
    }

    /**
     * Used to retrieve the mode at the time when this StreamEvent object was created.
     *
     * @return int - mode. Following values are supported-
     *
     *      STREAM_MODE_PAUSED
     *      STREAM_MODE_PLAYING
     *      STREAM_MODE_STOPPED
     *      STREAM_MODE_STOPPED_AT_BEGIN
     *      STREAM_MODE_STOPPED_AT_END
     *      STREAM_MODE_REACHED_LIVE
     */
    public int getMode()
    {
        return mode;
    }

    /**
     * Gets the stream to which this StreamEvent is associated with.
     * @return Stream - the source Stream object
     */
    public Stream getSource()
    {
        return stream;
    }

}

/****************************************************************************
 ********************* END OF Flle ******************************************
 ****************************************************************************/
