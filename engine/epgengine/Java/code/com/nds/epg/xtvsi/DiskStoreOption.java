
package com.nds.epg.xtvsi;

public interface DiskStoreOption
{
	/**
	 * Include the booked events in the disk while setting Pin Protection
	 * for events
	 */
	public static final int EVENT_TYPE_BOOKED = 1;
	
	/**
	 * include the recorded events in the disk while setting Pin 
	 * Protection for the events
	 */
	public static final int EVENT_TYPE_RECORDED = 2;
	
	/**
	 * Include both booked and recorded events in the disk while setting
	 * Pin protection for the events
	 */
	public static final int EVENT_TYPE_ALL = 3;
	
	
	/**
	 * This field sets the disk Store Type
	 * 
	 * @param diskSToreType
	 *           This takes values of com.nds.epg.xtvsi.DiskStoreType
	 *           Default value of this is {@link #DiskStoreType.NON_RESIDENT}
	 */
	public void setDiskStoreType(int diskStoreType);
	
	/**
	 * This field returns the disk store Type which is already set
	 * 
	 * @return This returns the value of com.nds.epg.xtvsi.DiskStoreType
	 *  
	 */
	public int getDiskStoreType();
	
	/**
	 * This field indicates whether to consider Explicit Bookings
	 * 
	 * @param isExplicit
	 *            true - If application is interested in including explicit
	 *            bookings during Pin Protection for events <br>
	 *            false - If application is not interested in including explicit
	 *            booking.during Pin Protection for events<br>
	 *            Default value of this is false
	 */
	public void includeExplicitBook(boolean isExplicit);
	
	/**
	 * This field returns the Explicit Bookings Option set
	 * 
	 * @return explicitBooking 
	 *         true - If application is interested in including
	 *         explicit booking <br>
	 *         false - If application is not interested in including explicit
	 *         booking.
	 */
	public boolean getExplicitBook();
	
	/**
	 * This field indicates the event type to be considered while setting 
	 * the Pin Protection  
	 * 
	 * @param eventType
	 *           this can be either 
	 *           {@link #EVENT_TYPE_BOOKED} , {@link #EVENT_TYPE_RECORDED},
	 *           {@link #EVENT_TYPE_ALL}
	 *           Default value of this is {@link #EVENT_TYPE_ALL}
	 * @throws IllegalArgumentException
	 * 			If the disk Event Type set is lesser than 
	 * 			{@link #EVENT_TYPE_BOOKED} and greater than
	 *          {@link #EVENT_TYPE_ALL}          
	 */
	public void setDiskEventType(int eventType);
	
	/**
	 * This field returns the event type which was considered while setting
	 * the Pin Protection
	 * 
	 * @param eventType
	 *           this can be either 
	 *           {@link #EVENT_TYPE_BOOKED} , {@link #EVENT_TYPE_RECORDED},
	 *           {@link #EVENT_TYPE_ALL}
	 */
	public int getDiskEventType();
		
}