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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.epg.si.service                  				*
 *  File Name           :  RestartServiceInfo.java	   		  	        		*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  RestartServiceInfo Interface							*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si.service;

import com.nds.epg.si.RestartInfo;

/**
 * <p>
 * <code>RestartServiceInfo</code> Interface provides information about restart
 * capability for a service.Services transmitted through OTT(Over The Top)IP
 * front-end, supports restart functionality and User can perform pause and Jump
 * operation on these services based on depth.
 * </p>
 */
public interface RestartServiceInfo extends RestartInfo {
	/**
	 * Method provides depth of restart functionality in second.
	 * 
	 * @return depth in second.
	 */
	int getDepth();
}
