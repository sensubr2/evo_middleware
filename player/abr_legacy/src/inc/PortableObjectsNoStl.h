/*
 * Copyright (c) 2011: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef PORTABLEOBJECTSNOSTL_H
#define PORTABLEOBJECTSNOSTL_H

#include "MallocImpl.h"
#include "NumericLimits.h"

#include <new>
#include <string.h>
#include <stdio.h>

/**
 * Provides an implementation of STL classes and functions for Windows and
 * Posix used by the ABR library.
 */
namespace legacy_abr {

namespace porting {

template<typename T1, typename T2>
bool equal(T1 leftStart, T1 leftEnd, T2 rightStart) {
    bool eq = true;

    while (eq && leftStart != leftEnd) {
        eq = *leftStart == *rightStart;
        ++leftStart;
        ++rightStart;
    }

    return eq;
}

template<typename IterType, typename ReturnType>
ReturnType accumulate(IterType b, IterType e, ReturnType v) {
    while(b != e) {
        v += *b++;
    }
    return v;
}

template<typename T>
const T &min(const T &l, const T &r) {
    return l < r ? l : r;
}

template<typename T>
const T &max(const T &l, const T &r) {
    return l > r ? l : r;
}

template<typename T>
void swap(T &l, T &r) {
    T t = l;
    l = r;
    r = t;
}


template<class InputIterator, class UnaryPredicate>
  InputIterator find_if (InputIterator first, InputIterator last, UnaryPredicate pred)
{
  while (first!=last) {
    if (pred(*first)) return first;
    ++first;
  }
  return last;
}


template<typename T>
struct auto_ptr_ref {
    auto_ptr_ref(T *value) : m_value(value) {
    }

    T *m_value;
};

template<typename T>
class auto_ptr {
public:
    explicit auto_ptr(T *const value = 0) : m_value(value) {
    }

    auto_ptr(auto_ptr<T> &rhs) : m_value(0) {
        operator=(rhs);
    }

    auto_ptr(auto_ptr_ref<T> rhsRef) : m_value(rhsRef.m_value) {
        rhsRef.m_value = 0;
    }

    auto_ptr<T> &operator=(auto_ptr<T> &rhs) {
        if (&rhs != this) {
            reset(rhs.m_value);
            rhs.m_value = 0;
        }
        return *this;
    }

    ~auto_ptr() {
        free();
    }

    T *get() const {
        return m_value;
    }

    void reset(T *const value = 0) {
        if (value != m_value) {
            free();
            m_value = value;
        }
    }

    T *operator->() const {
        return m_value;
    }

    const T &operator*() const {
        return *m_value;
    }

    T &operator*() {
        return *m_value;
    }

    template<typename Other>
    operator auto_ptr_ref<Other>() {
        Other *p = m_value;
        auto_ptr_ref<Other> apr(p);
        m_value = 0;
        return apr;
    }

    auto_ptr<T> &operator=(auto_ptr_ref<T> rhsRef) {
        T *p = rhsRef.m_value;
        rhsRef.m_value = 0;
        reset(p);
        return *this;
    }

    T *release() {
        T *t = m_value;
        m_value = 0;
        return t;
    }

private:
    void free() {
        if (m_value) {
            delete m_value;
            m_value = 0;
        }
    }

    T *m_value;
};

template<typename T>
class ReverseIterator {
public:
    ReverseIterator() : m_currPos(0) {
    }

    ReverseIterator(T *currPos) : m_currPos(currPos) {
    }

    T &operator*() {
        return *m_currPos;
    }

    const T &operator*() const {
        return *m_currPos;
    }

    T *operator->() {
        return m_currPos;
    }

    const T *operator->() const {
        return m_currPos;
    }

    ReverseIterator<T> &operator++() {
        --m_currPos;
        return *this;
    }

    ReverseIterator<T> operator++(int) {
        ReverseIterator i = *this;
        --m_currPos;
        return i;
    }

    const T *get() const {
        return m_currPos;
    }

    bool operator==(const ReverseIterator &r) const {
        return m_currPos == r.m_currPos;
    }

