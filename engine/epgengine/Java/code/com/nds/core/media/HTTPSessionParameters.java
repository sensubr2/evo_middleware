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
 *  Project Name        :  VM Engine
 *  Task/Module Name    :  com.nds.core.media
 *  File Name           :  HTTPSessionParameters.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.media;

/**
 * This <code>HTTPSessionParameters</code> class is used to hold the HTTP
 * session related parameters for playing DLNA content.
 */
public class HTTPSessionParameters extends SessionParameters {

	private String playStartPosition;
	private int sessionTimeOut;

	public HTTPSessionParameters() {
		this.sessionTimeOut = 5000; // minimum of 5 sec Timeout for HTTP session.
		this.playStartPosition = null;
	}

	/**
	 * Method to set the Time Out value, after which Application would get
	 * Session Time Out error, if the asset can't be played.
	 * timeOut must be specified in msec.
	 *
	 * @param timeOut
	 *            Session time out value (in msec) for the asset being played.
	 * @throws IllegalArgumentException
	 * 				If the given time out value is <= 0.
	 */
	public void setSessionTimeOut(int timeOut) throws IllegalArgumentException {
		if (timeOut <= 0) {
			throw new IllegalArgumentException();
		}
		this.sessionTimeOut = timeOut;
	}

	/**
	* Sets the position from where to start the HTTP playback.
	* Application can set the position offset as number of bytes
	* from where the playback will be started.
	*
	* @param position
	* 				-byte offset in string format
	*
	* @throws IllegalArgumentException
	* 				If the given position offset string is null or empty.
	*/
	public void setPosition(String position) throws IllegalArgumentException {
		if (position == null || position.length() == 0) {
			throw new IllegalArgumentException();
		}
		this.playStartPosition = position;
	}
}
