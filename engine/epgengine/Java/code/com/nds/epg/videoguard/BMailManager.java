/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems
 *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.
 * without whose prior written permission its contents must not be published,
 * adapted or reproduced in any form or disclosed or issued to any third party.
 *
 ********************************************************************************
 *  Project Name	: EPGEngine
 *  Task/Module Name	: com.nds.core.epg.videoguard
 *  File Name	: BMailManager.java
 *  Author		:  RavichandranR
 *  Originated	:
 *
 *  Description	:  Interface to deal with BroadcastMail(BMail) module
 *
 ********************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     		$$Author:    	 $$Date:								                                           *
 *******************************************************************************/

package com.nds.epg.videoguard;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_BMAIL_START]//
import com.nds.core.epg.videoguard.BMailManagerImpl;
//[FEATURE_BMAIL_END]//


/**
 * <p>
 * The Broadcast Mail feature in Set Top Box systems enables broadcasters to
 * transmit text messages to one or more subscribers. The messages could appear
 * in the subscriber's mailbox as well as on prominent locations on the screen.
 * </p>
 * <p>
 * The <code>BMailManager</code> class is responsible for managing the STB BMail
 * related features, from the subscriber perspective. It allows the application
 * to query the total numbers of mails received, get the list of bmails, how
 * many are yet to be read, how many urgent messages are yet to be read and so
 * on.
 * </p>
 * <p>
 * By registering to the {@link com.nds.epg.videoguard.BMailStatusListener},
 * application can receive notifications whenever there is a change in the
 * status of a {@link com.nds.epg.videoguard.Bmail}.
 * </p>
 * </p>
 */
public abstract class BMailManager {

//[FEATURE_BMAIL_START]//
	/*
	 * The private class instance based on singleton class design pattern.
	 */
	private static BMailManager instance = null;

//[FEATURE_BMAIL_END]//

	public static final boolean featureEnabled = true;

	/**
	 * Method to get the BMailManager instance.
	 * 
	 * @return BMailManager Returns the BMailManager instance
	 * @throws FeatureNotSupportedException
	 *             if the feature is not supported.
	 */
	public static BMailManager getInstance() {
		//[FEATURE_BMAIL_START]//
		if (featureEnabled) {
			if (instance == null) {
				instance = new BMailManagerImpl();
			}
			return instance;
		} else
		//[FEATURE_BMAIL_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_BMAIL);
		}
	}

	/**
	 * Add a BMail Status Listener. This is used for listening to notifications
	 * related to change in status of BMails.
	 *
	 * @param bmobj
	 *            - {@link BMailStatusListener} object
	 */
	public abstract void addBMailListener(BMailStatusListener bmobj);

	/**
	 * Remove an already registered BMail Status Listener
	 *
	 * @param bmobj
	 *            - {@link BMailStatusListener} object
	 */
	public abstract void removeBMailListener(BMailStatusListener bmobj);

	/**
	 * Returns an iterator containing a FILTERED list of BMails from STB BMail
	 * Storage. The {@link com.nds.epg.videoguard.BmailList} object obtained may
	 * become obsolete after a new BMail notification is sent. So it is
	 * recommended that any old BmailList object should be discarded and a new
	 * one created each time BMail status has changed.
	 *
	 * @param bmfobj
	 *            - BmailFilter.
	 * @return - On successful completion a valid B-Mail list.
	 * @throws BmailException
	 *             Exception will be thrown if this API is unable to create the
	 *             list. Reason for failure may be mask criteria does not match
	 *             etc.
	 */
	public abstract BmailList getBMailList(BmailFilter bmfobj)
			throws BmailException;

	/**
	 * Returns the total number of BMails from STB BMail Storage .
	 */
	public abstract int getBmailCount();

	/**
	 * Returns the total number of unread BMails from STB BMail Storage.
	 */
	public abstract int getUnreadBmailCount();

	/**
	 * Returns the total number of urgent BMailS which are unread from STB BMail
	 * Storage
	 */
	public abstract int getUnreadUrgentBmailCount();

}
