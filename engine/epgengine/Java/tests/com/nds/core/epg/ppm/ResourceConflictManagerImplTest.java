package com.nds.core.epg.rcm;

import static org.junit.Assert.fail;

import java.util.Hashtable;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;

import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.epg.rcm.ConflictEvent;
import com.nds.epg.rcm.ConflictListener;
import com.nds.epg.rcm.ConflictParam;
import com.nds.epg.rcm.ConflictParamType;
import com.nds.epg.rcm.ResourceConflictManager;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.system.DiskPartitionType;
import com.nds.loader.NativeLoader;

public class ResourceConflictManagerImplTest {

	@Before
	public void setUp() throws Exception {
		NativeLoader.loadEngineSo();
	}

	@After
	public void tearDown() throws Exception {
	}

	@Test(expected = IllegalArgumentException.class)
	public void testCreateConflictController_Parameter_null_Hashtable() {
		ResourceConflictManager rcm = ResourceConflictManager.getInstance();
		rcm.createConflictController(null);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testCreateConflictController_Parameter_illegal_HashtableParams() {
		ResourceConflictManager rcm = ResourceConflictManager.getInstance();
		Hashtable ht = new Hashtable();
		rcm.createConflictController(ht);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testAddConflictEventListener_Parameter_Invalid_ConflictMask() {
		ConflictEventListener conflictEventListener = new ConflictEventListener();
		ResourceConflictManager rcm = ResourceConflictManager.getInstance();

		rcm.addConflictListener(0, conflictEventListener);
	}

	@Test
	public void testAddConflictEventListener_Parameter_Valid_ConflictMask() {
		ConflictEventListener conflictEventListener = new ConflictEventListener();
		ResourceConflictManager rcm = ResourceConflictManager.getInstance();

		try {
			rcm.addConflictListener(ConflictParam.ConflictType.TUNER_IMMEDIATE,
					conflictEventListener);
		} catch (IllegalArgumentException ex) {
			fail("Illegal Argument");
		}

		rcm.removeConflictListener(ConflictParam.ConflictType.TUNER_IMMEDIATE,
				conflictEventListener);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testCreateConflictController_null_Locator() {

		ResourceConflictManager.getInstance().createConflictController(null);
	}
	
	@Test(expected = NullPointerException.class)
	public void testCreateConflictController_Invalid_Locator() {
		ResourceConflictManager rcm = ResourceConflictManager.getInstance();

		Hashtable ht = new Hashtable();
		ht.put(new Integer(ConflictParamType.LOCATOR), null);
		ht.put(new Integer(ConflictParamType.CONFLICT_ITEM_TYPE), new Integer(
				ConflictParam.ConflictItemType.RECORD));

		ht.put(new Integer(ConflictParamType.TARGET_TYPE), new Integer(2));

		rcm.createConflictController(ht);
	}

	@Test
	// (expected = IllegalArgumentException.class)
	// needs to enable once PPM integrated
	public void testCreateConflictController_Invalid_targetType() {
		ResourceConflictManager rcm = ResourceConflictManager.getInstance();
		DVBEventLocator dvbEventLocator = new DVBEventLocatorImpl();

		Hashtable ht = new Hashtable();
		ht.put(new Integer(ConflictParamType.LOCATOR), dvbEventLocator);
		ht.put(new Integer(ConflictParamType.CONFLICT_ITEM_TYPE), new Integer(
				ConflictParam.ConflictItemType.RECORD));

		ht.put(new Integer(ConflictParamType.TARGET_TYPE), new Integer(20));
		ht.put(new Integer(ConflictParamType.DISK_PARTITION_TYPE), new Integer(
				DiskPartitionType.USER));

		try {
			rcm.createConflictController(ht);
		} catch (IllegalArgumentException ex) {
			fail("Illegal Argument");
		}
	}

	@Test(expected = IllegalArgumentException.class)
	public void testCreateConflictController_Invalid_diskPartitionType() {
		ResourceConflictManager rcm = ResourceConflictManager.getInstance();
		DVBEventLocator dvbEventLocator = new DVBEventLocatorImpl();

		Hashtable ht = new Hashtable();
		ht.put(new Integer(ConflictParamType.LOCATOR), dvbEventLocator);
		ht.put(new Integer(ConflictParamType.CONFLICT_ITEM_TYPE), new Integer(
				ConflictParam.ConflictItemType.RECORD));

		ht.put(new Integer(ConflictParamType.TARGET_TYPE), new Integer(2));
		ht.put(new Integer(ConflictParamType.DISK_PARTITION_TYPE), new Integer(
				DiskPartitionType.USER + 9));

		rcm.createConflictController(ht);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testCreateConflictController_Invalid_ItemType() {
		ResourceConflictManager rcm = ResourceConflictManager.getInstance();
		DVBEventLocator dvbEventLocator = new DVBEventLocatorImpl();

		Hashtable ht = new Hashtable();
		ht.put(new Integer(ConflictParamType.LOCATOR), dvbEventLocator);
		ht.put(new Integer(ConflictParamType.CONFLICT_ITEM_TYPE), new Integer(
				ConflictParam.ConflictItemType.RECORD + 45));

		ht.put(new Integer(ConflictParamType.TARGET_TYPE), new Integer(2));
		ht.put(new Integer(ConflictParamType.DISK_PARTITION_TYPE), new Integer(
				DiskPartitionType.USER));

		rcm.createConflictController(ht);
	}

	@Test
	public void testCreateConflictController_Valid_hashTable() {
		ResourceConflictManager rcm = ResourceConflictManager.getInstance();
		DVBEventLocator dvbEventLocator = new DVBEventLocatorImpl();

		Hashtable ht = new Hashtable();
		ht.put(new Integer(ConflictParamType.LOCATOR), dvbEventLocator);
		ht.put(new Integer(ConflictParamType.CONFLICT_ITEM_TYPE), new Integer(
				ConflictParam.ConflictItemType.RECORD));

		ht.put(new Integer(ConflictParamType.TARGET_TYPE), new Integer(2));
		ht.put(new Integer(ConflictParamType.DISK_PARTITION_TYPE), new Integer(
				DiskPartitionType.USER));

		try {
			rcm.createConflictController(ht);
		} catch (IllegalArgumentException ex) {
			fail("Illegal Argument");
		}
	}

	@Test(expected = IllegalArgumentException.class)
	public void testIsTunerAvailable_Invalid_seconds() {
		ResourceConflictManager.getInstance().isTunerAvailable(-45,
				ResourceConflictManager.START_GUARD_TIME_MASK);
	}
	
	class ConflictEventListener implements ConflictListener {
		public void onConflictNotification(ConflictEvent conflictEvent) {
		}
	}
}
