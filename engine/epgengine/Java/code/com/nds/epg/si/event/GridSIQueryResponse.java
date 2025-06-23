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
 *  Task/Module Name    :  com.nds.epg.si.event									*
 *  File Name           :  GridSIQueryResponse.java                				*
 *  Author              :  Dipankar Dey                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Generic Grid SI Query Response object				*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 * 																				*
 * 																				*
 *  																			*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si.event;

import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.SIQueryResponse;

/**
 * This interface provides the Grid data, which application has to get this
 * object through SIManager.
 * 
 */
public interface GridSIQueryResponse extends SIQueryResponse {

	/**
	 * Method to get the GRID data, from the response of GRID si query. GRID
	 * data includes list of services and for individual services the list of
	 * events.
	 * 
	 * @return GridSIData consist of service and event informations.
	 */
	public GridSIData getGridData() throws DataNotAvailableException;
}
