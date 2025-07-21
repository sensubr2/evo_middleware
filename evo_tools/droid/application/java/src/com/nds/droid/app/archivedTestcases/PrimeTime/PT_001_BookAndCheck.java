/* ***************************************************************************
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   DBS
 *  Task/Module Name        :   Prime Time
 *  File Name               :   PT_001_BookAndCheck.java
 *  Author                  :   Avinash Monappa
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PrimeTime;

import java.util.NoSuchElementException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.droid.app.helper.ParameterExtractor;



/**TestCase description:
* 1. Get the Service Locator for service for which Prime Time should be booked
*    Service number is read from droid.cfg file.
* 2. Delete all previous Prime Time bookings.
* 3. Set Booking Options.
*    Record Startime as current time and Duration of two hours
* 4. Book Prime Time using the above info.
* 5. Check for the returned XTVCollectionInfo type.
*    Testcase is pass if type is COLLECTION_TYPE_PRIME_TIME, else fail.
**/

public class PT_001_BookAndCheck extends TestCase {

    public static TestCaseParam testCaseParam;
    private String seqID = null;
    ServiceList serList = null;
    private Service service = null;	
    int indexOfService = 0;
    Event event = null;
    XTVEvent xtvEvent = null;
    BookingOptions bookingOptions = null;
    ServiceLocator serviceLoc;
    XTVCollectionInfo xtvCollectionInfo;
    PrimeTimeHelper ptHelper = null;

    public boolean init(String sequenceId, TestCaseParam param) {

        TestLog.debug("[PT_001_BookAndCheck]Inside init");
        testCaseParam = param;
        seqID = sequenceId;
        try 
        {
            ptHelper = new PrimeTimeHelper();
            ServiceSelector serviceSelector = new ServiceSelector();
            serList = serviceSelector.getServiceList();
            indexOfService = serList.findService(PrimeTimeSuite.channelNumber1);
            service = (Service) serList.elementAt(indexOfService);
            serviceSelector.tuneToChannel(PrimeTimeSuite.channelNumber1);
            serviceLoc = service.getServiceLocator();
            TestLog.debug(" [PT_001_BookAndCheck][init()] Service name = "
                    + service.getServiceName()); 
            TestLog.debug(" [PT_001_BookAndCheck][init()] serviceId = "
                    + PrimeTimeSuite.channelNumber1); 

            try
             {
                 ptHelper.deletePreviousBookings();
             
             } catch(BookingException e) 
             {
                 TestLog.debug(" [PT_001_BookAndCheck][unInit()]Exception Caught: BookingException "
                         + e.getMessage()+" Msg Id: "+ e.getMessageId());
             }
             
            bookingOptions = BookingOptions.getBookingOptions(BookingType.PRIME_TIME);
            bookingOptions.setPrimeTimeRecordDuration(PrimeTimeSuite.ONE_HOUR_IN_SEC * 2 *1000);
            bookingOptions.setPrimeTimeRecordStartTime(EPGTime.getUTCCurrentTime() );
            
            
        } catch (InvalidLocatorException e) {
            TestLog.debug(" [PT_001_BookAndCheck][init()] Exception Caught:InvalidLocatorException"
                    + e.getMessage());
            e.printStackTrace();
        } catch (IllegalArgumentException e){
            TestLog.debug(" [PT_001_BookAndCheck][init()] Exception Caught:IllegalArgumentException"
                    + e.getMessage());
            e.printStackTrace();
        } catch (ServiceNotFoundException e) {
            TestLog.debug(" [PT_001_BookAndCheck][init()] Exception Caught:ServiceNotFoundException"
                    + e.getMessage());
            e.printStackTrace();
        } catch (InvalidServiceException e) {
            TestLog.debug(" [PT_001_BookAndCheck][init()] Exception Caught:InvalidServiceException"
                    + e.getMessage());
            e.printStackTrace();
        }catch (Exception e) {
             TestLog.debug(" [PT_001_BookAndCheck][init()] Exception Caught:Exception"
                     + e.getMessage());
        }

        return true;
    }

    public void execute() {
        TestLog.debug("[PT_001_BookAndCheck] Inside execute");
        try {

            TestLog.debug(" Booking Type: " + bookingOptions.getBookingType());
            TestLog.debug("Trying to book...");
            /*Booking Prime Time*/
            xtvCollectionInfo = XTVManager.getInstance().addPrimeTimeBooking(serviceLoc,
                                    bookingOptions);
            TestLog.debug("Booked");
            
        } catch (NoSuchElementException e) {
            TestLog.debug(" [PT_001_BookAndCheck][execute()] Exception Caught:NoSuchElementException "
                    + e.getMessage());
        } catch (BookingException e) {
            TestLog.debug(" [PT_001_BookAndCheck][execute()] Exception Caught: BookingException "
                    + e.getMessage()+" Msg Id: "+ e.getMessageId());
        } catch (Exception e) {
            TestLog.debug(" [PT_001_BookAndCheck][execute()] Exception Caught:"
                    + e.getMessage());
        }
    }


    public void unInit() 
    {
        try
        {
            TestLog.debug(" [PT_001_BookAndCheck] Inside uninit ");
            TestLog.debug("Collection Title: "+ xtvCollectionInfo.getCollectionTitle());
            TestLog.debug("Collection Type: "+ xtvCollectionInfo.getCollectionType());
            TestLog.debug("Record duration: "+ xtvCollectionInfo.getRecordDuration());
            TestLog.debug("Record start time: "+ xtvCollectionInfo.getRecordStartTime());
            if(xtvCollectionInfo.getCollectionType() 
                    == XTVCollectionInfo.COLLECTION_TYPE_PRIME_TIME){
                setResult(PASS);
            }
            else{
                setResult(FAIL);
            }
            serList = null;
        }catch(BookingException e) 
        {
            TestLog.debug(" [PT_001_BookAndCheck][unInit()] Exception Caught: BookingException "
                    + e.getMessage()+" Msg Id: "+ e.getMessageId());
        }    
        
    }
}

