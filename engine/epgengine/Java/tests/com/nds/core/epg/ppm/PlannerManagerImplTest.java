package com.nds.core.epg.ppm;

import static org.junit.Assert.*;

import org.junit.After;
import org.junit.AfterClass;
import org.junit.Before;
import org.junit.BeforeClass;
import org.junit.Test;

import com.nds.loader.NativeLoader;
import com.nds.epg.appbase.JNI;
import com.nds.epg.ppm.*;
import com.nds.core.epg.ppm.PlannerManagerImpl;

public class PlannerManagerImplTest {

	@BeforeClass
	public static void setUp() throws Exception {
		NativeLoader.loadEngineSo();
	}

	@AfterClass
	public static void tearDown() throws Exception {
	}

	@Test(expected = IllegalArgumentException.class)
	public void testCreatePlannerRequestInfo_Parameter_Lower_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		pm.createPlannerRequestInfo(PlannerRequestType.BOOK - 1);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testCreatePlannerRequestInfo_Parameter_Upper_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		pm.createPlannerRequestInfo(PlannerRequestType.SESSION_CONTROL + 1);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testCreatePlannerRequest_Null_Param() throws PlannerException {
		PlannerManager pm = PlannerManager.getInstance();
		try {
			PlannerRequest plannerRequest = pm.createPlannerRequest(null);
		} catch (PlannerException e) {
		}
	}

