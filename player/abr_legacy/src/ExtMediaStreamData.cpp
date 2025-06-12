/*
 * Copyright (c) 2014: Cisco Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "ExtMediaStreamData.h"
#include "LabelStreams.h"

namespace legacy_abr {

ExtMediaStreamData::ExtMediaStreamData(const DEPRECATED_ABR_STREAM_TYPE streamType, const porting::string &name, const porting::string &groupID)
    : m_streamType(streamType)
    , m_name(name)
    , m_groupId(groupID)
{
}

void ExtMediaStreamData::setId(const int id) {
    m_id = id;
    createLabel();
}

void ExtMediaStreamData::setSelected(const bool val) {
    m_selected = val;
}

void ExtMediaStreamData::setLang(const porting::string &lang) {
    m_lang = lang;
    createLabel();
}

void ExtMediaStreamData::setCodec(const porting::string &codec) {
    m_codec = codec;
}

void ExtMediaStreamData::setUri(const UriPair &uri) {
    m_uri = uri;
}

void ExtMediaStreamData::setMediaSelectionFlags(const int value) {
    m_mediaSelectionFlags = value;
}

DEPRECATED_ABR_STREAM_TYPE ExtMediaStreamData::getStreamType() const {
   return m_streamType;
}

const porting::string &ExtMediaStreamData::getLabel() const {
    return m_label;
}
                        
const porting::string &ExtMediaStreamData::getName() const {
    return m_name;
}

const porting::string &ExtMediaStreamData::getGroupId() const {
    return m_groupId;
}

const porting::string &ExtMediaStreamData::getLang() const {
    return m_lang;
}

const porting::string &ExtMediaStreamData::getCodec() const {
    return m_codec;
}

const UriPair &ExtMediaStreamData::getUri() const {
    return m_uri;
}

int ExtMediaStreamData::getMediaSelectionFlags() const  {
    return m_mediaSelectionFlags;
}

bool ExtMediaStreamData::isSelected() const {
    return m_selected;
}

int ExtMediaStreamData::getId() const {
    return m_id;
}

void ExtMediaStreamData::createLabel() {
    switch (m_streamType) {
    case DEPRECATED_ABR_STREAM_SUBTITLE:
        m_label = Label::fromSubtitle(m_lang, m_id);
        break;
    case DEPRECATED_ABR_STREAM_AUDIO:
        m_label = Label::fromAudio(m_lang, m_id);
        break;
    default:
        m_label = Label::fromUnknownType(m_id);
        break;
    }
}

}

