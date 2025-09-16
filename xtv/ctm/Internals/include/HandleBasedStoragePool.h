/*****************************************************************************\
Copyright (C) 2007  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: An adapter class for SotragePool which is handle based.
Each object allocated from the pool is issued a unique handle, which is later 
used for retrieving the object and releasing the allocated instance.

The class is based on the StragePool which allocates an array in the 
size of the template parameter Size. Variable which instantiate the 
HandleBasedStoragePool class should be declared static.

\*****************************************************************************/

#ifndef _INCLUDE_HANDLEBASEDSTORAGEPOOL_H_
#define _INCLUDE_HANDLEBASEDSTORAGEPOOL_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "config.h"
#include "storagepool.h"

namespace NDS_NS {

	/* Handles to object stored in the pool */
	typedef unsigned long STORAGE_POOL_HANDLE;
	/* Illegal handle */
	const STORAGE_POOL_HANDLE STORAGE_POOL_HANDLE_ILLEGAL = 0xFFFFFFFF;
	/* Constants */
	const int BITS_IN_BYTE = 8;
	const int BYTE_MASK = 0xFF;
	const int BITS_IN_SHORT = 16;
	const int SHORT_MASK = 0xFFFF;
	const int MAX_POOL_NAME = 64;

	/* A class for storing objects. 
	The HandleBasedStoragePool is an adapter to the StoragePool class.
	The class issues a unique handle for the objects stored in it. 
	*/
	template <class Value, int Size> 
	class HandleBasedStoragePool {

	public:
		/*--- Functions ---*/

		/* C-tor. Name can be up to MAX_POOL_NAME characters
		if poolId is not specified - it will be generated internally according to a static member.
		Otherwise - the pool id will be set according to the poolId parameter (not necessarily unique) */		
		HandleBasedStoragePool(char* name, unsigned char poolId = 0);

		/* Allocate an object out of the pool.
		Returns a unique handle for the object or 
		STORAGE_POOL_HANDLE_ILLEGAL if pool is full */
		STORAGE_POOL_HANDLE allocate(Value** v);

		/* Get the object instance associated with the handle.
		Returns true if operation completed successfully, false for invalid handles */
		bool get(STORAGE_POOL_HANDLE handle, Value** v);

		/* Get the handle associated with the object.
		Returns true if operation completed successfully, false for invalid handles */
		bool getHandlebyObj(const Value* v, STORAGE_POOL_HANDLE* handle);

		/* Release a previously allocated object. Handle is invalid after this call.
		Returns true if successful, false otherwise */
		bool release(STORAGE_POOL_HANDLE handle);

		/* Returns the number of allocated elements in the pool */
		int size(void);

		/* Empties the pool */
		void reset();


	private:
		/*--- Functions ---*/

		/* Generate a unique handle for the pool.
		The handle is a 32-bit number, divided into 3 parts:
		| -- pool id (8 bits) -- | -- phase (16 bits) -- | -- index (8 bits) -- |
		Setting the index to 8 bits limits the number of objects that can be added 
		to the pool	to 2^8. In the same way the number of lists is limited to 2^16.
		The phase factors in the unqiueness of the handle. Each cell in the underlying 
		storage pool has a phase associated with it. The phase is inceremented when the
		handle issued for that cell is released. Handle validity is based on all 
		3 factors above.
		*/
		STORAGE_POOL_HANDLE generateHandle(int index);

		/* Get the index of given handle. Returns true if handle is valid and
		operation completed successfully, false otherwise. */
		bool getIndex(STORAGE_POOL_HANDLE handle, unsigned long &index);

		/*--- Fields ---*/

		/* Storage pool underlying the handle-based storage pool adapter */
		StoragePool<Value, Size> pool;

		/* Nonce array. A handle is valid only if it is set and the handle phase
		matches the one in this array */
		unsigned short phaseArr[Size];

		/* This pool's unique id (integrated in the handles for objects in the pool) */
		static unsigned char listIdGenerator; 
		unsigned char id;

		char poolName[MAX_POOL_NAME];

	};

	template <class Value, int Size> 
	unsigned char HandleBasedStoragePool<Value,Size>::listIdGenerator = 1;

