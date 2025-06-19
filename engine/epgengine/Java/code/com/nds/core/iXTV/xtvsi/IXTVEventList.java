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
 *  Project Name        :  NDS Core EPG Engine                                             	*
 *  Task/Module Name    : com.nds.core.iXTV.xtvsi									*
 *  File Name           :  iXTVEventList.java              						*
 *  Author              :                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         : Event list interface for the list of XTV Events          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 16:28:56  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
import com.nds.core.si.event.IEventList;

/**
 * <p>
 * <code>IXTVEventList</code> is the Event list interface for the list of XTV
 * Events retrieved from the PVR database.
 * </p>
 */
public interface IXTVEventList extends IEventList {

	/**
	* Return the number of elements int the list.
	*
	* @return the number of elements int the list.
	*/
	public int size();

}
//[FEATURE_IXTV_END]//


