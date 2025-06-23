/********************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system.transportstream					*
 *  File Name           :  LNBConnectionConfig.java                        		*
 *  Author              :  Roshini Hegde                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface which deals with Connection Configurations *
 *                         of LNB with the STB                                  *
 *                                                                             	*
 ********************************************************************************/


package com.nds.epg.system.transportstream;

/**
 * Connection Configurations from LNB to STB.
 */
public interface LNBConnectionConfig {

	/**
	 * Switch Type NONE would mean STB is directly connected to LNB without any
	 * switch.
	 */
	int NONE = 0;

	/**
	 * Switch Type DISEQC would mean STB is connected to LNB via a DISEQC switch
	 */
	int DISEQC = 1;

	/**
	 * Switch Type MULTISWITCH would mean STB is connected to LNB via a
	 * Multiswitch
	 */
	int MULTISWITCH = 2;

	/**
	 * Sets the type of switch between LNB and STB. Switch Types can be one
	 * among the following.
	 *
	 * @see #NONE
	 * @see #DISEQC
	 * @see #MULTISWITCH
	 *
	 * @throws IllegalArgumentException
	 *             If invalid Switch Type is set by EPG
	 */
	void setSwitchType(int switchType) throws IllegalArgumentException;

	/**
	 * Gets the switch type present between LNB to STB. Switch Types can be one
	 * among the following.
	 *
	 * @see #NONE
	 * @see #DISEQC
	 * @see #MULTISWITCH
	 *
	 * @return Switch type set.
	 */
	int getSwitchType();

	/**
	 * This is applicable only for two tuner boxes. Sets the loop through status
	 * of tuners as True/ False. If True, then tuners are looped through and if
	 * FALSE, then tuners are not looped through.
	 * 
	 * @param enabled
	 *            true: would mean tuners are looped through. </br> false: would
	 *            mean tuners are not looped through.
	 */
	void setTunerLoopThroughStatus(boolean enabled);

	/**
	 * Indicates if tuners are looped through or not.
	 * 
	 * @return Boolean indicating EPG whether tuners are looped through or not.
	 */
	boolean isTunerLoopThroughEnabled();

}
