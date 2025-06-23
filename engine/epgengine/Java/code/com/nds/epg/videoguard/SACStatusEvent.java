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
 *  File Name           :  SACStatusEvent      									*
 *  Author              :  Bharathi S                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with SACStatusEvent	          	*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.videoguard;

/**
 * <code> SACStatusEvent interface </code> holds the status updates related to
 * SAC status change.
 */

public interface SACStatusEvent extends VideoGuardStatusEvent {
	/**
	 * Returns the status of the SAC from the interface
	 * {@link com.nds.epg.diagnostics.SACStatus}
	 */
	public SACStatus getStatus();

}
