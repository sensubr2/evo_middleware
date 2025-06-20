/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems             				*
 *                                                                             							*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              					*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       			*
 * without whose prior written permission its contents must not be published,  			*
 * adapted or reproduced in any form or disclosed or issued to any third party.			*
 ********************************************************************************
 *                                                                             							*
 *  Project Name         :  VMEngine                                            					*
 *  Task/Module Name  :  com.nds.epg.si											*
 *  File Name           	:  FrontPanelTransitionStateListener.java                			*
 *  Author              	:  Kalyanasundaram G                                      				*
 *  Originated          	:									                  			*
 *                                                                             							*
 *  Description         	:  Interface to deal with front panel transition state    			*
 *                      		:                                                      						*
 *                                                                             							*
 ********************************************************************************
 *                                                                             							*
 *  Last Modification  (Ref. PVCS for Modification History)                    				*
 *  -------------------------------------------------------                    		*
 *                                                                             							*
 ****************************************************************************** */
 
 package com.nds.epg.system;


/**
 * Listener interface to register for front panel transition state notification
 */
public interface FrontPanelTransitionStateListener {
	/**
	 * Listener to front panel transition state change notification.
	 */
	public void transitionStateChangeNodification(byte fromState, byte toState);
}