    bool operator!=(const ReverseIterator &r) const {
        return !(operator==(r));
    }

    T *base() const {
        return m_currPos + 1;
    }

private:
    T *m_currPos;
};

template<typename T>
class vector {
public:
    typedef ReverseIterator<const T> const_reverse_iterator;
    typedef ReverseIterator<T> reverse_iterator;
    typedef const T *const_iterator;
    typedef T *iterator;
    typedef T value_type;

    vector() : m_storage(0), m_size(0), m_capacity(0) {
        reserve(10);
    }

    vector(size_t n, const T &v = T()) : m_storage(0), m_size(0), m_capacity(0) {
        reserve(n);
        while (n--) {
            push_back(v);
        }
    }

    vector(const vector &rhs) : m_storage(0), m_size(0), m_capacity(0) {
        reserve(rhs.size());

        for (size_t count = 0; count < rhs.size(); ++count) {
            new (&m_storage[count]) T(rhs[count]);
        }
        m_size = rhs.size();
    }

    template<typename InputIterator>
    vector(InputIterator start, InputIterator finish)  : m_storage(0), m_size(0), m_capacity(0) {
        reserve(finish - start);
        assign<InputIterator>(start, finish);
    }

    ~vector() {
        clear();
        freeAndNull();
    }

    vector &operator=(const vector &rhs) {
        if (this != &rhs) {
            clear();
            reserve(rhs.size());

            for (size_t count = 0; count < rhs.size(); ++count) {
                new(&m_storage[count]) T(rhs[count]);
            }
            m_size = rhs.size();
        }
        return *this;
    }

    void clear() {
        for (size_t count = 0; count < m_size; ++count) {
            m_storage[count].~T();
            memset(&m_storage[count], 0, sizeof(T));
        }
        m_size = 0;
    }

    void push_back(const T &el) {
        insert(end(), el);
    }

    T pop_back() {
        --m_size;
        T retVal = m_storage[m_size];
        m_storage[m_size].~T();
        memset(&m_storage[m_size], 0, sizeof(T));
        return retVal;
    }

    iterator insert(iterator i, const T &el) {
        const size_t insertPos = i - m_storage;

        checkCapacity(m_size + 1);
        ++m_size;

        for (size_t count = m_size - 1; count > insertPos; --count) {
            // Use placement new to initialize into pre-allocated storage. 
            ::new (&m_storage[count]) T(m_storage[count - 1]);
            m_storage[count-1].~T();
        }

        // Use placement new to initialize into pre-allocated storage. 
        return ::new(&m_storage[insertPos]) T(el);
    }

    template<typename InputIterator>
    void insert(iterator position, InputIterator first, InputIterator last) {
        vector<T> temp;
        while (first != last) {
            temp.push_back(*first);
            ++first;
        }
        first = temp.begin();
        last = temp.end();

        size_t insertPos = position - m_storage;
        while (first != last) {
            insert(position, *first++);
            position = m_storage + (++insertPos);
        }
    }

    const T &front() const {
        return m_storage[0];
    }

    const T &back() const {
        return m_storage[m_size - 1];
    }

    T &front() {
        return m_storage[0];
    }

    T &back() {
        return m_storage[m_size - 1];
    }

    size_t size() const {
        return m_size;
    }

    bool empty() const {
        return m_size == 0;
    }

    const T &at(size_t index) const {
        return m_storage[index];
    }

    T &operator[](size_t index) {
        return m_storage[index];
    }

    const T &operator[](size_t index) const {
        return m_storage[index];
    }

    iterator begin() {
        return m_storage;
    }

    const_iterator begin() const {
        return m_storage;
    }

    iterator end() {
        return m_storage + m_size;
    }

    const_iterator end() const {
        return m_storage + m_size;
    }

    void reserve(const size_t newSize) {
        if (newSize > m_capacity) {
            T *const newStorage = reinterpret_cast<T *>(memalloc_impl(sizeof (T) * newSize));
            memset(newStorage, 0, sizeof(T) * newSize);

            for (size_t count = 0; count < m_size; ++count) {
                // Create a new instance in the new storage based on the existing
                // instance in the current storage.
                ::new (&newStorage[count]) T(m_storage[count]);
                // Delete the old instance in the current storage since it has
                // now been copied.
                m_storage[count].~T();
            }
            freeAndNull();
            m_storage = newStorage;
            m_capacity = newSize;
        }
    }

