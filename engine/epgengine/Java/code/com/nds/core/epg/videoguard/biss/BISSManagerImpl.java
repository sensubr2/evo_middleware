/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.biss								*
 *  File Name           :  BISSManagerImpl.java     							*
 *  Author              :    Baskar. A											*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Manager for BISS Module			          			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   baskara  $$Date:   Aug 20 2007 15:28:56  $ 	*
 *                                                                             	*
 ****************************************************************************** */

//[FEATURE_BISS_START]//
package com.nds.core.epg.videoguard.biss;

import java.util.Vector;

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.biss.BISSConfig;
import com.nds.epg.videoguard.biss.BISSConfigFilter;
import com.nds.epg.videoguard.biss.BISSConfigList;
import com.nds.epg.videoguard.biss.BISSManager;
import com.nds.epg.videoguard.biss.BISSStatusListener;

public class BISSManagerImpl extends BISSManager {

	/**
	 * Handler for BISS status events.
	 */
	private BISSStatusHandler bissStatusHandler = null;

	/**
	 * private internal class for BISS status events.
	 */
	private class BISSStatusHandler {

		/**
		 * Vector for BISS Messages listener.
		 */
		private Vector notifyBISSStatusListenerList = null;

		/* first method: call back method for the native layer */
		public void event(final int status) {
			for (int i = 0; i < notifyBISSStatusListenerList.size(); i++) {
					((BISSStatusListener) notifyBISSStatusListenerList.elementAt(i))
							.notifyBISSStatus(status);
			}
		}

		/**
		 * Default constructor.
		 *
		 */
		public BISSStatusHandler() {
			notifyBISSStatusListenerList = new Vector(0, 5);
		}

		private boolean isAlreadyRegistered(final BISSStatusListener appListener) {
			boolean alreadyRegisterd = false;
			BISSStatusListener listener = null;

			for (int i = 0; i < notifyBISSStatusListenerList.size(); i++) {
				listener = (BISSStatusListener) (notifyBISSStatusListenerList
						.elementAt(i));

				if (appListener.equals(listener)) {
					alreadyRegisterd = true;
					break;
				}
			}
			return alreadyRegisterd;
		}

		/*
		 * Method to register the listener for handling BISS status events.
		 */
		public void addBISSStatusListener(final BISSStatusListener listener) {
			if (isAlreadyRegistered(listener) == false) {
				if (notifyBISSStatusListenerList.size() == 0) {
					natSetBISSStatusCallback(bissStatusHandler);
				}
				notifyBISSStatusListenerList.addElement(listener);
			}
		}

		/*
		 * Method to de-register the listener for handling BISS status events.
		 */
		public void removeBISSStatusListener(BISSStatusListener listener) {
			if (notifyBISSStatusListenerList.size() > 0) {
				notifyBISSStatusListenerList.removeElement(listener);
				if (notifyBISSStatusListenerList.size() == 0) {
					natSetBISSStatusCallback(null);
				}
			}
		}
	}

	public BISSManagerImpl() {
		bissStatusHandler = new BISSStatusHandler();
	}

	public void registerBISSStatusListener(BISSStatusListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}
		bissStatusHandler.addBISSStatusListener(listener);
	}

	public void deRegisterBISSStatusListener(BISSStatusListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}
		bissStatusHandler.removeBISSStatusListener(listener);
	}

	public BISSConfigList getBISSConfigList(final BISSConfigFilter filter)
			throws PersistentStoreException {
			if (filter == null) {
				throw new IllegalArgumentException();
			}
		return new BISSConfigListImpl(filter);
	}

	public void commitBISSConfigList(final BISSConfigList list)
			throws PersistentStoreException {
		if (list == null) {
			throw new IllegalArgumentException();
		}
		final BISSConfig[] bissConfigArray = ((BISSConfigListImpl) list)
				.getBissConfigArray();
		final BISSConfigFilter bissFilter = ((BISSConfigListImpl) list)
				.getBissConfigListFilter();

		((PersistentStoreManagerImpl) PersistentStoreManagerImpl.getInstance())
				.commitBissConfigList(bissConfigArray, bissFilter);
	}

	public int getDecodingServiceBISSStatus() {
		return natGetBISSStatus();
	}

	private static native void natSetBISSStatusCallback(BISSStatusHandler handler);

	private static native int natGetBISSStatus();

}
//[FEATURE_BISS_END]//
