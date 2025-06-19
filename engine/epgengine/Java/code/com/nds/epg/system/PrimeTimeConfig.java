/* *******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	 *
 *                                                                             	 *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	 *
 *********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	 *
 * without whose prior written permission its contents must not be published,  	 *
 * adapted or reproduced in any form or disclosed or issued to any third party.	 *
 *********************************************************************************
 *                                                                             	 *
 *  Project Name        :  VMEngine                    							 *
 *  Task/Module Name    :  com.nds.epg.system									 *
 *  File Name           :  PrimeTimeConfig.java                   				 *
 *  Author              :  Vishnu Prasad Koduri                                  *
 *  Description         :  Allows user to enquire info related to   			 *
 *  						default Prime Time Channels				 			 *
 *																and duration	 *
 *                     								                             *
 *********************************************************************************
 ****************************************************************************** */

//[FEATURE_PRIME_TIME_START]//
package com.nds.epg.system;

public interface PrimeTimeConfig {

	/**
	 * Method to get the default prime time channel numbers
	 * 
	 */
	public int[] getChannelNumber();

	/**
	 *	Method to get the default start time for the channels.
	 *
	 *  returns {array of channels} or {NULL}
	 * 
	 */
	public int getStartTime();

	/**
	 *	Method to get the default duration for the channels.
	 *
	 *  returns {duration in integer format} or {NULL}
	 * 
	 */
	public int getDuration();
}
//[FEATURE_PRIME_TIME_END]//