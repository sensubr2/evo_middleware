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
 *  File Name           :  MosaicCellImpl.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $Author:   dipankard  $Date:   Apr 3, 2006 2:30:31 PM
 *
 ******************************************************************************/
//[FEATURE_MOSAIC_START]//
package com.nds.core.epg.si.service;

import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.service.MosaicCell;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.appbase.JNI;

/**
 * <p>
 * <code>MosaicCellImpl</code> is an implementation of MosaicCell.
 * </p>
 */
public class MosaicCellImpl implements MosaicCell {

	/**
	 * Mosaic service locator.
	 */
	private Locator mosaicServiceLocator = null;

	/**
	 * Cell linkage locator
	 */
	private DVBEventLocator locator = null;

	/**
	 * X co-ordinate position interms of block(s)
	 */
	private int x = -1;

	/**
	 * Y co-ordinate position interms of block(s)
	 */
	private int y = -1;

	/**
	 * Height interms of block(s)
	 */
	private int height = -1;

	/**
	 * Width interms of block(s)
	 */
	private int width = -1;

	/**
	 * Linkage type
	 */
	private int linkageType = -1;

	/**
	 * Presentation type
	 */
	private int presentationType = -1;

	/**
	 * Logical cell ID
	 */
	private int mosaicId = -1;

	/**
	 * Create the MosaicCell using the mosaic service locator
	 * 
	 * @param mosaicServiceLocator
	 *            is the Service locator represents the Mosaic service.
	 * @param mosaicId
	 *            Mosaic logical cell id
	 * @throws InvalidLocatorException
	 */
	public MosaicCellImpl(final Locator mosaicServiceLocator, final int mosaicId)
			throws InvalidLocatorException {
		this.mosaicServiceLocator = new DVBServiceLocatorImpl(mosaicServiceLocator);	
		this.locator = new DVBEventLocatorImpl();
		this.mosaicId = mosaicId;
		if (natGetMosaicCell(mosaicServiceLocator, mosaicId, this) < 0) {
			throw new InvalidLocatorException(0, "Invalid locator");
		}
	}

	/**
	 * @see MosaicCell for more information.
	 */
	public byte getX() {
		return (byte) x;
	}

	/**
	 * @see MosaicCell for more information.
	 */
	public byte getY() {
		return (byte) y;
	}

	/**
	 * @see MosaicCell for more information.
	 */
	public byte getHeight() {
		return (byte) height;
	}

	/**
	 * @see MosaicCell for more information.
	 */
	public byte getWidth() {
		return (byte) width;
	}

	/**
	 * @see MosaicCell for more information.
	 */
	public int getLogicalCellID() {
		return mosaicId;
	}

	/**
	 * @see MosaicCell for more information.
	 */
	public int getLinkageType() {
		return linkageType;
	}

	/**
	 * @see MosaicCell for more information.
	 */
	public int getPresentationType() {
		return presentationType;
	}

	/**
	 * @see MosaicCell for more information.
	 */
	public Locator getLocator() {
		return this.locator;
	}

	/**
	 * @see MosaicCell for more information.
	 */
	public void onFocus() throws DataNotAvailableException {
		if (natSetMosiacCellComponent(this.mosaicServiceLocator, this.mosaicId) == JNI.ERROR) {
			throw new DataNotAvailableException(0);
		}
	}

	/**
	 * Creates the logical cell corresponding to the id
	 *
	 * @param mosaicServiceRef --- represents the mosaic service locator.
	 * @param id --- Mosaic Cell id
	 * @param mCell --- Mosaic logical cell
	 * @return
	 */
	 private static native int natGetMosaicCell(Locator mosaicServiceRef,
			int id, MosaicCellImpl mCell);

	/**
	 * Method will replace current running service
	 * component(audio,video,subtitle...) with on focused component tag in
	 * current service. Index will be considered as component tag.
	 * 
	 * @param mosaicServiceRef
	 *            Service reference represents the Mosaic service.
	 * @param logicalCellId
	 *            Mosaic logical cell id
	 */
	private static native int natSetMosiacCellComponent(
			Locator mosaicServiceRef, int logicalCellId);
}
//[FEATURE_MOSAIC_END]//

