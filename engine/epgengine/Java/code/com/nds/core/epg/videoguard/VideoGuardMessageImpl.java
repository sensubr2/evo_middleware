/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************
 *                                                                             *
 *  Project Name        :  VMEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.videoguard                         *
 *  File Name           :  VideoGuardMessageImpl.java                          *
 *  Author              :  Ramaraj Bijur                                       *
 *  Originated          :									                   *
 *                                                                             *
 *  Description         :  Interface to deal with various CA module	           *
 *                      :                                                      *
 *                                                                             *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:   1.3  $$Author:   ramarajb  $$Date:   27 Sep 2006 23:10:54  $   *
 *                                                                              *
 ****************************************************************************** */

package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.appbase.JNI;

public class VideoGuardMessageImpl implements VideoGuardMessage {

	/**
	 * CA OSD Message number.
	 */
	private int messageNumber;	

	/**
	 * Constructor for VideoGuardMessage.
	 * 
	 * @param messageNumber
	 *            CA OSD Message number.
	 * @param messageText
	 *            OSD Message Text.
	 */
	public VideoGuardMessageImpl(final int messageNumber) {
		this.messageNumber = messageNumber;
	}

	/**
	 * @see VideoGuardMessage <code>VideoGuardMessage</code> for more information.
	 */
	public int getNumber() {
		return messageNumber;
	}

	/**
	 * @see VideoGuardMessage <code>CAMsg</code> for more information.
	 */
	public String getText() throws VideoGuardException {
		String messageText = null;

		// Check for the valid message number
		if ((messageNumber < CLEAR) || (messageNumber > UNKNOWN)) {
			throw new VideoGuardException(0, "Invalid message Number");
		}

		messageText = natGetVideoGuardMessageText(messageNumber);

		// Get the message text from native
		if (messageText == null) {
			throw new VideoGuardException(0, "Unable to get message text");
		}
		return messageText;
	}

	/**
	 * @see VideoGuardMessage <code>CAMsg</code> for more information.
	 */
	public int getTextLanguageType() throws VideoGuardException {
		int languageType = JNI.ERROR;
		
		// Check for the valid message number
		if ((messageNumber < CLEAR) || (messageNumber > UNKNOWN)) {
			throw new VideoGuardException(0, "Invalid message Number");
		}

		languageType = natGetVideoGuardMessageTextCharacterSet(messageNumber);
		
		// Check for the valid language type
		if(languageType == JNI.ERROR) {
			throw new VideoGuardException(0, "Invalid Language Type");
		}
		
		return languageType;		
	}

	/* Native Functions */

	 private static native String natGetVideoGuardMessageText(
			int messageNumber);

	 private static native int natGetVideoGuardMessageTextCharacterSet(
			int messageNumber);
}
