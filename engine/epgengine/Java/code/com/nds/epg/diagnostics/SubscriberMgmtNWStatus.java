package com.nds.epg.diagnostics;

/**
 * Provides read-only diagnostic values for one subscriber-management network
 * report. The timestamp, status and response code describe the same report.
 * <p>
 * A result represents a snapshot: its values do not change when a later report
 * occurs. Calling these getters only reads the result; it does not initiate a
 * network report or refresh the diagnostic data.
 * </p>
 * <p>
 * Consumers should use {@link #getStatus()} to determine success or failure
 * and {@link #getErrorCode()} to obtain the response code. This interface does
 * not expose a response description or provide a method to retrieve a result.
 * </p>
 */
public interface SubscriberMgmtNWStatus {

	/** Indicates that no report has been called since the last reboot. */
	public static final int STATUS_NOT_AVAILABLE = 0;

	/** Indicates a successful report outcome; this is not an HTTP response code. */
	public static final int STATUS_SUCCESS = 1;

	/** Indicates a failed report outcome; this is not an HTTP response code. */
	public static final int STATUS_FAILURE = 2;

	/**
	 * Returns the report invocation time.
	 * The value is expressed in seconds, not milliseconds, and is not the time
	 * at which this getter is called.
	 *
	 * @return report invocation time in seconds since 1 January 1970, 00:00:00 UTC
	 *         or zero if no report has been called since the last reboot
	 */
	public long getTimestamp();

	/**
	 * Returns the report outcome represented by this result. 
	 *
	 * @return {@link #STATUS_NOT_AVAILABLE}, {@link #STATUS_SUCCESS} or
	 *         {@link #STATUS_FAILURE}
	 */
	public int getStatus();

    /**
     * Returns the HTTP status code as a string
     *
     * @return HTTP status such as "400" or "500"; 
     */
	public String getErrorCode();
}
