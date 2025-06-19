package com.nds.epg.system;

import com.nds.buildconfig.BuildConfig;

public class DolbyDigitalException extends Exception {
	
	/**
	 * Exception id - DOLBY_DIGITAL_NOT_SUPPORTED
	 */
	public static final int DOLBY_DIGITAL_NOT_SUPPORTED = 0;

	/**
	 * Exception id - UNABLE_TO_SET_AUDIO_PREFERENCE
	 */
	public static final int UNABLE_TO_SET_AUDIO_PREFERENCE = 1;

	/**
	 * Exception id - UNABLE_TO_SET_DOLBY_DIGITAL_OUTPUT
	 */
	public static final int UNABLE_TO_SET_DOLBY_DIGITAL_OUTPUT = 2;

	/**
	 * Exception id - UNABLE_TO_SET_AUDIO_OUTPUT_PREFERENCE
	 */
	public static final int UNABLE_TO_SET_AUDIO_OUTPUT_PREFERENCE = 3;
	
	/**
	 * Exception id - INVALID_AUDIO_OUTPUT_PREFERENCE
	 */
	public static final int INVALID_AUDIO_OUTPUT_PREFERENCE = 4;


	private int msgId;

	/**
	 * Default constructor for Dolby Control Exception
	 */
	public DolbyDigitalException() {
		super();
	}

	/**
	 * Parameterized constructor for Dolby Control Exception
	 * 
	 * @param s
	 *            String holds the error message
	 */
	public DolbyDigitalException(String s) {
		super(s);
	}

	/**
	 * Parameterized constructor for Dolby Control Exception
	 * 
	 * @param msgId
	 *            Holds the message id in between 0-3
	 * @param s
	 *            String holds the error message
	 */
	public DolbyDigitalException(int msgId) {
		this.msgId = msgId;
	}

	/**
	 * Gets the message ID of the exception
	 * 
	 * @return message ID in between 0-3
	 */
	public int getMessageId() {
		return msgId;
	}

	/**
	 * Gets the error message of the id specified
	 * 
	 * @param msgId
	 *            Message id in between 0-3
	 * @return Error Message 
	 */
	public String getErrorMessage(int msgId) {
		String msg = "";

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (msgId) {
			case DOLBY_DIGITAL_NOT_SUPPORTED:
				msg = "Dolby Digital not supported";
				break;
			case UNABLE_TO_SET_AUDIO_PREFERENCE:
				msg = "Unable to set audio preference";
				break;
			case UNABLE_TO_SET_DOLBY_DIGITAL_OUTPUT:
				msg = "Unable to set Dolby Digital output";
				break;
			case UNABLE_TO_SET_AUDIO_OUTPUT_PREFERENCE:
				msg = "Unable to set audio output preference";
				break;
			case INVALID_AUDIO_OUTPUT_PREFERENCE:
				msg = "Unable to set audio output preference with Audio type ";
				break;
			default:
				msg = "This error id ( " + msgId + " ) is not for Dolby Control Exception";
				break;
			}
		}

		return msg;
	}
}
