/* ***************************************************************************
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  DBS
 *  Task/Module Name    :  Prime Time
 *  File Name           :  PrimeTimeHelper.java
 *  Author              :  avinashm
 *
 *****************************************************************************
 */


package com.nds.droid.app.testcases.PrimeTime;

import java.io.IOException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;
import com.nds.epg.system.PVRException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVCollectionInfoList;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.InvalidServiceException;

/**
* Helper class which contains frequently used methods of the PrimeTime Test Suite.
*/

public class PrimeTimeHelper {

    public String getReadableTimefromUTC(int UTCTime)
    {
        String time = "";
        String day = ""; 
        int hour = 0, minutes =0, sec=0;
        switch(EPGTime.getDayOfWeek(UTCTime))
        {
            case 1: day = "Sun";
                    break;
            case 2: day = "Mon";
                    break;
            case 3: day = "Tue";
                    break;
            case 4: day = "Wed";
                    break;
            case 5: day = "Thu";
                    break;
            case 6: day = "Fri";
                    break;
            case 7: day = "Sat";
                    break;
            default:
        }
        hour = EPGTime.getHour(UTCTime);
        minutes = EPGTime.getMinute(UTCTime);
        sec = EPGTime.getSecond(UTCTime);
        time = day+" "+hour+":"+minutes+":"+sec;

        return time;
    }
    
    public void deletePreviousBookings() throws BookingException
    {
        XTVCollectionInfoList primeCollectionList = null;
        XTVCollectionInfo primeCollection = null;
        int collectionType;
        int index = 0, listIndex = 0, ptListSize = 0;
        primeCollectionList = XTVManager.getInstance()
                                 .getXTVCollectionInfoList(XTVCollectionInfo.COLLECTION_TYPE_PRIME_TIME);
         ptListSize = primeCollectionList.size();
         TestLog.debug("primeCollectionList size: "+ptListSize);
         while(listIndex < ptListSize)
         {
             TestLog.debug("---Deleting collection Info---");
             if ((primeCollectionList != null) && (primeCollectionList.isEmpty() == false)) 
             {
                TestLog.debug("Getting collection info object");
                primeCollection = (XTVCollectionInfo)(primeCollectionList.elementAt(listIndex));

                primeCollection.delete(CancelOption.DELETE_ALL_EPISODES);
             }
             listIndex++;
         }
    }
    public String getServiceName(XTVCollectionInfo xtvcollectionInfo) throws BookingException{
         String serviceName = "";
         if (xtvcollectionInfo != null) {
             ServiceLocator locator = null;
             Service service = null;
 
             locator = (ServiceLocator) xtvcollectionInfo.getServiceLocator();
             try {
                 service = SIManager.getInstance().getService(locator);
                 if (service != null
                         && ((DVBService) service).isServiceAvailable()) {
                     serviceName = service.getServiceName();
 
                 }
             } catch (InvalidLocatorException e) {
             TestLog.debug(" [PT_004_RecordAndCheck][getServiceName()] InvalidLocatorException:"
                     + e.getMessage());
                 
             } catch (InvalidServiceException e) {
             TestLog.debug(" [PT_004_RecordAndCheck][getServiceName()] InvalidServiceException:"
                     + e.getMessage());
                 
             } catch (Exception e) {
             TestLog.debug(" [PT_004_RecordAndCheck][getServiceName()] Exception Caught:"
                     + e.getMessage());
         } 
             
         }
         TestLog.info("Service name: "+serviceName);
         return serviceName;
     }

    public EventList getDVBEventList(Service service, int duration, int startTime) 
        throws InvalidEventFilterException, InvalidServiceException, InvalidParameterException
    {
        DVBEventFilter eventFilter = null;
        
        /* Set the event filter */
        eventFilter = (DVBEventFilter) DVBEventFilter
             .getDVBEventFilter();
        eventFilter.setEventFilterStartTime(startTime);
        eventFilter.setEventFilterDuration(duration);

        return service.getServiceEventList(eventFilter);
    }
    
    public void printDVBEventList(DVBEventList eventList) 
    {
        int index = 0;
        Event event = null;
        int currentTime = 0, eventStartTime = 0, eventDuration = 0;
        
        TestLog.debug("------Printing EIT table ------");
        TestLog.debug(" [printDVBEventList] Size of Event List = "
                     + eventList.size());

        for (index = 0; index < eventList.size(); index++) 
        {
            event = (Event) eventList.elementAt(index);
            currentTime = EPGTime.getUTCCurrentTime();
            eventStartTime = event.getEventStartTime();
            eventDuration = ((event.getEventDuration()) / 1000);
            TestLog.debug(index+" Event name "+ event.getEventName());
            TestLog.debug(index+" Event start time = "
             + this.getReadableTimefromUTC(eventStartTime));
            TestLog.debug(index+" event duration = " + eventDuration+"sec");
            TestLog.debug("----------------");
        }
    }
    
    public XTVCollectionInfo bookPrimeTime(Service service, int startTime, int duration) 
        throws BookingException, InvalidServiceException
    {
        ServiceLocator serviceLoc = null;
        BookingOptions bookingOptions = null;
        
        serviceLoc = service.getServiceLocator();
        
        bookingOptions = BookingOptions.getBookingOptions(BookingType.PRIME_TIME);
        bookingOptions.setPrimeTimeRecordDuration(duration);
        bookingOptions.setPrimeTimeRecordStartTime(startTime);

        TestLog.debug("Trying to book Prime Time...");
        
        /*Booking event*/
        return XTVManager.getInstance().addPrimeTimeBooking(serviceLoc,
                             bookingOptions);
    }
}

