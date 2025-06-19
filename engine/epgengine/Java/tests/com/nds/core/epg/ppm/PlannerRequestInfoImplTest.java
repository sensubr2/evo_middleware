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
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerParam.BookingUpdateType;
import com.nds.epg.videoguard.PPVType;
import com.nds.epg.videoguard.PurchaseOption;

public class PlannerRequestInfoImplTest {

	@Before
	public void setUp() throws Exception {
		NativeLoader.loadEngineSo();
	}

	@After
	public void tearDown() throws Exception {
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Null_Hashtable() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = null;

		requestInfo.setRequestParams(hashTable);

	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Null_Hashtable_Array() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable[] hashTable = null;

		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Hashtable_Size_Zero() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable[] hashTable = new Hashtable[1];

		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Null_Locator() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.LOCATOR),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Null_Target() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.TARGET_NAME),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Null_TBRInfo() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(
				PlannerRequestParamType.TIME_BASED_RECORDING_INFO),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Null_DVBEventInfo() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(
				new Integer(PlannerRequestParamType.DVB_EVENT_INFORMATION),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_LockOption_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.LOCK_OPTION),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_KeepOption_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.KEEP_OPTION),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_CopyFlag_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.COPY_FLAG),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_AutoDeleteOption_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(PlannerRequestParamType.AUTO_DELETE_OPTION,
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_SaveFromRBOption_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.SAVE_FROM_RB_OPTION),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_IgnoreConflict_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.IGNORE_CONFLICT),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_IsViewed_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.IS_VIEWED),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_ProgressivePlaybackOption_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(
				PlannerRequestParamType.PROGRESSIVE_PLAYBACK_OPTION),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_AutoTuneOption_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.AUTO_TUNE_OPTION),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_GroupID_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.GROUP_ID),
				new Boolean(true));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_FinalExpiryDate_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.FINAL_EXPIRY_DATE),
				new Boolean(true));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_PurchaseOption_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.PURCHASE_OPTIONS),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_PPVType_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.PPV_TYPE),
				new Boolean(true));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_PurchaseCombination_PPV() {
		/* set only PPV type */
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.PPV_TYPE),
				new Integer(PPVType.IPPV));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_PurchaseCombination_PurchaseOption() {
		/* set only Purchase option */
		PurchaseOptionImpl purchaseOption = new PurchaseOptionImpl();
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.PURCHASE_OPTIONS),
				purchaseOption);
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Valid_PurchaseCombination_InvalidData_PPV() {
		/* set both Purchase option & PPV type */
		PurchaseOptionImpl purchaseOption = new PurchaseOptionImpl();
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.PURCHASE_OPTIONS),
				purchaseOption);
		/* Invalid PPV data type */
		hashTable.put(new Integer(PlannerRequestParamType.PPV_TYPE),
				new Boolean(true));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Valid_PurchaseCombination_InvalidData_PurchaseOption() {
		/* set both Purchase option & PPV type */
		PurchaseOptionImpl purchaseOption = new PurchaseOptionImpl();
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.PURCHASE_OPTIONS),
				new Integer(10));
		/* Invalid PPV data type */
		hashTable.put(new Integer(PlannerRequestParamType.PPV_TYPE),
				new Integer(PPVType.IPPV));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_IPEventInformation_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(
				new Integer(PlannerRequestParamType.IP_EVENT_INFORMATION),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_PurchaseAuxData() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.CANCEL_BOOKING);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.PURCHASE_AUX_DATA),
				new Integer(10));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_TargetType_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Boolean(true));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingType_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Boolean(true));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingPriority_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_PRIORITY),
				new Boolean(true));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingUpdateType_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_UPDATE_TYPE),
				new Boolean(true));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_CancellationType_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_LastViewedPosition_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(
				new Integer(PlannerRequestParamType.LAST_VIEWED_POSITION),
				new Boolean(true));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingStrategy_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Boolean(true));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_TargetType_Lower_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.ANY - 1));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_TargetType_Upper_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.HOME_NETWORK_PVR + 1));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingType_Lower_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD - 1));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingType_Upper_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.TRANSCODE + 1));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingUpdateType_Lower_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_UPDATE_TYPE),
				new Integer(BookingUpdateType.UPDATE_RECORD_TO_SERIES - 1));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingUpdateType_Upper_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_UPDATE_TYPE),
				new Integer(BookingUpdateType.UPDATE_XPUSH_TO_PDL + 1));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingCancellationType_Lower_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(BookingCancellationType.STOP_ITEM - 1));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingCancellationType_Upper_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(BookingCancellationType.DELETE_PLANNER + 1));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingStrategy_Lower_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(PlannerParam.BookingStrategy.SCHEDULE - 1));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_BookingStrategy_Upper_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(PlannerParam.BookingStrategy.ON_DEMAND + 1));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_Max_Collections_Lower_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.UPDATE);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(
				PlannerRequestParamType.COLLECTION_MAX_RECORDED_EVENTS),
				new Integer(-1));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_key_Data_Type() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Boolean(true), new Boolean(true));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_key_Lower_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(new Integer(PlannerRequestParamType.LOCATOR - 1),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testSetRequestParams_Invalid_key_Upper_Limit() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		Hashtable hashTable = new Hashtable();
		hashTable.put(
				new Integer(PlannerRequestParamType.PURCHASE_OPTIONS + 1),
				new Integer(0));
		requestInfo.setRequestParams(hashTable);
	}

	@Test
	public void testGetRequestType() {
		PlannerManager pm = PlannerManager.getInstance();
		PlannerRequestInfo requestInfo = pm
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		assertTrue(PlannerRequestType.BOOK == requestInfo.getRequestType());
	}
}
