/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef STREAMTYPEMAP_H
#define STREAMTYPEMAP_H

#include "Primitive.h"
#include "AbrCommon.h"

namespace abr {

    /**
     * Helper class for ABR_STREAM_TYPE values
     */
    struct StreamTypeHelpers
    {
        /// Number of different types in ABR_STREAM_TYPE
        static const int ArrayMax = 3;

        static bool isValidStreamType(ABR_STREAM_TYPE type) { return type >= 0 && type < ABR_STREAM_TYPE_MAX; }

        static ABR_STREAM_TYPE forceIntoValidStreamType(ABR_STREAM_TYPE type) { return isValidStreamType(type) ? type : ABR_STREAM_TYPE_MAX; }
    };

    /**
     * StreamTypeMap is a Map that is referenced by ABR_STREAM_TYPE and only contains 3 entries
     * VIDEO, AUDIO and SUBTITLES
     */
    template<typename T>
    class StreamTypeMap : public StreamTypeHelpers
    {
        /// Flag to indicate if the stored entry is active/valid
        mutable bool m_entryValid[ArrayMax];
        /// Array of entries in the map - fixed size, inactive entries are default constructed
        T m_entries[ArrayMax];
    public:
        /**
         * Iterator base class
         */
        template<typename U>
        class iterator_base : public StreamTypeHelpers
        {
        private:
            StreamTypeMap<U>* m_owner;
            ABR_STREAM_TYPE m_position;
            
            void validate() {
                m_position = forceIntoValidStreamType(m_position);
            }
            void increment() {
                m_position = forceIntoValidStreamType(static_cast<ABR_STREAM_TYPE>(static_cast<int>(m_position) + 1));
            }
            void decrement() {
                m_position = forceIntoValidStreamType(static_cast<ABR_STREAM_TYPE>(static_cast<int>(m_position) - 1));
            }
        public:
            iterator_base(StreamTypeMap<U>* owner)
                : m_owner(owner)
                , m_position(ABR_STREAM_TYPE_MAX)
            {
            }
            iterator_base(StreamTypeMap<U>* owner, ABR_STREAM_TYPE position)
                : m_owner(owner)
                , m_position(forceIntoValidStreamType(position))
            {
                findNextValidEntry();
            }
            iterator_base(const iterator_base& other)
                : m_owner(other.m_owner)
                , m_position(other.m_position)
            {
            }

            iterator_base operator=(const iterator_base& other) {
                m_owner = other.m_owner;
                m_position = other.m_position;
                return *this;
            }
            /**
             * Moves to the next valid entry, or goes to end state
             * Skips invalid/inactive entries
             */
            void findNextValidEntry() {
                while(m_position != ABR_STREAM_TYPE_MAX) {
                    if(m_owner->m_entryValid[m_position]) {
                        break;
                    }
                    increment();
                }
            }
            /**
             * Moves to the previous valid entry, or goes to end state
             * Skips invalid/inactive entries
             */
            void findPrevValidEntry() {
                while(m_position != ABR_STREAM_TYPE_MAX) {
                    if(m_owner->m_entryValid[m_position]) {
                        break;
                    }
                    decrement();
                }
            }

            const U& get() const {
                assert(isValidStreamType(m_position));
                return (*m_owner)[m_position];
            }

            U& get() {
                assert(isValidStreamType(m_position));
                return (*m_owner)[m_position];
            }

            bool operator==(const iterator_base& other) const {
                assert(other.m_owner == m_owner);
                return (other.m_owner == m_owner) && (other.m_position == m_position);
            }
        };
        
        template<typename U>
        class iterator_type
        {
            iterator_base<U> m_iter;
        public:
            iterator_type(StreamTypeMap* owner)
                : m_iter(owner)
            {
            }
            iterator_type(StreamTypeMap* owner, ABR_STREAM_TYPE position)
                : m_iter(owner, position)
            {
            }
            iterator_type(const iterator_type& other)
                : m_iter(other.m_iter)
            {
            }

            iterator_type& operator=(const iterator_type& other) {
                m_iter = other.m_iter;
                return *this;
            }