	@Test
	public void testCreatePlannerRequestInfo_RequestInfo_With_Null_Hashtable() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		try {
			pm.createPlannerRequest(requestInfo);
		} catch (PlannerException e) {
			assertTrue(e.getMessageId() == PlannerException.INVALID_PARAMETER);
		}
	}

	/*
	 * @Test(expected = PlannerException.class) public void
	 * testCreatePlannerRequest_Null_RequestParam() throws PlannerException {
	 * PlannerManager pm = PlannerManager.getInstance();
	 * pm.createPlannerRequest(null); }
	 */
	@Test(expected = IllegalArgumentException.class)
	public void testAddPlannerEventListener_Null_Param() {
		PlannerManager pm = PlannerManager.getInstance();
		pm.addPlannerEventListener(
				PlannerManager.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK, null);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testAddPlannerEventListener_Param_Out_Of_Range() {
		PlannerEventListener plannerEventListener = new LocalPlannerEventListener();
		PlannerManager pm = PlannerManager.getInstance();

		pm.addPlannerEventListener(
				PlannerManager.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK - 1,
				plannerEventListener);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testRemovePlannerEventListener_Null_Param() {
		PlannerManager pm = PlannerManager.getInstance();
		pm.removePlannerEventListener(
				PlannerManager.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK, null);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testRemovePlannerEventListener_Param_Out_Of_Range() {

		PlannerEventListener plannerEventListener = new LocalPlannerEventListener();
		PlannerManager pm = PlannerManager.getInstance();

		pm.removePlannerEventListener(
				PlannerManager.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK - 1,
				plannerEventListener);
	}

	@Test
	public void testGetInstance() {
		PlannerManager pm = PlannerManager.getInstance();
		assertTrue(pm != null);
	}

	@Test
	public void testGetInstance_Call_Twice() {
		PlannerManager first_pm = PlannerManager.getInstance();
		PlannerManager second_pm = PlannerManager.getInstance();
		assertTrue(first_pm == second_pm);
	}

	@Test
	public void testThrowPPMExceptionFromReturnStatus_PlannerException_INVALID_PARAMETER() {
		try {
			PlannerManagerImpl
					.throwPPMExceptionFromReturnStatus(PlannerException.INVALID_PARAMETER);
			fail("Expected an exception..!!");
		} catch (PlannerException e) {
			assertTrue(PlannerException.INVALID_PARAMETER == e.getMessageId());
		}
	}

	@Test
	public void testThrowPPMExceptionFromReturnStatus_PlannerException_ILLEGAL_OPERATION() {
		try {
			PlannerManagerImpl
					.throwPPMExceptionFromReturnStatus(PlannerException.ILLEGAL_OPERATION);
			fail("Expected an exception..!!");
		} catch (PlannerException e) {
			assertTrue(PlannerException.ILLEGAL_OPERATION == e.getMessageId());
		}
	}

	@Test
	public void testThrowPPMExceptionFromReturnStatus_PlannerException_RESOURCE_UNAVAILABLE() {
		try {
			PlannerManagerImpl
					.throwPPMExceptionFromReturnStatus(PlannerException.RESOURCE_UNAVAILABLE);
			fail("Expected an exception..!!");
		} catch (PlannerException e) {
			assertTrue(PlannerException.RESOURCE_UNAVAILABLE == e
					.getMessageId());
		}
	}

	@Test
	public void testThrowPPMExceptionFromReturnStatus_PlannerException_INVALID_OPERATION() {
		try {
			PlannerManagerImpl
					.throwPPMExceptionFromReturnStatus(PlannerException.INVALID_OPERATION);
			fail("Expected an exception..!!");
		} catch (PlannerException e) {
			assertTrue(PlannerException.INVALID_OPERATION == e.getMessageId());
		}
	}

	@Test
	public void testThrowPPMExceptionFromReturnStatus_PlannerException_FAILED() {
		try {
			PlannerManagerImpl
					.throwPPMExceptionFromReturnStatus(PlannerException.FAILED);
			fail("Expected an exception..!!");
		} catch (PlannerException e) {
			assertTrue(PlannerException.FAILED == e.getMessageId());
		}
	}

	@Test
	public void testThrowPPMExceptionFromReturnStatus_PlannerException_REQUEST_EXCEED_MAX_COUNT() {
		try {
			PlannerManagerImpl
					.throwPPMExceptionFromReturnStatus(PlannerException.REQUEST_EXCEED_MAX_COUNT);
			fail("Expected an exception..!!");
		} catch (PlannerException e) {
			assertTrue(PlannerException.REQUEST_EXCEED_MAX_COUNT == e
					.getMessageId());
		}
	}

	@Test
	public void testThrowPPMExceptionFromReturnStatus_PlannerException_INVALID_REQUEST_HANDLE() {
		try {
			PlannerManagerImpl
					.throwPPMExceptionFromReturnStatus(PlannerException.INVALID_REQUEST_HANDLE);
			fail("Expected an exception..!!");
		} catch (PlannerException e) {
			assertTrue(PlannerException.INVALID_REQUEST_HANDLE == e
					.getMessageId());
		}
	}

	@Test
	public void testThrowPPMExceptionFromReturnStatus_PlannerException_LISTENER_NOT_REGISTERED() {
		try {
			PlannerManagerImpl
					.throwPPMExceptionFromReturnStatus(PlannerException.LISTENER_NOT_REGISTERED);
			fail("Expected an exception..!!");
		} catch (PlannerException e) {
			assertTrue(PlannerException.LISTENER_NOT_REGISTERED == e
					.getMessageId());
		}
	}

	@Test
	public void testThrowPPMExceptionFromReturnStatus_PlannerException_JNI_OK() {
		try {
			PlannerManagerImpl.throwPPMExceptionFromReturnStatus(JNI.OK);
			// pass by default
		} catch (PlannerException e) {
			fail("Did not expected an exception..!!");
		}
	}

	@Test
	public void testThrowPPMExceptionFromReturnStatus_PlannerException_UNKNOWN() {
		try {
			PlannerManagerImpl.throwPPMExceptionFromReturnStatus(-1);
			fail("Expected an exception..!!");
		} catch (PlannerException e) {
			assertTrue(PlannerException.FAILED == e.getMessageId());
		}
	}

	class LocalPlannerEventListener implements PlannerEventListener {
		public void onPlannerEvent(PlannerEvent plannerEvent) {
		}
	}
}
