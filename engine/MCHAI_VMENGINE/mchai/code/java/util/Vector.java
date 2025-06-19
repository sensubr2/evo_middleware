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
*  Task/Module Name    :  Vector
*  File Name           :  Vector.java
*  Author              :  Steve Coul
*  Originated          :  uchai
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   avinashp  $$Date:   13 Mar 2007 15:29:00  $
*
******************************************************************************/
 
package java.util;

/**
 * A <code>Vector</code> object provides a dynamic array of objects. A vector will
 * attempt to provide the best tradeoff between speed and memory overhead, by
 * shrinking the storage where possible, and growing as necessary, with capacity
 * increments under application control.
 */
public 
class Vector
{
	/** allocation increment */
	protected int      capacityIncrement;

	/** # defined elements */
	protected int      elementCount;

	/** Underlying data store */
	protected Object[] elementData;

	/**
	 * Constructs an empty vector with the specified initial capacity 
	 * and capacity increment. 
	 * 
	 * @param	initSize	the initial size of the vector.
	 * @param	increment	the amount by which the capacity is increased 
	 *						when the vector overflows. 
	 */
	public 
	Vector(int initSize, int increment)
	{
		this(initSize);
		capacityIncrement = increment;
	}

	/**
	 * Constructs an empty vector with the specified initial capacity.
	 * 
	 * @param	initSize	the initial size of the vector.
	 */
	public 
	Vector(int initSize)
	{
		elementData = new Object[initSize];
	}

	/**
	 * Constructs an empty vector with the default initial capacity.
	 */
	public 
	Vector()
	{
		this(10);
	}

	/**
	 * Append the given object to the array maintained by Vector.
	 * @param	o	new object to add.
	 */
	public synchronized 
	void addElement(Object o)
	{
		if (elementCount >= elementData.length) ensureCapacity(elementCount + 1);
		elementData[elementCount++] = o;
	}

	/**
	 * Query the total capacity.
	 * @return maximum number of extires storable without increasing the size.
	 */
	public 
	int capacity()
	{
		return elementData.length;
	}

	/**
	 * Check an object exists in the list.
	 * @param elem	Object to look for.
	 * @return <code>true</code> if the object is in the vector, otherwise <code>false</code>.
	 */
	public 
	boolean contains(Object elem)
	{
		try
		{
			return (indexOf(elem, 0) >= 0);
		} catch (IndexOutOfBoundsException e)
		{
			return false;
		}
	}
	
	/**
	 * Copies the components of this vector into the specified array. The item 
	 * at index k in this vector is copied into component k of objArray. The array 
	 * must be big enough to hold all the objects in this vector, else an 
	 * <code>IndexOutOfBoundsException</code> is thrown. 
	 *
	 * @param objArray	destination array object.
	 */
	public synchronized 
	void copyInto(Object objArray[]) 
	{
		if (objArray.length < elementCount) throw new ArrayIndexOutOfBoundsException();
		System.arraycopy(elementData, 0, objArray, 0, elementCount);
	}

	/**
	 * Retrieve an indexed element.
	 * @param	index		Index into array for element to return.
	 * @return	The Object at the given index.
	 */
	public synchronized 
	Object elementAt(int index)
	{
		if (index < elementCount && index >= 0) return elementData[index];
		else throw new ArrayIndexOutOfBoundsException();
	}

	/**
	 * Get an Enumeration object interface to walk the Vector with.
	 * @return Enumeration object.
	 */
	public synchronized 
	Enumeration elements()
	{
		return new P_VectorEnumeration(this);
	}

	/**
	 * Ensure that the underlying storage can accomodate at least 'n' objects.
	 * @param minCapacity		Minimum storage requirement.
	 */
	public synchronized 
	void ensureCapacity(int minCapacity)
	{
		int newCapacity;
		if (minCapacity > elementData.length)
		{
			newCapacity = elementData.length + ((capacityIncrement > 0) ?	capacityIncrement : elementData.length);
			if (newCapacity < minCapacity)
				newCapacity = minCapacity;
			Object newData[] = new Object[newCapacity];
			System.arraycopy(elementData, 0, newData, 0, elementCount);
			elementData = newData;
		}
	}

	/**
	 * Get the first element of an array.
	 * @return First Object.
	 * @throws NoSuchElementException if the array is empty.
	 */
	public synchronized  
	Object firstElement()
	{
		if (elementCount > 0) return elementData[0];
		else throw new NoSuchElementException();
	}

	/**
	 * Lookup a given object in the array and return the first index at
	 * which it can be found.
	 * @param	obj		Object to lookup.
	 * @return	Index into array at which the object can be found, or 
	 * <code>-1</code> if the object isn't in the array.
	 */
	public 
	int indexOf(Object obj)
	{
		return indexOf(obj, 0);
	}

	/**
	 * Lookup a given object in the array from a set start point and return 
	 * the first index after that point at which the object can be found.
	 * @param	obj		Object to lookup.
	 * @param	index	Offset into array from which to start lookup.
	 * @return	Index into array at which the object can be found, or 
	 * <code>-1</code> if the object isn't in the array.
	 */
	public synchronized 
	int indexOf(Object obj, int index)
	{
		if (index < 0) index = 0;

		for (int i = index; i < elementCount; i++)
			if ((obj != null) && obj.equals(elementData[i])) 
			{
				return i;
			} else if ((obj == null) && (elementData[i] == null)) 
			{
				return i;
			}

		return -1;
	}

