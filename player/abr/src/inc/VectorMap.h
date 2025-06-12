/*
 * Copyright (c) 2013: NDS Limited 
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

/*
*******************************************************************************
 * Class that aids in control and management of each ISO-BMFF box-level.  This
 * is a consolidator for the information that needs to be associated with each
 * box in the ISO-BMFF box hierarchy. 
 *
 * @file VectorMap.h
 * @date February 13, 2013
 *
 * $Id: $
 *
********************************************************************************
 */

#ifndef ISOBMFF_VECTORMAP_H
#define ISOBMFF_VECTORMAP_H

#include "PortableObjects.h"

template <class T> class VectorMap;


/**
 * Templated class to provide an associative 'vector of vector' data structure
 */
template <class T>
class VectorMap {
public:
    typedef typename abr::porting::vector<abr::porting::pair<abr::porting::string, abr::porting::vector<T> > >::const_iterator const_iterator;
    typedef typename abr::porting::vector<abr::porting::pair<abr::porting::string, abr::porting::vector<T> > >::iterator iterator;


    VectorMap() { m_isValid = 0; }
    ~VectorMap() {}

    /**
     * Insert a 'T' into the data structure.  If we have seen a box of this
     * type before, push it onto the existing vector of that type.  If not,
     * create a new vector.
     *
     * @param name Key
     * @param newBox Value
     * @return
     */
    bool insert(abr::porting::string& name, T newBox) {
        iterator i = find(name);
        if (i != m_vectorVect.end()) {
            (i->second).push_back(newBox);

        } else {
            abr::porting::vector<T> newVector;
            newVector.push_back(newBox);
            m_vectorVect.push_back(abr::porting::make_pair(name, newVector));
        }
        return true;
    }

    bool removeLastOf(const abr::porting::string& name, T &removedBox){
        iterator i = find(name);
        if (i != m_vectorVect.end()) {
            if (!i->second.empty()) {
                removedBox = i->second.back();
                i->second.pop_back();
                return true;
            }
        }
        return false;
    }


    /**
     * Grab the list associated with a particular name
     *
     * @param name
     * @param result
     * @return
     */
    bool getElement(const abr::porting::string& name, abr::porting::vector<T> &result) {
        iterator i = find(name);
        if (i != m_vectorVect.end()) {
            result = i->second;
            return true;
        }

        return false;
    }


    /**
     * Get an iterator pointing to the first T associated with a particular
     * name.  Otherwise return an iterator to the end of the data structure
     *
     * @param name
     * @return
     */
    iterator find(const abr::porting::string& name) {
        iterator i;
        for (i=m_vectorVect.begin(); i<m_vectorVect.end(); ++i) {
            if (name == i->first) {
                return i;
            }
        }
        return i;
    }

    size_t size() const { return m_vectorVect.size(); }
    const_iterator begin() const { return m_vectorVect.begin(); }
    const_iterator end() const { return m_vectorVect.end(); }
    void clear() {m_vectorVect.clear();}

private:
    abr::porting::vector<abr::porting::pair<abr::porting::string, abr::porting::vector<T> > > m_vectorVect;
    bool m_isValid;
};




#endif /* ISOBMFF_VECTORMAP_H */
