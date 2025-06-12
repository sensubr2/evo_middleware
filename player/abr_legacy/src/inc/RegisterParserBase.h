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
#ifndef REGISTERPARSERBASE_H
#define REGISTERPARSERBASE_H

#include "IntType.h"
#include "ParserRegister.h"

namespace legacy_abr {

/**
 * An enumeration to indicate how the parser should be registered.
 */
enum INDEX_BY {
    /// The registration is a registration of the parser by file extension.
    INDEX_BY_EXTENSION,
    /// The registration is a registration of the parser by content type.
    INDEX_BY_CONTENT_TYPE
};

/**
 * Base class for register parser which provides common functionality.
 */
class RegisterParserBase {
public:
    /**
     * Register a parser with the parser register.
     * @param indexType The indexing to use for registration.
     * @param registerValue The value to index by.
     * @param instantiator The instantiator for parser instantiation.
     */
    template<typename IndexType, typename RegisteredType>
    void registerParser(IndexType indexType, RegisteredType registerValue, ParserRegister::Instantiator instantiator);
    void registerParser(IntType<INDEX_BY_EXTENSION> indexType, porting::string registerValue, ParserRegister::Instantiator instantiator);
    void registerParser(IntType<INDEX_BY_EXTENSION> indexType, porting::pair<const porting::string, ParserRegister::TokenType> registerValue, ParserRegister::Instantiator instantiator);
    void registerParser(IntType<INDEX_BY_CONTENT_TYPE> indexType, porting::string registerValue, ParserRegister::Instantiator instantiator);
    void registerParser(IntType<INDEX_BY_CONTENT_TYPE> indexType, porting::pair<const porting::string, ParserRegister::TokenType> registerValue, ParserRegister::Instantiator instantiator);

    /**
     * Register a parser as the default parser to use.
     * @param registerValue The value to log to indicate what is the default parser.
     * @param instantiator The instantiator for parser instantiation.
     */
    template<typename RegisteredType>
    void registerAsDefault(RegisteredType registerValue, ParserRegister::Instantiator instantiator);
    void registerAsDefault(porting::string registerValue, ParserRegister::Instantiator instantiator);
    void registerAsDefault(porting::pair<const porting::string, ParserRegister::TokenType> registerValue, ParserRegister::Instantiator instantiator);
protected:
    /**
     * Non-virtual destruction for parser instantiation only.
     */
    ~RegisterParserBase();
};

} // namespace abr

#endif

