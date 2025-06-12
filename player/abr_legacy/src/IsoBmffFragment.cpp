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
 * Method's associated with the ISO-BMFF Fragment class.  This class contains
 * the top-level methods and data which is associated with the entirety of an
 * DASH ISO-BMFF file (otherwise known as a fragment)
 *
 * @file IsoBmffFragment.cpp
 * @date February 10, 2013
 * @author Eric Cunningham (ercunnin@cisco.com)
 *
 * $Id: $
 *
********************************************************************************
 */

#include "IsoBmffFragment.h"


namespace legacy_iso14496_12 {

using namespace legacy_abr;


IsoBmffFragment::IsoBmffFragment()
    : m_boxCount(0)
    , m_scatterList()
    , m_topBox(*this, m_scatterList)
    , m_validator()
{
    addValidationAction(new CompositionValidator(m_topBox));
    addValidationAction(new DurationValidator(m_topBox));
    addValidationAction(new LengthValidator(m_topBox));
}


IsoBmffFragment::IsoBmffFragment(ScatterList &scatterList)
    : m_boxCount(0)
    , m_scatterList(scatterList)
    , m_topBox(*this, m_scatterList)
    , m_validator()
{
    addValidationAction(new CompositionValidator(m_topBox));
    addValidationAction(new DurationValidator(m_topBox));
    addValidationAction(new LengthValidator(m_topBox));
}

IsoBmffFragment::~IsoBmffFragment() {

    vIsoBmffValidator::iterator bxValIter;
    for (bxValIter=m_validator.begin(); bxValIter<m_validator.end(); ++bxValIter) {
        delete *bxValIter;
    }
}


uint64_t IsoBmffFragment::getFragmentDuration() {
    uint64_t totalDuration = 0;

    uint64_t sidxDuration = 0;
    uint64_t trunDuration = 0;

    {
        legacy_iso14496_12::IsoBmffBoxGrp moofBoxes;
        legacy_iso14496_12::IsoBmffBoxGrp::iterator moofIter;
        if (m_topBox.getBoxGrp("moof", moofBoxes)) {
            
            for (moofIter=moofBoxes.begin(); moofIter<moofBoxes.end(); ++moofIter) {
                legacy_iso14496_12::IsoBmffBoxGrp trafBoxes;
                legacy_iso14496_12::IsoBmffBoxGrp::iterator trafIter;

                if (!(*moofIter)->getBoxGrp("traf", trafBoxes)) {
                    continue;
                }

                for (trafIter=trafBoxes.begin(); trafIter<trafBoxes.end(); ++trafIter) {
                    legacy_iso14496_12::IsoBmffBoxGrp trunBoxes;
                    if (!(*trafIter)->getBoxGrp("trun", trunBoxes)) {
                        continue;
                    }

                    if (trunBoxes.size() != 1) {
                        LOG_ERROR("TRUN box has more than one entry - "
                                  "skipping all but first one");
                    }
                    legacy_iso14496_12::Trun *trunBox = (legacy_iso14496_12::Trun *)(trunBoxes[0]);
                    trunDuration += trunBox->getTotalDuration();
                }
            }
        }
    }

    {
        legacy_iso14496_12::IsoBmffBoxGrp sidxBoxes;
        legacy_iso14496_12::IsoBmffBoxGrp::iterator sidxIter;
        if (m_topBox.getBoxGrp("sidx", sidxBoxes)) {
            for (sidxIter=sidxBoxes.begin(); sidxIter<sidxBoxes.end(); ++sidxIter) {
                legacy_iso14496_12::Sidx *sidxBox = (legacy_iso14496_12::Sidx *)(*sidxIter);
                sidxDuration += sidxBox->getTotalDuration();
            }
        }
    }

    if (sidxDuration) {
        totalDuration = sidxDuration;
    } else {
        totalDuration = trunDuration;
    }

    return totalDuration;
}

bool IsoBmffFragment::validateFragment() {
    vIsoBmffValidator::iterator boxValIter;

    for (boxValIter=m_validator.begin(); boxValIter<m_validator.end(); ++boxValIter) {
        if (!(*boxValIter)->doAction()) {
            return false;
        }
    }

    return true;
}

} //namespace iso14496_12
