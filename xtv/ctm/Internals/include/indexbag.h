#ifndef _INCLUDE_INDEXBAG_H_
#define _INCLUDE_INDEXBAG_H_

#ifdef _MSC_VER
#include "Windows.h"
#include "basetsd.h"
#endif

namespace NDS_NS {

	template <class Value, int Size> 
	class IndexBag;

	template<class Value, int Size>
	class IndexBagIterator {
	public:
		typedef IndexBag<Value, Size> Container;

		IndexBagIterator(Container& pBag) : pBag_(pBag), offset_(-1) {
		}

		bool nextProperty(Value& v) {
			while((++offset_)<Size && !pBag_.entries_[offset_].isSet);
			if (offset_ < Size) {
				v = pBag_.entries_[offset_].value;
				return true;
			} else {
				return false;
			}
		}
		int getIndex() {
			return offset_;
		}

	private:
		Container& pBag_;
		int offset_;
	};

	template <class Value, int Size> 
	class IndexBag {
	public:
		IndexBag();
		bool set(const int& idx, const Value& v);
		bool get(const int& idx, Value& v);
		bool is_set(const int& idx);
		bool erase(const int& idx);
		void clear();
		typedef IndexBagIterator<Value, Size> Iterator;
		friend class Iterator;
	private:
		struct Entry {
			bool isSet;
			Value value;
		};
		Entry entries_[Size];
	};



	template <class Value, int Size> 
	IndexBag<Value,Size>::IndexBag() {
		clear();
	}

	template <class Value, int Size> 
	bool IndexBag<Value,Size>::set(const int& idx, const Value& v) {
		if (idx < 0 || idx >= Size) return false;
		entries_[idx].isSet = true;
		entries_[idx].value = v;
		return true;
	}

	template <class Value, int Size> 
	bool IndexBag<Value,Size>::get(const int& idx, Value& v) {
		if (idx < 0 || idx >= Size) return false;
		if (!entries_[idx].isSet) return false;
		v = entries_[idx].value;
		return true;
	}

	template <class Value, int Size> 
	bool IndexBag<Value,Size>::is_set(const int& idx) {
		if (idx < 0 || idx >= Size) return false;
		return entries_[idx].isSet;
	}

	template <class Value, int Size> 
	bool IndexBag<Value,Size>::erase(const int& idx) {
		if (idx < 0 || idx >= Size) return false;
		entries_[idx].isSet = false;
		return true;
	}

	template <class Value, int Size> 
	void IndexBag<Value,Size>::clear() {
		for(int i=0; i<Size; i++) {
			entries_[i].isSet = false;
		}
	}

};

#endif /* _INCLUDE_INDEXBAG_H_ */
