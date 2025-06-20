/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             						*
 *                                                                             									*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       					*
 * without whose prior written permission its contents must not be published,  					*
 * adapted or reproduced in any form or disclosed or issued to any third party.				*
 ********************************************************************************
 *                                                                             									*
 *  Project Name        		:  VMEngine                                      							*
 *  Task/Module Name    	:  com.nds.epg.si.event										*
 *  File Name           		:  IPEventLocator.java  										*
 *  Author              		:  Kirti Kitekar                            								*
 *  Originated          		:							                  					*
 *                                                                             									*
 *  Description         		:  Interface to deal with various SI module						*
 *                                                                            									*
 *                                                                             									*
 ********************************************************************************
 *                                                                             									*
 *  Last Modification  (Ref. PVCS for Modification History)                    						*
 *  -------------------------------------------------------                    			*
 *  $Revision:   1.0  $$Author:   KirtiK  $$Date:   Oct 12 2007   $ 							*
 *                                                                             									*
 ****************************************************************************** */

package com.nds.epg.si.event;


/**
 * <p>
 * <code>IPEventLocator</code> provides an interface for the IP Event Locator.
 * </p>
 *
 * <p>
 * It provides methods for the application to get the IP event locator id and
 * the event locator corresponding to the scheduler event.
 * </p>
 */
public interface IPEventLocator extends EventLocator {

	/**
	 * Method returns the Catalog ID from NVRAM PPV History.
	 * 
	 * @return integer that indicates the Asset Catalog ID of the Asset.
	 */
	public int getCatalogID();

	/**
	 * Method returns the Asset Program ID from PPV History.
	 * 
	 * @return integer that indicates the Asset Program ID of the Asset.
	 */
	public int getAssetProgramID();

	/**
	 * Method returns the Asset Program ID. This method maps the asset Id from
	 * integer to long.
	 * 
	 * @return Asset id of the ip event locator on which this method is called.
	 */
	public long getAssetProgramIDEx();
	
	/**
	 * Method to set asset programId. <b>NOTE:</b> In REPG implementation,
	 * schedule query is populating catchup asset of a programId. With this
	 * programId an IPEventLocator is creating by epg with helper API { @link
	 * ContentUtil#getLocator(LocatorCreationParam)}, but asset program Id is
	 * assigned with default value. This method used to override the default
	 * value with catchup asset programId with valid programId.
	 * 
	 */
	public void setProgramId(final int progId);
	

}

