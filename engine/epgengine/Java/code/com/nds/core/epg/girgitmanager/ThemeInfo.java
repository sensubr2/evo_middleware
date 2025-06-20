/********************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  GirgitManager                                       	*
 *  Task/Module Name    :  com.nds.core.epg.girgitmanager						*
 *  File Name           :  ThemeInfo.java              							*
 *  Author              :  Venkata G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     	$$Author:     	$$Date:    								$ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.girgitmanager;

import com.nds.epg.appbase.JNI;

/**
 * ThemeInfo gives about a theme in the theme catalog such as Theme Name, Theme Preview File Path
 * and theme applied status and skin loader object to load /unload the theme.
 */

public class ThemeInfo {

	private SkinLoader   sLoader;
	private String       themeName;
	private String       previewFileName;
	private int          isBase;
	private int          isActive;

	ThemeInfo() {
		this.sLoader = new SkinLoader();
		this.isActive = JNI.FALSE;
		this.isBase   = JNI.FALSE;
	}

	/**
	 * Gets the Theme Name.
	 *
	 * @return Theme Name
	 *
	 */
	public String getThemeName() {
		return this.themeName;
	}

	/**
	 * Gets the theme preview file path,
	 * This should be used by application to fetch the preview image
	 *
	 * @return the theme preview file path
	 */
	public String getThemePreviewFilePath() {
		return this.previewFileName;
	}

	/**
	 * Gets whether the current theme is applied or not
	 *
	 * @return boolean value to indicate whether Theme already loaded or not.
	 *
	 */
	public boolean isActive() {
		return (this.isActive == JNI.TRUE) ? true : false;
	}

	/**
	 * Gets whethere the current theme is Base theme or not.
	 *
	 * @return boolean value to indecate the base theme or ot
	 *
	 */
	 public boolean isBase()
	{
		return (this.isBase == JNI.TRUE) ? true : false;
	}

	/**
	 * Gets the SkinLoader from the ThemeInfo.
	 *
	 * @return SkinLoader {@link com.nds.core.epg.girgitmanager.SkinLoader}
	 *
	 */
	public SkinLoader getLoader() {
		return this.sLoader;
	}
}

