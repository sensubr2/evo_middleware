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
 *  Task/Module Name    :  com.nds.core.epg.si.event							*
 *  File Name           :  DVBEventRepeatInfoImpl.java               						*
 *  Author              :  Saravana                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_EVENT_REPEAT_INFO_START]//
package com.nds.core.epg.si.event;

import com.nds.epg.si.event.DVBEventRepeatInfo;
import com.nds.epg.si.event.Event;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.JNI;

/**
 * <p>
 * <code>DVBEventRepeatInfoImpl</code> is an implementation class.
 * </p>
 * 
 * <p>
 * <code>DVBEventRepeatInfoImpl</code>Implements the <code>DVBEventRepeatInfo</code>interface .
 * </p>
 */
public class DVBEventRepeatInfoImpl implements DVBEventRepeatInfo
{

	/**
	 * DVB EventRepeat start time in Seconds.
	 */	 
	int    evtStartTime; 

	/**
	 * DVB Repeat Evt service ID.
	 */
	int   evtSvcId;    
	
	/**
	 * DVB Repeat Evt transport ID.
	 */
	int   evtTsId;

	/**
	 * DVB Repeat Evt other network ID.
	 */
	int   evtOnId;        

	/**
	 * DVB Repeat Evt genre.
	 */
	int   evtGenre;
	
	/**
	 * DVB Repeat Evt user nibble.
	 */	
	int   evtUserNibble;
	
	public int getEventStartTime() {
		return this.evtStartTime;
	}

	public ServiceLocator getServiceLocator() throws InvalidLocatorException {		
		return new DVBServiceLocatorImpl(Locator.LOCATOR_TYPE_DVB_SERVICE, this.evtSvcId, this.evtTsId,
				this.evtOnId);
	}
	
	public int getEventGenre() {
		return this.evtGenre;
	}

	public int getEventUserNibble(final byte requiredNibble)
			throws InvalidParameterException {
		int ret = JNI.ERROR;

		if ((requiredNibble < Event.FIRST_USER_NIBBLE) || (requiredNibble > Event.BOTH_USER_NIBBLES)) {
			throw new InvalidParameterException(0, "Invalid Parameter");
		}
		if (requiredNibble == Event.FIRST_USER_NIBBLE) {
			ret = ((this.evtUserNibble & 0xF0)>>4);
		} else if (requiredNibble == Event.SECOND_USER_NIBBLE) {
			ret = this.evtUserNibble & 0x0F;
		} else if (requiredNibble == Event.BOTH_USER_NIBBLES) {
			ret = this.evtUserNibble;
		}
		return ret;
	}
}
//[FEATURE_EVENT_REPEAT_INFO_END]//
