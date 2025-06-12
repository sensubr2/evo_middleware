// Copyright (c) 2019 Synamedia. All rights reserved.

#ifndef DASHEVENTSTREAMEVENT_H
#define DASHEVENTSTREAMEVENT_H

#include "AbrCommon.h"
#include "Primitive.h"
#include "PortableObjects.h"

namespace abr {

//Forward declatrations in the porting namesapce
namespace porting {
    class XMLNode;
}
namespace dash {

// Forward declarations
class DashEventStream;
    /**
     * A class to wrap a Event Stream Event in the MPD
     */
class DashEventStreamEvent : public Allocatable{
public:
    /**
     * Construct from the associated xml node
     * @param nodeRepresentation The associated xml node
     */
    DashEventStreamEvent(DashEventStream *const dashEventStream, const porting::XMLNode &nodeEvent);

    /**
     * Return the Presentation time of the event relative to the start of the Period.
     * @return Presentation time value (64-bit unsigned integer)
     */
    unsigned long getEventPresentationTime() const;

    /**
     * Return the presentation duration of the event
     * @return duration value (64-bit unsigned integer)
     */
    unsigned long getEventDuration()const;

    /**
     * Return the unique identifier of the event
     * @return id value 64-bit unsigned integer but get as string
     */
    porting::string& getEventId();

    /**
     * Return the event message as SCTE-35 xml with base64-encoded message or message data
     * @return id value like xml data sub tree <scte35:Binary>text</scte35:Binary> or Raw message Data
     */
    porting::string& getEventData();

    /**
     * Return the length of the EventId string in terms of bytes.
     * @return length in bytes
     */
    unsigned long getEventIdLength()const;

    /**
     * Return the length of the EvenData  in terms of bytes.
     * @return length in bytes
     */
    unsigned long getEventDataLength()const;

   /**
    * Return the Event Data Tag Id to identify type of data in the Event
    * @return tag id
    */
    const porting::string& getEventDataIdTag();

    /**
     * Return the length of the Event Data Tag Id in terms of bytes.
     * @return length in bytes
     */
    unsigned long getEventDataIdTagLength()const;

    /**
     * Return the Event Data param in terms of DATE_RANGE_INSTANCE
     * @return DATE_RANGE_INSTANCE  value
     */
    const porting::vector<ABR_DATE_RANGE_INSTANCE_PARAMS_INFO>& getEventDataParam();

    /**
     * @return A flag indicating that this structure seems valid
     */
    bool isValid() const ;
private:
    /// Parent 'EventStream' object.
    DashEventStream *const m_dashEventStream;

    /// Static value to indicate an unspecified item
    static const porting::uint64_t UnspecifiedItem = 0xffffffffffffffffLL;

    /* Presentation time of the event relative to the start of the Period in milisecond*/
    Primitive<porting::uint64_t, 0> m_presentationTime;

    //presentation duration for event reporting
    Primitive<porting::uint64_t, UnspecifiedItem> m_durationMs;

    //unique identifier of the event
    porting::string m_id;

    //event message data as value attribute
    porting::string m_msgData;

    //event message as SCTE-35 xml with base64-encoded message
    porting::string m_XmlData;

    //Event Data Tag to identify type of data(value attribute) in the Event
    porting::string m_msgDataTag;

    //Event Data Tag to identify type of data(xml node) in the Event
    porting::string m_XmlDataTag;

    //Event Data param in terms of DATE_RANGE_INSTANCE
    porting::vector<ABR_DATE_RANGE_INSTANCE_PARAMS_INFO> m_dateRangeParam;
};
}// namespace dash
}// namespace ABR
#endif
