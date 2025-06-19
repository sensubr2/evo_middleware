/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VmEngine
 *  Task/Module Name    :  Hashtable
 *  File Name           :  Hashtable.java
 *  Author              :  Steve Coul
 *  Originated          :  uchai
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.3  $$Author:   CoulS  $$Date:   Nov 28 2002 16:45:18  $
 *
 ******************************************************************************/

package java.util;

/**
 * Implements a hashtable, which maps keys to values. Any non-null object can be
 * used as a key or as a value.
 * <p>
 * To successfully store and retrieve objects from a hashtable, the objects used
 * as keys must implement the hashCode method and the equals method.
 */

public class Hashtable extends Object {
	private static class EntryItem {
		EntryItem(Object key, Object value) {
			mKey = key;
			mValue = value;
		}

		private Object mKey;
		private Object mValue;
		EntryItem mNext;
	}

	class HashtableEnumerator implements Enumeration {
		EntryItem[] array; // hash table entry array
		EntryItem current; // next entry item
		int bucket;
		boolean keys;

		HashtableEnumerator(EntryItem[] entryArray, boolean choice) {
			this.array = entryArray;
			this.bucket = entryArray.length;
			this.current = null;
			this.keys = choice;
		}

		private Object next(boolean peek) {
			EntryItem next = current;
			int index = bucket;

			if (next != null)
				next = next.mNext;

			while ((next == null) && (index > 0))
				next = array[--index];

			if (peek == false) {
				bucket = index;
				current = next;
			}

			return next;
		}

		public boolean hasMoreElements() {
			return next(true) != null;
		}

		public Object nextElement() {
			if (next(false) != null)
				return keys ? current.mKey : current.mValue;

			throw new NoSuchElementException();
		}
	}

	/**
	 * Create a hashtable with an initial space allocation.
	 * 
	 * @param initialCapacity
	 *            Pre-allocation size.
	 * 
	 * @throws IllegalArgumentException
	 *             if the size is <= 0
	 */
	public Hashtable(int initialCapacity) {
		if (initialCapacity <= 0)
			throw new IllegalArgumentException();

		mrEntryArray = new EntryItem[initialCapacity];

		this.threshold = (int) (initialCapacity * loadFactor) / 100;
	}

	/**
	 * Create a hashtable with the default initial allocation size.
	 */
	public Hashtable() {
		this(31);
	}

	/**
	 * Empty this table so that it contains no keys.
	 */
	public synchronized void clear() {
		for (int i = mrEntryArray.length; i-- > 0;)
			mrEntryArray[i] = null;
		mEntryItemCount = 0;
	}

	/**
	 * Check to see if this table contains any keys whose value object matches
	 * the given object.
	 * 
	 * @param value
	 *            Object to look for within table.
	 * 
	 * @return <code>true</code> if one or more keys in this table map to a
	 *         value-object which equals the supplied object (according to their
	 *         <code>equals</code> methods).
	 */
	public synchronized boolean contains(Object value) {
		// Search through the entry array
		for (int i = mrEntryArray.length; i-- > 0;)
			for (EntryItem entryItem = mrEntryArray[i]; entryItem != null; entryItem = entryItem.mNext)
				if (entryItem.mValue.equals(value))
					return true;
		return false;
	}

	/**
	 * Test if a given key is found in the table.
	 * 
	 * @param key
	 *            Key object to search for.
	 * @return <code>true</code> if the given object matches an existing key
	 *         based on the objects' <code>equals</code> method.
	 */
	public boolean containsKey(Object key) {
		return get(key) != null;
	}

	/**
	 * Returns an enumeration of the values in this hashtable. Use the
	 * Enumeration methods on the returned object to fetch the elements
	 * sequentially.
	 * 
	 * @return An Enumeration object interface.
	 */
	public synchronized Enumeration elements() {
		return new HashtableEnumerator(mrEntryArray, false);
	}

	/**
	 * Look up a key object in the table and return any associated value object.
	 * 
	 * @param key
	 *            Key to match.
	 * @return Either the associated value object, or null.
	 */
	public synchronized Object get(Object key) {
		// Use hash value to locate bucket
		int hashCode = key.hashCode();
		int entryIndex = (hashCode & 0x7FFFFFFF) % mrEntryArray.length;

		for (EntryItem entryItem = mrEntryArray[entryIndex]; entryItem != null; entryItem = entryItem.mNext)
			if (entryItem.mKey.equals(key))
				return entryItem.mValue;

		return null;
	}

	/**
	 * Check to see if the table is empty of keys.
	 * 
	 * @return <code>true</code> if the table contains no keys.
	 */
	public boolean isEmpty() {
		return mEntryItemCount == 0;
	}

	/**
	 * Returns an enumeration of the keys in this hashtable. Use the Enumeration
	 * methods on the returned object to fetch the elements sequentially.
	 * 
	 * @return An Enumeration object interface.
	 */
	public synchronized Enumeration keys() {
		return new HashtableEnumerator(mrEntryArray, true);
	}

