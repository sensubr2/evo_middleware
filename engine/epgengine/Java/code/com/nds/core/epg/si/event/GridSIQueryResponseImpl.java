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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.si.event							*
 *  File Name           :  GridSIQueryResponseImpl.java            				*
 *  Author              :  Dipankar Dey                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Generic Grid Response object    						*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 * 																				*
 * 																				*
 *  																			*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.si.event;

import com.nds.core.epg.si.SIQueryResponseImpl;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.event.GridSIData;
import com.nds.epg.si.event.GridSIQueryResponse;

/**
 * This class is internal to VM and provides the implementation of GridSIQueryResponse. While querying
 * for the Grid data application has to get this object through SIManager.
 * 
 */
public class GridSIQueryResponseImpl extends SIQueryResponseImpl implements
		GridSIQueryResponse {

	public GridSIQueryResponseImpl(final int queryHandle) {
		super(queryHandle);
	}

	public GridSIData getGridData() throws DataNotAvailableException {
		return new GridSIDataImpl(super.queryHandle);
	}
}
