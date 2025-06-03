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
 *  File Name           :  EventListImpl.java          							*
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
 *  $Revision:   1.5  $$Author:   ramarajb  $$Date:   Apr 27 2006 12:47:42  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.droid.app.testcases.Animagik;

import java.util.NoSuchElementException;
import java.util.Vector;

import com.nds.epg.appbase.InvalidLocatorException;

/**
 * <p>
 * <code>EventListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>EventListImpl</code> will implements the <code>EventList</code>
 * interface.
 * </p>
 */
public class ImageList extends Vector  {
	/**
	 * @see EventList <code>EventList</code> for more information.
	 */
	public void addImageObj(Object obj) {

		try {
			
		super.addElement(obj);
			} catch ( Exception e)
				{
					System.out.println(" imagelist add exception ");
				}

	}


}
