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
#ifndef REGISTERPARSER_H
#define REGISTERPARSER_H

#include "CallIf.h"
#include "IntType.h"
#include "ParserRegister.h"
#include "RegisterParserBase.h"
#include "StaticPolicy.h"

namespace abr {

/**
 * Register a new parser with the parser register.
 */
template<typename T, bool useAsDefault>
class RegisterParser : private RegisterParserBase {
public:
    /**
     * Register the parser on construction, set as default parser as required.
     */

    RegisterParser();
    /**
     * Protected destructor.
     */
    ~RegisterParser() {}

    /**
     * Set this parser as the default parser.
     */
    void asDefault();

protected:    
    /**
     * Create a new parser.
     * @param documentContents The initial document contents.
     * @param token The parser token to use for document interpretation.
     * @param fileLocation The location of the document.
     * @param fileName The name of the file.
     * @param livePointGuardMs The live point guard to apply in MS.
     * @param sessionType the session type live, NRT etc
     */
    static porting::auto_ptr<FileParserBase> createParser(
        const ParserRegister::TokenType token,
        const porting::string &fileLocation,
        const porting::string &fileName,
        const DurationMs livePointGuardMs,
        const short ptsBurstAdaptationMs,
        const ABR_SESSION_TYPE sessionType);
};

} // namespace abr

#include "RegisterParserInline.h"

#endif

