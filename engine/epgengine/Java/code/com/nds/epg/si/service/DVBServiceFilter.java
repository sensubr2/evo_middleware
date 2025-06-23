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
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  DVBServiceFilter.java             					*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   rajeshj  $$Date:   14 Jun 2007 13:22:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.service;

import com.nds.core.epg.si.service.DVBServiceFilterImpl;
import com.nds.epg.servicequery.EnhancedServiceFilter;

/**
 * <p>
 * <code>DVBServiceFilter</code> is the Service Filter interface for the DVB
 * Service database.
 * </p>
 * 
 * <p>
 * DVB Service Filter will provide the various types of service filtering
 * functionality for the DVB SI Database.
 * </p>
 */
public abstract class DVBServiceFilter extends EnhancedServiceFilter {

	/**
	 * Creates the service filter object. Note: The application should set the
	 * required filter values, to create a service filter with a valid filter.
	 */
	static public ServiceFilter getDVBServiceFilter() {
		return new DVBServiceFilterImpl();
	}
}
