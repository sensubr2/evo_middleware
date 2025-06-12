/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ExtMediaStreamData.h"
#include "LabelStreams.h"

namespace abr {

ExtMediaStreamData::ExtMediaStreamData(const ABR_STREAM_TYPE streamType, const porting::string &name, const porting::string &groupID)
    : m_streamType(streamType)
    , m_name(name)
    , m_groupId(groupID)
{
}

void ExtMediaStreamData::setId(const int id) {
    m_id = static_cast<int16_t>(id);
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
    createLabel();
}

void ExtMediaStreamData::setUri(const UriPair &uri) {
    m_uri = uri;
}

void ExtMediaStreamData::setMediaSelectionFlags(const int value) {
    m_mediaSelectionFlags = value;
    createLabel();
}

void ExtMediaStreamData::setName(const porting::string &name) {
    m_name = name;
}

void ExtMediaStreamData::setGroupId(const char *groupId) {
    m_groupId = groupId;
}

void ExtMediaStreamData::setStreamType(ABR_STREAM_TYPE type) {
    m_streamType = type;
}

ABR_STREAM_TYPE ExtMediaStreamData::getStreamType() const {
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
    case ABR_STREAM_VIDEO:
        m_label = Label::fromVideo(m_id);
        break;
    case ABR_STREAM_SUBTITLE:
        m_label = Label::fromSubtitle(m_lang, m_id, m_codec, 0, m_mediaSelectionFlags);
        break;
    case ABR_STREAM_AUDIO:
        m_label = Label::fromAudio(m_lang, m_id, m_codec, 0, m_mediaSelectionFlags);
        break;
    default:
        m_label = Label::fromUnknownType(m_id);
        break;
    }
}

} // namespace abr // LCOV_EXCL_LINE

