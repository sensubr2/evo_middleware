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
 *  Task/Module Name    :  com.nds.epg.xtvsi.rcm								*
 *  File Name           :  ConflictInfo.java                   				    *
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv system	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1.1.0  $$Author:   satisha  $$Date:   Apr 13 2007 19:35:06  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi.rcm;

/**
 * <p>
 * <code>ConflictInfo</code> is an interface represents information to
 * identify a conflict.
 * </p>
 *
 * <p>
 * <code>ConflictInfo</code> is an interface provides methods to get the
 * Conflict information.
 * </p>
 */
public interface ConflictInfo {

	/**
	 * Acquires the conflict identifier to a conflict.
	 *
	 * @return Conflict Identifer to the conflict
	 */
	public int getConfIdentifier();

	/**
	 * Get the conflict type.
	 *
	 * @return conflict Type.
	 *         <p>
	 *         See com.nds.epg.xtvsi.rcm.ConflictType for conflict Types
	 *         </p>
	 */
	public int getConflictType();

	/**
	 * Get the reason for the conflict.
	 *
	 * @return conflict Reason.
	 *         <p>
	 *         See com.nds.epg.xtvsi.rcm.ConflictReason for conflict Reasons
	 *         </p>
	 */
	public int getConflictReason();

	/**
	 * Get the notification type for the conflict.
	 *
	 * @return conflict notification type.
	 *         <p>
	 *         See com.nds.epg.xtvsi.rcm.ConflictListenerEx for notification
	 *         type
	 *         </p>
	 */
	public int getNotificationType();

}