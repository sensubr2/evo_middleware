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
 *  Task/Module Name    :  com.nds.epg.videoguard								*
 *  File Name           :  CardStatusEvent 										*
 *  Author              :  Bharathi S                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with CardStatusEvent     	    	*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.videoguard;

/**
 * <code> CardStatusEvent interface </code> holds the status updates related
 * to card status change.
 */

public interface CardStatusEvent extends VideoGuardStatusEvent {

	/**
	 * Returns the status of the Card from interface
	 * {@link com.nds.epg.videoguard.CACardStatus}
	 * 
	 * @return int
	 */
	public int getStatus();
}
