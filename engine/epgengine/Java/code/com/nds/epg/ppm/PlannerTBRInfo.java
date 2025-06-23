/* **************************************************************************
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
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerTBRInfo.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class to set the time based recording info.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

import com.nds.core.epg.ppm.PlannerTBRInfoImpl;

/**
 * 
 * Interface <code>PlannerTBRInfo </code> provides the method to set the time
 * based recording informations.<br>
 * TBRInfo object should be an input to hash
 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])} w.r.t
 * parameter type in hash
 * {@link PlannerRequestParamType#TIME_BASED_RECORDING_INFO} when planner
 * request info is being formed using {@link PlannerRequestType#UPDATE}or
 * {@link PlannerRequestType#BOOK} This has to be used with booking type as
 * {@link PlannerParam.BookingType#RECORD} and strategy as
 * {@link PlannerParam.BookingStrategy#TIMEBASE} and recurrence as
 * {@link PlannerParam.BookingRecurrence#MULTIPLE}
 */

public abstract class PlannerTBRInfo {

	/**
	 * Method returns the instance of <code>TBRInfo</code>.
	 * 
	 * @return TBRInfo Object.
	 */
	static public PlannerTBRInfo getTBRInfo() {
		return new PlannerTBRInfoImpl();
	}

	/**
	 * Method to set the time based recording start time in mjd format.<br>
	 * This is applicable only for booking type as
	 * {@link PlannerParam.BookingType#RECORD} and strategy as
	 * {@link PlannerParam.BookingStrategy#TIMEBASE}.
	 * 
	 * @param startTime
	 *            Start Time in mjd format for time based recording.
	 * @throws IllegalArgumentException
	 *             : if start time is less than or equal to 0.
	 */
	public abstract void setRecordStartTime(int startTime);

	/**
	 * Method to get the record start time of time base recording.
	 * 
	 * @return : time base record start time in mjd format.
	 * @see #setRecordStartTime(int)
	 */
	public abstract int getRecordStartTime();

	/**
	 * Method to set the time based recording duration in millisecond.<br>
	 * This is applicable only for booking type
	 * {@link PlannerParam.BookingType#RECORD} and strategy as
	 * {@link PlannerParam.BookingStrategy#TIMEBASE}.
	 * 
	 * @param duration
	 *            Duration of time based record booking in millisecond.
	 * @throws IllegalArgumentException
	 *             : if duration is less than or equal to 0.
	 */
	public abstract void setRecordDuration(int duration);

	/**
	 * Method to get the record duration of time base recording.
	 * 
	 * @return :time base record duration in milliseconds.
	 * @see #setRecordDuration(int)
	 */
	public abstract int getRecordDuration();

	/**
	 * Method to set the time based record booking title.<br>
	 * This is applicable only for booking type
	 * {@link PlannerParam.BookingType#RECORD} and strategy as
	 * {@link PlannerParam.BookingStrategy#TIMEBASE}.
	 * 
	 * @param title
	 *            : Title string for time base recording.
	 * @throws IllegalArgumentException
	 *             : if title name is NULL.
	 */
	public abstract void setRecordTitle(String title);

	/**
	 * Method to get the record title of time base recording.
	 * 
	 * @return :time base recording title.
	 * @see #setRecordTitle(String)
	 */
	public abstract String getRecordTitle();

	/**
	 * Method to set the time based recording end time in mjd .<br>
	 * This is applicable only for booking type
	 * {@link PlannerParam.BookingType#RECORD} and strategy as
	 * {@link PlannerParam.BookingStrategy#TIMEBASE}.after the EndTime No
	 * Recording will happen on Disk for time based recording.
	 * 
	 * @param endTime
	 *            : End time for time base recording in mjd.
	 * @throws IllegalArgumentException
	 *             : if end time is less than or equal to 0.
	 * 
	 */
	public abstract void setRecordEndTime(int endTime);

