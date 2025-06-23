/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  ModemLineStatusListener.java
 *  Author              :  Venkata G
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $Author:   Venkata G  $Date:   Sep 06 2008 09:38:00  $
 *
 ******************************************************************************/
package com.nds.epg.system;

/**
 * Define the interface by which clients are notified of Modem Line Status notifications.
 */
public interface ModemLineStatusListener {	
	/**
	 * This is the callback method by which EPG will get notified
	 * whenever the Modem line status is getting changed. After getting
	 * this callback application should match this event with the  
	 * corresponding Caller ID event 
	 * 
	 * @param ModemLineStatusInfo 
	 * 				---	Object of ModemLineStatusInfo class which has the  	 	 
	 * 					details related to the current modem status
	 */
	public void modemLineStatusChanged(ModemLineStatusInfo modemLineStatusInfo);

}
