#ifndef _INCLUDE_STORAGEPOOL_H_
#define _INCLUDE_STORAGEPOOL_H_

#include "config.h"
#include <string.h>

namespace NDS_NS {

	template <class Value, int Size> 
	class StoragePool;

	template<class Value, int Size>
	class StoragePoolIterator {
	public:
		typedef StoragePool<Value, Size> Container;

		StoragePoolIterator(Container& container) : container_(container), offset_(-1) {
		}
		bool next(Value** v) {
			while((++offset_)<Size && !container_.entries_[offset_].isSet);
			if (offset_ < Size) {
				*v = &(container_.entries_[offset_].value);
				return true;
			} else {
				return false;
			}
		}
		int getIndex() {
			return offset_;
		}

	private:
		Container& container_;
		int offset_;
	};

	template <class Value, int Size> 
	class StoragePool {
	public:
		StoragePool();
		bool get(const int& idx, Value** v, bool isSet = true);
		bool isSet(const int& idx);
		bool getFreeEntry(int* idx, Value** v);
		unsigned int getFreeCount();
		bool getIndexByObj(const Value* v, int* idx);
		bool getIndexByVal(const Value* v, int* idx);
		bool getObjByIndex(const int idx, Value** v);
		//release an entry according to its index in pool

		bool release(const int& idx);
		//release an entry according to a pointer of value in the pool (by pointers comparision)
		bool release(const Value* v);
		//release an entry according to a value (by values comparision. ==operator must be declared for Value class in order to use this function)
		bool releaseByVal(const Value* v);
		void clear();
		typedef StoragePoolIterator<Value, Size> Iterator;
		friend class StoragePoolIterator<Value, Size>;
	private:
		struct Entry {
			bool isSet;
			Value value;
		};
		Entry entries_[Size];
		int nextIdx_;
	private:
		unsigned int getEntrySize();
	};

	template <class Value, int Size> 
	StoragePool<Value,Size>::StoragePool() : nextIdx_(0){
		clear();
	}

	template <class Value, int Size> 
	void StoragePool<Value,Size>::clear() {
		nextIdx_ = 0;
		for(int i=0; i<Size; i++) {
			entries_[i].isSet = false;
		}
	}

	template <class Value, int Size> 
	bool StoragePool<Value,Size>::release(const int& idx) {
		if (idx < 0 || idx >= Size) return false;
		entries_[idx].isSet = false;
		return true;
	}

	template <class Value, int Size> 
	bool StoragePool<Value,Size>::release(const Value* v) {
		int idx;
		if (!getIndexByObj(v, &idx)) return false;
		entries_[idx].isSet = false;
		return true;
	}
	
	template <class Value, int Size> 
	bool StoragePool<Value,Size>::releaseByVal(const Value* v) {
		int idx;
		if (!getIndexByVal(v, &idx)) return false;
		entries_[idx].isSet = false;
		return true;
	}

	template <class Value, int Size> 
	bool StoragePool<Value,Size>::isSet(const int& idx) {
		if (idx < 0 || idx >= Size) return false;
		return entries_[idx].isSet;
	}

	template <class Value, int Size> 
	bool StoragePool<Value,Size>::get(const int& idx, Value** v, bool isIdxSet) {
		if (idx < 0 || idx >= Size) return false;
		if (isIdxSet && !entries_[idx].isSet) return false;
		*v = &(entries_[idx].value);
		return true;
	}

	template <class Value, int Size> 
	unsigned int StoragePool<Value,Size>::getEntrySize() {
		return sizeof(Entry);
	}

	template <class Value, int Size> 
	bool StoragePool<Value,Size>::getFreeEntry(int* idx, Value** v) {
		int stored = nextIdx_;
		while(entries_[nextIdx_].isSet) {
			nextIdx_++;
			if (Size == nextIdx_) nextIdx_ = 0;
			if (stored == nextIdx_) return false;
		}
		entries_[nextIdx_].isSet = true;
		*v = &(entries_[nextIdx_].value);
		*idx = nextIdx_;
		return true;
	}

	template <class Value, int Size> 
	unsigned int StoragePool<Value,Size>::getFreeCount() {
		unsigned int count = 0;
		for (int i = 0; i < Size; i++) {
			if (!entries_[i].isSet) count++;
		}
		return count;
	}

	template <class Value, int Size> 
	bool StoragePool<Value,Size>::getIndexByObj(const Value* v, int* idx) {
		static unsigned int size = getEntrySize();
		static Value* first = 0;
		if (0 == first) get(0, &first, false);
		*idx = (PtrToUlong(v) - PtrToUlong(first)) / size;
		if (*idx < 0 || *idx >= Size) return false;
		return true;
	}
	
	template <class Value, int Size> 
	bool StoragePool<Value,Size>::getIndexByVal(const Value* v, int* idx) {
        bool bFound = false;
		for (int i = 0; i < Size; i++) {
		if ((entries_[i].isSet) && (memcmp(&(entries_[i].value),v,sizeof(Value))==0)) {
				*idx = i;
				bFound = true;
				break;
			}
		}
		return bFound;
	}

	template <class Value, int Size> 
	bool StoragePool<Value,Size>::getObjByIndex(int idx, Value** v) {
		if (!get(idx, (Value**)v)) return false;
		return true;
	}

};

#endif /* _INCLUDE_STORAGEPOOL_H_ */
