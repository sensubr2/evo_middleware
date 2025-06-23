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
 *  Project Name        :  NDS Core EPG Engine                                            	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi								*
 *  File Name           :  IXTVEventFilter.java              					*
 *  Author              :                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         : interface for the XTV Event Filter	       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   ramarajb  $$Date:   Dec 30 2006 15:48:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
import com.nds.core.iXTV.xtvsi.internal.IXTVEventFilterImpl;
import com.nds.core.si.event.IEventFilter;

/**
 * <code>IXTVEventFilter</code> provides an interface for the XTV Event Filter
 * that is to be set while retrieving the XTV Events from PVR database.
 */
public abstract class IXTVEventFilter implements IEventFilter {

	/**
	 * Method returns the instance of Event Filter with default value.
	 *
	 * @return IEventFilter Object {@link com.nds.core.si.event.IEventFilter }
	 */
	static public IEventFilter getXTVEventFilter() {
		return (IEventFilter) (new IXTVEventFilterImpl());
	}

	/**
	 * Method to get the xtv event list filter type, which has been set by
	 * application.
	 *
	 * @return xtvFilterType.
	 * @see com.nds.core.iXTV.xtvsi.ISortType
	 *
	 */
	public abstract int getXTVFilterType();

	/**
	 * Method sets the xtv event list filter.
	 *
	 * @param xtvFilterType takes the values of {@link com.nds.core.iXTV.xtvsi.IXTVFilterType}
	 */
	public abstract void setXTVFilterType(int xtvFilterType);

	/**
	* Method to set the UCRID to get the XTV event list.
	* This is used to find xtv event for given UCRID
	*
	* @param UCRID
	*				UCRID value to find relevant xtv event
	* @param checkUCRIDExpiry
	*				check the expiry of UCRID
					TRUE: filter out the XTV event of expired UCRID
					FALSE: don't check for expiry of UCRID
	*
	* @throws IllegalArgumentException
	*/

	public abstract void setUCRID(long UCRID, boolean checkUCRIDExpiry)
								throws IllegalArgumentException;

	/**
	 * Method to get the UCRID which has been set by app.
	 *
	 * @return UCRID.
	 */
	public abstract long getUCRID();



}
//[FEATURE_IXTV_END]//