	/**
	 * Method to get the record end time for a time base recording.
	 * 
	 * @return :time base recording end time in mjd format.
	 * @see #setRecordEndTime(int)
	 */
	public abstract int getRecordEndTime();

	/**
	 * Method to set the time based record frequency for Manual Recording. <br>
	 * This is applicable only for booking type
	 * {@link PlannerParam.BookingType#RECORD} and strategy as
	 * {@link PlannerParam.BookingStrategy#TIMEBASE}.
	 * 
	 * @param frequency
	 *            takes values of {@link PlannerParam.TBRFrequency}
	 * @throws IllegalArgumentException
	 *             : if record frequency is set other than
	 *             {@link PlannerParam.TBRFrequency}.
	 */
	public abstract void setRecordFrequency(int frequency);

	/**
	 * Method to get the record frequency for a time base recording.
	 * 
	 * @return : time base recording frequency (i.e.
	 *         {@link PlannerParam.TBRFrequency}).
	 * @see #setRecordFrequency(int)
	 */
	public abstract int getRecordFrequency();

	/**
	 * Method to set the number of active recordings on disk allowed for the
	 * time base record .<br>
	 * 
	 * This is applicable only for booking type
	 * {@link PlannerParam.BookingType#RECORD} and strategy as
	 * {@link PlannerParam.BookingStrategy#TIMEBASE} And booking recurrence is
	 * {@link PlannerParam.BookingRecurrence#MULTIPLE}.<br>
	 * 
	 * Example: <br>
	 * if Application sets the setRecordFrequency as
	 * {@link PlannerParam.TBRFrequency#MONDAY_TO_FRIDAY} or
	 * {@link PlannerParam.TBRFrequency#SUNDAY_TO_THURSDAY} , and
	 * setRecordStartTime as some future time of MONDAY and
	 * setNumberOfActiveRecordingsOnDisk as 3 then MONDAY to WEDNESSDAY
	 * recording will happen and on THURSDAY MONDAY's recording will be deleted
	 * from disk and THURSDAY's recording will happen in Disk
	 * 
	 * @param numberOfRecordings
	 * @throws IllegalArgumentException
	 *             : if active number of recording is less than or equal to 0.
	 */
	public abstract void setNumberOfActiveRecordingsOnDisk(
			int numberOfRecordings);

	/**
	 * Method to get the number of active recordings on disk allowed for the
	 * time base record.
	 * 
	 * @return : active number of recording.
	 * @see #setNumberOfActiveRecordingsOnDisk(int)
	 */
	public abstract int getNumberOfActiveRecordingsOnDisk();

	/**
	 * Method to set the selected days when time base record frequency is
	 * {@link PlannerParam.TBRFrequency#SELECT_DAYS} .<br>
	 * This is applicable only for {@link PlannerParam.BookingStrategy#TIMEBASE}
	 * 
	 * @param selectDays
	 *            bit field mapping to store the recurring days of the week. The
	 *            values are defined in {@link PlannerParam.TBRSelectedDay}
	 *            interface. Application has to do logical ORing of the
	 *            constants if more than a day is selected.
	 * 
	 * @throws IllegalArgumentException
	 *             If the parameter MSB is 1 or parameter is zero
	 */
	public abstract void setRecordSelectDays(int selectDays)
			throws IllegalArgumentException;

	/**
	 * Method to get the selected days when time base record frequency is
	 * {@link PlannerParam.TBRFrequency#SELECT_DAYS} for time base recording.
	 * This is applicable only for {@link PlannerParam.BookingType#RECORD} and
	 * strategy {@link PlannerParam.BookingStrategy#TIMEBASE}.
	 * 
	 * @return mask of the constants defined in
	 *         {@link PlannerParam.TBRSelectedDay} interface as set by
	 *         application using {@link #setRecordSelectDays(int)}.
	 * @see #setRecordSelectDays(int)
	 */
	public abstract int getRecordSelectDays();

}