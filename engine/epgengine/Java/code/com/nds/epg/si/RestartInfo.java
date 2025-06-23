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
 *  Task/Module Name    :  com.nds.epg.si.                  					*
 *  File Name           :  RestartInfo.java	   		  	        				*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  RestartInfo Interface								*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si;

/**
 * <p>
 * <code>RestartInfo</code> Interface provides information about restart
 * capability for a service and Event.
 * 
 * </p>
 */
public interface RestartInfo {
	/**
	 * Method gives information that restart functionality is Supported for this
	 * Service/Event or not.
	 * 
	 * @return true if restart functionality is supported else false.
	 */
	boolean isSupported();
}
