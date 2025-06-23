/* ***************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  package com.nds.core.epg.si;
 *  File Name           :  MosaicInfoImpl.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.4  $Author:   dipankard  $Date:   Apr 3, 2006 2:32:50 PM
 *
 ******************************************************************************/
//[FEATURE_MOSAIC_START]//
package com.nds.core.epg.si.service;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.MosaicCellList;
import com.nds.epg.si.service.MosaicServiceInfo;
import com.nds.epg.si.service.ServiceLocator;

/**
 * <p>
 * <code>MosaicServiceInfoImpl</code> is an implementation of
 * MosaicServiceInfoe.
 * </p>
 */
public class MosaicServiceInfoImpl implements MosaicServiceInfo {
	/**
	 * Mosaic service locator.
	 */
	private Locator locator = null;

	/**
	 * Number of horizontal blocks.
	 */
	private byte numberOfHorizontalCells;

	/**
	 * Number of vertical blocks.
	 */
	private byte numberOfVerticalCells;

	/**
	 * Is entry point mosaic.
	 */
	private boolean isEntryPt;

	/**
	 * Create the Mosaic Service Info using the service locator
	 * 
	 * @param loc
	 *            is the Service locator represents the DVB service.
	 * @throws InvalidLocatorException
	 */
	public MosaicServiceInfoImpl(final ServiceLocator loc) throws InvalidLocatorException {
		locator = new DVBServiceLocatorImpl(loc);
		if (natMosaicInit(this) != 0) {
			throw new InvalidLocatorException(0,
					"Mosaic Infrastructure not created !!");
		}
	}

	/**
	 * @see MosaicServiceInfo for more information.
	 */
	public byte getNumberOfHorizontalCells() {
		return numberOfHorizontalCells;
	}

	/**
	 * @see MosaicServiceInfo for more information.
	 */
	public byte getNumberOfVerticalCells() {
		return numberOfVerticalCells;
	}

	/**
	 * @see MosaicServiceInfo for more information.
	 */
	public boolean isEntryPoint() {
		return isEntryPt;
	}

	/**
	 * @see MosaicServiceInfo for more information.
	 */
	public MosaicCellList getMosaicCellList() throws InvalidServiceException {
		try {
			return new MosaicCellListImpl(locator);
		} catch (InvalidLocatorException e) {
			throw new InvalidServiceException(0, "Invalid Service");
		}
	}

	/**
	 * Creates the mosaic information casch is native and populate the
	 * properties of Mosaic Service information class.
	 * 
	 * @return -- on success returns non zero value.
	 */
	 private static native int natMosaicInit(
			MosaicServiceInfoImpl mosaicServiceInfoImpl);
}
//[FEATURE_MOSAIC_END]//
