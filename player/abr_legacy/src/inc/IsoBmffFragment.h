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

/**
*******************************************************************************
 * Header associated with the ISO-BMFF Fragment class.  This class contains the
 * top-level methods and data which is associated with the entirety of an DASH
 * ISO-BMFF file (otherwise known as a fragment)
 *
 * @file IsoBmffFragment.h
 * @date February 10, 2013
 * @author Eric Cunningham (ercunnin@cisco.com)
 *
 * $Id: $
 *
********************************************************************************
 */

#ifndef ISOBMFF_FRAGMENT_H
#define ISOBMFF_FRAGMENT_H


#include "PortableObjects.h"
#include "IsoBmffBox.h"
#include "IsoBmffBoxDefs.h"
#include "VectorMap.h"
#include "ScatterCursor.h"


#define DASH_ISOBMFF_CLASSES

namespace legacy_iso14496_12 {

using namespace legacy_abr;


typedef porting::vector<IsoBmffBox *> IsoBmffBoxGrp;
typedef VectorMap<IsoBmffBox *> IsoBmffBoxLevel;


/**
 * Class that manages a memory buffer containing an ISO-BMFF downloadable fragment.
 */
class IsoBmffFragment : private porting::noncopyable {
public:
    typedef porting::vector<IsoBmffValidator *> vIsoBmffValidator;

    /**
     * Constructor to initialize this fragment instance with a particular buffer.
     */
    IsoBmffFragment();

    /**
     * Constructor to initialize this fragment instance with a pre-defined
     * ScatterList. This is used primarily for test purposes.
     */
    IsoBmffFragment(ScatterList &scatterList);

    /**
     * Destructor of IsoBmffFragment class instances.
     */
    ~IsoBmffFragment();


    /**
     * Query internal boxes for a specific type of box.  This is a shallow
     *        handler that passes through to the fragment's single topBox Node.
     * @param name 4 character name of box
     * @param result empty list of boxes to be filled in by method
     * @return true if the queried box is found.
     */
    bool getBoxGrp(porting::string name, IsoBmffBoxGrp &result) {
        return m_topBox.getBoxGrp(name, result);
    }

    /**
     * Return the container holding all sub-box elements.
     * @return the entire tree of boxes contained within this one
     */
    const IsoBmffBoxLevel *getSubLevel() { return m_topBox.getSubLevel(); }

    /**
     * Method to kick off the the parsing of this fragment
     * @return True if all boxes are valid
     */
    bool parseFragment() {
        m_topBox.resetBox(m_scatterList);
        return m_topBox.parseBoxes();
    }

    /**
     * Returns the top-level cursor (describes the fragment itself in memory).
     * This is currently only used by the test infrastructure.
     * @return a cursor
     */
    ScatterCursor getFragCursor() {
        if (!m_topBox.getCursor().isSetup()) {
            m_topBox.resetBox(m_scatterList);
        }
        return m_topBox.getCursor();
    }


    /**
     * Return the current box isValid state (BOX_VALID or not)
     * @return the current box state
     */
    IsoBmffBoxState getBoxState() { return m_topBox.getBoxState(); }

    /**
     * Method to retrieve the current box index.  This is used during subBox
     * parsing to positively record the order in which boxes appeared in the
     * original file.
     *
     * @param incBox - true will cause the internal index to increment
     * @return the current box index.
     */
    uint32_t getBoxIdx(bool incBox = true) {
        uint32_t boxIdx = m_boxCount;
        if (incBox) { ++m_boxCount; }
        return boxIdx;
    }

    /**
     * Method to add a discontinuous buffer to this fragment
     * @param[in] buffer pointer to a uint8_t buffer
     * @param[in] length length of buffer
     */
    void addBuffer(uint8_t *buffer, uint64_t length) {
        if (length > 0) {
            m_scatterList.push_back(ScatterListEntry(buffer, length));
        }
    }

    /**
     * Method to add a discontinuous buffer to this fragment
     * @param[in] vector of uint8_t
     */
    void addBuffer(porting::vector<uint8_t> &buffer) {
        addBuffer(&buffer[0], buffer.size());
    }

    /**
     * Method to retrieve data associated with a particular buffer
     * @param[out] buffer reference of a pointer to a uint8_t buffer
     * @param[out] length reference to a length of buffer
     * @param[in] idx index of the buffer in question
     * @return bool - true if succeeded, false otherwise
     */
    bool getBuffer(uint8_t *&buffer, uint64_t &length, uint8_t idx) {
        bool retVal = true;
        if (idx >= m_scatterList.size()) {
            retVal = false;
        } else {
            buffer = m_scatterList[idx].m_basePointer;
            length = m_scatterList[idx].m_length;
        }
        return retVal;
    }

    /**
     * Method to accumulate the fragment duration from the valid box
     * contents.
     * @return duration of this fragment
     */
    uint64_t getFragmentDuration();
        
    /**
     * Method to add a validation class instance to the list of post-parsing
     * validation activities.  These actions will be completed in order of their
     * addition to the m_validator vector.
     * @param[in] pointer to a validation instance.
     */
    void addValidationAction(IsoBmffValidator *newValidationAction) {
        m_validator.push_back(newValidationAction);
    }

    /**
     * Method to execute all registered validation classes.  This routine will
     * iterate through the list of validation instanes, executing each
     * doAction() in order of their addition to the m_validator vector.  NOTE
     * that this routine utilizes an iterator, so there a validator adding a
     * validation instance to the queue would be a problem.
     * @return true if all validation instances returned true.
     */
    bool validateFragment();

protected:

private:

    uint32_t          m_boxCount;
    ScatterList       m_scatterList;
    Node              m_topBox;
    vIsoBmffValidator m_validator;
};


} //namespace iso14496_12

#endif /* ISOBMFF_FRAGMENT_H_ */
