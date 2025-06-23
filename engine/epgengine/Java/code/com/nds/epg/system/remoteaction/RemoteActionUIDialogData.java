/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.system.remoteaction						*
 *  File Name           :  RemoteActionUIDialogData.java				        *
 *  Author              :  			                                    	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :        			                                    *
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.remoteaction;

import java.util.Hashtable;

import com.nds.core.epg.system.remoteaction.RemoteActionUIDialogDataImpl;

/**
* The <code>RemoteActionUIDialogData</code> is used to send UI dialog information
* like the UI dialog title, actions to CD. This data is sent in response to a REMOTE_UI_DIALOG
* request by VWS
*
*/
public abstract class RemoteActionUIDialogData {

	/**
	 * None of the defined UI Dialog types
	 */
	public static final int REMOTE_ACTION_UI_DIALOG_TYPE_NONE = 0x0;
	
	/**
	 * Action Dialog type
	 */
	public static final int REMOTE_ACTION_UI_DIALOG_TYPE_ACTION = 0x01;
	
	/**
	 * Number entry Dialog type
	 */
	public static final int REMOTE_ACTION_UI_DIALOG_TYPE_NUMBER_ENTRY = 0x02;
	
	/**
	 * Email entry Dialog type
	 */
	public static final int REMOTE_ACTION_UI_DIALOG_TYPE_EMAIL_ENTRY = 0x03;
	
	/**
	 * Text entry Dialog type
	 */
	public static final int REMOTE_ACTION_UI_DIALOG_TYPE_TEXT_ENTRY = 0x04;

	/**
	 * None of the defined actions
	 */
	public static final int REMOTE_UI_DIALOG_ACTION_NONE = 0x0;
	
	/**
	 * Rewind action on UI
	 */
	public static final int REMOTE_UI_DIALOG_ACTION_REWIND = 0x01;
	
	/**
	 * Stop action on UI
	 */
	public static final int REMOTE_UI_DIALOG_ACTION_STOP = 0x02;
	
	/**
	 * Forward action on UI
	 */
	public static final int REMOTE_UI_DIALOG_ACTION_FORWARD = 0x03;
	
	/**
	 * Jump to live action on UI
	 */
	public static final int REMOTE_UI_DIALOG_POPUP_ACTION_JUMPTOLIVE = 0x04;
    
	/**
	 * Play action on UI
	 */
	public static final int REMOTE_UI_DIALOG_ACTION_PLAY = 0x05;
	
	/**
	 * Standby action on UI
	 */
	public static final int REMOTE_UI_DIALOG_POPUP_ACTION_STANDBY = 0x06;
	
	/**
	 * Cancel action on UI
	 */
	public static final int REMOTE_UI_DIALOG_POPUP_ACTION_CANCEL = 0x07;

	
	/**
	 * Next action on UI
	 */
	public static final int REMOTE_UI_DIALOG_POPUP_ACTION_NEXT = 0x08;
	
	/**
	 * Previous action on UI
	 */
	public static final int REMOTE_UI_DIALOG_POPUP_ACTION_PREVIOUS = 0x09;

	/**
	 * Method to create a <code>RemoteActionUIDialogData</code> object with
	 * default values.
	 * 
	 * @return <code>RemoteActionUIDialogData</code> object.
	 * 
	 */
	static public RemoteActionUIDialogData getRemoteActionUIDialogData() {
		return new RemoteActionUIDialogDataImpl();
	}


	/**
	 * Method to set the UI dialog title displayed
	 *
	 * @param title the title message 
	 * 
	 * @throws IllegalArgumentException
	 *             if title is null.
	 *             
	 * @return none
	 */
   public abstract void setUIDialogTitle(String title);
    
   /**
    * Method to set the UI dialog type 
    *
    * @param dialogtype this can have value from {@link #REMOTE_ACTION_UI_DIALOG_TYPE_ACTION}
    *                  to {@link #REMOTE_ACTION_UI_DIALOG_TYPE_TEXT_ENTRY}
    *
    * @return none
    * 
    * @throws IllegalArgumentException
	*             if dialogtype is not a valid type.
    */

   public abstract void setUIDialogType(int dialogtype);
   
   /**
    * Method to set the actions in the popup UI along with the corresponding action strings. 
    * 
    * @param actionTable is a {@link Hashtable} where the key is an action value from 
    * {@link #REMOTE_UI_DIALOG_ACTION_REWIND} to {@link #REMOTE_UI_DIALOG_ACTION_PLAY} and the 
    * value is the corresponding string displayed.
    * 
    * @throws IllegalArgumentException
	*             if actionTable is null.
	*             
    * @return none
    * 
    */
   public abstract void setUIAction(Hashtable actionTable);
    

}