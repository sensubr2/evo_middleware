/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_ARRAY_H_
#define _MDE_ARRAY_H_

#include <mde/platform.h>

namespace MDE
{
	/**
		@defgroup Templates Templates Unit
		Contains very general and reusable data structures (partial STL replacement).
	*/

	/**
		Linear array template class
		@ingroup Templates
	*/
	template <typename T> class Array
	{
		/**
			Pointer to the first element in the data array
		*/
		T* data;
		
		/**
			The maximum number of elements the array currently can contain
		*/
		unsigned int capacity;
		
		/**
			The number of elements currently contained in the array.
			Less than or equal to the arrays capacity.
		*/
		unsigned int used;
	public:
		/**
			Creates an empty array
		*/
		Array()
		{
			data = new T[1];
			capacity = 1;
			used = 0;
		}

		/**
			Creates a new array of a given size.
		*/
		Array(unsigned int size)
		{
			data = new T[size];
			capacity = size;
			used = size;
		}

		~Array()
		{
			delete [] data;
		}

		/**
			Returns a pointer to the first element in the array.
			@return Pointer to the first element in the array.
		*/
		T* getData()
		{
			return data;
		}

		/**
			Reserves a total amount of elements for faster insertion.
			This function does not change the official size of the array, but will make the insertion
			of up to size elements much more efficient.
			@param size The new total reserved size for the array.
			@throws MDE::Exception If trying to reserve fewer elements than allready in use.
		*/
		void reserve(unsigned int size)
		{
			MDE_DEBUG_ASSERT((size >= used), "Reserving fewer elements for the array than already in use");
			if (size < capacity) return;
			T* newData = new T[size];
			for (unsigned int i = 0; i < used; i++) newData[i] = data[i];
			delete [] data;
			data = newData;
			capacity = size;
		}

		/**
			Resizes the array, expanding or contracting as neccessary.
			If the size is set lower than getSize() elements will be lost.
			If the size is set higher than getSize(), new elements will be added.
			@param size The new size of the array.
			@see reserve()
		*/
		void resize(unsigned int size)
		{
			if (size < used) used = size;
			reserve(size);
			used = size;
		}

		/**
			Inserts an element at the end of the array.
			@param item The item to be inserted.
		*/
		unsigned int add(T item)
		{
			if(capacity < used+1) reserve(used+5);
			data[used++] = item;
			return used-1;
		}

		/**
			Returns the index of the first occurence of the given element.
			@param item The element to find
			@return The index of the first occurence of the item, or -1 if not found.
		*/
		int indexOf(T item)
		{
			for (unsigned int i = 0; i < used; i++) if (data[i] == item) return i;
			return -1;
		}

		/**
			Removes the item at the given index.
			All subsequent items will have their indices decremented by 1.
			@param index The index of the item to remove
			@throws MDE::Exception If the index is out of range.
		*/
		void removeAt(unsigned int index)
		{
			MDE_DEBUG_ASSERT(index < used, "Array index out of range");
			for (unsigned int i = index; i < used-1; i++) data[i] = data[i+1];
			used--;
		}

		/**
			Removes the first occurence of the given item.
			If the item doesn't exist, nothing happens.
			@param item The item to remove the first occurence of
			@see removeAt()
		*/
		void remove(T item)
		{
			int i = indexOf(item);
			if (i != -1) removeAt(i);
		}

		/**
			Returns the number of elements in the array.
			This size can be set with getSize() or incremented by add().
			@return The number of elements in the array
			@see getSize()
			@see add()
		*/
		unsigned int getSize()
		{
			return used;
		}

		/**
			Returns the total number elements reserved for insertion.
			Inserting elements beyond the capacity is very slow, as the entire array
			needs to be copied into a larger buffer. Consider using reserve() to increase
			the capacity before a series of insertions.
			@return The capacity of the array buffer.
			@see reserve()
			@see getSize()
		*/

		unsigned int getCapacity()
		{
			return capacity;
		}

		/**
			Removes all elements from the array.
		*/
		void clear()
		{
			used = 0;
		}

		/**
			Returns a reference to the element at the given index.
			This allows looking up array elements using the [] operator.
			@param index The index to look up at.
			@return A reference to the requested element.
			@throws MDE::Exception If the index was out of range
		*/
		T& operator [] (unsigned int index)
		{
			MDE_DEBUG_ASSERT(index < used, "Array index out of range");
			return data[index];
		}
	};
}

#endif //_MDE_ARRAY_H_
