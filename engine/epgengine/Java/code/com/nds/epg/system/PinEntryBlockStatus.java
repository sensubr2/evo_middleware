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
 *  Task/Module Name    :  com.nds.epg.system								    *
 *  File Name           :  PinEntryBlockStatus.java  				            *
 *  Author              :  Manmohan Dasari		                                *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with  Pin Block Timer Expiry           *
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

/**
 * <P>
 * This Interface is used to handle status of Pin Entry Block Timer Indicates the
 * time remaining in the Block period.
 * </P>
 */

public interface PinEntryBlockStatus {
	/**
	 * Gets the remaining Pin Entry lock period
	 * 
	 * @return lock period in minutes
	 */

	public int getRemainingTime();
}
