#ifndef _INCLUDE_PROPBAG_H_
#define _INCLUDE_PROPBAG_H_

namespace NDS_NS {

	template <class Key, class Value, int Size> 
	class PropertyBag;

	template<class Key, class Value, int Size>
	class PropertyBagIterator {
	public:
		typedef PropertyBag<Key, Value, Size> Container;

		PropertyBagIterator(Container& pBag) : pBag_(pBag), offset_(-1) {
		}

		bool nextProperty(Key& k, Value& v) {
			while((++offset_)<Size && !pBag_.entries_[offset_].isSet);
			if (offset_ < Size) {
				k = pBag_.entries_[offset_].key;
				v = pBag_.entries_[offset_].value;
				return true;
			} else {
				return false;
			}
		}

	private:
		Container& pBag_;
		int offset_;

	};

	template<class Key, class Value, int Size>
	class PropertyBagMultivalueIterator {
	public:
		typedef PropertyBag<Key, Value, Size> Container;

		PropertyBagMultivalueIterator(Container& pBag, const Key& k) : pBag_(pBag), offset_(-1), k_(k) {
		}

		bool nextProperty(Value& v) {
			while((++offset_)<Size && 
				!(pBag_.entries_[offset_].isSet && (pBag_.entries_[offset_].key == k_)));
			if (offset_ < Size) {
				v = pBag_.entries_[offset_].value;
				return true;
			} else {
				return false;
			}
		}

	private:
		Container& pBag_;
		int offset_;
		Key k_;
	};


	template <class Key, class Value, int Size> 
	class PropertyBag {
	public:
		PropertyBag();
		bool setProperty(const Key& k, const Value& v, bool multivalue = false);
		bool getProperty(const Key& k, Value& v);
		void clear(const Key& k);
		void clear();
		typedef PropertyBagIterator<Key, Value, Size> Iterator;
		typedef PropertyBagMultivalueIterator<Key, Value, Size> MultivalueIterator;
		friend class PropertyBagIterator<Key, Value, Size>;
		friend class PropertyBagMultivalueIterator<Key, Value, Size>;
	private:
		struct Entry {
			bool isSet;
			Key key;
			Value value;
		};
		Entry entries_[Size];
		int findKey(const Key& k);
		int findUnsetEntry();
	};



	template <class Key, class Value, int Size> 
	PropertyBag<Key,Value,Size>::PropertyBag() {
		clear();
	}


	template <class Key, class Value, int Size> 
	bool PropertyBag<Key,Value,Size>::setProperty(const Key& k, const Value& v, bool multivalue) {
		int idx = (multivalue) ? -1 : findKey(k);
		if (idx >= 0) {
			entries_[idx].value = v;
		} else {
			idx = findUnsetEntry();
			if (idx >= 0) {
				entries_[idx].isSet = true;
				entries_[idx].key = k;
				entries_[idx].value = v;
			} else {
				return false;
			}
		}
		return true;
	}


	template <class Key, class Value, int Size> 
	bool PropertyBag<Key,Value,Size>::getProperty(const Key& k, Value& v) {
		int idx = findKey(k);
		if (idx >= 0) {
			v = entries_[idx].value;
			return true;
		} else {
			return false;
		}
	}

	template <class Key, class Value, int Size> 
	int PropertyBag<Key,Value,Size>::findKey(const Key& k) {
		for(int i=0; i<Size; i++) {
			if (entries_[i].isSet && entries_[i].key == k)
				return i;
		}
		return -1;
	}

	template <class Key, class Value, int Size> 
	int PropertyBag<Key,Value,Size>::findUnsetEntry() {
		for(int i=0; i<Size; i++) {
			if (!entries_[i].isSet)
				return i;
		}
		return -1;
	}
	
	template <class Key, class Value, int Size> 
	void PropertyBag<Key,Value,Size>::clear(const Key& k) {
		for(int i=0; i<Size; i++) {
			if (entries_[i].isSet && entries_[i].key == k) {
				entries_[i].isSet = false;
				return;
			}
		}
	}

	template <class Key, class Value, int Size> 
	void PropertyBag<Key,Value,Size>::clear() {
		for(int i=0; i<Size; i++) {
			entries_[i].isSet = false;
		}
	}

};

#endif /* _INCLUDE_PROPBAG_H_ */
