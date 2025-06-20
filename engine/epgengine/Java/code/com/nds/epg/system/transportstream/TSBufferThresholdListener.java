/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.system.transportstream
 *  File Name           :  TSBufferThresholdListener.java
 *  Author              :  Pranay J
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $Author:   Pranay J  $Date:   March 10 2009 09:43:00  $
 *
 ******************************************************************************/
package com.nds.epg.system.transportstream;

/**
 * Define the interface by which clients are notified of TS Buffer Threshold.
 */
public interface TSBufferThresholdListener {	
	/**
	 * This is the callback method by which EPG will get notified
	 * whenever the TS Buffer Threshold is reached. 
	 * 
	 * @param threshold 	TS_BUFFER_HIGH_THRESHOLD / TS_BUFFER_LOW_THRESHOLD 
	 *					@TransportStreamManager.java
	 */
	public void TSBufferThresholdReached(byte threshold);
}

