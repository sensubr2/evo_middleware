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
 *  File Name           :  MosaicCellListImpl.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.4  $Author:   dipankard  $Date:   Apr 3, 2006 2:28:07 PM
 *
 ******************************************************************************/
//[FEATURE_MOSAIC_START]//
package com.nds.core.epg.si.service;

import java.util.NoSuchElementException;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.service.MosaicCell;
import com.nds.epg.si.service.MosaicCellList;

/**
 * <p>
 * <code>MosaicCellListImpl</code> is an implementation of MosaicCellList.
 * </p>
 */
public class MosaicCellListImpl implements MosaicCellList {
	/**
	 * Mosaic service locator.
	 */
	private Locator locator;

	/**
	 * Mosaic Cell Locator
	 */
	private MosaicCellLocator[] mosaicCellLocator = null;

	/**
	 * Current index position
	 */
	private int curIndex = -1;

	/**
	 * Size of the logical mosaic cell list
	 */
	private int size;

	/**
	 * Direction up
	 */
	private static final byte DIR_UP = 1;

	/**
	 * Direction right
	 */
	private static final byte DIR_RIGHT = 2;

	/**
	 * Direction down
	 */
	private static final byte DIR_DOWN = 3;

	/**
	 * Direction left
	 */
	private static final byte DIR_LEFT = 4;

	/**
	 * Create the MosaicCellList using the mosaic service locator
	 * 
	 * @param loc
	 *            is the Service locator represents the Mosaic service.
	 * @throws InvalidLocatorException
	 */
	public MosaicCellListImpl(final Locator locator) throws InvalidLocatorException {

		this.locator = new DVBServiceLocatorImpl(locator);

		size = natCreateMosaicCellList(locator);
		if (size > 0) {
			mosaicCellLocator = new MosaicCellLocator[size];
			for (int i = 0; i < mosaicCellLocator.length; i++) {
				mosaicCellLocator[i] = new MosaicCellLocator();
			}
			size = natGetMosaicCellList(this.locator, mosaicCellLocator);
			if (size <= 0) {
				throw new InvalidLocatorException(0, "Invalid locator");
			}
		}
	}

	/**
	 * @see MosaicCellList for more information.
	 */
	public Object next() throws NoSuchElementException {
		return getMosaicCell(DIR_RIGHT);
	}

	/**
	 * @see MosaicCellList for more information.
	 */
	public Object previous() throws NoSuchElementException {
		return getMosaicCell(DIR_LEFT);
	}

	/**
	 * @see MosaicCellList for more information.
	 */
	public Object up() throws NoSuchElementException {
		return getMosaicCell(DIR_UP);
	}

	/**
	 * @see MosaicCellList for more information.
	 */
	public Object down() throws NoSuchElementException {
		return getMosaicCell(DIR_DOWN);
	}

	/**
	 * @see MosaicCellList for more information.
	 */
	public Object elementAt(final int index) throws NoSuchElementException {
		Object obj = null;
		if ((index < 0) || (index >= mosaicCellLocator.length)) {
			throw new NoSuchElementException();
		}
		try {
			obj = new MosaicCellImpl(locator, mosaicCellLocator[index].cellId);
		} catch (InvalidLocatorException e) {
			throw new NoSuchElementException();
		}

		return obj;
	}

	/**
	 * @see MosaicCellList for more information.
	 */
	public int size() {
		return size;
	}

	/**
	 * @see MosaicCellList for more information.
	 */
	public int getCurrentIndex() {
		return curIndex;
	}

	/**
	 * @see MosaicCellList for more information.
	 */
	public void setCurrentIndex(final int index) throws IndexOutOfBoundsException {
		if ((index < 0) || (index >= mosaicCellLocator.length)) {
			throw new IndexOutOfBoundsException();
		}
		this.curIndex = index;
	}

	/**
	 * @see MosaicCellList for more information.
	 */
	public Object getCurrentCell() throws NoSuchElementException {
		Object obj = null;
		final int index = (curIndex == -1) ? 0 : curIndex;

		try {
			obj = new MosaicCellImpl(locator, mosaicCellLocator[index].cellId);
		} catch (InvalidLocatorException e) {
			throw new NoSuchElementException();
		}

		return obj;
	}

	private MosaicCell getMosaicCell(final int direction)
			throws NoSuchElementException {
		MosaicCell mosaicCell = null;
		int id = -1;
		if (size > 0) {
			switch (direction) {
			case DIR_LEFT:
				if (curIndex == -1) {
					curIndex++;
				}
				curIndex = mosaicCellLocator[curIndex].left;
				break;
			case DIR_RIGHT:
				if (curIndex == -1) {
					curIndex++;
				} else {
					curIndex = mosaicCellLocator[curIndex].right;
				}
				break;
			case DIR_UP:
				if (curIndex == -1) {
					curIndex++;
				}
				curIndex = mosaicCellLocator[curIndex].up;
				break;
			case DIR_DOWN:
				if (curIndex == -1) {
					curIndex++;
				} else {
					curIndex = mosaicCellLocator[curIndex].down;
				}
				break;
			default:
				break;
			}
			id = mosaicCellLocator[curIndex].cellId;
			try {
				mosaicCell = new MosaicCellImpl(locator, id);
			} catch (InvalidLocatorException e) {
				throw new NoSuchElementException();
			}
		}else{
			throw new NoSuchElementException();
		}
		
		return mosaicCell;
	}

	/**
	 * Get the size of the logical cell list.
	 * 
	 * @param mosaicServiceRef
	 *            represents the mosaic service locator.
	 * @return size of the list
	 */
	 private static native int natCreateMosaicCellList(
			Locator mosaicServiceRef);

	/**
	 * Populate the mosaic cell locator array, with the cell id, left index,
	 * right index etc.
	 * 
	 * @param locator
	 *            represents the mosaic service locator.
	 * @param mosaicCellLocator
	 * @return --- on success returns size of the list, -ve or zero otherwise.
	 */
	 private static native int natGetMosaicCellList(
			Locator locator, MosaicCellLocator[] mosaicCellLocator);

}
//[FEATURE_MOSAIC_END]//
