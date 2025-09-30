package com.cisco;

public interface XMLParserHandler {
	public void initialize();
	public void newRecord(Record record);
	public void finalise();
	public void setParseFile(String file);
}
