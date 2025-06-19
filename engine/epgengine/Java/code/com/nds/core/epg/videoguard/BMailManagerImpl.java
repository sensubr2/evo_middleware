/* *****************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	
 *                                                                             	
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	
 * without whose prior written permission its contents must not be published,  	
 * adapted or reproduced in any form or disclosed or issued to any third party.	
 *******************************************************************************
 *                                                                             	
 *  Project Name	:  EPGEngine                                            
 *  Task/Module Name	:  com.nds.core.epg.videoguard							
 *  File Name	:  BMailManagerImpl.java      							
 *  Author		:  Ravichandranr                                       	
 *  Originated	:									                  	
 *                                                                        	
 *  Description	:  Interface to deal with BroadcastMail(BMail)Module	
 ********************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)                    	
 *  -------------------------------------------------------                    	
 *  $Revision:   1.0  $$Author:   	  $$Date:   
 *                                                                             	
 *******************************************************************************/

//[FEATURE_BMAIL_START]//

package com.nds.core.epg.videoguard;

import java.util.Vector;

import com.nds.epg.videoguard.BMailManager;
import com.nds.epg.videoguard.BMailStatusListener;
import com.nds.epg.videoguard.BmailException;
import com.nds.epg.videoguard.BmailFilter;
import com.nds.epg.videoguard.BmailList;

/**
 * <p>
 * BMailManagerImpl class
 * </p>
 */

public class BMailManagerImpl extends BMailManager {


	
	/**
	 * Handler for event B-Mail listener.
	 */
	private BmailHandler bmailHandler = null;

	private BMailStatus BmailstatusInfo = new BMailStatus();
	
	public BMailManagerImpl() {
	
		bmailHandler = new BmailHandler();	
	
	}
		
	/* Listener class */
	private class BmailHandler {

		private Vector notifyBmailStatusListenerList = null;

		/* Call back method for the native layer */
		public void event(final byte status) {
			natGetBmailStatus(BmailstatusInfo);
			/* Send the event to all registered objects */
			for (int i = 0; i < notifyBmailStatusListenerList.size(); i++) 
			{
				((BMailStatusListener) notifyBmailStatusListenerList.elementAt(i))
						.bmailStatusChanged((byte)status);
			}
		}

		/* Default constructor for BMail Status change call back */
		public BmailHandler() {
			notifyBmailStatusListenerList = new Vector(0, 5);
		}

		private boolean isAlreadyAdded(final BMailStatusListener appListener) {
			boolean alreadyRegisterd = false;
			BMailStatusListener listener = null;
			for (int i = 0; i < notifyBmailStatusListenerList.size(); i++) {
				listener = (BMailStatusListener) (notifyBmailStatusListenerList
						.elementAt(i));
				if (appListener.equals(listener)) {
					alreadyRegisterd = true;
					break;
				}
			}
			return alreadyRegisterd;
		}

		public void addBMailListener(final BMailStatusListener listener) {
			if (bmailHandler.isAlreadyAdded(listener) == false) 
			{
				if (notifyBmailStatusListenerList.size() == 0) 
				{
					natSetBmailStatusCallback(bmailHandler);
				}
				notifyBmailStatusListenerList.addElement(listener);
			}
		}

		public void removeBMailListener(final BMailStatusListener listener) {
			if (notifyBmailStatusListenerList.size() > 0) {
				notifyBmailStatusListenerList.removeElement(listener);
				if (notifyBmailStatusListenerList.size() == 0) {
					natSetBmailStatusCallback(null);
				}
			}
		}
	}

	/* Innerclass of BmailManager */
	private class BMailStatus{
	
		/* number of total bmails */
		private int totalNumBmails;
	
		/* number of unread bmails */
		private int numUnreadBmails;
	
		/* number of unread bmails which are urgent */
		private int  numUnreadUrgentBmails;			

		public BMailStatus(){
			natGetBmailStatus(this);
		}	
	}
	

	public void addBMailListener(final BMailStatusListener listener) {
    	bmailHandler.addBMailListener(listener);
	}

	public void removeBMailListener(final BMailStatusListener listener) {
		bmailHandler.removeBMailListener(listener);
	}

   	public BmailList getBMailList(final BmailFilter bmfobj) throws BmailException 
	{
			return new BmailListImpl(bmfobj);
	}
	/**
	 * Returns the total number of BMails from STB BMail Storage.
	 */
	public int getBmailCount()
	{ 
	  		return BmailstatusInfo.totalNumBmails;
	}
	
	/**
	 * Returns the total number of unread BMails from STB BMail Storage.
	 */
	public int getUnreadBmailCount()
	{
	  		return BmailstatusInfo.numUnreadBmails;
	}
	
	/**
	 * Returns the total number of urgent BMails which are unread from STB BMail Storage
	 */
	public int getUnreadUrgentBmailCount()
	{
			return BmailstatusInfo.numUnreadUrgentBmails;
	}

	/* native callback for Bmail Status change */
	private static native void natSetBmailStatusCallback(BmailHandler handlerObject);
	private static  native int natGetBmailStatus(BMailStatus bmailStatus);
}
//[FEATURE_BMAIL_END]//