    void resize(const size_t newSize) {
        reserve(newSize);

        while (size() < newSize) {
            push_back(T());
        }

        while (size() > newSize) {
            pop_back();
        }
    }

    reverse_iterator rbegin() {
        return m_storage + m_size - 1;
    }

    reverse_iterator rend() {
        return m_storage - 1;
    }

    const_reverse_iterator rbegin() const {
        return m_storage + m_size - 1;
    }

    const_reverse_iterator rend() const {
        return m_storage - 1;
    }

    bool operator==(const vector<T> &rhs) const {
        bool same = m_size == rhs.size();

        for (size_t count = 0; same && count < m_size; ++count) {
            same = m_storage[count] == rhs.m_storage[count];
        }

        return same;
    }

    bool operator!=(const vector<T> &rhs) const {
        return !(*this == rhs);
    }

    void swap(vector<T> &other) {
        legacy_abr::porting::swap(m_storage, other.m_storage);
        legacy_abr::porting::swap(m_size, other.m_size);
        legacy_abr::porting::swap(m_capacity, other.m_capacity);
    }


    template<typename InputIterator>
    vector<T> &assign(InputIterator start, InputIterator finish) {
        resize(finish - start);

        T *curr = m_storage;

        while (start != finish) {
            *curr++ = *start++;
        }
        return *this;
    }

    iterator erase(iterator itemToRemove) {
        iterator position = itemToRemove;
        while (++position != end()) {
            *(position - 1) = *position;
        }
        pop_back();
        return itemToRemove;
    }

private:
    void checkCapacity(size_t newCapacity) {
        if (m_capacity < newCapacity) {
            reserve(m_capacity * 2 < newCapacity ? newCapacity : m_capacity * 2);
        }
    }

    void freeAndNull() {
        if (m_storage) {
            memfree_impl(m_storage);
            m_storage = 0;
        }
    }
protected:
    T *m_storage;
    size_t m_size;
    size_t m_capacity;
};

template<typename T>
class list : public vector<T> {
public:
    list() {
    }

    list(size_t n, const T &v) : vector<T>(n, v) {
    }

    template<typename InputIterator>
    list(InputIterator start, InputIterator finish) : vector<T>(start, finish) {
    }

    void remove(const T &v) {
        porting::list<T> tmp;
        for (typename vector<T>::iterator i = vector<T>::begin(); i != vector<T>::end(); ++i) {
            if (!(*i == v)) {
                tmp.push_back(*i);
            }
        }
        vector<T>::swap(tmp);
    }


    void push_front(const T &el) {
        vector<T>::insert(vector<T>::begin(), el);
    }

    void pop_front() {
        for (size_t count = 0; count < vector<T>::m_size - 1; ++count) {
            vector<T>::m_storage[count].~T();
            new(&vector<T>::m_storage[count]) T(vector<T>::m_storage[count + 1]);
        }

        vector<T>::pop_back();
    }

};

template<typename T>
struct DefaultComparator {
    bool operator()(const T &l, const T &r) {
        return l < r;
    }
};

template<typename T, typename Comparator = DefaultComparator<T> >
class set : protected vector<T> {
public:
    typedef size_t size_type;
    typedef ReverseIterator<T> reverse_iterator;
    typedef const T *const_iterator;
    typedef T *iterator;

    void insert(const T &v) {
        iterator i = begin();

        while (i != end() && Comparator()(*i, v)) {
            ++i;
        }

        if (i == end() || Comparator()(*i, v) || Comparator()(v, *i)) { // i != v
            vector<T>::insert(i, v);
        }
    }

    const_iterator upper_bound(const T &v) const {
        const_iterator i = begin();

        while (i != end() && (Comparator()(*i, v) || !Comparator()(v, *i)/* i == v */)) {
            ++i;
        }

        return i;
    }

    const_iterator begin() const {
        return vector<T>::begin();
    }

