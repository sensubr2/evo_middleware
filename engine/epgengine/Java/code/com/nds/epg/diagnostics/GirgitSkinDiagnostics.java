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
 *  File Name           :  GirgitSkinDiagnostics.java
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
 * The <code>GirgitSkinDiagnostics</code> interface provides methods to get the
 * diagnostics information related to girigt skin diganostics
 */
public interface GirgitSkinDiagnostics {
	/**
	 *	Get the Skin Staus (Applied /pending)
	 */
	public int getSkinStatus();

	/**
	 *	Get the Skin Type (BASE /DU /Theme)
	 */
	public int getSkinType();

	/**
	 *	Get the Version of the Skin
	 */
	public int getCfgVersion();

	/**
	 *	Get the Girgit action of the Skin
	 */
	public int getGirgitAction();

	/**
	 *  Get the Update Mode of the Skin
	 */
	public int getUpadteMode();

	/**
	 *	Get the start time of the Skin
	 */
	public int getStartTime();


	/**
	 *	Get the end time of the Skin
	 */
	public int getEndTime();


	/**
	 *	Get the Applied time of the Skin
	 */
	public int getAppliedTime();

	/**
	 *	Get the Modified resolution of the Skin
	 */
	public int getResolutionsModified();


	/**
	 *	Get the acquired resolutions of the Skin
	 */
	public int getResolutionsAcquired();


	/**
	 *	Get the persisted resolutions of the Skin
	 */
	public int getResolutionsPersisted();

}

