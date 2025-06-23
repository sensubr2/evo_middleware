package com.nds.epg.xtvsi;

/**
 * <code>RecordNotificationType</code> provides an interface for the Record
 * notification type for which the notification has recieved.
 */
public interface RecordNotificationType {

	/**
	 * Notification when the record started.
	 */
	public static final int RECORD_STARTED = 370;

	/**
	 * Notification when the record stopped.
	 */
	public static final int RECORD_STOPED = 371;

	/**
	 * Notification when the record failed.
	 */
	public static final int RECORD_FAILED = 372;

}