    const_iterator end() const {
        return vector<T>::end();
    }

    iterator begin() {
        return vector<T>::begin();
    }

    iterator end() {
        return vector<T>::end();
    }

    bool empty() const {
        return vector<T>::empty();
    }

    void clear() {
        vector<T>::clear();
    }

    size_t size() const {
        return vector<T>::size();
    }
};

template<typename T1, typename T2>
struct pair {
    typedef T1 first_type;
    typedef T2 second_type;
    T1 first;
    T2 second;

    pair() : first(T1()), second(T2()) {}

    pair(const T1 &t1, const T2 &t2) : first(t1), second(t2) {}

    template<typename RT1, typename RT2>
    pair(const pair<RT1, RT2> &rhs) : first(rhs.first), second(rhs.second) {}
};

template<typename T1, typename T2>
bool operator==(const porting::pair<T1, T2> &l, const porting::pair<T1, T2> &r) {
    return l.first == r.first && l.second == r.second;
}

template<typename T1, typename T2>
bool operator!=(const porting::pair<T1, T2> &l, const porting::pair<T1, T2> &r) {
    return !(l == r);
}

template<typename T1, typename T2>
bool operator<(const porting::pair<T1, T2> &l, const porting::pair<T1, T2> &r) {
    return
        (l.first < r.first) ||
        (!(r.first < l.first) && l.second < r.second);
}

template<typename PairType, typename SubComparator = DefaultComparator<typename PairType::first_type> >
struct FirstOfPairComparator {
    bool operator()(const PairType &left, const PairType &right) const {
        return SubComparator()(left.first, right.first);
    }
};

template<typename T1, typename T2>
class map : public set< pair<T1, T2 >, FirstOfPairComparator< pair< T1, T2 >, DefaultComparator<T1> > > {
  typedef set< pair<T1, T2 >, FirstOfPairComparator< pair< T1, T2 >, DefaultComparator<T1> > > BaseType;
public:
    typedef T1 key_type;
    typedef T2 mapped_type;
    typedef pair<T1, T2> value_type;
    typedef size_t size_type;
    typedef ReverseIterator<const value_type> const_reverse_iterator;
    typedef ReverseIterator<value_type> reverse_iterator;
    typedef const value_type *const_iterator;
    typedef value_type *iterator;

    reverse_iterator rbegin() {
        return vector<value_type>::rbegin();
    }

    reverse_iterator rend() {
        return vector<value_type>::rend();
    }

    const_reverse_iterator rbegin() const {
        return vector<value_type>::rbegin();
    }

    const_reverse_iterator rend() const {
        return vector<value_type>::rend();
    }

    const_iterator upper_bound(const T1 &v) const {
        return BaseType::upper_bound(pair<T1, T2>(v, T2()));
    }

    T2 &operator[](const T1 &key) {
        iterator i = vector<value_type>::begin();
        while (i != vector<value_type>::end() && i->first != key) {
            ++i;
        }
        bool found = i != vector<value_type>::end();
        if (!found) {
            BaseType::insert(pair<T1, T2>(key, T2()));
        }
        return found ? i->second : (*this)[key];
    }

    iterator find(const T1 &key) {
        // Implement in terms of const find, casting away constness.
        return
            const_cast<iterator>(
                static_cast<const map<T1, T2> *>(this)->find(key)
                );
    }

    const_iterator find(const T1 &key) const {

        bool done = false;

        const_iterator result = vector<value_type>::end();

        if (!BaseType::empty()) {
            size_t min = 0;
            size_t max = BaseType::size() - 1;
            do {
                size_t currGuess = ((max - min) / 2) + min;

                if (vector<value_type>::operator[](currGuess).first < key) {
                    if (min == max) {
                        done = true;
                    }

                    if (currGuess == min) {
                        ++min;
                    } else {
                        min = currGuess;
                    }
                } else if (key < vector<value_type>::operator[](currGuess).first) {
                    if (min == max) {
                        done = true;
                    }
                    max = currGuess;
                } else {
                    // Item found.  Notify equality and set result.
                    done = true;
                    result = vector<value_type>::begin() + currGuess;
                }

            } while (!done);
        }

        return result;
    }

