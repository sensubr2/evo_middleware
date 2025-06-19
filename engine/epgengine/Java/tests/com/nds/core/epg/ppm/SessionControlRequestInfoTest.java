package com.nds.core.epg.ppm;

import static org.junit.Assert.*;

import java.util.Hashtable;

import org.junit.After;
import org.junit.AfterClass;
import org.junit.Before;
import org.junit.BeforeClass;
import org.junit.Test;

import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerManager;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerSessionControlData;
import com.nds.loader.NativeLoader;

public class SessionControlRequestInfoTest {

	@Before
	public void setUp() throws Exception {
		NativeLoader.loadEngineSo();
	}

	@After
	public void tearDown() throws Exception {
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSessionControl_null_param() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.SESSION_CONTROL);

		Hashtable ht = new Hashtable();
		ht.put(new Integer(PlannerRequestParamType.SESSION_CONTROL_DATA), pm);   // pm is not instance of session control

		requestInfo.setRequestParams(ht);

	}

	@Test(expected = IllegalArgumentException.class)
	public void testSessionControl_invalid_param() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.SESSION_CONTROL);

		Hashtable ht = new Hashtable();
		ht.put(new Integer(PlannerRequestParamType.SESSION_CONTROL_DATA),
				new Boolean(true));

		requestInfo.setRequestParams(ht);
	}

	@Test
	public void testSessionControl_EnableAll() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setOperationType(PlannerParam.SessionParam.SessionOperationType.ENABLE_ALL);

		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.SESSION_CONTROL);

		Hashtable ht = new Hashtable();
		ht.put(new Integer(PlannerRequestParamType.SESSION_CONTROL_DATA),
				sessionControl);
		ht.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(
				PlannerParam.TargetType.LOCAL_PVR));

		requestInfo.setRequestParams(ht);
		try {
			PlannerRequest request = pm.createPlannerRequest(requestInfo);
		} catch (PlannerException e) {
			fail("Exeception during create / send request");
			e.printStackTrace();
		}
	}
	
	@Test
	public void testSessionControl_StartSesstion() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setOperationType(PlannerParam.SessionParam.SessionOperationType.RESUME);
		sessionControl.setStartOption(PlannerParam.SessionParam.SessionStartOption.START_NOW);

		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.SESSION_CONTROL);

		Hashtable ht = new Hashtable();
		ht.put(new Integer(PlannerRequestParamType.SESSION_CONTROL_DATA),
				sessionControl);
		ht.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(
				PlannerParam.TargetType.LOCAL_PVR));

		requestInfo.setRequestParams(ht);
		try {
			PlannerRequest request = pm.createPlannerRequest(requestInfo);
		} catch (PlannerException e) {
			fail("Exeception during create / send request");
			e.printStackTrace();
		}
	}
}
