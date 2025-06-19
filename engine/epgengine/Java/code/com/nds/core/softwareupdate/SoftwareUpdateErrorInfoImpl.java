package com.nds.core.softwareupdate;

public class SoftwareUpdateErrorInfoImpl implements SoftwareUpdateErrorInfo {

	private String errorDescription;
	private int errorReason;

	private int errorId;

	protected SoftwareUpdateErrorInfoImpl()
	{
		errorReason = 0;
		errorId = 0;
		errorDescription = null;
	}

	public int getErrorReason()
	{
		return this.errorReason;
	}

	public int getErrorId() {
		return this.errorId;
	}

	public String getErrorDescription() {
		return this.errorDescription;
	}

}
