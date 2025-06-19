/* *******************************************************************************
 *           Copyright (c) 2014       : CISCO Systems          					 *
 *                                                                             	 *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	 *
 *********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.    	 *
 * without whose prior written permission its contents must not be published,	 *
 * adapted or reproduced in any form or disclosed or issued to any third party.	 *
 *********************************************************************************
 *                                                                             	 *
 *  Project Name        	:  EPGEngine                                 		 *
 *  Task/Module Name   		:  com.nds.core.epg.system                       	 *
 *  File Name           	:  PrimeTimeConfigImpl.java       					 *
 *  Author              	:  Vishnu Prasad Koduri          					 *
 *  Originated          	:                                                 	 *
 *                                                                             	 *
 *  Description         	:  Get the details of default primetime settings	 *
 *********************************************************************************/
//[FEATURE_PRIME_TIME_START]//
package com.nds.core.epg.system;

import com.nds.epg.system.PrimeTimeConfig;

public class PrimeTimeConfigImpl implements PrimeTimeConfig {
	private int[] channelNumber;
	private int startTime;
	private int duration;

	protected PrimeTimeConfigImpl() {
		channelNumber = null;
		startTime = 0;
		duration = 0;
	}

	public int[] getChannelNumber() {
		return channelNumber;
	}

	/*
	 * returns StartTime in HHMM format
	 */
	public int getStartTime() {
		return startTime;
	}

	/*
	 * returns Duration in seconds
	 */
	public int getDuration() {
		return duration;
	}
}
//[FEATURE_PRIME_TIME_END]//