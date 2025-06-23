/* ******************************************************************************
 *           Copyright (c) 2018       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.syshistory								*
 *  File Name           :  SysHistoryReader.java    			   						    *
 *  Author              :  uvaraja pandian                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with syshistory reader        	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.syshistory;

/**
 * <p>
 * <code>SysHistoryReader</code> interface used to read the written history from
 * the device.
 * </p>
 */
public abstract class SysHistoryReader {

	/**
	 * Method will create the filter with default values and return the filter
	 * object, please refer {@link SysHistoryReadFilter}.
	 *
	 * User can modify the filter and set again using {@link #setFilter}
	 *
	 * @return filter
	 *
	 */
	public abstract SysHistoryReadFilter getFilter();

	/**
	 * Method to fetch the record from the configured path.
	 *
	 * @param linesRequired
	 *            No of lines to be fetched
	 *
	 * @return record Returns the fetched array of records
	 *
	 * @throws IllegalArgumentException
	 *             when linesRequired is invalid.
	 *
	 * @throws SysHistoryException
	 *             {@link SysHistoryException#NOT_OK} when failed to fetch.
	 */
	public abstract Record[] fetchRecord(int linesRequired) throws SysHistoryException;

	/**
	 * Method to close the current reader instance.
	 *
	 * @throws SysHistoryException
	 *             {@link SysHistoryException#NOT_OK} when failed to close.
	 */
	public abstract void close() throws SysHistoryException;

	/**
	 * Method to set the position for fetching the record.
	 *
	 * @param position
	 *            position {@link SysHistoryManager#RECORD_FETCH_POSITION_BEGIN},
	 *            {@link SysHistoryManager#RECORD_FETCH_POSITION_CURRENT},
	 *            {@link SysHistoryManager#RECORD_FETCH_POSITION_END}
	 *
	 * @throws IllegalArgumentException
	 *             when position is invalid.
	 */
	public abstract void setPosition(int position);

	/**
	 * Method to set the direction from which the record should be fetched.
	 *
	 * @param direction
	 *            direction {@link SysHistoryManager#RECORD_FETCH_DIRECTION_NEXT},
	 *            {@link SysHistoryManager#RECORD_FETCH_DIRECTION_PREVIOUS}
	 *
	 * @throws IllegalArgumentException
	 *             when direction is invalid.
	 */
	public abstract void setDirection(int direction);

	/**
	 * Method to set the filter object, please refer {@link SysHistoryReadFilter}.
	 * If the filter object is not set, the default values will be used as mentioned
	 * in the {@link SysHistoryReadFilter}
	 *
	 * @param filter
	 *            filter object
	 *
	 * @throws IllegalArgumentException
	 *             when filter is invalid.
	 */
	public abstract void setFilter(SysHistoryReadFilter filter);

	/**
	 * Method to get the position.
	 *
	 * @return position {@link SysHistoryManager#RECORD_FETCH_POSITION_BEGIN},
	 *         {@link SysHistoryManager#RECORD_FETCH_POSITION_CURRENT},
	 *         {@link SysHistoryManager#RECORD_FETCH_POSITION_END}
	 *
	 */
	public abstract int getPosition();

	/**
	 * Method to get the direction.
	 *
	 * @return direction {@link SysHistoryManager#RECORD_FETCH_DIRECTION_NEXT},
	 *         {@link SysHistoryManager#RECORD_FETCH_DIRECTION_PREVIOUS}
	 */
	public abstract int getDirection();



}
