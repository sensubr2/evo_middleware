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
 *  File Name           :  LanguagePackInfo.java              							*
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
 * LanguagePackInfo gives about a LanguagePack in the LanguagePack catalog such as LanguagePack Name, 
 * and LanguagePack applied status and skin loader object to load /unload the theme.
 */

public class LanguagePackInfo {

	private SkinLoader   sLoader;
	private String       languagePackName;
	private String       languageCode;
	private int          imageMirrorType;
	private int          isActive;	
	
	LanguagePackInfo() {
		this.sLoader = new SkinLoader();
		this.imageMirrorType = 0;
	}

	/**
	 * Gets the LanguagePack Name.
	 *
	 * @return LanguagePack Name
	 *
	 */
	public String getLanguagePackName() {
		return this.languagePackName;
	}

	/**
	* To get Lnaguage code for the Language Pack.
	*
	* @return ISO languageCode 
	*/
	public String getLanguage() {
		return this.languageCode;
	}

	/**
	 * Gets whether the image mirror type for the language
	 *
	 * @return image mirror type.
	 *
	 */
	public int getImageMirrorType() {
		return this.imageMirrorType;
	}

	/**
	 * Gets whether the current LP is applied or not
	 *
	 * @return boolean value to indicate whether LP already loaded or not.
	 *
	 */
	public boolean isActive() {
	    return (this.isActive == JNI.TRUE) ? true : false;
	}

    /**
     * Gets the SkinLoader from the LanguagePackInfo.
	 *
	 * @return SkinLoader {@link com.nds.core.epg.girgitmanager.SkinLoader}
	 *
	 */
	public SkinLoader getLoader() {
		return this.sLoader;
	}
}

