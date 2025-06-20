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
 *  Task/Module Name    :  com.nds.core.epg.videoguard							*
 *  File Name           :  PurchaseOptionList.java	     						*
 *  Author              :  Latish Gianchandani                                 	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   27 Sep 2006 23:19:16  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

import com.nds.epg.appbase.ListIterator;

/**
 * <code>PurchaseOptionList</code> represents the list of purchase options
 * available. This interface provides iteration through all the PurchaseOption
 * objects. PurchaseOptionList is a ListIterator, it supports all the
 * ListIterator functionality.
 * 
 * @see com.nds.epg.videoguard.PurchaseOption
 * 
 */
public interface PurchaseOptionList extends ListIterator {

}