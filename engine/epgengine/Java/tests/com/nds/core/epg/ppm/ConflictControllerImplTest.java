package com.nds.core.epg.rcm;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.fail;

import java.util.Hashtable;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;

import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.test.JunitHelper;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.rcm.ConflictActionEvent;
import com.nds.epg.rcm.ConflictCheckActionEvent;
import com.nds.epg.rcm.ConflictItemList;
import com.nds.epg.rcm.ConflictSetsRetrievalActionEvent;
import com.nds.epg.rcm.ConflictResolutionActionEvent;
import com.nds.epg.rcm.ConflictActionListener;
import com.nds.epg.rcm.ConflictController;
import com.nds.epg.rcm.ConflictException;
import com.nds.epg.rcm.ConflictItem;
import com.nds.epg.rcm.ConflictItemsRetrievalActionEvent;
import com.nds.epg.rcm.ConflictParam;
import com.nds.epg.rcm.ConflictParamType;
import com.nds.epg.rcm.ConflictSet;
import com.nds.epg.rcm.ConflictStatus;
import com.nds.epg.rcm.ResourceConflictManager;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.system.DiskPartitionType;
import com.nds.loader.NativeLoader;

public class ConflictControllerImplTest {
	ConflictSet[] set = null;
	ConflictItemList items = null;

	private int svcId = 5;
	private int eventId = 99;
	private int tsId = 22;
	private int onId = 34;
	private int requestTag = 0;

	@Before
	public void setUp() throws Exception {
		NativeLoader.loadEngineSo();
	}

	@After
	public void tearDown() throws Exception {
	}

	@Test
	public void testGetConflictInitiatorInfo() {
		ConflictController conflictController = this.createConflictController();
		Hashtable ht = conflictController.getConflictInitiatorInfo();

		Integer intValue = (Integer) ht.get(new Integer(
				ConflictParamType.CONFLICT_ITEM_TYPE));

		assertEquals(ConflictParam.ConflictItemType.RECORD, intValue.intValue());

		if (ConflictParam.ConflictItemType.RECORD != intValue.intValue()) {
			fail("Conflict Item Type mismatch!!");
		}

		intValue = (Integer) ht.get(new Integer(
				ConflictParamType.DISK_PARTITION_TYPE));

		assertEquals(DiskPartitionType.USER, intValue.intValue());

		DVBEventLocator dvbEventLocator = (DVBEventLocator) ht.get(new Integer(
				ConflictParamType.LOCATOR));

		assertEquals(eventId, dvbEventLocator.getEventId());
	}

	@Test(expected = IllegalArgumentException.class)
	public void testRegisterConflictActionListener_null_listener() {
		ConflictController conflictController = this.createConflictController();

		System.out
				.println("ConflictControllerImplTest.testRegisterConflictActionListener_null_listener()");

		try {
			conflictController.registerConflictActionListener(null);
		} catch (ConflictException e) {
			System.out
					.println("testRegisterConflictActionListener_null_listener ConflictException : "
							+ e.getMessage());
		}
	}

	@Test
	public void testRegisterConflictActionListener_valid_listener() {
		ConflictController test = this.createConflictController();
		ConflictActionResponseListener conflictActionResponseListener = new ConflictActionResponseListener();

		try {
			test.registerConflictActionListener(conflictActionResponseListener);
		} catch (ConflictException e) {
			System.out
					.println("testRegisterConflictActionListener_valid_listener ConflictException : "
							+ e.getMessage());
		}
		test.deRegisterConflictActionListener(conflictActionResponseListener);
		try {
			test.dispose();
		} catch (ConflictException e) {
			System.out
					.println("ConflictControllerImplTest.testRegisterConflictActionListener_valid_listener()dispose failed");
			e.printStackTrace();
		}
	}

