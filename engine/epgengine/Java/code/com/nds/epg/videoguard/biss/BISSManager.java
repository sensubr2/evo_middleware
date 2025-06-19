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
 *  Task/Module Name    :  com.nds.epg.biss										*
 *  File Name           :  BISSManager.java      								*
 *  Author                 :  Baskar. A											*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with BISS module		          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   baskara  $$Date:   Aug 20 2007 15:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard.biss;

//[FEATURE_BISS_START]//
import com.nds.core.epg.videoguard.biss.BISSManagerImpl;
//[FEATURE_BISS_END]//
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * The BISS Manager <code>BISSManager</code> is responsible for managing the
 * Basic Interoperable Scrambling System(BISS) related features.
 */

public abstract class BISSManager {

	/**
	 * The private class instance based on singleton class design pattern.
	 */
	private static BISSManager instance = null;

	/**
	 * Status which indicates that currently tuned service is a BISS service
	 * and the descrambling of its content is in progress.
	 */
	public static final int BISS_STATUS_AUTHORIZATION_IN_PROGRESS = 0;

	/**
	 * Status which indicates that the tuned BISS service is not authorized with
	 * any of the BISS words of the service, i.e, Descrambling of Biss Content
	 * was not successful.
	 */
	public static final int BISS_STATUS_AUTHORIZATION_FAILED = 1;

	/**
	 * Status which indicates that the tuned BISS service is authorized, i,e,
	 * Descrambling of Biss Content is successful.
	 */
	public static final int BISS_STATUS_AUTHORIZATION_SUCCESSFUL = 2;

	/**
	 * Status which indicates that the tuned service is NOT a BISS service.
	 */
	public static final int BISS_STATUS_NONE = 3;

	/**
	 * protected constructor
	 */
	protected BISSManager() {
		/* Default Constructor */
	}

	/**
	 * Method to get the BISSManager instance.
	 *
	 * @return BISSManager Instance
	 *
	 */
	public static BISSManager getInstance() {
		//[FEATURE_BISS_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (instance == null) {
				instance = new BISSManagerImpl();
			}
			return instance;
		} else
		//[FEATURE_BISS_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_BISS);
		}
	}

	/**
	 * Register to listen for BISS related status events. BISS status events can
	 * be of type new biss service or all biss words exhausted.
	 *
	 * @param listener
	 *            <code>BISSStatusListener</code>
	 * @throws InvalidParameterException
	 */
	public abstract void registerBISSStatusListener(BISSStatusListener listener)
			throws InvalidParameterException;

	/**
	 * Deregister the listener for BISS related status events. BISS events can
	 * be of new biss service or all biss words exhausted.
	 *
	 * @param listener
	 *            <code>BISSStatusListener</code>
	 * @throws InvalidParameterException
	 */
	public abstract void deRegisterBISSStatusListener(
			BISSStatusListener listener) throws InvalidParameterException;

	/**
	 * Method to get the list of BISS Config objects depending on the filter set
	 * by EPG.
	 *
	 * @param filter
	 *            {@link BISSConfigFilter} object
	 *
	 * @return BISSConfigList {@link com.nds.epg.videoguard.biss.BISSConfigList}
	 *
	 * @throws PersistentStoreException
	 *             if the object was unable to be retrieved from the persistent
	 *             store.
	 * @throws IllegalArgumentException
	 *             If invalid filter type is set for the BissConfig list.
	 */
	public abstract BISSConfigList getBISSConfigList(final BISSConfigFilter filter)
			throws PersistentStoreException;

	/**
	 * Method to store the BISSConfigList to the persistent store.
	 *
	 * @param BISSConfigList
	 *            {@link com.nds.epg.videoguard.biss.BISSConfigList}
	 *
	 * @throws IllegalArgumentException
	 *             If BISSConfigList object is null.
	 *
	 * @throws PersistentStoreException
	 *             If an error occurred in storage.
	 */
	public abstract void commitBISSConfigList(final BISSConfigList list)
			throws PersistentStoreException;

	/**
	 * Method to get the BISS status of the currently tuned Service. If the
	 * currently tuned Service is NOT a biss service or if status of the biss
	 * service is unknown, then this method will return
	 * {@link #BISS_SERVICE_NONE}. If tuned service is a BISS SERVICE, then the
	 * BISS Status returned will be either {@link #BISS_SERVICE_NOT_AUTHORIZED}
	 * or {@link #BISS_SERVICE_AUTHORIZED} according to the Decoding Status.
	 * 
	 * @return Biss Status. Returns one of the following status.</br>
	 *         {@link #BISS_STATUS_AUTHORIZATION_IN_PROGRESS} - When
	 *         descrambling of tuned Biss service is in progress. </br>
	 *         {@link #BISS_STATUS_AUTHORIZATION_FAILED} - When tuned BISS
	 *         service could not be descrambled. </br>
	 *         {@link #BISS_STATUS_AUTHORIZATION_SUCCESSFUL} - When tuned BISS
	 *         service could be descrambled successfully.</br>
	 *         {@link #BISS_STATUS_NONE}- When tuned service is NOT a BISS
	 *         service.
	 */
	public abstract int getDecodingServiceBISSStatus();
}
