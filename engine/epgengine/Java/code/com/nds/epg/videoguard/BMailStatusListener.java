/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	
 *                                                                             	
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	
 * without whose prior written permission its contents must not be published,  	
 * adapted or reproduced in any form or disclosed or issued to any third party.	
 *******************************************************************************
 *  Project Name       :  EPGEngine 			                                           	
 *  Task/Module Name   :  com.nds.core.epg.videoguard							
 *  File Name          :  BmailStatusListener.java								
 *  Author             :   RavichandranR				                                     	
 *  Originated         :									                  	
 *                                                                             	
 *  Description        :  Interface to deal with BroadcastMail(BMail) module  	
 *                                                                             	
 ******************************************************************************* 
 *                                                                             	
 *  Last Modification  (Ref. PVCS for Modification History)                    	
 *  -------------------------------------------------------                    	
 *  $Revision:     		$$Author:    	 $$Date:								                                           *
 *******************************************************************************/

package com.nds.epg.videoguard;

/**
 * Listener for BMail related asynchronous notifications. Notifications are sent
 * to this interface whenever there is the following change in the system:
 * <p>
 * 1. A New Bmail arrives
 * </p>
 * <p>
 * 2. A Bmail is deleted
 * </p>
 * <p>
 * 3. A Bmail is marked as read.
 * </p>
 * <p>
 * 4. A Bmail status has changed.
 * </p>
 * The EPG needs to implement this interface. This interface must be installed
 * using
 * {@link com.nds.epg.videoguard.BMailManager#addBMailListener(BMailStatusListener)}
 * 
 *<p>
 * The following is a sample code that uses BMailStatusListener.
 * <p>
 * 
 * import com.nds.core.*; import com.nds.epg.videoguard.BMailStatusListener;
 * import com.nds.core.FeatureNotSupportedException;
 * 
 * 
 * public class ExampleBMailListener extends CoreApp implements
 * BMailStatusListener { public void start() { try {
 * BMailManager.getInstance.addBMailListener(this); }
 * catch(FeatureNotSupportedException e) {
 * System.out.print("ERROR: Feature not supported"); } }
 * 
 * public void stop() { try {
 * BMailManager.getInstance.removeBMailListener(this); }
 * catch(FeatureNotSupportedException e) {
 * System.out.print("ERROR: Feature not supported"); }
 * 
 * }
 * 
 * public void bmailStatusChanged(byte status) { switch(status) { case
 * BMailStatusListener.BMAIL_STATUS_NEW:
 * System.out.print("Notify: New BMail has been arrived"); break; case
 * BMailStatusListener.BMAIL_STATUS_DELETE:
 * System.out.print("Notify: BMail has been deleted"); break; case
 * BMailStatusListener.BMAIL_STATUS_READ:
 * System.out.print("Notify: BMail has been Read"); break; } } }
 * </p>
 * Listener for BMail related asynchronous notifications. The EPG needs to
 * implement this interface.
 * <p>
 * Registration method to add BmailListener
 * {@link BMailManager#addBMailListener(BMailStatusListener)}
 */
public interface BMailStatusListener {

	/**
	 * Constant indicating change in the number of New BMails.
	 */

	public static final byte BMAIL_STATUS_NEW = 1;

	/**
	 * Constant indicating change in the number of deleted BMails.
	 * 
	 */
	public static final byte BMAIL_STATUS_DELETE = 2;

	/**
	 * Constant specifying change in the number of read BMails.
	 * 
	 */

	public static final byte BMAIL_STATUS_READ = 3;

	/**
	 * Changes in the BMail list even though total number of bmail and urread
	 * bamil count is same.
	 * <p>
	 * Constant value of BMAIL_STATUS_CHANGED= {@value #BMAIL_STATUS_CHANGED}.
	 * <p>
	 */

	public static final byte BMAIL_STATUS_CHANGED = 4;

	/**
	 * This method is invoked to notify that the BMail status has changed. A
	 * BMail status can change in any of the following conditions : - Change in
	 * the total number of BMails [arrival or deletion of BMail] - Change in the
	 * number of read BMails [BMail marked as read]. In order to get the actual
	 * status of the BMail the EPG needs to call the methods provided by
	 * {@link com.nds.epg.videoguard.BMailManager}
	 * 
	 * @param status
	 *            - refers any one of the value as follows
	 *            {@link BMailStatusListener#BMAIL_STATUS_NEW}
	 *            {@link BMailStatusListener#BMAIL_STATUS_DELETE}
	 *            {@link BMailStatusListener#BMAIL_STATUS_READ}
	 *            {@link BMailStatusListener#BMAIL_STATUS_CHANGED}
	 * 
	 */
	public void bmailStatusChanged(byte status);
}
