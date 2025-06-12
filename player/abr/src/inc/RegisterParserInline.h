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
#ifndef REGISTERPARSERINLINE_H
#define REGISTERPARSERINLINE_H

#include "RegisterParser.h"

namespace abr {

template<typename T, bool useAsDefault>
RegisterParser<T, useAsDefault>::RegisterParser() {
    RegisterParserBase::registerParser(IntType<INDEX_BY_EXTENSION>(), T::getExtensionDetails(), &RegisterParser<T, useAsDefault>::createParser);
    RegisterParserBase::registerParser(IntType<INDEX_BY_CONTENT_TYPE>(), T::getContentTypeDetails(), &RegisterParser<T, useAsDefault>::createParser);
    CallIf<useAsDefault>(*this, &RegisterParser<T, useAsDefault>::asDefault);
}

template<typename T, bool useAsDefault>
void RegisterParser<T, useAsDefault>::asDefault() {
    RegisterParserBase::registerAsDefault(T::getExtensionDetails(), &RegisterParser<T, useAsDefault>::createParser);
}

template<typename T, bool useAsDefault>
porting::auto_ptr<FileParserBase> RegisterParser<T, useAsDefault>::createParser(
        const ParserRegister::TokenType token,
        const porting::string &fileLocation,
        const porting::string &fileName,
        const DurationMs livePointGuardMs,
        const short m_ptsBurstAdaptationMs,
        const ABR_SESSION_TYPE sessionType) {
    return
        porting::auto_ptr<FileParserBase>(
            new T(fileLocation, fileName, token, livePointGuardMs, m_ptsBurstAdaptationMs, sessionType));
}

template<typename T1, typename T2>
porting::pair<const T1, T2> normaliseConstness(porting::pair<T1, T2> p) {
    return porting::make_pair(static_cast<const T1>(p.first), p.second);
}

template<typename IndexType, typename RegisteredType>
void RegisterParserBase::registerParser(IndexType indexType, RegisteredType registerValue, ParserRegister::Instantiator instantiator) {
    for (typename RegisteredType::const_iterator i = registerValue.begin(); i != registerValue.end(); ++i) {
        registerParser(indexType, normaliseConstness(*i), instantiator);
    }
}

template<typename RegisteredType>
void RegisterParserBase::registerAsDefault(RegisteredType registerValue, ParserRegister::Instantiator instantiator) {
    if (!registerValue.empty()) {
        registerAsDefault(normaliseConstness(*registerValue.begin()), instantiator);
    }
}

} // namespace abr

#endif
