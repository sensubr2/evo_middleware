package com.nds.epg.xtvsi;

/**
 * Interface <code>BookingFailureReasonCode</code> provides the possible status of
 * booking request.
 */
public interface BookingFailureReasonCode {

	/**
	 * Indicates the reason for failure is none i.e. there is no error.
	 */
	public static final int NONE = 0;

	/**
	 * Constant to indicate that request is failed, reason unknown.
	 */
	public static final int UNKNOWN = 1;

	/**
	 * Constant to indicate that request is failed, timeout.
	 */
	public static final int TIME_OUT = 2;

	/**
	 * Indicates the reason for failure as the given Locator is invalid.
	 */
	public static final int INVALID_LOCATOR = 3;

	/**
	 * Constant to indicate that invalid request received.
	 */
	public static final int INVALID_REQUEST = 4;

	/**
	 * Constant to indicate that request cannot be processed, CA error or FECM
	 * validation error.
	 */
	public static final int CAN_NOT_PROCESS_REQUEST = 5;

	/**
	 * Constant to indicate that booking failed, reason system time not
	 * available.
	 */
	public static final int TIME_NOT_AVAILABLE = 6;

	/**
	 * Indicates the reason for failure as currently the same item is playing
	 * back.
	 */
	public static final int ITEM_CURRENTLY_PLAYING = 7;

	/**
	 * Indicates the reason for failure as some conflict exist in system.
	 */
	public static final int CONFLICT_EXISTS = 8;

	/**
	 * Indicates the reason for failure as disk is not connected.
	 */
	public static final int DISK_NOT_CONNECTED = 9;

	/**
	 * Indicates the reason for failure as hard disk is FULL.
	 */
	public static final int DISK_FULL = 10;

	/**
	 * Indicates the reason for failure as some error occurred with disk, like -
	 * disk is not ready or it's not in PVR mode etc.
	 */
	public static final int DISK_ERROR = 11;

	/**
	 * Constant to indicate that booking failed, reason smart card is not
	 * inserted.
	 */
	public static final int CARD_NOT_PRESENT = 12;

	/**
	 * Indicates the reason for failure as maximum booking limit reached.
	 */
	public static final int MAX_BOOKINGS_REACHED = 13;

	/**
	 * Indicates the reason for failure as the booking not present.
	 */
	public static final int NO_SUCH_BOOKING = 14;

	/**
	 * Indicates the reason for failure as subscription not available/service
	 * not authorized.
	 */
	public static final int INVALID_SUBSCRIPTION = 15;

	/**
	 * Indicates the reason for failure as PDL subscription not available.
	 */
	public static final int NO_PDL_SUBSCRIPTION = 16;

	/**
	 * Indicates the reason for failure as some error occurred with network.
	 */
	public static final int NETWORK_ERROR = 17;

	/**
	 * Indicates the reason for failure as asset is purchasable and purchase is
	 * required before download the asset.
	 */
	public static final int PURCHASE_REQUIRED = 18;

	/**
	 * Indicates the reason for PPV event purchase or booking not allowed.
	 */
	public static final int IPPV_PURCHASE_NOT_AVAILABLE = 19;

	/**
	 * Indicates the reason for failure as some purchase problem occurred Ex.
	 * credit check failed, ppv slot is full.
	 */
	public static final int PURCHASE_FAILED = 20;

	/**
	 * Indicates the reason for failure as some card error occurred while PDL
	 * purchase.
	 */
	public static final int PURCHASE_FAILED_CARD_ERROR = 21;

	/**
	 * Indicates the reason for failure of PDL purchase due to insufficient
	 * credit.
	 */
	public static final int PURCHASE_FAILED_INSUFFICIENT_CREDIT = 22;

	/**
	 * Indicates the reason for failure of PDL purchase due to unavailability of
	 * PPV slots.
	 */
	public static final int PURCHASE_FAILED_PPV_SLOTS_FULL = 23;

	/**
	 * Cannot process offer of a PDL asset due to card error
	 */
	public static final int CANNOT_PROCESS_OFFER_CARD_ERROR = 24;

	/**
	 * Indicates the reason for failure as Active record task
	 */
	public static final int ACTIVE_RECORDING = 25;

	/**
	 * Indicates the reason for failure as Item is locked by user
	 */
	public static final int RESTRICTED_OBJECT = 26;
}
