/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.epg.user                 				*
 *  File Name           :  ViewingTimeInformationImpl.java	     	        	*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.user;

import com.nds.epg.user.ViewingTimeInformation;

public class ViewingTimeInformationImpl implements ViewingTimeInformation {
	/**
	 * Maximum duration in minutes
	 */
	private static int MAX_DURATION = (24 * 60);

	private String startTime = null;

	private int duration = 0;

	public int getDuration() {
		return this.duration;
	}

	public void setDuration(final int duration) throws IllegalArgumentException {
		if (duration < 0 || duration > MAX_DURATION)
			throw new IllegalArgumentException();
		this.duration = duration;
	}

	public String getStartTime() {
		return this.startTime;
	}

	public void setStartTime(final String time) throws NullPointerException {
		if (time == null) {
			throw new NullPointerException();
		}
		this.startTime = time;
	}
}
