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
 *  Task/Module Name    :  com.nds.epg.videoguard
 *  File Name           :  BmailListener.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $Author:   dipankard  $Date:   May 19 2006 12:24:02  $
 *
 ******************************************************************************/

package com.nds.epg.system;

/**
 * Listener for Force Tune related asynchronous notifications. The EPG needs to
 * implement this interface
 */
public interface Data2IRDListener {

	/**
	 * This method is invoked to notify the JEPG of a new EMM.	
	 * data2IRDinfo represents the common payload for all types
	 * of EMMs.In case of forcetune,JEPG gets the service locator 
	 * on which it is supposed to tune,from the payload.
	 */
	public void data2IRDMessage(Data2IRDInfo data2IRDinfo);
}
