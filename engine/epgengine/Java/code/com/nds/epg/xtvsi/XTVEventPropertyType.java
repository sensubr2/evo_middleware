package com.nds.epg.xtvsi;

/**
 * Interface provides the event property values which is used when an event
 * status is updated through the XTVEventListner.
 */
public interface XTVEventPropertyType {

	/**
	 * Refers the record duration
	 */

	public static final int RECORD_DURATION = 1;

	/**
	 * Refers whether the XTV event is stored permanently or not on the disk.
	 */
	public static final int DISK_STORE_TYPE = 26;

	/**
	 * Indicates that transcoding is failed in between.
	 */
	public static final int TRANSCODING_FAILED = 115;

	/**
	 * Indicates the content archive status.
	 */
	public static final int ARCHIVE_STATUS = 352;

	/**
	 * Indicates current state of the transcoding.
	 */
	public static final int TRANSCODE_BOOKING_STATUS = 454;

	/**
	 * Indicates whether content transfer is going on or not.
	 */
	public static final int IS_BEING_TRANSFERRED = 458;

	/**
	 * Total transfer count for the event.
	 */
	public static final int TOTAL_TRANSFER_COUNT = 459;
};

