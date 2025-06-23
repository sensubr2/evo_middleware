/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.dlna
 *  File Name           :  PlayerBufferStatus.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   VijayP  $$Date:   $
 *
 ******************************************************************************/

package com.nds.core.media;

/**
 * <P>
 * This interface is used to handle buffer status events that are triggered to
 * indicate the status of the player buffer.
 * </P>
 */

/**
 * @author vijayp
 *
 */
public class PlayerBufferStatus {
	/**
	 * Code that indicate player ran out of content buffer during media playback
	 */
	public static final int BUFFER_UNDERFLOW = 0;

	/**
	 * Code that indicate player again has sufficient amount of content buffer
	 * for media playback.
	 */
	public static final int BUFFER_UNDERFLOW_RECOVERED = 1;

	private int bufferStatus;
	
	/**
	 * Default constructor.  
	 */
	protected PlayerBufferStatus() {
		// For restricting creation of object outside this package.
	}
	
	/**
	 * Constructor.
	 * 
	 * @param bufferStatus
	 */
	protected PlayerBufferStatus(int bufferStatus) {
		this.bufferStatus = bufferStatus;
	}

	/**
	 * Method to give the player buffer status.
	 * 
	 * @return int status of player buffer, which can be either
	 *         {@link #BUFFER_UNDERFLOW} or {@link #BUFFER_UNDERFLOW_RECOVERED}.
	 */
	public int getBufferStatus() {
		return this.bufferStatus;
	}
}
