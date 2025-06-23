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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  GirgitDiagnostics.java
 *  Author              :  Venkatag
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

/**
 * The <code>GirgitDiagnostics</code> interface provides methods to get the
 * diagnostics information related to the girgit Config and girigt skin diganostics
 */
public interface GirgitDiagnostics {
	/**
	 *   Skin status Invalid
	 */
	public static final int SKIN_STATUS_INVALID = 0;

	/**
	 *   Skin status Applied
	 */
	public static final int SKIN_STATUS_APPLIED = 1;

	/**
	 *   Skin status Pending
	 */
	public static final int SKIN_STATUS_PENDING = 2;

	/**
	 *   Skin type BaseTheme
	 */
	public static final int SKIN_TYPE_BASE_THEME = 0;

	/**
	 *   Skin type BaseDU
	 */
	public static final int SKIN_TYPE_BASE_DU = 1;

	/**
	 *   Skin type Derived Theme
	 */
	public static final int SKIN_TYPE_DERIVED_THEME = 2;

	/**
	 *   Skin type Derived Theme DU
	 */
	public static final int SKIN_TYPE_THEME_DU = 3;


	/**
	 * Get the Girgit Configuration information
	 *
	 * @return an object <code>GirgitConfiguration</code> denoting girgit configuration info
	 */
	public GirgitConfiguration getGirgitConfiguartion();

	/**
	 * Get the list of Girgit skin diganostics persent in the System
	 *
	 * @return an object <code>GirgitSkinDiagnostics</code> denoting girgit skin info
	 */
	public GirgitSkinDiagnostics[] getSkinDiagnostics();

}

