/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_MAP_H_
#define _MDE_MAP_H_

#include <mde/templates/array.h>

namespace MDE
{
	/**
		Template class for representing dictionary maps.
		@ingroup Templates
	*/
	template <typename KeyType, typename ValueType> class Map
	{
	public:
		/**
			Array containing all the keys of the map
		*/
		Array<KeyType> keys;
		
		/**
			Array containing all the values of the map
		*/
		Array<ValueType> values;
		
		/**
			Returns a reference to the value associated with a key if the key exists. 
			If the key does not exist, a new entry will be inserted for the key, without any associated value. 
			@param key The key to lookup.
			@returns Reference to the value associated with 'key'.
		*/
		ValueType& operator [] (KeyType key)
		{
			int i = keys.indexOf(key);
			if (i == -1)
			{
				keys.add(key);
				values.resize(values.getSize()+1);
				return values[values.getSize()-1];
			}
			return values[i];
		}

		/**
			Checks whether of not a specific key exists in a map.
			@param key The key to lookup.
			@return True if the key exists, false if the key doesn't exists.
		*/
		bool containsKey(KeyType key)
		{
			return (keys.indexOf(key) != -1);
		}

		/**
			Inserts a new key,value pair into a map. 
			If the key already exists, the new value will be ignored.
			@param key The key to add.
			@param value The value to be associated with key.
			@return The index of the key,value pair.
		*/
		unsigned int add(KeyType key, ValueType value)
		{
			int i = keys.indexOf(key);
			if (i != -1)
			{
				return i;
			}
			else
			{
				keys.add(key);
				return values.add(value);
			}
		}

		/**
			Removes the key,value pair found when looking up using a key.
			If no key,value pair is found when looking up using the key, nothing is removed.
			@param key The key to lookup.
		*/
		void remove(KeyType key)
		{
			int i = keys.indexOf(key);
			if(i != -1)
			{
				keys.removeAt(i);
				values.removeAt(i);
			}
		}
	};
}


#endif //_MDE_MAP_H_
