// Copyright (c) 2019 Synamedia. All rights reserved.

#ifndef DASHEVENTSTREAM_H
#define DASHEVENTSTREAM_H

#include "AbrCommon.h"
#include "Primitive.h"
#include "PortableObjects.h"
#include "DashCommon.h"
#include "DashEventStreamEvent.h"

namespace abr {

// Forward declatrations in the porting namesapce
namespace porting {
    class XMLNode;
}
namespace dash {

// Forward declarations
class DashPeriod;
class DashEventStreamEvent;

class DashEventStream : public DashCommon,public Allocatable{
public:
    /**
     * Construct from the associated xml node
     * @param dashPeriod The containing period of this eventStream
     * @param nodeEventStream The associated xml node
     */
    DashEventStream(DashPeriod *const dashPeriod, const porting::XMLNode &nodeEventStream);

    /**
     * Construct the full base url at this element
     * @return The base url
     */
    virtual porting::string getFullBaseURL() const;

    /**
     * Return scheme Identifier of the message in EventStream
     * @return m_schemeIdUri
     */
    porting::string& getSchemeIdUri();

    /**
     * Return timescale attribute, in ticks per second in EventStream
     * @return m_timeScale
     */
    unsigned long getTimeScale()const;

    /**
     * Return EventStream value attribute
     * @return event type like track or adbreak in string form
     */
    porting::string& getEventStreamValue();

    /**
     * Map All Events from EventStream to ABR_DATE_RANGE_INFO structure.
     * ABR_DATE_RANGE_INFO added to the vector has live pointers to this structure and is only valid as long as this object is not modified or deleted.
     * @param dateRangeInfo[in,out] ,Vector of dateRangeInfo entries in, out(populated and added)
     * @Param[In] durationFromStart time relative to the start of the asset
     */
    void getEventStreamList(porting::vector<ABR_DATE_RANGE_INFO> &dateRangeInfo, DurationMs durationFromStart);

    /**
     * Return EventStream value attribute length
     * @return length of "value" attribute in bytes
     */
    unsigned long getEventStreamValueLength()const;

    /**
     * Return length of scheme Identifier in EventStream
     * @return length of schemeIdUri attribute value in bytes
     */
    unsigned long getSchemeIdUriLength()const;

    /**
     * @return A flag indicating that this structure seems valid
     */
    bool isValid() const ;

    /**
     * @return The containing period object.
     */
    const DashPeriod* getPeriod() { return m_dashPeriod; }
private:
    /// My parent period
    DashPeriod *const m_dashPeriod;

    /// Static value to indicate an unspecified item
    static const porting::uint64_t UnspecifiedItem = 0xffffffffffffffffLL;

    /* The schemeID URI-Identifies the scheme of the message */
    porting::string m_schemeIdUri;

    //time scale
    Primitive<porting::uint64_t, UnspecifiedItem>  m_timeScale;

    //"com.synamedia.dai.tracking" or "com.synamedia.dai.adbreak"
    // will define tracking events or ad breaks
    porting::string m_value;

    // typdef an iterator to walk through EventStreams
    typedef porting::vector<porting::shared_ptr<DashEventStreamEvent> >::const_iterator EventIter;

    // A vector of all events in the EventStream event
    porting::vector<porting::shared_ptr<DashEventStreamEvent > > m_events;
};
}// namespace dash
}// namespace ABR
#endif
