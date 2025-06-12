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
#include "RegisterParserBase.h"

#include "RegisterParser.h"

namespace abr {

RegisterParserBase::~RegisterParserBase() {
}

void RegisterParserBase::registerParser(IntType<INDEX_BY_EXTENSION> indexType, porting::string registerValue, ParserRegister::Instantiator instantiator) {
    ParserRegister::instance().registerExtension(registerValue, 0, instantiator);
}

void RegisterParserBase::registerParser(IntType<INDEX_BY_EXTENSION> indexType, porting::pair<const porting::string, ParserRegister::TokenType> registerValue, ParserRegister::Instantiator instantiator) {
    ParserRegister::instance().registerExtension(registerValue.first, registerValue.second, instantiator);
}

void RegisterParserBase::registerParser(IntType<INDEX_BY_CONTENT_TYPE> indexType, porting::string registerValue, ParserRegister::Instantiator instantiator) {
    ParserRegister::instance().registerContentType(registerValue, 0, instantiator);
}

void RegisterParserBase::registerParser(IntType<INDEX_BY_CONTENT_TYPE> indexType, porting::pair<const porting::string, ParserRegister::TokenType> registerValue, ParserRegister::Instantiator instantiator) {
    ParserRegister::instance().registerContentType(registerValue.first, registerValue.second, instantiator);
}

void RegisterParserBase::registerAsDefault(porting::string registerValue, ParserRegister::Instantiator instantiator) {
    ParserRegister::instance().setDefaultInstantiator(instantiator, 0);
}

void RegisterParserBase::registerAsDefault(porting::pair<const porting::string, ParserRegister::TokenType> registerValue, ParserRegister::Instantiator instantiator) {
    ParserRegister::instance().setDefaultInstantiator(instantiator, registerValue.second);
}

} // namespace abr // LCOV_EXCL_LINE