    /**
     * This is not a correct implementation of map::erase(). All iterators, pointers and references pointing to itemToRemove or the elements after itemToRemove will be invalidated.
     * This function hides the real erase() method to ensure that it is not used by accident (see CQ1816054).
     */
    iterator eraseBadly(iterator itemToRemove) {
        return BaseType::erase(itemToRemove);
    }
};

class string : public vector<char> {
    friend bool operator==(const string &, const string &);
public:
    typedef size_t size_type;
    typedef char* iterator;
    typedef ReverseIterator<const char> const_reverse_iterator;
    typedef ReverseIterator<char> reverse_iterator;
    typedef const char *const_iterator;

    string(const char *s = EMPTY_STRING) {
        assign(s, strlen(s));
    }
        
    template<typename InputIterator>
    string(InputIterator start, InputIterator finish) {
        assign<InputIterator>(start, finish);
    }

    string(const char *s, const size_t n) {
        assign(s, n);
    }


    string &operator+=(const char *rhs) {
        porting::vector<char>::reserve(vector<char>::size() + strlen(rhs));
        pop_back(); // Remove null terminator.
        while (*rhs) {
            push_back(*rhs++);
        }
        push_back(0); // Replace null terminator.
        return *this;
    }

    string &operator+=(const string &rhs) {
        porting::vector<char>::reserve(size() + rhs.size());
        pop_back(); // Remove null terminator.
        for (const char *c = &rhs.at(0); *c; ++c) {
            push_back(*c);
        }
        push_back(0);
        return *this;
    }

    string &operator+=(char c) {
        porting::vector<char>::reserve(size() + 1);
        pop_back(); // Remove null terminator.
        push_back(c);
        push_back(0);
        return *this;
    }

    string operator+(const char *c) const {
        string r(*this);
        r += c;
        return r;
    }

    string operator+(const string &s) const {
        string r(*this);
        r += s;
        return r;
    }

    string operator+(const char c) const {
        string r(*this);
        r += c;
        return r;
    }

    void reserve(const size_t newSize) {
        porting::vector<char>::reserve(newSize + 1);
    }

    const char &at(const size_t pos) const {
        return porting::vector<char>::at(pos);
    }

    void resize(const size_t newSize) {
        // Store the old size.
        size_t oldSize = m_size;
        // Ask the vector to reallocate, add on the null terminator.
        porting::vector<char>::resize(newSize + 1);

        // Store a space in the new memory, rather than a null terminator.
        for (size_t count = oldSize; count < newSize; ++count) {
           m_storage[count] = ' ';
        }

        // Null terminate the new string.
        m_storage[newSize] = 0;
    }

    const char *c_str() const {
        return &at(0);
    }

    size_t size() const {
        return vector<char>::size() - 1;
    }

    size_t length() const {
        return size();
    }

    bool empty() const {
        return at(0) == 0;
    }

    void clear() {
        porting::vector<char>::resize(1);
        (*this)[0] = 0;
    }

    const_iterator begin() const {
        return vector<char>::begin();
    }

    const_iterator end() const {
        const_iterator i = vector<char>::end();
        i--;
        return i;
    }

    template<typename InputIterator>
    string &assign(InputIterator start, InputIterator finish) {
        porting::vector<char>::reserve(finish - start + 1);
        porting::vector<char>::assign<InputIterator>(start, finish);
        if (start == finish || *(finish - 1)) {
            porting::vector<char>::push_back(0);
        }
        return * this;
    }

    string &assign(const char *s) {
        return assign(s, npos);
    }

    string &assign(const char *s, const size_t n) {
        porting::vector<char>::resize(n == npos ? strlen(s) + 1 : n + 1);
        size_t count = 0;
        for (; count < n && s[count]; ++count) {
            operator[](count) = s[count];
        }
        operator[](count) = 0;
        return *this;
    }

    reverse_iterator rbegin() {
        reverse_iterator i = vector<char>::rbegin();
        ++i;
        return i;
    }

    reverse_iterator rend() {
        return vector<char>::rend();
    }