	/**
	 * Insert an object into a given point of the array.
	 * @param	obj		Object to insert.
	 * @param	index	Offset at which to insert it.
	 * @throws ArrayIndexOutOfBoundsException if index is not within the defined array size.
	 */
	public synchronized 
	void insertElementAt(Object obj, int index)
	{
		if (index < 0 || index > elementCount)	throw new ArrayIndexOutOfBoundsException();
		if (elementCount  >= elementData.length)
			ensureCapacity(elementCount + 1);
		elementCount++;
		for (int i= (elementCount - 1); i > index; i--)
			elementData[i] = elementData[i-1];
		elementData[index] = obj;
	}

	/**
	 * Check to see if the array is empty.
	 * @return <code>true</code> if the array is empty.
	 */
	public 
	boolean isEmpty()
	{
		return elementCount == 0;
	}

	/**
	 * Get the last element of an array.
	 * @return Last Object.
	 * @throws NoSuchElementException if the array is empty.
	 */
	public synchronized 
	Object lastElement()
	{
		if (elementCount == 0)	throw new NoSuchElementException();
		else					return elementData[elementCount - 1];
	}

	/**
	 * Lookup a given object in the array and return the last index at
	 * which it can be found.
	 * @param	obj		Object to lookup.
	 * @return	Index into array at which the object can be found, or 
	 * <code>-1</code> if the object isn't in the array.
	 */
	public int 
	lastIndexOf(Object obj)
	{
		return lastIndexOf(obj, elementCount - 1);
	}
  
	/**
	 * Lookup a given object in the array from a set start point and return 
	 * the first index before that point at which the object can be found.
	 * @param	obj		Object to lookup.
	 * @param	index	Offset into array from which to start lookup.
	 * @return	Index into array at which the object can be found, or 
	 * <code>-1</code> if the object isn't in the array.
	 */
	public synchronized 
	int lastIndexOf(Object obj, int index)
	{
		for (int i = index; i >= 0; i--)
			if ((obj != null) && (obj.equals(elementData[i]))) 
			{
				return i;
			} else if ((obj == null) && (elementData[i] == null)) 
			{
				return i;
			}
		return -1;
	}

	/**
	 * Empties all objects from the array and resets the storage area. The
	 * underlying storage array is not cleared, so the capacity remains the
	 * same.
	 */
	public synchronized 
	void removeAllElements()
	{
		for (int i = 0; i < elementCount; i++)
		{
			elementData[i] = null;
		}
		elementCount = 0;

	}

	/**
	 * Lookup the first instance of a given object, and remove it.
	 * @param	obj		Object to remove if found in array.
	 * @return <code>true</code> if the object was found, and removed.
	 */
	public synchronized 
	boolean removeElement(Object obj)
	{
		int index;
		if ((index = indexOf(obj)) != -1)
		{
			removeElementAt(index);
			return true;
		}

		return false;
	}

	/**
	 * Remove an element at a given index.
	 * @param index		Element index to clear.
	 * @throws ArrayIndexOutOfBoundsException if index is not within the array limits.
	 */
	public synchronized 
	void removeElementAt(int index)
	{
		if (index < 0 || index >= elementCount)	throw new ArrayIndexOutOfBoundsException();

		elementCount--;
		for (int i = index; i < elementCount; i++)
		{
			elementData[i] = elementData[i+1];
		}
		elementData[elementCount] = null;  //remove reference
	}

	/**
	 * Set an element at a given index.
	 * @param index		Element index to store.
	 * @throws ArrayIndexOutOfBoundsException if index is not within the array limits.
	 */
	public synchronized 
	void setElementAt(Object obj, int index)
	{
		if (index < 0 || index >= elementCount)	throw new ArrayIndexOutOfBoundsException();
		elementData[index] = obj;
	}

	/**
	 * Set the size of the vector ( defined elements ). If the new size is larger
	 * than the current, new <code>null</code> elements are added. If the size
	 * is less than the current data set, the data set will be truncated.
	 *
	 * @param	newSize		new array size required.
	 */
	public synchronized 
	void setSize(int newSize)
	{
		if (newSize < elementCount)
			for (int i = newSize; i < elementCount; i++)
				elementData[i] = null;
		else
			ensureCapacity(newSize);
		elementCount = newSize;
	}

	/**
	 * Return the number of elements defined in the array.
	 * @return the number of elements defined in the array.
	 */
	public 
	int size()
	{
		return elementCount;
	}

	/**
	 * Get a String object describing the Vector.
	 */
	public synchronized 
	String toString()
	{
		StringBuffer buf = new StringBuffer();
		buf.append("[");
		for (int i = 0; i < elementCount - 1; i++)
		{
			buf.append(elementData[i]);
			buf.append(", ");
		}
		if (elementCount > 0)
			buf.append(elementData[elementCount - 1]);

		buf.append("]");
		return buf.toString();
	}

	/**
	 * Remove any extra reallocated storage space, making the underlying data
	 * store exactly fit the defined data set.
	 */
	public synchronized 
	void trimToSize()
	{
		if (elementCount < elementData.length)
		{
			Object newData[] = new Object[elementCount];
			System.arraycopy(elementData, 0, newData, 0, elementCount);
			elementData = newData;
		}
	}
	
	public void destroy()
	{
	    if(elementData != null)
		{
			for (int i = 0; i < elementCount; i++)
			{
				elementData[i] = null;
			}
			elementData = null;
            elementCount = 0;
		}
	}

}

 
class P_VectorEnumeration implements Enumeration  
{
  private Vector _vector;
  private int _nextIndex;

  P_VectorEnumeration(Vector vector)
  {
    _vector = vector;
  }

  public boolean hasMoreElements()
  {
    return _nextIndex < _vector.size();
  }

  public Object nextElement() 
  {
    try{
      return _vector.elementAt(_nextIndex++);
    } catch (IndexOutOfBoundsException e){
      throw new NoSuchElementException();
    }
  }
 
}

