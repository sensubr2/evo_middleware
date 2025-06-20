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
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  BlockMenuItem.java                   		        *
 *  Author              :  Basavanta                                          	*
 *                                                                             	*
 ********************************************************************************/
package com.nds.epg.system;

public interface BlockMenuItem {
	/**
	 * Method returns the block menu ID associated with the
	 * <code>BlockMenuItem</code>.
	 * 
	 * @return the menuID
	 */
	public int getMenuID();
}
