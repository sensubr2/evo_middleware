/*
 * Copyright (c) 2012: NDS Limited 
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
#include "ParserRegister.h"

#include "FileParserBase.h"

namespace abr {

ParserRegister::ParserRegister() {
}

ParserRegister &ParserRegister::instance() {
    static ParserRegister singleton;
    return singleton;
}

void ParserRegister::setDefaultInstantiator(Instantiator instantiator, const TokenType token) {
    m_defaultInstantiator = porting::make_pair(instantiator, token);
}

void ParserRegister::registerExtension(const porting::string &extension, const ParserRegister::TokenType token, ParserRegister::Instantiator instantiator) {
    m_extensionMap[extension] = porting::make_pair(instantiator, token);
}

void ParserRegister::registerContentType(const porting::string &contentType, const ParserRegister::TokenType token, ParserRegister::Instantiator instantiator) {
    m_contentTypeMap[contentType] = porting::make_pair(instantiator, token);
}

template<typename T>
porting::string toCsvList(const T &container) {
    porting::string s;
    for (typename T::const_iterator i = container.begin(); i != container.end(); ++i) {
        if (!s.empty()) {
            s += ", ";
        }
        s += i->first;
    } 
    return s;
}

void ParserRegister::logSupportedFormats() const {
#ifdef ABR_ENABLE_LOGGING
    porting::string defaultCapability = "";
    LOG_MILESTONE(
        "ABR built with support for " +
        porting::lexical_cast<porting::string>(m_extensionMap.size()) +
        " file type(s) and " +
        porting::lexical_cast<porting::string>(m_contentTypeMap.size()) +
        " content-type(s).");

    LOG_MILESTONE(" - Supported file formats: " + toCsvList(m_extensionMap));
    LOG_MILESTONE(" - Supported content-types: " + toCsvList(m_contentTypeMap));

    for (ExtensionMap::const_iterator i = m_extensionMap.begin(); i != m_extensionMap.end(); ++i) {
        if (defaultCapability.empty() && m_defaultInstantiator.first == i->second.first) {
            defaultCapability = i->first;
        }
    } 
     
    if (defaultCapability.empty()) {
        LOG_MILESTONE("No default file format is specified.");
    } else {
        LOG_MILESTONE("The default file format is " + defaultCapability);
    }
#endif
}

template<typename T>
const ParserRegister::InstantiatorTokenPair *ParserRegister::getInstantatorTokenPairFromMap(const T &map, const typename T::key_type &key) {
    const typename T::const_iterator i = map.find(key);
    return i == map.end() ? 0 : &(i->second);
}

porting::auto_ptr<FileParserBase> ParserRegister::createParser(
    const porting::string &extension,
    const porting::string &contentType,
    const porting::string &fileLocation,
    const porting::string &fileName,
    const DurationMs livePointGuardMs,
    const short ptsBurstAdaptationMs,
    const ABR_SESSION_TYPE sessionType) const {
    const InstantiatorTokenPair *itPair = getInstantatorTokenPairFromMap(m_extensionMap, extension);

    if (!itPair) {
        itPair = getInstantatorTokenPairFromMap(m_contentTypeMap, contentType);
    }

    if (!itPair) {
        itPair = &m_defaultInstantiator;
    }

    return
        porting::auto_ptr<FileParserBase>(
            (itPair && itPair->first) ?
                (itPair->first)(itPair->second, fileLocation, fileName, livePointGuardMs, ptsBurstAdaptationMs, sessionType) :
                porting::auto_ptr<FileParserBase>(0)
            );
}

} // namespace abr // LCOV_EXCL_LINE
