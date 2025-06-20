/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.rcm                                      *
 *  File Name           :  ConflictListener.java                                *
 *  Author              :  SHIV KEDIA                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with various system conflicts.     *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.rcm;

/**
 * <p>
 * <code>ConflictListener</code> is an interface which notifies all the
 * immediate, opened and resolved Conflicts. <br>
 * Application shall use controller given via
 * {@link ConflictEvent#getConflictController()} to manage these system
 * conflicts.
 * </p>
 * 
 * @see <br>
 *      Referances: <br>
 *      {@link ResourceConflictManager#addConflictListener(int, ConflictListener)}
 * <br>
 *      {@link ResourceConflictManager#removeConflictListener(int, ConflictListener)}
 * <br> {@link ConflictEvent}
 */
public interface ConflictListener {

	/**
	 * Method to post the system generated [run time] conflict notification to
	 * application.
	 * 
	 * @param event
	 *            : {@link ConflictEvent} object.
	 */
	public void onConflictNotification(ConflictEvent event);
}
