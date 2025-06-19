package com.nds.core.epg.xtvsi;

import com.nds.epg.xtvsi.DiskStoreOption;
import com.nds.epg.xtvsi.DiskStoreType;

public class DiskStoreOptionImpl implements DiskStoreOption {

	private int diskStoreType;

	private int diskEventType;

	private boolean explicitBooking;

	DiskStoreOptionImpl()
	{
		this.diskStoreType = DiskStoreType.NON_RESIDENT;
		this.diskEventType = DiskStoreOption.EVENT_TYPE_ALL;
		this.explicitBooking = false;
	}

	DiskStoreOptionImpl(final int diskStoreType, final int diskEventType,
			final boolean explicitBooking) {
		this.diskStoreType = diskStoreType;
		this.diskEventType = diskEventType;
		this.explicitBooking = explicitBooking;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.xtvsi.DiskStoreOption#setDiskStoreType()
	 */
	public void setDiskStoreType(final int diskStoreType) {
		this.diskStoreType = diskStoreType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.xtvsi.DiskStoreOption#getDiskStoreType()
	 */
	public int getDiskStoreType() {
		return this.diskStoreType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.xtvsi.DiskStoreOption#includeExplicitBook()
	 */
	public void includeExplicitBook(final boolean isExplicit) {
		this.explicitBooking = isExplicit;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.xtvsi.DiskStoreOption#getExplicitBook()
	 */
	public boolean getExplicitBook() {
		return this.explicitBooking;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.xtvsi.DiskStoreOption#setDiskEventType()
	 */
	public void setDiskEventType(final int eventType) {
		this.diskEventType = eventType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.xtvsi.DiskStoreOption#getDiskEventType()
	 */
	public int getDiskEventType() {
		return this.diskEventType;
	}
}
