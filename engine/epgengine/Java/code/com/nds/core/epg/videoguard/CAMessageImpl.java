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
 *  Task/Module Name    :  com.nds.core.epg.videoguard							*
 *  File Name           :  CAMsgImpl.java           							*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   ramarajb  $$Date:   27 Sep 2006 23:10:54  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardMessage;

public class CAMessageImpl implements CAMessage {

	/**
	 * CA OSD Message number.
	 */
	private int messageNumber;

	/**
	 * Constructor for Ca Messsage.
	 * 
	 * @param messageNumber
	 *            CA OSD Message number.
	 * @param messageText
	 *            OSD Message Text.
	 */
	public CAMessageImpl(final int messageNumber) {
		this.messageNumber = messageNumber;
	}

	/**
	 * @see CAMessage <code>CAMsg</code> for more information.
	 */
	public int getNumber() {
		return messageNumber;
	}

	/**
	 * @see CAMessage <code>CAMsg</code> for more information.
	 */
	public String getText() throws VideoGuardException {
		final VideoGuardMessage vgMessage = new VideoGuardMessageImpl(messageNumber);
		return vgMessage.getText();		
	}

	/**
	 * @see CAMessage <code>CAMsg</code> for more information.
	 */
	public int getTextLanguageType() throws VideoGuardException {
		final VideoGuardMessage vgMessage = new VideoGuardMessageImpl(messageNumber);
		return vgMessage.getTextLanguageType();
	}

}
