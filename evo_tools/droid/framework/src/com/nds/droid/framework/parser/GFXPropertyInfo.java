/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.framework.testapp.GFXPropertyInfo
 *  File Name           :  GFXPropertyInfo.java
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/

package com.nds.droid.framework.parser;

import com.nds.droid.framework.util.TestLog;

/**
 * GFXPropertyInfo - This class represents the Graphics properties such as
 * BasePath, ScreenCapture etc.
 * 
 * @author uvarajap
 * 
 */

public class GFXPropertyInfo {

	private boolean screenCapture = false;

	private String basePath = "/NDS/config";

	/**
	 * @return the screenCapture
	 */
	public boolean isScreenCaptureEnabled() {
		return screenCapture;
	}

	/**
	 * @param screenCapture
	 *            the screenCapture to set
	 */
	public void setScreenCapture(boolean screenCapture) {
		this.screenCapture = screenCapture;
	}

	/**
	 * @return the basePath
	 */
	public String getBasePath() {
		return basePath;
	}

	/**
	 * @param basePath
	 *            the basePath to set
	 */
	public void setBasePath(String basePath) {
		this.basePath = basePath;
	}

	public void cleanup() {
		if (basePath != null)
			basePath = null;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see java.lang.Object#toString()
	 */

	public String toString() {
		return "PropertyInfo [screenCapture=" + screenCapture + ", basePath="
				+ basePath + "]";
	}
}
