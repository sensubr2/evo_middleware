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
 *  Project Name        :  PiP
 *  Task/Module Name    :  com.nds.epg.playercontext
 *  File Name           :  PlayerContextException.java
 *  Author              :  Ramanan M
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.playercontext;

import com.nds.buildconfig.BuildConfig;

/**
 * ContextException is thrown whenever the context related functionality fails.
 */
public class PlayerContextException extends Exception {

    /**
     * Indicates that the stream transition is in progress
     */
    public static final int STREAM_TRANSITION_IN_PROGRESS = 2;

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
     * Indicates that the operation has failed
     */
    public static final int OPERATION_FAILED = 6;

    /**
     * Indicates that the swap has failed
     */
    public static final int SWAP_FAILED = 7;

    /**
     * Indicates that no contexts are available
     */
    public static final int CONTEXTS_NOT_AVAILABLE = 8;

    /**
     * Indicates that tuner is not available
     */
    public static final int TUNER_NOT_AVAILABLE = 9;

    private int msgID;

    /**
     * Default constructor
     */
    protected PlayerContextException() {
        super();
    }

    /**
     * Constructs a new exception with <code>null</code> as its detail message.
     * The cause is not initialized, and may subsequently be initialized by a
     * call to {@link #initCause}.
     * 
     * @param msgID
     *            message ID for the exception
     */
    public PlayerContextException(final int msgID) {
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
    protected PlayerContextException(final int msgID, final String msg) {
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
     * @return the <code>String</code> corresponding the message id is returned
     * @see java.lang.Throwable#getMessage()
     */
    public String getMessage() {
        return getMessage(msgID);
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

            case INVALID_DATA:
                message = "Invalid data";
                break;

            case GET_FAILED:
                message = "Unable to get";
                break;

            case SET_FAILED:
                message = "Unable to set";
                break;

            case OPERATION_FAILED:
                message = "Operation failed";
                break;

            case SWAP_FAILED:
                message = "Swap failed";
                break;

            case STREAM_TRANSITION_IN_PROGRESS:
                message = "Stream transition in progress";
                break;

            case CONTEXTS_NOT_AVAILABLE:
                message = "Contexts not available";
                break;

            case TUNER_NOT_AVAILABLE:
                message = "Tuner not available";
                break;

			default:
				message = "Unkown reason";
				break;
			}
		}
		return message;
	}

}
