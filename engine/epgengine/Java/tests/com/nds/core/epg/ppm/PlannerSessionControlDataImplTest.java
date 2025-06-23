/**
 * 
 */
package com.nds.core.epg.ppm;

import static org.junit.Assert.*;

import org.junit.After;
import org.junit.AfterClass;
import org.junit.Before;
import org.junit.BeforeClass;
import org.junit.Test;

import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerSessionControlData;
import com.nds.loader.NativeLoader;

/**
 * @author shrinivask
 * 
 */
public class PlannerSessionControlDataImplTest {

	@Before
	public void setUp() throws Exception {
		NativeLoader.loadEngineSo();
	}

	@After
	public void tearDown() throws Exception {
	}

	/**
	 * Test method for
	 * {@link com.nds.core.epg.ppm.PlannerSessionControlDataImpl#setOperationType(int)}
	 * .
	 */
	@Test(expected = IllegalArgumentException.class)
	public void testSetOperationType_Invalid_LL() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setOperationType(PlannerParam.SessionParam.SessionOperationType.RESUME - 1);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetOperationType_Invalid_UL() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setOperationType(PlannerParam.SessionParam.SessionOperationType.DISABLE_ALL + 1);
	}

	@Test
	public void testSetOperationType() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setOperationType(PlannerParam.SessionParam.SessionOperationType.DISABLE_ALL);

		int operationType = sessionControl.getOperationType();

		assertEquals(operationType,
				PlannerParam.SessionParam.SessionOperationType.DISABLE_ALL);
	}

	/**
	 * Test method for
	 * {@link com.nds.core.epg.ppm.PlannerSessionControlDataImpl#setStartOption(int)}
	 * .
	 */
	@Test(expected = IllegalArgumentException.class)
	public void testSetStartOption_Invalid_LL() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setStartOption(PlannerParam.SessionParam.SessionStartOption.START_NOW - 1);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetStartOption_Invalid_UL() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setStartOption(PlannerParam.SessionParam.SessionStartOption.START_IN_TURN + 1);
	}

	/**
	 * Test method for
	 * {@link com.nds.core.epg.ppm.PlannerSessionControlDataImpl#getStartOption()}
	 * .
	 */
	@Test
	public void testSetStartOption() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setStartOption(PlannerParam.SessionParam.SessionStartOption.START_IN_TURN);

		int startOption = sessionControl.getStartOption();

		assertEquals(startOption,
				PlannerParam.SessionParam.SessionStartOption.START_IN_TURN);
	}

	/**
	 * Test method for
	 * {@link com.nds.core.epg.ppm.PlannerSessionControlDataImpl#setSuspendReason(int)}
	 * .
	 */
	@Test(expected = IllegalArgumentException.class)
	public void testSetPauseOption_Invalid_LL() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setSuspendReason(PlannerParam.SessionParam.SessionSuspendReason.UNKNOWN - 1);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetPauseOption_Invalid_UL() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setSuspendReason(PlannerParam.SessionParam.SessionSuspendReason.ABORTED_BY_USER + 1);
	}

	/**
	 * Test method for
	 * {@link com.nds.core.epg.ppm.PlannerSessionControlDataImpl#getSuspendReason()}
	 * .
	 */
	@Test
	public void testSetPauseOption() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setSuspendReason(PlannerParam.SessionParam.SessionSuspendReason.ABORTED_BY_USER);

		int pauseOption = sessionControl.getSuspendReason();
		assertEquals(pauseOption,
				PlannerParam.SessionParam.SessionSuspendReason.ABORTED_BY_USER);
	}

	/**
	 * Test method for
	 * {@link com.nds.core.epg.ppm.PlannerSessionControlDataImpl#setStopOption(int)}
	 * .
	 */
	@Test(expected = IllegalArgumentException.class)
	public void testSetStopOption_Invalid_LL() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setStopOption(PlannerParam.SessionParam.SessionStopOption.NORMAL - 1);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetStopOption_Invalid_UL() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setStopOption(PlannerParam.SessionParam.SessionStopOption.REMOVE_HISTORY + 1);
	}

	/**
	 * Test method for
	 * {@link com.nds.core.epg.ppm.PlannerSessionControlDataImpl#getStopOption()}
	 * .
	 */
	@Test
	public void testSetStopOption() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		sessionControl
				.setStopOption(PlannerParam.SessionParam.SessionStopOption.REMOVE_HISTORY);

		int stopOption = sessionControl.getStopOption();

		assertEquals(stopOption,
				PlannerParam.SessionParam.SessionStopOption.REMOVE_HISTORY);
	}

	/**
	 * Test method for
	 * {@link com.nds.core.epg.ppm.PlannerSessionControlDataImpl#PlannerSessionControlDataImpl()}
	 * .
	 */
	@Test
	public void testPlannerSessionControlDataImpl() {
		PlannerSessionControlDataImpl sessionControl = PlannerSessionControlData
				.getPlannerSessionControlData();

		assertNotNull(sessionControl);
	}

}
