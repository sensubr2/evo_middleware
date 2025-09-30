package com.cisco;

import java.util.Date;

public final class EventSchedule extends Record{
	public int sourceId;
	public int prgSvcId;
	public String TMSId;
	public String StartDateTime;
	public int duration;
	public long utcDay;
	public long utcTime;
	public long pk_utcDay_source_id_utcTime;
}
