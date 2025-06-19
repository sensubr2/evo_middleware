//[FEATURE_APPSTORE_START]//
/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Java Platform
*  Task/Module Name    :  AppStore - Catalogue Event Interface
*  File Name           :  AppCatalogListener.java
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :  Harsha Wardhana / Mazahir Andaleeb
*
******************************************************************************/

package com.nds.core.appstore;

/**
 * <code>CatalogListener</code> Interface that needs to be implemented by application for getting notifications
 * about page acquisitions
 */

public interface AppCatalogListener{
	/**
	 * Method will be invoked by engine to indicate catalog page acquisition success/failure.
	 * @param event Instance of CatalogSearchEvent class
	 */
	public void catalogEventRecieved(AppCatalogEvent event);
}

//[FEATURE_APPSTORE_END]//