	/**
	 * Store a new value for the given key. If the key has been used before,
	 * then then table entry for that key is reused with the new value, and the
	 * old returned. If the key does not exist in the table, then a new key
	 * entry is added, hashed, and has the given value attached to it.
	 * 
	 * @param key
	 *            Key object.
	 * @param value
	 *            Value to associate with key.
	 * @return <code>null</code> if this is a new key/value pair, or if the
	 *         value is replacing an existing value for a given key, the
	 *         original value object is returned.
	 */
	public synchronized Object put(Object key, Object value) {
		EntryItem entryItem;

		// Check valid argument
		if (value == null)
			throw new NullPointerException();

		int entryIndex = (key.hashCode() & 0x7FFFFFFF) % mrEntryArray.length;

		for (entryItem = mrEntryArray[entryIndex]; entryItem != null; entryItem = entryItem.mNext)
			if (entryItem.mKey.equals(key)) {
				// If the key already exists, save the old value for return
				// and replace with new value
				Object oldValue = entryItem.mValue;
				entryItem.mValue = value;
				return oldValue;
			}

		// Extend if necessary
		if (mEntryItemCount >= threshold) {
			rehash();
			entryIndex = (key.hashCode() & 0x7FFFFFFF) % mrEntryArray.length;
		}

		entryItem = new EntryItem(key, value);
		entryItem.mNext = mrEntryArray[entryIndex];
		mrEntryArray[entryIndex] = entryItem;

		mEntryItemCount++;
		return null;
	}

	/**
	 * Hashtable capacity increases and reorganizes internally to access it more
	 * efficiently. This method is called automatically when the number of keys
	 * in the hashtable exceeds this hashtable's capacity and load factor.
	 */
	protected void rehash() {
		int origCap = mrEntryArray.length;
		int newCap = origCap * 2 + 1;
		EntryItem[] oldEntryArray = mrEntryArray;

		mrEntryArray = new EntryItem[newCap];
		threshold = (int) (newCap * loadFactor) / 100;

		for (int i = origCap; i-- > 0;)
			// Reassign all old entry items to new entry
			for (EntryItem oldEntryItem = oldEntryArray[i]; oldEntryItem != null;) {
				int hashCode = (oldEntryItem.mKey).hashCode();
				int index = (hashCode & 0x7FFFFFFF) % newCap;

				EntryItem newEntryItem = oldEntryItem;
				oldEntryItem = oldEntryItem.mNext;

				// Put new entry to the top of the list
				newEntryItem.mNext = mrEntryArray[index];
				mrEntryArray[index] = newEntryItem;
			}
	}

	/**
	 * Remove a given key and it's value from the list.
	 * 
	 * @param key
	 *            Key to look for.
	 * @return If the key existed, the value object associated with it is
	 *         returned, otherwise a <code>null</code> is returned.
	 */
	public synchronized Object remove(Object key) {
		// Get the hash code
		int hashCode = key.hashCode();

		// Use the hash code to find the index to entry array
		int entryIndex = (hashCode & 0x7FFFFFFF) % mrEntryArray.length;

		EntryItem entryItem, prevItem;

		// Search through this entry to find the EntryItem with the
		// matching key.
		for (entryItem = mrEntryArray[entryIndex], prevItem = null; entryItem != null; prevItem = entryItem, entryItem = entryItem.mNext) {
			if (entryItem.mKey.equals(key)) {
				if (prevItem != null)
					prevItem.mNext = entryItem.mNext;
				else
					mrEntryArray[entryIndex] = entryItem.mNext;

				mEntryItemCount--;

				return entryItem.mValue;
			}
		}

		return null;
	}

	/**
	 * Get the number of key/value pairs in the list.
	 * 
	 * @return number of entries.
	 */
	public int size() {
		return mEntryItemCount;
	}

	/**
	 * Convert the list to a readable string.
	 * 
	 * @return String object containing lists of keys/values for output.
	 */
	public synchronized String toString() {
		StringBuffer buffer = new StringBuffer();

		Enumeration keyEnum = keys();
		Enumeration elemEnum = elements();

		buffer.append("{");

		for (int i = 0; i < mEntryItemCount; i++) {
			String kStr = (keyEnum.nextElement()).toString();
			String eStr = (elemEnum.nextElement()).toString();

			buffer.append(kStr + "=" + eStr);

			// Keep track of when to add ,
			if (i + 1 < mEntryItemCount)
				buffer.append(", ");
		}
		buffer.append("}");

		return buffer.toString();
	}

	private static final int loadFactor = 75;
	private int threshold; // rehash, if reached
	transient private EntryItem[] mrEntryArray; // entry array
	transient private int mEntryItemCount; // entry count
}