	@Test(expected = IllegalArgumentException.class)
	public void testDeRegisterConflictActionListener_null_listener() {
		ConflictController conflictController = this.createConflictController();

		conflictController.deRegisterConflictActionListener(null);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testDeRegisterConflictActionListener_invalid_listener() {
		ConflictController conflictController = this.createConflictController();
		;
		ConflictActionResponseListener conflictActionResponseListener = new ConflictActionResponseListener();

		conflictController
				.deRegisterConflictActionListener(conflictActionResponseListener);
	}

	@Test
	public void testDeRegisterConflictActionListener_valid_listener() {
		ConflictController conflictController = this.createConflictController();
		ConflictActionResponseListener conflictActionResponseListener = new ConflictActionResponseListener();

		try {
			conflictController
					.registerConflictActionListener(conflictActionResponseListener);
		} catch (ConflictException e) {
			System.out
					.println("testDeRegisterConflictActionListener_valid_listener ConflictException : "
							+ e.getMessage());
		}
		conflictController
				.deRegisterConflictActionListener(conflictActionResponseListener);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testCheckConflict_null_listener() {
		ConflictController conflictController = this.createConflictController();

		try {
			conflictController.checkConflict();
		} catch (ConflictException e) {

			System.out.println("ConflictException : " + e.getMessage());
		}
	}

	@Test
	public void testCheckConflict() {
		ConflictController conflictController = this.createConflictController();
		ConflictActionResponseListener conflictActionResponseListener = new ConflictActionResponseListener();

		try {
			conflictController
					.registerConflictActionListener(conflictActionResponseListener);
		} catch (ConflictException e1) {
			System.out.println("ConflictException : " + e1.getMessage());
		}

		try {
			this.requestTag = conflictController.checkConflict();
		} catch (ConflictException e) {
			conflictController
					.deRegisterConflictActionListener(conflictActionResponseListener);
			fail("Check failed!!!!");
		}

		JunitHelper.triggerSelfEvent();
		conflictController
				.deRegisterConflictActionListener(conflictActionResponseListener);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testGetConflictSets_null_listener() {
		ConflictController conflictController = this.createConflictController();

		try {
			this.requestTag = conflictController
					.getConflictSets(ConflictParam.ConflictType.TUNER_PREDICTED);
		} catch (ConflictException e) {
			System.out.println("ConflictException : " + e.getMessage());
		}
	}

	@Test
	public void testGetConflictSets() {
		ConflictController conflictController = this.createConflictController();
		ConflictActionResponseListener conflictActionResponseListener = new ConflictActionResponseListener();

		try {
			conflictController
					.registerConflictActionListener(conflictActionResponseListener);
		} catch (ConflictException e1) {
			System.out.println("ConflictException : " + e1.getMessage());
		}

		try {
			this.requestTag = conflictController
					.getConflictSets(ConflictParam.ConflictType.DECODER_IMMEDIATE);
		} catch (ConflictException e) {
			conflictController
					.deRegisterConflictActionListener(conflictActionResponseListener);
			fail("GetConflictSets failed!!!!");
		}

		JunitHelper.triggerSelfEvent();
		conflictController
				.deRegisterConflictActionListener(conflictActionResponseListener);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testGetConflictItemList_null_listener() {
		ConflictController conflictController = this.createConflictController();

		try {
			conflictController
					.getConflictItemList(ConflictParam.ConflictType.TUNER_PREDICTED);
		} catch (ConflictException e) {
			System.out.println("ConflictException : " + e.getMessage());
		}
	}

	@Test
	public void testGetConflictItemList() {
		ConflictController conflictController = this.createConflictController();
		ConflictActionResponseListener conflictActionResponseListener = new ConflictActionResponseListener();

		try {
			conflictController
					.registerConflictActionListener(conflictActionResponseListener);
		} catch (ConflictException e1) {
			System.out.println("ConflictException : " + e1.getMessage());
		}

		try {
			this.requestTag = conflictController
					.getConflictItemList(ConflictParam.ConflictType.TUNER_PREDICTED);
		} catch (ConflictException e) {
			conflictController
					.deRegisterConflictActionListener(conflictActionResponseListener);

			System.out.println("ConflictException : " + e.getMessage());
		}

		JunitHelper.triggerSelfEvent();
		conflictController
				.deRegisterConflictActionListener(conflictActionResponseListener);
	}

	@Test
	public void testGetConflictActions() {
		ConflictController conflictController = this.createConflictController();
		ConflictActionResponseListener conflictActionResponseListener = new ConflictActionResponseListener();

		try {
			conflictController
					.registerConflictActionListener(conflictActionResponseListener);
		} catch (ConflictException e1) {
			System.out.println("ConflictException : " + e1.getMessage());
		}

		try {
			int checkActionRequestTag = 0;

			checkActionRequestTag = conflictController.checkConflict();

		} catch (ConflictException e) {
			conflictController
					.deRegisterConflictActionListener(conflictActionResponseListener);
			fail("Check failed!!!!");
		}
		JunitHelper.triggerSelfEvent();

		try {
			conflictController
					.getConflictItemList(ConflictParam.ConflictType.TUNER_PREDICTED);
		} catch (ConflictException e) {
			conflictController
					.deRegisterConflictActionListener(conflictActionResponseListener);

			fail("Get Items failed!!!!");
		}

		JunitHelper.triggerSelfEvent();

		try {
			conflictController
					.getConflictSets(ConflictParam.ConflictType.TUNER_PREDICTED);

		} catch (ConflictException e) {
			conflictController
					.deRegisterConflictActionListener(conflictActionResponseListener);

			fail("Get Items failed!!!!");
		}
		JunitHelper.triggerSelfEvent();

		try {
			ConflictItem[] conflictItems = new ConflictItemImpl[1];

			for (int i = 0; (i < conflictItems.length) && (0 < items.size()); i++) {
				conflictItems[0] = (ConflictItem) items.get(i);
				break;
			}
			conflictController.resolveConflict(
					ConflictParam.ConflictType.TUNER_PREDICTED, conflictItems);

		} catch (ConflictException e) {
			conflictController
					.deRegisterConflictActionListener(conflictActionResponseListener);
			System.out.println("ConflictException : " + e.getMessage());
		}

		JunitHelper.triggerSelfEvent();

		try {
			conflictController.resolveConflict(
					ConflictParam.ConflictType.TUNER_PREDICTED, this.set[0]);
		} catch (ConflictException e) {
			conflictController
			.deRegisterConflictActionListener(conflictActionResponseListener);			
			fail("resolve failed!!!!");
		}

		JunitHelper.triggerSelfEvent();

		conflictController
				.deRegisterConflictActionListener(conflictActionResponseListener);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testResolveConflictIntConflictSet_null_listener() {
		ConflictController conflictController = this.createConflictController();
		ConflictSet set = new ConflictSetImpl();

		try {
			conflictController.resolveConflict(
					ConflictParam.ConflictType.TUNER_PREDICTED, set);
		} catch (ConflictException e) {
			System.out.println("ConflictException : " + e.getMessage());
		}
	}

	@Test(expected = IllegalArgumentException.class)
	public void testResolveConflictIntConflictSet_null_set() {
		ConflictController conflictController = this.createConflictController();
		ConflictSet set = null;

		try {
			conflictController.resolveConflict(
					ConflictParam.ConflictType.TUNER_PREDICTED, set);
		} catch (ConflictException e) {
			System.out.println("ConflictException : " + e.getMessage());
		}
	}

	@Test
	public void testResolveConflictIntConflictSet() {
		ConflictController conflictController = this.createConflictController();
		ConflictActionResponseListener conflictActionResponseListener = new ConflictActionResponseListener();
		ConflictSet set = null;

		try {
			conflictController
					.registerConflictActionListener(conflictActionResponseListener);
		} catch (ConflictException e1) {
			System.out.println("ConflictException : " + e1.getMessage());
		}

		try {
			conflictController.resolveConflict(
					ConflictParam.ConflictType.TUNER_PREDICTED, set);
		} catch (ConflictException e) {
			conflictController
					.deRegisterConflictActionListener(conflictActionResponseListener);
			System.out.println("ConflictException : " + e.getMessage());
		}

		conflictController
				.deRegisterConflictActionListener(conflictActionResponseListener);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testResolveConflictIntConflictItemArray_null_items() {
		ConflictController conflictController = this.createConflictController();
		ConflictActionResponseListener conflictActionResponseListener = new ConflictActionResponseListener();
		ConflictItem[] conflictItems = new ConflictItemImpl[2];

		try {
			conflictController
					.registerConflictActionListener(conflictActionResponseListener);
		} catch (ConflictException e1) {
			System.out.println("ConflictException : " + e1.getMessage());
		}

		try {
			conflictController.resolveConflict(
					ConflictParam.ConflictType.TUNER_PREDICTED, conflictItems);
		} catch (ConflictException e) {
			conflictController
					.deRegisterConflictActionListener(conflictActionResponseListener);
			System.out.println("ConflictException : " + e.getMessage());
		}

		conflictController
				.deRegisterConflictActionListener(conflictActionResponseListener);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testResolveConflictIntConflictItemArray() {
		ConflictController conflictController = this.createConflictController();
		ConflictActionResponseListener conflictActionResponseListener = new ConflictActionResponseListener();
		ConflictItem[] conflictItems = new ConflictItemImpl[2];

		try {
			conflictController
					.registerConflictActionListener(conflictActionResponseListener);
		} catch (ConflictException e1) {
			System.out.println("ConflictException : " + e1.getMessage());
		}

		try {
			conflictController.resolveConflict(
					ConflictParam.ConflictType.TUNER_PREDICTED, conflictItems);
		} catch (ConflictException e) {
			conflictController
					.deRegisterConflictActionListener(conflictActionResponseListener);
			System.out.println("ConflictException : " + e.getMessage());
		}

		conflictController
				.deRegisterConflictActionListener(conflictActionResponseListener);
	}

	/*
	 * @Test public void testTestConflictResolution_null_items() {
	 * ConflictController conflictController = this.createConflictController();
	 * ConflictActionResponseListener conflictActionResponseListener = new
	 * ConflictActionResponseListener(); ConflictItem[] conflictItems = new
	 * ConflictItemImpl[2];
	 * 
	 * try { conflictController
	 * .registerConflictActionListener(conflictActionResponseListener); } catch
	 * (ConflictException e1) { System.out.println("ConflictException : " +
	 * e1.getMessage()); }
	 * 
	 * try { conflictItems[0] = new ConflictItemImpl(); conflictItems[1] = new
	 * ConflictItemImpl(); conflictController.testConflictResolution(
	 * ConflictParam.ConflictType.TUNER_PREDICTED, conflictItems); } catch
	 * (ConflictException e) { conflictController
	 * .deRegisterConflictActionListener(conflictActionResponseListener);
	 * System.out.println("ConflictException : " + e.getMessage()); }
	 * 
	 * conflictController
	 * .deRegisterConflictActionListener(conflictActionResponseListener); }
	 * 
	 * @Test public void testTestConflictResolution() { ConflictController
	 * conflictController = this.createConflictController();
	 * ConflictActionResponseListener conflictActionResponseListener = new
	 * ConflictActionResponseListener(); ConflictItem[] conflictItems = new
	 * ConflictItemImpl[2];
	 * 
	 * try { conflictController
	 * .registerConflictActionListener(conflictActionResponseListener); } catch
	 * (ConflictException e1) { System.out.println("ConflictException : " +
	 * e1.getMessage()); }
	 * 
	 * try { conflictItems[0] = new ConflictItemImpl(); conflictItems[1] = new
	 * ConflictItemImpl(); conflictController.testConflictResolution(
	 * ConflictParam.ConflictType.TUNER_PREDICTED, conflictItems); } catch
	 * (ConflictException e) { conflictController
	 * .deRegisterConflictActionListener(conflictActionResponseListener);
	 * System.out.println("ConflictException : " + e.getMessage()); }
	 * 
	 * conflictController
	 * .deRegisterConflictActionListener(conflictActionResponseListener); }
	 * 
	 * @Test public void testDispose() {
	 * 
	 * ConflictController conflictController = this.createConflictController();
	 * ConflictActionResponseListener conflictActionResponseListener = new
	 * ConflictActionResponseListener(); ConflictSet set = new
	 * ConflictSetImpl(); ConflictItemImpl[] conflictItems = new
	 * ConflictItemImpl[2];
	 * 
	 * try { conflictController
	 * .registerConflictActionListener(conflictActionResponseListener); } catch
	 * (ConflictException e1) { System.out.println("ConflictException : " +
	 * e1.getMessage()); }
	 * 
	 * try { int checkActionRequestTag = 0;
	 * 
	 * checkActionRequestTag = conflictController.checkConflict();
	 * natJUNIT_TriggerSelfEvent(); if (this.requestTag ==
	 * checkActionRequestTag) { System.out.println("testCheckConflict pass"); }
	 * else { // fail("Check response not recevied properly !!!!"); }
	 * 
	 * } catch (ConflictException e) { conflictController
	 * .deRegisterConflictActionListener(conflictActionResponseListener);
	 * fail("Check failed!!!!"); }
	 * 
	 * try { conflictController
	 * .getConflictItemList(ConflictParam.ConflictType.TUNER_PREDICTED); } catch
	 * (ConflictException e) { conflictController
	 * .deRegisterConflictActionListener(conflictActionResponseListener);
	 * 
	 * fail("Get Items failed!!!!"); }
	 * 
	 * try { conflictController.resolveConflict(
	 * ConflictParam.ConflictType.TUNER_PREDICTED, set); } catch
	 * (ConflictException e) { fail("resolve failed!!!!"); }
	 * 
	 * try { conflictItems[0] = new ConflictItemImpl(); conflictItems[1] = new
	 * ConflictItemImpl(); conflictController.resolveConflict(
	 * ConflictParam.ConflictType.TUNER_PREDICTED, conflictItems);
	 * 
	 * } catch (ConflictException e) { conflictController
	 * .deRegisterConflictActionListener(conflictActionResponseListener);
	 * System.out.println("ConflictException : " + e.getMessage()); }
	 * 
	 * try { conflictController.dispose(); } catch (ConflictException e) {
	 * conflictController
	 * .deRegisterConflictActionListener(conflictActionResponseListener);
	 * System.out.println("ConflictException : " + e.getMessage()); } }
	 */

	private ConflictController createConflictController() {
		ConflictController conflictController = null;
		DVBEventLocator dvbEventLocator = null;

		try {
			dvbEventLocator = new DVBEventLocatorImpl(
					Locator.LOCATOR_TYPE_DVB_EVENT, eventId, svcId, tsId, onId);
		} catch (InvalidLocatorException ex) {
			fail("Locator creation failed");
		}

		Hashtable ht = new Hashtable();
		ht.put(new Integer(ConflictParamType.LOCATOR), dvbEventLocator);
		ht.put(new Integer(ConflictParamType.CONFLICT_ITEM_TYPE), new Integer(
				ConflictParam.ConflictItemType.RECORD));

		ht.put(new Integer(ConflictParamType.TARGET_TYPE), new Integer(2));
		ht.put(new Integer(ConflictParamType.DISK_PARTITION_TYPE), new Integer(
				DiskPartitionType.USER));

		try {
			conflictController = ResourceConflictManager.getInstance()
					.createConflictController(ht);
		} catch (IllegalArgumentException ex) {
			conflictController = null;
			fail("Test createConflictController failed !!!!!");
		}

		return conflictController;
	}

	public class ConflictActionResponseListener implements
			ConflictActionListener {
		public void onConflictActionNotification(ConflictActionEvent actionEvent) {
			int checkActionRequestTag = 0;
			
			checkActionRequestTag = actionEvent.getRequestTag();

			if (requestTag == checkActionRequestTag) {
				System.out.println("Testase pass for event "
						+ actionEvent.getEventType());
			} else {
			}

			switch (actionEvent.getEventType()) {
			case ConflictActionEvent.CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE: {
				ConflictItemsRetrievalActionEvent conflictItemlistResponse = (ConflictItemsRetrievalActionEvent) actionEvent;

				System.out
						.println("CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE conflictActionstatus "
								+ conflictItemlistResponse
										.getConflicActionStatus()
								+ "RequestTag "
								+ conflictItemlistResponse.getRequestTag());

				items = conflictItemlistResponse.getConflictItemList();

				System.out.println("list size " + items.size());

				for (int i = 0; i < items.size(); i++) {
					ConflictItem item = (ConflictItem) items.get(i);

					System.out
							.println("CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE itemType "
									+ item.getItemType()
									+ "jobType "
									+ item.getJobType());
				}
			}
				break;

			case ConflictActionEvent.CONFLICT_CHECK_ACTION_EVENT_TYPE: {
				ConflictCheckActionEvent conflictCheckResponse = (ConflictCheckActionEvent) actionEvent;

				System.out
						.println("CONFLICT_CHECK_ACTION_EVENT_TYPE conflictActionstatus "
								+ conflictCheckResponse
										.getConflicActionStatus()
								+ "RequestTag "
								+ conflictCheckResponse.getRequestTag());

				ConflictStatus[] conflictStatus = conflictCheckResponse
						.getConflictStatus();
				System.out.println("Status length " + conflictStatus.length);

				for (int i = 0; i < conflictStatus.length; i++) {
					System.out
							.println("CONFLICT_CHECK_ACTION_EVENT_TYPE conflictMask "
									+ conflictStatus[i].getConflictMask()
									+ "targetStatus "
									+ conflictStatus[i].getTargetStatus()
									+ "targetType "
									+ conflictStatus[i].getTargetType());
				}
			}
				break;

			case ConflictActionEvent.CONFLICT_RESOLUTION_ACTION_EVENT_TYPE: {
				ConflictResolutionActionEvent conflitctResolutionResponse = (ConflictResolutionActionEvent) actionEvent;

				System.out
						.println("CONFLICT_CHECK_ACTION_EVENT_TYPE conflictActionstatus "
								+ conflitctResolutionResponse
										.getConflicActionStatus()
								+ "RequestTag "
								+ conflitctResolutionResponse.getRequestTag());

				System.out
						.println("CONFLICT_RESOLUTION_ACTION_EVENT_TYPE conflictResolutionStatus "
								+ conflitctResolutionResponse
										.getConflictResolutionStatus());
			}
				break;

			case ConflictActionEvent.CONFLICT_SET_RETRIEVAL_ACTION_EVENT_TYPE: {
				ConflictSetsRetrievalActionEvent conflictSetsResponse = (ConflictSetsRetrievalActionEvent) actionEvent;

				System.out
						.println("CONFLICT_SET_RETRIEVAL_ACTION_EVENT_TYPE conflictActionstatus "
								+ conflictSetsResponse.getConflicActionStatus()
								+ "RequestTag "
								+ conflictSetsResponse.getRequestTag());

				set = conflictSetsResponse.getConflictSets();

				System.out.println("set size " + set.length);

				for (int i = 0; i < set.length; i++) {
					ConflictSet setItem = (ConflictSet) set[i];

					System.out
							.println("CONFLICT_SET_RETRIEVAL_ACTION_EVENT_TYPE setType "
									+ setItem.getSetType()
									+ "Target type "
									+ setItem.getTargetType());
				}
			}
				break;

			default:
				System.out.println("Callback Received for unexpected event ");
				break;
			}			

			System.out
					.println("ConflictActionResponseListener Response received Sucessfully for Request tag : "
							+ requestTag);
		}

		public ConflictActionResponseListener() {

		}
	}
}