            iterator_type& operator++() {
                m_iter.findNextValidEntry();
                return *this;
            }
            iterator_type operator++(int) {
                iterator_type current = *this;
                m_iter.findNextValidEntry();
                return current;
            }
            iterator_type& operator--() {
                m_iter.findPrevValidEntry();
                return *this;
            }
            iterator_type operator--(int) {
                iterator_type current = *this;
                m_iter.findPrevValidEntry();
                return current;
            }

            bool operator==(const iterator_type& other) const {
                return m_iter == other.m_iter;
            }
            bool operator!=(const iterator_type& other) const {
                return !(m_iter == other.m_iter);
            }

            U& operator*() {
                return m_iter.get();
            }
            U* operator->() {
                return &m_iter.get();
            }
            const U& operator*() const {
                return m_iter.get();
            }
            const U* const operator->() const {
                return &m_iter.get();
            }
        };

        template<typename U>
        class const_iterator_type
        {
            iterator_base<U> m_iter;
        public:
            const_iterator_type(StreamTypeMap* owner)
                : m_iter(owner)
            {
            }
            const_iterator_type(StreamTypeMap* owner, ABR_STREAM_TYPE position)
                : m_iter(owner, position)
            {
            }
            const_iterator_type(const const_iterator_type& other)
                : m_iter(other.m_iter)
            {
            }

            const_iterator_type& operator=(const const_iterator_type& other) {
                m_iter = other.m_iter;
                return *this;
            }

            const_iterator_type& operator++() {
                m_iter.findNextValidEntry();
                return *this;
            }
            const_iterator_type operator++(int) {
                const_iterator_type current = *this;
                m_iter.findNextValidEntry();
                return current;
            }
            const_iterator_type& operator--() {
                m_iter.findPrevValidEntry();
                return *this;
            }
            const_iterator_type operator--(int) {
                const_iterator_type current = *this;
                m_iter.findPrevValidEntry();
                return current;
            }

            bool operator==(const const_iterator_type& other) const {
                return m_iter == m_iter.other;
            }
            bool operator!=(const const_iterator_type& other) const {
                return !(m_iter == m_iter.other);
            }

            const U& operator*() const {
                return m_iter.get();
            }
            const U* const operator->() const {
                return &m_iter.get();
            }
        };

        typedef iterator_type<T> iterator;
        typedef const_iterator_type<T> const_iterator;

        StreamTypeMap() {
            for(int i = 0; i < ArrayMax; ++i) {
                m_entryValid[i] = false;
            }
        }
        ~StreamTypeMap() {
            clear();
        }

        void insert(ABR_STREAM_TYPE type, const T& value) {
            assert(isValidStreamType(type));
            if(!m_entryValid[type]) {
                m_entryValid[type] = true;
            }
            m_entries[type] = value;
        }

        T& operator[](ABR_STREAM_TYPE type) {
            assert(isValidStreamType(type));
            if(!m_entryValid[type]) {
                m_entryValid[type] = true;
            }
            return m_entries[type];
        }

        const T& operator[](ABR_STREAM_TYPE type) const {
            assert(isValidStreamType(type));
            if(!m_entryValid[type]) {
                m_entryValid[type] = true;
            }
            return m_entries[type];
        }

        iterator begin() {
            return iterator(this, 0);
        }
        iterator end() {
            return iterator(this);
        }
        const_iterator begin() const {
            return const_iterator(this, 0);
        }
        const_iterator end() const {
            return const_iterator(this);
        }

        iterator find(ABR_STREAM_TYPE type) {
            assert(isValidStreamType(type));
            return m_entryValid[type] ? iterator(this, type) : end();
        }
        const_iterator find(ABR_STREAM_TYPE type) const {
            assert(isValidStreamType(type));
            return m_entryValid[type] ? iterator(this, type) : end();
        }

        void clear() {
            for(int i = 0; i < ABR_STREAM_TYPE_MAX; ++i) {
                m_entryValid[i] = false;
                m_entries[i] = T();
            }
        }

        void erase(ABR_STREAM_TYPE type) {
            assert(isValidStreamType(type));
            if(m_entryValid[type]) {
                m_entryValid[type] = false;
                m_entries[type] = T();
            }
        }
    };

} //namespace abr

#endif // STREAMTYPEMAP_H