	template <class Value, int Size> 
	HandleBasedStoragePool<Value,Size>::HandleBasedStoragePool(char *name, unsigned char poolId) {

		/* Reset the pool's data structures */
		reset();

		/* Ugh... POSIX subset does not support strncpy :( */
//		strncpy(poolName, name, MAX_POOL_NAME);
		char * thisUrl = poolName;
		while (*name)
		{
			*thisUrl++ = *name++;
		}
		*thisUrl = '\0';

		/* Id generator for the class of HandleBasedStoragePool. 
		Responsible for generating unique ids for lists */
		/*
		static unsigned char listIdGenerator = 1; 
		*/
		if (poolId == 0) {
			id = listIdGenerator;
			listIdGenerator++;
		}
		else {
			id = poolId;
		}
	}

	template <class Value, int Size> 
	STORAGE_POOL_HANDLE HandleBasedStoragePool<Value,Size>::allocate(Value** v)
	{
		STORAGE_POOL_HANDLE handle = STORAGE_POOL_HANDLE_ILLEGAL;
		int index;

		if (pool.getFreeEntry(&index, v))
		{
			handle = generateHandle(index);
		}
		return handle;
	}

	/* Get the object instance associated with the handle.
	Returns XNULL for invalid handles */
	template <class Value, int Size> 
	bool HandleBasedStoragePool<Value,Size>::get(STORAGE_POOL_HANDLE handle, Value** v)
	{
		bool res = false;
		unsigned long index;
		if (getIndex(handle, index))
		{
			res = pool.getObjByIndex(index, v);
		}
		return res;
	}

	template <class Value, int Size> 
	bool HandleBasedStoragePool<Value,Size>::getHandlebyObj(const Value* v, STORAGE_POOL_HANDLE* handle)
	{
		int index;
		if (pool.getIndexByObj(v, &index)) {
			//This suppose to generate the original handle of the object
			//since the phase was not changed.
			*handle = generateHandle(index);			
			return true;
		}
		else {
			*handle = STORAGE_POOL_HANDLE_ILLEGAL;
			return false;
		}
	}

	template <class Value, int Size> 
	bool HandleBasedStoragePool<Value,Size>::release(STORAGE_POOL_HANDLE handle)
	{
		bool res = false;
		unsigned long index;
		if (getIndex(handle, index))
		{
			if (pool.release(index))
			{
				res = true;
				/* Update nonce array */
				phaseArr[index]++;
			}
		}
		return res;
	}

	template <class Value, int Size> 
	int HandleBasedStoragePool<Value,Size>::size(void)
	{
		return (Size - pool.getFreeCount());
	}

	template <class Value, int Size> 
	void HandleBasedStoragePool<Value,Size>::reset(void)
	{
		/* This function does not reset the pool id generator so that
		previously issued handles will remain invalid */
		for(int i=0; i<Size; i++) 
		{
			/* Initialize nonce per entry in the array */
			phaseArr[i] = 1;
		}
		pool.clear();
	}

	template <class Value, int Size> 
	STORAGE_POOL_HANDLE HandleBasedStoragePool<Value,Size>::generateHandle(int index)
	{
		/* Left most byte of the handle holds the list id (for debugging) */
		STORAGE_POOL_HANDLE handle = id;

		/* The 2 middle bytes are used for the phase used for handle uniqueness */
		handle <<= BITS_IN_SHORT;
		handle |= phaseArr[index];

		/* The rightmost byte is used for representing the index in the storage pool */
		handle <<= BITS_IN_BYTE;
		handle |= index;

		return handle;
	}

	template <class Value, int Size> 
	bool HandleBasedStoragePool<Value,Size>::getIndex(STORAGE_POOL_HANDLE handle, unsigned long &index)
	{
		unsigned long listId, phase;

		index = handle & BYTE_MASK;
		handle >>= BITS_IN_BYTE;

		phase = handle & SHORT_MASK;
		handle >>= BITS_IN_SHORT;

		listId = handle & BYTE_MASK;

		return ( (listId == id) && pool.isSet(index) && (phase == phaseArr[index]) );
	}

};

#endif /* _INCLUDE_HANDLEBASEDSTORAGEPOOL_H_ */


