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
 *  File Name           :  CallerIDDetailsListener.java
 *  Author              :  Venkata G
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $Author:   Venkata G  $Date:   Sep 06 2008 09:43:00  $
 *
 ******************************************************************************/
package com.nds.epg.system;

/**
 * Define the interface by which clients are notified of CallerID Status notifications.
 */
public interface CallerIDDetailsListener {	
	/**
	 * This is the callback method by which EPG will get notified
	 * whenever the CallerID details are upodated. After getting
	 * this callback application should match this event with the  
	 * corresponding Modem Line status  event 
	 * 
	 * @param callerIDDetailsInfo 
	 * 				---	Object of CallerIDDetailsInfo class which has the
 	 * 					details related to the Caller ID details
	 */
	public void CallerIDDetailsChanged(CallerIDDetailsInfo callerIDDetailsInfo);
}
