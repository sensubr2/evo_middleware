package com.nds.core.epg.diagnostics;

import com.nds.epg.diagnostics.SubscriberMgmtNWStatus;

/**
 * Read-only holder for one subscriber-management network report result.
 */
public final class SubscriberMgmtNWStatusImpl implements SubscriberMgmtNWStatus {

	private long timestamp;
	private int status;
	private String errorCode;

	private static native int natGetSubscriberMgmtNWStatus(
			SubscriberMgmtNWStatusImpl data);

	public SubscriberMgmtNWStatusImpl() {
		natGetSubscriberMgmtNWStatus(this);
	}

	public long getTimestamp() {
		return timestamp;
	}

	public int getStatus() {
		return status;
	}

	public String getErrorCode() {
		return errorCode;
	}
}