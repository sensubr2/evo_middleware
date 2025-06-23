/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.ppm
 *  File Name           :  TBRInfoImpl.java
 *  Author              :  ShrinivasK
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.ppm;

import com.nds.epg.ppm.PlannerParam.TBRFrequency;
import com.nds.epg.ppm.PlannerTBRInfo;

public class PlannerTBRInfoImpl extends PlannerTBRInfo {

	private String title;
	private int startTime;
	private int endTime;
	private int duration;
	private int frequency;
	private int numberOfRecordings;
	private int selectDays;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#setRecordStartTime(int)
	 */

	public void setRecordStartTime(final int startTime) {
		if (startTime <= 0) {
			throw new IllegalArgumentException();
		}
		this.startTime = startTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#getRecordStartTime()
	 */
	public int getRecordStartTime() {
		return this.startTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#setRecordDuration(int)
	 */
	public void setRecordDuration(final int duration) {
		if (duration <= 0) {
			throw new IllegalArgumentException();
		}
		this.duration = duration;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#getRecordDuration()
	 */
	public int getRecordDuration() {
		return this.duration;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#setRecordTitle(java.lang.String)
	 */
	public void setRecordTitle(final String title) {
		if ((title == null) || (title.length() < 1)) {
			throw new IllegalArgumentException();
		}
		this.title = title;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#getRecordTitle()
	 */
	public String getRecordTitle() {
		return this.title;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#setRecordEndTime(int)
	 */
	public void setRecordEndTime(final int endTime) {
		if (endTime <= 0) {
			throw new IllegalArgumentException();
		}
		this.endTime = endTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#getRecordEndTime()
	 */
	public int getRecordEndTime() {
		return this.endTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#setRecordFrequency(int)
	 */
	public void setRecordFrequency(final int frequency) {
		if ((frequency < TBRFrequency.WEEKLY)
				|| (frequency > TBRFrequency.SELECT_DAYS)) {
			throw new IllegalArgumentException();
		}
		this.frequency = frequency;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#getRecordFrequency()
	 */
	public int getRecordFrequency() {
		return this.frequency;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#setNumberOfActiveRecordingsOnDisk(int)
	 */
	public void setNumberOfActiveRecordingsOnDisk(final int numberOfRecordings) {
		if (numberOfRecordings <= 0) {
			throw new IllegalArgumentException();
		}
		this.numberOfRecordings = numberOfRecordings;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#getNumberOfActiveRecordingsOnDisk()
	 */
	public int getNumberOfActiveRecordingsOnDisk() {
		return this.numberOfRecordings;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#setRecordSelectDays(int)
	 */
	public void setRecordSelectDays(final int selectDays) {
		final int MAX_SELECT_DAYS_MASK = 0x80;

		if ((selectDays >= MAX_SELECT_DAYS_MASK) || (selectDays == 0x00)) {
			throw new IllegalArgumentException();
		}
		this.selectDays = selectDays;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.TBRInfo#getRecordSelectDays()
	 */
	public int getRecordSelectDays() {
		return this.selectDays;
	}
}
