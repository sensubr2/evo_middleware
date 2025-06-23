/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  StandbyListener.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $Author:   dipankard  $Date:   Jun 21 2006 15:35:24  $
 *
 ******************************************************************************/
package com.nds.epg.system;

/**
 * Define the interface by which clients are notified of Auto Standby Action
 * notifications.
 */
public interface AutoStandbyListener {

	/**
	 * This action notifies to Application when there is no key pressed in
	 * AutoStandby inactive period. On receiving this notification,application
	 * needs to show warning OSD that STB is about to switch to Auto Standby.
	 */
	public static final int DISPLAY_WARNING = 0;

	/**
	 * This action notifies to Application when there is no key pressed in
	 * AutoStandby warning period. On receiving this notification, application
	 * should switch to standby mode.
	 */
	public static final int SWITCH_TO_STANDBY = 1;

	/**	 
	 * This action notifies to application when there is a key press in auto
	 * standby warning period. On receiving this notification, application has
	 * to remove the warning OSD. 
	 * NOTE:- This notification sends on any key event including STANDBY
	 * key and MULTI key also. And this notification sent to application
	 * only after notifying the key event. It is application's responsibility
	 * to ignore or handle key when warning OSD is displayed.	 
	 */
	public static final int REMOVE_WARNING = 2;

	/**
	 * This is the callback method by which EPG will get notified for
	 * AutoStandby Action notifications. After getting the callback application
	 * should take the appropriate action.
	 * 
	 * @param autoStandbyAction
	 *            --- This argument tells which action should be taken by EPG
	 * 
	 */
	public void statusChanged(int autoStandbyAction);
}
