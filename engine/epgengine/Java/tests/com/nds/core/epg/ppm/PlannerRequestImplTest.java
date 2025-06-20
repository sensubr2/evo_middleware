package com.nds.core.epg.ppm;

import static org.junit.Assert.*;

import java.util.Hashtable;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;

import com.nds.loader.NativeLoader;
import com.nds.core.epg.videoguard.PurchaseAuxiliaryDataImpl;
import com.nds.core.epg.videoguard.PurchaseOptionImpl;
import com.nds.epg.ppm.*;
import com.nds.epg.videoguard.PPVType;

public class PlannerRequestImplTest {

	@Before
	public void setUp() throws Exception {
		NativeLoader.loadEngineSo();
	}

	@After
	public void tearDown() throws Exception {
	}

	@Test(expected = IllegalArgumentException.class)
	public void testRegisterPlannerRequestListener() {
		PlannerRequest plannerRequest = null;

		PlannerManager pm = PlannerManager.getInstance();
		Hashtable hashTable = new Hashtable();

		/* cancellation does not check metadata */
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.CANCEL_BOOKING);
		hashTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(PlannerParam.BookingCancellationType.DELETE_ITEM));
		
		requestInfo.setRequestParams(hashTable);

		try {
			plannerRequest = pm.createPlannerRequest(requestInfo);
		} catch (PlannerException e) {
			fail("Did not expect an exception..!!");
		}

		plannerRequest.registerPlannerRequestListener(null);
	}

	@Test
	public void testSend_with_Listener_Null() {

		PlannerRequest plannerRequest = null;

		PlannerManager pm = PlannerManager.getInstance();
		Hashtable hashTable = new Hashtable();

		/* cancellation does not check metadata */
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.CANCEL_BOOKING);

		hashTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(PlannerParam.BookingCancellationType.DELETE_ITEM));

		requestInfo.setRequestParams(hashTable);

		try {
			plannerRequest = pm.createPlannerRequest(requestInfo);
		} catch (PlannerException e) {
			fail("Did not expect an exception..!!");
		}
		try {
			plannerRequest.send();
		} catch (PlannerException e) {
			assertTrue(e.getMessageId() == PlannerException.LISTENER_NOT_REGISTERED);
		}
	}

	@Test
	public void testGetRequestInfo() {
		PlannerRequest plannerRequest = null;

		PlannerManager pm = PlannerManager.getInstance();
		Hashtable hashTable = new Hashtable();

		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.CANCEL_BOOKING);
		hashTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(PlannerParam.BookingCancellationType.DELETE_ITEM));
		
		requestInfo.setRequestParams(hashTable);
		try {
			plannerRequest = pm.createPlannerRequest(requestInfo);
		} catch (PlannerException e) {
			fail("Did not expect an exception..!!");
		}

		assertTrue(plannerRequest.getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING);
	}

	@Test
	public void testSend() {
		PlannerRequest plannerRequest = null;
		PlannerRequestListener plannerRequestListener = new LocalPlannerRequestListener();
		PlannerManager pm = PlannerManager.getInstance();
		Hashtable hashTable = new Hashtable();

		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.CANCEL_BOOKING);
		hashTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(PlannerParam.BookingCancellationType.DELETE_ITEM));
		
		requestInfo.setRequestParams(hashTable);
		try {
			plannerRequest = pm.createPlannerRequest(requestInfo);
		} catch (PlannerException e) {
			fail("Did not expect an exception..!!");
		}

		plannerRequest.registerPlannerRequestListener(plannerRequestListener);
		try {
			plannerRequest.send();
		} catch (PlannerException e) {
			fail("Did not expect an exception..!!");
		}
		assertTrue(true);
	}

	@Test
	public void testSend_Call_Twice() {
		PlannerRequest plannerRequest = null;
		PlannerRequestListener plannerRequestListener = new LocalPlannerRequestListener();
		PlannerManager pm = PlannerManager.getInstance();
		Hashtable hashTable = new Hashtable();

		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.CANCEL_BOOKING);
		hashTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(PlannerParam.BookingCancellationType.DELETE_ITEM));
		requestInfo.setRequestParams(hashTable);

		try {
			plannerRequest = pm.createPlannerRequest(requestInfo);
		} catch (PlannerException e) {
			fail("Did not expect an exception..!!");
		}

		plannerRequest.registerPlannerRequestListener(plannerRequestListener);
		try {
			plannerRequest.send();
		} catch (PlannerException e) {
			fail("Did not expect an exception..!!");
		}
		try {
			plannerRequest.send();
		} catch (PlannerException e) {
			assertTrue(e.getMessageId() == PlannerException.INVALID_OPERATION);
		}
	}

	//@Test
	public void testSend_Book_TBR() {
		PlannerRequest plannerRequest = null;
		PlannerRequestListener plannerRequestListener = new LocalPlannerRequestListener();
		PlannerManager pm = PlannerManager.getInstance();
		Hashtable hashTable = new Hashtable();
		PlannerTBRInfo TBRInfo = PlannerTBRInfo.getTBRInfo();

		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(PlannerParam.BookingType.RECORD));
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(PlannerParam.BookingRecurrence.SINGLE));
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(PlannerParam.BookingStrategy.TIMEBASE));
		hashTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));

		hashTable.put(new Integer(PlannerRequestParamType.KEEP_OPTION),
				new Boolean(true));

		TBRInfo.setNumberOfActiveRecordingsOnDisk(5);
		TBRInfo.setRecordDuration(300);
		TBRInfo.setRecordEndTime(10000);
		TBRInfo.setRecordFrequency(PlannerParam.TBRFrequency.DAILY);
		TBRInfo.setRecordStartTime(500);
		TBRInfo.setRecordTitle("TBR_TITLE");
		hashTable.put(new Integer(
				PlannerRequestParamType.TIME_BASED_RECORDING_INFO), TBRInfo);
		requestInfo.setRequestParams(hashTable);
		try {
			plannerRequest = pm.createPlannerRequest(requestInfo);
		} catch (PlannerException e) {
		}
		plannerRequest.registerPlannerRequestListener(plannerRequestListener);
		try {
			plannerRequest.send();
		} catch (PlannerException e) {
			fail("Did not expect an exception..!!");
		}
		assertTrue(true);
	}
	
	@Test
	public void testSetRequestParams_Valid_PurchaseOption_n_PPV() {
		/* set both Purchase option & PPV type, this test should pass */
		PurchaseOptionImpl purchaseOption = new PurchaseOptionImpl();
		PurchaseAuxiliaryDataImpl aux = new PurchaseAuxiliaryDataImpl();
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.CANCEL_BOOKING);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.PURCHASE_OPTIONS),
				purchaseOption);
		/* Invalid PPV data type */
		hashTable.put(new Integer(PlannerRequestParamType.PPV_TYPE),
				new Integer(PPVType.IPPV));
		hashTable.put(new Integer(PlannerRequestParamType.PURCHASE_AUX_DATA),
				aux);
		requestInfo.setRequestParams(hashTable);
		try {
			PlannerRequest plannerRequest = pm.createPlannerRequest(requestInfo);
			PlannerRequestListener plannerRequestListener = new LocalPlannerRequestListener();
			plannerRequest.registerPlannerRequestListener(plannerRequestListener);
			plannerRequest.send();
		} catch (PlannerException e) {
			fail("Unexpected exception during planner request");
			e.printStackTrace();
		}
	}

	private class LocalPlannerRequestListener implements PlannerRequestListener {
		public void onPlannerResponse(PlannerResponseEvent responseEvent) {

		}
	}
}
