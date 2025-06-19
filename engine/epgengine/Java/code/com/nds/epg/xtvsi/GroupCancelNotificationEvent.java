/* ******************************************************************************
 *           Copyright (c) 2006       : CISCO              		             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  GroupCancelNotificationEvent.java	       			*
 *  Author              :  Guruprasad Jois                                      *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with information about group		*
 *  					   event cancel									      	*
 *                      :                                                      	*
 *                                                                             	*
 *******************************************************************************/

package com.nds.epg.xtvsi;

import com.nds.epg.appbase.Locator;

/**
 * Interface provides the information about group event cancel.
 */

public interface GroupCancelNotificationEvent  {
	/**
	 * Returns the locator of the Group Event which got deleted.
	 *
	 * @return {@link Locator}
	 */
	public Locator getLocator();
}
