// Copyright (c) 2019 Synamedia. All rights reserved.

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
#include "DashEventStreamEvent.h"
#include "DashEventStream.h"
#include "DashPeriod.h"
#include "DashConstants.h"
#include "PortableObjectsXML.h"
#include "AbrCommon.h"
namespace abr {

namespace dash {

namespace constants {
    const porting::string eventStreamPeriodIdAttr = ABR_DATE_RANGE_INFO_ATTR_PERIOD_ID;
}

DashEventStreamEvent::DashEventStreamEvent(DashEventStream *const dashEventStream, const porting::XMLNode &nodeEvent)
: m_dashEventStream(dashEventStream) {
    //Find presentationTime in ms attribute
    m_presentationTime = nodeEvent.findAttribute(constants::attrNamePresentationTime).valueAsUint();
    // Find the duration in ms attribute
    m_durationMs = nodeEvent.findAttribute(constants::attrNameDuration).valueAsUint();
    //find the id attribute
    m_id = nodeEvent.findAttribute(constants::attrNameId).valueAsString();
    //find the messageData attribute
    m_msgData = nodeEvent.findAttribute(constants::attrNameEventMsgData).valueAsString();
    //find the <scte35:Binary> xml node as string
    m_XmlData = nodeEvent.getContentAsString();
    if(!(m_XmlData.empty())) {
        LOG_LOW("m_XmlDataValue= " + m_XmlData);
    } else {
        LOG_ERROR("SCTE35Node value is empty");
    }

    ABR_DATE_RANGE_INSTANCE_PARAMS_INFO drip_ed, drip_period_id;
    drip_ed._attrId = reinterpret_cast<unsigned char*>(const_cast<char*>(getEventDataIdTag().c_str()));
    drip_ed._attrIdLength = getEventDataIdTagLength();
    drip_ed._attrValue = reinterpret_cast<unsigned char*>(const_cast<char*>(getEventData().c_str()));
    drip_ed._attrValueLength = getEventDataLength();

    drip_period_id._attrId = reinterpret_cast<unsigned char*>(const_cast<char*>(constants::eventStreamPeriodIdAttr.c_str()));
    drip_period_id._attrIdLength = constants::eventStreamPeriodIdAttr.size();
    drip_period_id._attrValue = reinterpret_cast<unsigned char*>(const_cast<char*>(dashEventStream->getPeriod()->getId().c_str()));
    drip_period_id._attrValueLength = dashEventStream->getPeriod()->getId().size();

    m_dateRangeParam.push_back(drip_ed);
    m_dateRangeParam.push_back(drip_period_id);
}

unsigned long DashEventStreamEvent::getEventPresentationTime()const{
    return static_cast<unsigned long>(m_presentationTime);
}

unsigned long DashEventStreamEvent::getEventDuration()const{
    return static_cast<unsigned long>(m_durationMs);
}

porting::string& DashEventStreamEvent::getEventId(){
    return m_id;
}

unsigned long DashEventStreamEvent::getEventIdLength()const{
    return m_id.size();
}

porting::string& DashEventStreamEvent::getEventData(){
    if(!m_msgData.empty()){
        return m_msgData;
    }else{
        return m_XmlData;
    }
}

unsigned long DashEventStreamEvent::getEventDataLength()const{
    if(!m_msgData.empty()){
        return m_msgData.size();
    } else {
        return m_XmlData.size();
    }
}

const porting::string& DashEventStreamEvent::getEventDataIdTag(){
    if(!m_msgData.empty()){
        return constants::eventPayloadTypeMessageData;
    }else {
        return constants::eventPayloadTypeXmlData;
    }
}

unsigned long DashEventStreamEvent::getEventDataIdTagLength()const{
    if(!m_msgData.empty()){
        return constants::eventPayloadTypeMessageData.size();
    }else {
        return constants::eventPayloadTypeXmlData.size();
    }
}

const porting::vector<ABR_DATE_RANGE_INSTANCE_PARAMS_INFO>& DashEventStreamEvent::getEventDataParam(){
    return m_dateRangeParam;
}

bool DashEventStreamEvent::isValid() const {
    bool valid = true;
    if (m_XmlData.empty() && m_msgData.empty()){
        LOG_ERROR("DASH - Invalid EventStream Event [ " +
                  "m_XmlData" +
                  " ]: No <scte35:Binary> specified");
        valid = false;
    }
    return valid;
}
}// namespace dash
}// namespace ABR
#endif
