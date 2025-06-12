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
#ifndef PARSERREGISTER_H
#define PARSERREGISTER_H

#include "AbrCommon.h"

namespace legacy_abr {

/// Forward declaration of referenced ContentDownloader.
struct ContentDownloader;
/// Forward declaration of referenced FileParserBase.
class FileParserBase;

/**
 * Registrar for supported parsers.
 */
class ParserRegister : private porting::noncopyable {
public:
    /// The type of token to associate with a file parser registration.
    typedef int TokenType;
    /// Factory instantiator for a given parser type.
    typedef porting::auto_ptr<FileParserBase> (*Instantiator)(const TokenType token, const porting::string &fileLocation, const porting::string &fileName, const unsigned long livePointGuardMs, const short ptsBurstAdaptationMs);

    /**
     * Return the parser register singleton.
     * @return Parser register instance.
     */
    static ParserRegister &instance();

    /**
     * Set the default instantiator to use.
     * @param instantiator The instantiator to use for default parser.
     * @param token The token to parse to the instantiator.
     */
    void setDefaultInstantiator(Instantiator instantiator, const TokenType token);
    /**
     * Associate a new token and instantiator with a file extension.
     * @param extension The extension to associate with the parser.
     * @param token The token to pass to the instantiator.
     * @param instantiator The instantiator to use for parser instantiation.
     */
    void registerExtension(const porting::string &extension, const TokenType token, Instantiator instantiator);

    /**
     * Associate a new token and instantiator with a content type.
     * @param contentType The content type to associate with the parser.
     * @param token The token to pass to the instantiator.
     * @param instantiator The instantiator to use for parser instantiation.
     */
    void registerContentType(const porting::string &contentType, const TokenType token, Instantiator instantiator);

    /**
     * Log the supported formats and the associated file types and extensions.
     */
    void logSupportedFormats() const;

    /**
     * Create a new parser.
     * @param extension The extension for parser creation.
     * @param contentType The content type for parser creation.
     * @param documentContents The content of the document to parse.
     * @param fileLocation The file location of the document.
     * @param fileName The file name of the file.
     * @param contentDownloader The content downloader to use for downloading further content.
     * @param livePointGuardMs The live point guard to apply in milliseconds.
     */
    porting::auto_ptr<FileParserBase> createParser(
        const porting::string &extension,
        const porting::string &contentType,
        const porting::string &fileLocation,
        const porting::string &fileName,
        const unsigned long livePointGuardMs,
        const short m_ptsBurstAdaptationMs
        ) const;
private:
    /// Type of pair containing instantiator and associated token.
    typedef porting::pair<Instantiator, TokenType> InstantiatorTokenPair;
    /// Map of extensions to instantiators.
    typedef porting::map<porting::string, InstantiatorTokenPair> ExtensionMap;
    /// Map of content-types to instantiators.
    typedef porting::map<porting::string, InstantiatorTokenPair> ContentTypeMap;

    /**
     * Private construction for singleton only.
     */
    ParserRegister();

    /**
     * Return instantiation details from a map.
     * @param map The map to return the instantiation pair from.
     * @param key The map key to use for instantiator retrieval.
     * @return Pointer to instantiator details from a map.
     */
    template<typename T>
    static const InstantiatorTokenPair *getInstantatorTokenPairFromMap(const T &map, const typename T::key_type &key);

    /// The default instantiator to use.
    InstantiatorTokenPair m_defaultInstantiator;
    /// The map of extensions and their associated instantiation details.
    ExtensionMap m_extensionMap;
    /// The map of content types and their associated instantiation details.
    ContentTypeMap m_contentTypeMap;
};

} // namespace abr

#endif

