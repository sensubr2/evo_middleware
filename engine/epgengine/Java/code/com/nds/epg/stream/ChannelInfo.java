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
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.epg.stream					*
 *  File Name           :  ChannelInfo.java                         	*
 *  Author              :  TusharP                              				*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to get the decoding component information  *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   tusharp  $$Date:   July 21 2008 18:24:08  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.stream;

/**
 * ChannelInfo provides the information about the components
 * getting decoded
 */
public interface ChannelInfo {

	/**
	 * Get the Video PID of the currently decoding stream.
	 *
	 * @return Video PID
	 */
	public abstract int getVideoPID();

	/**
	 * Get the Audio PID of the currently decoding stream.
	 *
	 * @return Audio PID
	 */
	public abstract int getAudioPID();

	/**
	 * Get the Subtitle PID of the currently decoding stream.
	 *
	 * @return Video PID
	 */
	public abstract int getSubTitlePID();

	/**
	 * Get the PCR PID of the currently decoding stream.
	 *
	 * @return PCR PID
	 */
	public abstract int getPCRPID();
}
