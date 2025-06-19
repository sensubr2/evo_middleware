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
 * Define the interface by which clients are notified of entering 
 * or comming out of standby mode notifications.
 */
public interface StandbyListener {
	/**
	 * This is the callback method by wich EPG will get notified
	 * whenever system goes into or comming out of standby. After getting
	 * the callback application should set the operating mode to desire
	 * mode.
	 * 
	 * @param standByMode
	 * 				---	This argument tells which operating mode
	 * 					currently you are in. 
	 */
	public void standbyStatusChanged(int standByMode);
}
