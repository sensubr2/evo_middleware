/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.epg.user
 *  File Name           :  WishListItem.java
 *  Author              :  SunilKumar R
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.user;

import com.nds.epg.appbase.Locator;

/**
 * <code>WishListItem</code> provides interface to application to access the
 * information related to the content's which user is interested in.
 * 
 * <p>
 * <b>NOTE:</b> WishListItem holds the <code> LOCATOR </code>, using which
 * content unique identifiers can be extracted and the detailed information can
 * be retrieved on demand from the server.
 * </p>
 */
public interface WishListItem {

	/**
	 * Method to get the <code> Locator </code> containing content identifiers,
	 * from which the wished content can be fetched.
	 * 
	 * @return the <code> Locator </code>, which uniquely identifies a content.
	 */
	public Locator getLocator();
}
