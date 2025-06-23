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
 *  Task/Module Name    :  com.nds.epg.syshistory		         *
 *  File Name           :  SysHistoryReaderImpl.java    			       *
 *  Author              :  uvaraja pandian                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementation class for SysHistoryReader       	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system.syshistory;

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.syshistory.Record;
import com.nds.epg.system.syshistory.SysHistoryException;
import com.nds.epg.system.syshistory.SysHistoryManager;
import com.nds.epg.system.syshistory.SysHistoryReadFilter;
import com.nds.epg.system.syshistory.SysHistoryReader;

/**
 * <p>
 * <code>SysHistoryReaderImpl</code> implements the SysHistoryReader class
 * </p>
 */
public class SysHistoryReaderImpl extends SysHistoryReader {
	private SysHistoryReadFilter filter;
	private String clientName;
	private long readHandle;
	private int position;
	private int direction;

	public SysHistoryReaderImpl(String clientName) throws SysHistoryException {
		filter = new SysHistoryReadFilterImpl();
		filter.setBaseSeverity(SysHistoryManager.RECORD_SEVERITY_TYPE_INFO);
		this.clientName = new String(clientName);
		position = SysHistoryManager.RECORD_FETCH_POSITION_BEGIN;
		direction = SysHistoryManager.RECORD_FETCH_DIRECTION_NEXT;

		final int ret = natFetchStart();
		if(ret != SysHistoryManager.API_STATUS_SUCCESS) {
			throw new SysHistoryException(ret);
		}
	}

	public void setPosition(int position) {
		this.position = position;
	}

	public void setDirection(int direction) {
		this.direction = direction;
	}

	public void setFilter(SysHistoryReadFilter filter) {
		this.filter.setBaseSeverity(filter.getBaseSeverity());
	}

	public Record[] fetchRecord(int linesRequired) throws SysHistoryException {
		if ( linesRequired <= 0 ){
			throw new IllegalArgumentException();
		}
		Record[] recordInfo = new Record[0];
		final int availableCount = natGetRecordCount(linesRequired);
		if (availableCount > 0) {
			recordInfo = new Record[availableCount];
			for (int i = 0; i < availableCount; i++) {
				recordInfo[i] = new Record();
			}

			final int status = natFetchRecord(recordInfo);
			if (status != SysHistoryManager.API_STATUS_SUCCESS && status != SysHistoryManager.API_STATUS_DISCONTINUITY) {
				throw new SysHistoryException(status);
			}
		}
		return recordInfo;
	}

	public void close() throws SysHistoryException {
		final int ret = natFetchStop();
		if(ret != SysHistoryManager.API_STATUS_SUCCESS) {
			throw new SysHistoryException(ret);
		}
	}

/**
	 * Method to get the position.
	 *
	 * @return position
	 *            {@link SysHistoryManager#RECORD_FETCH_POSITION_BEGIN},
	 *            {@link SysHistoryManager#RECORD_FETCH_POSITION_CURRENT},
	 *            {@link SysHistoryManager#RECORD_FETCH_POSITION_END}
	 *
	 */
	public int getPosition() {
		return position;
	}

	/**
	 * Method to get the direction.
	 *
	 * @return direction
	 *            {@link SysHistoryManager#RECORD_FETCH_DIRECTION_NEXT},
	 *            {@link SysHistoryManager#RECORD_FETCH_DIRECTION_PREVIOUS}
	 */
	public int getDirection() {
		return direction;
	}

	/**
	 * Method to get the filter object, please refer {@link SysHistoryReadFilter}.
	 *
	 * @return filter
	 *
	 */
	public SysHistoryReadFilter getFilter() {
		SysHistoryReadFilter filterObj = new SysHistoryReadFilterImpl();
		filterObj.setBaseSeverity(filter.getBaseSeverity());
		return filterObj;
	}

	private native int natFetchStart();
	private native int natFetchRecord(Record[] lineObj);
	private native int natFetchStop();
	private native int natGetRecordCount(int reqdLine);

}
