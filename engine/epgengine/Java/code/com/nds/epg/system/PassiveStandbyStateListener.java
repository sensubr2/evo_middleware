/* ******************************************************************************
 *           Copyright (c) 2013       : CISCO Video Technology PVT Ltd          *
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in CISCO Video Technology PVT Ltd.  *
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  PassiveStandbyStateListener.java                   	*
 *  Author              :  Basavantakumar                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Allows user to enquire info related to the STB       *
 *  					   operating modes.                                 	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/
package com.nds.epg.system;

/**
 * <p><CODE>PassiveStandbyStateListener</CODE> interface for handling  
 * Passive Standby Suspend(PSS). This interface must be installed using
 * <CODE>SystemMannager</CODE></p>
 */
public interface PassiveStandbyStateListener {
	
	/**
	 * STB state. STB is entering Passive Standby Suspend state  
	 */
	public static final int SUSPEND = 0;
	
	/**
	 * STB state. STB is resumes from Passive Standby Suspend state
	 */
	public static final int RESUME = 1;
	
	/**
	 * 
	 * This is the callback method by which EPG will get notified
	 * whenever system enters passive standby suspend and resume form
	 * from passive standby suspend.
	 * 
	 * @param state
	 * 
	 *  If mode value is 
	 * 		{@link #SUSPEND}
	 *  it means STB is entering PSS state.
	 *  
	 *  If mode value is
	 * 		{@link #RESUME}
	 *  it means STB has resumed from PSS.
	 */
	public void notifyPassiveStandbyState(int state);
}
