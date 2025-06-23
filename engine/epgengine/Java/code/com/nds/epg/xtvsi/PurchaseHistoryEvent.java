/* ******************************************************************************
 *           Copyright (c) 2011       : NDS                                     *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.xtvsi                                    *
 *  File Name           :  PurchaseHistoryEvent.java                            *
 *  Author              :  Gokulakrishnanr                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :                                                       *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.xtvsi;

/**
 * The Interface Purchase History Event.
 */
public interface PurchaseHistoryEvent {

	/**
	 * Gets the history handle.
	 *
	 * @return the history handle
	 */
	public int getHandle();

	/**
	 * Gets the record count present in current page.
	 *
	 * @return the number of records acquired for the current query.
	 */
	public int getRecordCount();

	/**
	 * Gets the Total record count available in server.
	 * Sample usage: for display purpose in EPG like , 10/100 - 10th item
	 * of total 100 elements.
	 *
	 * @return the total number of records available in server.
	 */
	public int getTotalRecordCount();

	/**
	 * To check wether beginning of record is reached or not.
	 * EPG can request previous page if it is not reached.
	 *
	 * @return true or false
	 */
	public boolean isBeginningOfHistoryReached();

	/**
	 * To check wether end of record is reached or not.
	 * EPG can request next page if it is not reached.
	 *
	 * @return true or false
	 */
	public boolean isEndOfHistoryReached();

	/**
	 * Gets the history info list from STB (local purchase) or Head End
	 * purchase history info
	 * list. <br>
	 * NOTE: Currently only HEP history info is supported. Local purchase
	 * history listing has to be implemented.
	 *
	 * @return the HEPHistoryInfoList
	 *         {@link com.nds.epg.xtvsi.HEPHistoryInfoList}
	 *
	 * @throws HistoryException
	 *             the history exception in case list creation fails.
	 *
	 */
	public abstract HistoryInfoList getHistoryInfoList()
			throws HistoryException;
}