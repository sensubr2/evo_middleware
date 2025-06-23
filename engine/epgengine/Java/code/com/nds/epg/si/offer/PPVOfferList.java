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
 *  Task/Module Name    :  com.nds.epg.si.offer								*
 *  File Name           :  PPVOfferList.java                   						*
 *  Author              :  Amit Goel                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  PPV Offer List maintaining collection of PPVOffer objects       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:   May 03 2007 16:50:14  $ 	
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.offer;

import com.nds.epg.appbase.ListIterator;

/**
* This is an interface <code> PPVOfferList</code> to maintain the list of offers associated with an 
* event, program or package. It extends ListIterator to provide navigation in the list. 
* This list contains the objects of type <code>PPVOffer</code> 
* The first element of the list (i.e. at index 0) will always be the base offer. 
*/

public interface PPVOfferList extends ListIterator
{

	
}