    const_reverse_iterator rbegin() const {
        const_reverse_iterator i = vector<char>::rbegin();
        ++i;
        return i;
    }

    const_reverse_iterator rend() const {
        return vector<char>::rend();
    }

    string substr(const size_t ofs, const size_t num = npos) const {
        string returnVal;
        if (length() > ofs) {
            returnVal.assign(&at(ofs), num);
        }

        return returnVal;
    }

    size_t rfind(const char c) const {
        const_reverse_iterator i = rbegin();

        while (i != rend() && *i != c) {
            ++i;
        }

        return i == rend() ? npos : i.get() - &at(0);
    }

    size_t find(const char *const str, const size_t pos = 0) const {
        const int strLen = strlen(str);
        const int contentLen = length();

        size_t foundPos = npos;
        for (int currPos = pos; foundPos == npos && currPos <= contentLen - strLen; ++currPos) {
            bool differs = false;

            for (int count = 0; !differs && count < strLen; ++count) {
                differs = (str[count] != at(currPos + count));
            }

            if (!differs) {
                foundPos = currPos;
            }
        }

        return foundPos;
    }

    size_t find (char c, size_t pos = 0) const{
        size_t foundPos = npos;
        int contentLen = length();
        while(at(contentLen)=='\0' && contentLen > 0) {
            --contentLen;
        }
        for (int currPos = pos; foundPos == npos && currPos <= contentLen; ++currPos) {
            if (at(currPos) == c){
                foundPos = currPos;
            }
        }
        return foundPos;
    }

    size_t find_last_of(const char *const str, const size_t pos = 0) const {
        return find_last_of(string(str),pos);
    }

    size_t find_last_of(string str, const size_t pos = 0) const {
        size_t foundPos = npos;
        int currentPos = (pos == 0) ? size() : pos;
        while(at(currentPos) == '\0' && currentPos > 0) {
            --currentPos;
        }
        for(; foundPos == npos && currentPos >= 0;--currentPos){
            if (str.find(at(currentPos)) != npos) {
                foundPos=currentPos;
            }
        }
        return foundPos;
    }

    string& erase (size_t pos = 0, size_t len = npos){

        for (size_t currpos = pos; currpos< pos + len;currpos++){
            vector<char>::erase(iterator(&at(pos)));
        }
        return *this;
    }


   iterator insert (iterator position, const value_type& val){
       return vector<char>::insert(position,val);

   }

    string& insert (size_t pos, const string& str){
        vector<char>::insert(iterator(&at(pos)),str.begin(),str.end());
        return *this;
    }




    size_t copy(char* s, size_t n) const {
        size_t i = 0;
        for (; (i < n) && (at(i) != 0); i++) {
            *(s + i) = at(i);
        }
        return i;
    }

    const char &operator[](size_t pos) const {
        return vector<char>::operator[](pos);
    }

    char &operator[](size_t pos) {
        return vector<char>::operator[](pos);
    }

    static const char *const EMPTY_STRING;
    static const size_t npos = static_cast<size_t>(-1);
private:
    const vector<char> &toVector() const {
        return *this;
    }
};

template<typename T1, typename T2>
pair<T1, T2> make_pair(T1 t1, T2 t2) {
    return porting::pair<T1, T2>(t1, t2);
}

bool operator<(const string &l, const string &r);
bool operator==(const string &l, const string &r);
bool operator!=(const string &l, const string &r);

template<typename I, typename V>
void fill(I start, const I &end, const V &value) {
  while (start != end) {
    *start++ = value;
  }
}

template<typename I1, typename I2>
I2 copy(I1 srcStart, I1 srcEnd, I2 dstStart) {
  while (srcStart != srcEnd) {
    *dstStart++ = *srcStart++;
  }

  return dstStart;
}

template<typename I, typename F>
void for_each(I start, const I end, F f) {
  while (start != end) {
    f(*start++);
  }
}

template<class I, class T>
I find(I first, I last, const T& value ) {
    for (; first != last && *first != value; first++) {
        // Do nothing.
    }

    return first;
}

} // namespace porting

} // namespace abr

#endif

