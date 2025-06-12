// Copyright (c) 2019 Synamedia. All rights reserved.

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
#include "DashEventStream.h"
#include "DashConstants.h"
#include "PortableObjectsXML.h"
#include "AbrCommon.h"
#include "DashPeriod.h"
namespace abr {

namespace dash {

DashEventStream::DashEventStream(DashPeriod *const dashPeriod, const porting::XMLNode &nodeEventStream):
    DashCommon(nodeEventStream),
    m_dashPeriod(dashPeriod) {

    m_value = nodeEventStream.findAttribute(constants::attrNameEventStreamValue).valueAsString();
    m_timeScale = nodeEventStream.findAttribute(constants::attrNameTimescale).valueAsUint();
    m_schemeIdUri = nodeEventStream.findAttribute(constants::attrNameDescriptorSchemeIdUri).valueAsString();

    //find all event elements
    for (porting::XMLNode nodeEvent =
        nodeEventStream.findChild(constants:: nodeNameEvent, constants::xmlns, porting::XmlNsCaseInsensitive);!nodeEvent.empty();
        nodeEvent = nodeEvent.nextSibling(constants:: nodeNameEvent, constants::xmlns, porting::XmlNsCaseInsensitive)){

        porting::shared_ptr< DashEventStreamEvent > Event(new DashEventStreamEvent(this, nodeEvent));

        if (Event->isValid()) {
            m_events.push_back(Event);
        }
    }
}

porting::string DashEventStream::getFullBaseURL() const {
    return m_dashPeriod->getFullBaseURL() + m_baseURL;
}

porting::string& DashEventStream::getSchemeIdUri(){
    return m_schemeIdUri;
}

unsigned long DashEventStream::getTimeScale()const{
    return static_cast<unsigned long>(m_timeScale);
}

porting::string& DashEventStream::getEventStreamValue(){
    return m_value;
}

unsigned long DashEventStream::getEventStreamValueLength()const{
    return m_value.size();
}

unsigned long DashEventStream::getSchemeIdUriLength()const{
    return m_schemeIdUri.size();
}

// Sample Event Data mapped to ABR_DATE_RANGE_INFO
//  ABR_DATE_RANGE_INFO = [{
//   classId = "urn:scte:scte35:2014:xml+binary",
//   id = "tracking-1",
//   classIdValue = "com.synamedia.DAI.tracking",
//   startOffset = 3.5 seconds,
//   endOffset = 3.501 seconds,
//   dateRangeParams = [{
//                      attrId = "xmlData",
//                      attrValue = "<scte35:Binary>
//                      Base64-encoding omitted for space reasons
//                      </scte35:Binary>"
//                      }]
//   }, {
//   classId = "urn:scte:scte35:2014:xml+binary",
//   id = "adbreak-10",
//   classIdValue = "com.synamedia.DAI.adbreak",
//   startOffset = 0 seconds,
//   endOffset = 4 seconds,
//   dateRangeParams = [{
//                      attrId = "xmlData",
//                      attrValue = "<scte35:Binary>
//                      Base64-encoding omitted for space reasons
//                      </scte35:Binary>"
//                      }]
//   }]
void DashEventStream::getEventStreamList(porting::vector<ABR_DATE_RANGE_INFO> &dateRangeInfo, DurationMs durationFromStart) {
    if(!m_events.empty()){
        for (EventIter iter = m_events.begin(); iter != m_events.end(); ++iter) {
            ABR_DATE_RANGE_INFO dateRangeInfoTemp;
            memset(&dateRangeInfoTemp,0,sizeof(dateRangeInfoTemp));
            dateRangeInfoTemp._classId = reinterpret_cast<unsigned char*>(const_cast<char*>(getSchemeIdUri().c_str()));
            dateRangeInfoTemp._classIdLength = getSchemeIdUriLength();
            dateRangeInfoTemp._classIdValue = reinterpret_cast<unsigned char*>(const_cast<char*>(getEventStreamValue().c_str()));
            dateRangeInfoTemp._classIdValueLength=getEventStreamValueLength();
            dateRangeInfoTemp._id = reinterpret_cast<unsigned char*>(const_cast<char*>((*iter)->getEventId().c_str()));
            dateRangeInfoTemp._idLength = (*iter)->getEventIdLength();

            AbsoluteTimeValue _start = DashCommon::convertTimescaleToMs((*iter)->getEventPresentationTime(),getTimeScale());
            AbsoluteTimeValue _end = _start + DashCommon::convertTimescaleToMs((*iter)->getEventDuration(),getTimeScale());

            // Limit the endOffset to period end.
            if (_end > m_dashPeriod->getDuration()) {
                _end = m_dashPeriod->getDuration();
            }

            // Offset it by start of the asset (or whatever base is
            // specified by durationFromStart.
            DurationMs t = durationFromStart + static_cast<DurationMs>(_start);
            dateRangeInfoTemp._startOffset = (t < 0) ? 0U : static_cast<abr_uint64_t>(t);

            t = durationFromStart + static_cast<DurationMs>(_end);
            dateRangeInfoTemp._endOffset = (t < 0) ? 0U : static_cast<abr_uint64_t>(t);

            dateRangeInfoTemp._dateRangeParams=const_cast<ABR_DATE_RANGE_INSTANCE_PARAMS_INFO*>((*iter)->getEventDataParam().data());
            dateRangeInfoTemp._dateRangeParamsCount = (*iter)->getEventDataParam().size();
            dateRangeInfo.insert(dateRangeInfo.end(),dateRangeInfoTemp);

        }
    }
}

bool DashEventStream::isValid()const{
    bool valid = true;
    if(m_schemeIdUri.empty()){
        LOG_ERROR("DASH - Invalid EventStream scheme ID uri : No Scheme ID Uri specified");
        valid = false;
    }else if (m_timeScale < 0){
        LOG_ERROR("DASH - Invalid EventStream timeScale : No timescale specified");
        valid = false;
    }
    return valid ;
}
}// namespace dash
}// namespace ABR
#endif
