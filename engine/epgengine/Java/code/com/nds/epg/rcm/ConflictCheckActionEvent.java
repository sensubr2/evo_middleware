/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.rcm
 *  File Name           :  ConflictCheckActionEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for conflict check actions event notification.
 *
 ******************************************************************************/
package com.nds.epg.rcm;

/**
 * <code>ConflictCheckActionEvent</code> is used to notify the conflict check
 * actions which was performed using
 * {@linkResourceConflictManager#checkConflict(ConflictInitiator,
 * ConflictCheckListener)},results to application.
 * <p>
 * This interface have methods for application to get the conflict status event
 * where conflict status event have method to get the conflict on each target.
 * </p>
 * 
 * @see Methods and other relavent class where its used.<br>
 *      {@link ConflictController#registerConflictActionListener(ConflictActionListener)}
 * <br> {@link ConflictController#checkConflict()} <br> {@link ConflictActionListener} <br>
 *      {@link ConflictCheckActionEvent} <br> {@link ConflictStatus} <br>
 */
public interface ConflictCheckActionEvent extends ConflictActionEvent {
	/**
	 * Method to get the conflict status. This method return as array of
	 * conflict status which indicate the check status of conflict on each
	 * target.
	 * 
	 * @return conflictStatus : {@link ConflictStatus} objects.
	 */
	public ConflictStatus[] getConflictStatus();

}
