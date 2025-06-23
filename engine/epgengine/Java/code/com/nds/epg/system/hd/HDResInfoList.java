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
 *  File Name           :  DVBEventList.java              						*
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
 *  $Revision:   1.0  $$Author:   adityaa  $$Date:   Jun 05 2007 17:01:26  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.hd;

import com.nds.epg.appbase.ListIterator;

/**
 * <p>
 * <code>HDResInfoList</code> is the resolution list interface for retrieving the
 * list of supported resolutions for a HD Port. The HDResInfo objects are added to
 * this list after retreiving the resolution info. The Application should access
 * the HDResInfo object to get details about the supported resolutions.
 * </p>
 */
public interface HDResInfoList extends ListIterator{

}

