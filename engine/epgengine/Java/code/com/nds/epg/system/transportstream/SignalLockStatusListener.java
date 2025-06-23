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
 *  Task/Module Name    :  com.nds.epg.system.TransportStream					*
 *  File Name           :  SignalLockStatusListener.java                      	*
 *  Author              :  Raghu G  	                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various TransportStream module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   satisha  $$Date:   Apr 27 2007 18:25:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.transportstream;

/**
 * <p>
 * SignalLockStatusListener interface provides call back mechanism for signal
 * locking event
 * </p>
 *
 *
 */
public interface SignalLockStatusListener {
	/**
	 * Called when the signal lock event occurs.
	 *
	 * @param tunerId
	 *            If registered for box signal status, this tuner id shouldn't
	 *            be referred by application.
	 *
	 *		  If registered for signal monitoring, tunerID should be
	 *            referred.
	 *
	 * @param lockStatus
	 *            If the listener is registered for box signal status(i.e., live
	 *            signal status), then the current decoding signal lock status
	 *            will be notified with tunerID as 0.
	 *
	 *            If the listener is registered for signal monitoring purpose,
	 *            then the corresponding signal lock status will be notified
	 *            with valid tuner ID.
	 */
	public void signalLockStatus(int tunerID, int lockStatus);
}
