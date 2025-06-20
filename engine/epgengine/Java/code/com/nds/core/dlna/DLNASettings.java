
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
 *  Task/Module Name    :  com.nds.core.dlna									*
 *  File Name           :  DLNASettings.java                     				*
 *  Author              :  Mohan T  	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  	                                             		*
 ********************************************************************************/

package com.nds.core.dlna;

/**
 * <P>
 *  The<code>DLNASettings</code> class includes necessary parameters that needs to be
 *  configured prior to STB-Mediashare server communication.
 * </P>
 */

public class DLNASettings{

	private static final int COMMIT_NONE = 0x00;

	private static final int COMMIT_USER_AGENT = 0x01;

	private String userAgent;

	private int commitMask;

	public DLNASettings(){
		userAgent = null;
		commitMask = COMMIT_NONE;
	}

	/**
	 * <p>
	 * Method to set the User agent string, which helps the media server recognize the STB.<br>
	 * The media server shall filter requests arising from other devices using this string.
	 * Format - User-Agent : <OS-version>, <UPnP-version>,<Product Id>
	 * </p>
	 *
	 * @params userAgentString
	 *
	 * @throws IllegalArgumentException
	 */
	public void setUserAgentString(String userAgentString) throws
		IllegalArgumentException{

		if (userAgentString == null){
			throw new IllegalArgumentException();
		}
		userAgent = userAgentString;
		commitMask |= COMMIT_USER_AGENT;
	}


	protected int getCommitMask() {
		return commitMask;
	}

	protected void clearCommitMask() {
		commitMask = COMMIT_NONE;
	}

}
