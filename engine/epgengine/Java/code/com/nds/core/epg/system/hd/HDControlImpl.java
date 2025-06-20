//[FEATURE_HDSUPPORT_START]//
package com.nds.core.epg.system.hd;

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.hd.HDControl;
import com.nds.epg.system.hd.HDException;
import com.nds.epg.system.hd.HDPortList;
import com.nds.epg.system.persistentstore.PersistentStoreException;

public class HDControlImpl implements HDControl {

	/**
	 * Field for screenHorizontalOffset
	 */
	private int screenHorizontalOffset;

	/**
	 * Field for screenVerticalOffset
	 */
	private int screenVerticalOffset;

	/**
	 * @see HDControl for more information
	 */
	public HDPortList getAvailablePorts() throws HDException {
		return new HDPortListImpl();
	}

	/**
	 * @see HDControl for more information
	 */
	public int getScreenHorizontalOffset() {
		return screenHorizontalOffset;
	}

	/**
	 * @see HDControl for more information
	 */
	public int getScreenVerticalOffset() {
		return screenVerticalOffset;
	}

	/**
	 * @see HDControl for more information
	 */
	public void setScreenHorizontalOffset(final int pixelToShift)
			throws InvalidParameterException {
		if (pixelToShift < 0) {
			throw new InvalidParameterException(0, "Non positive value");
		}
		screenHorizontalOffset = pixelToShift;
	}

	/**
	 * @see HDControl for more information
	 */
	public void setScreenVerticalOffset(final int pixelToShift)
			throws InvalidParameterException {
		if (pixelToShift < 0) {
			throw new InvalidParameterException(0, "Non positive value");
		}
		screenVerticalOffset = pixelToShift;
	}

	public void commit() throws PersistentStoreException {
		((PersistentStoreManagerImpl) PersistentStoreManagerImpl.getInstance())
				.setHDControl(this);
	}
}
//[FEATURE_HDSUPPORT_END]//

