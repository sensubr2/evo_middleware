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
#ifndef URI_H
#define URI_H

#include "AbrCommon.h"
#include "StringOverlay.h"

namespace abr {

/**
 * A class to represent and manipulate URI's.
 */
class Uri {
public:
friend bool operator== (const Uri &l, const Uri &r);
friend bool operator!= (const Uri &l, const Uri &r);
friend bool operator< (const Uri &l, const Uri &r);

    enum URI_TYPE {
        /// The type of the URI is absolute.
        URI_TYPE_ABSOLUTE,
        /// The type of a URI is relative.
        URI_TYPE_RELATIVE,
        /// The type of the URI represents only a filename fragment.
        URI_TYPE_FRAGMENT
    };
    
    Uri() {}

    /**
     * Create a new URI.
     * @param uri The relative, fragment or absolute path to store in the URI.
     */
    explicit Uri(const porting::string &uri);

    /**
     * Create an absolute URI using a base URI as a reference.
     * If the target is already an absolute URI, then it is used unaltered.
     * @param baseUri The base URI to use to create the full URI if required.
     * @param fullRelativeOrFragmentUri The URI to turn into an absolute URI.
     */
    Uri(const StringOverlay &fullRelativeOrFragmentUri, const Uri &baseUri);

    /**
     * Determine the folder separator to use (/ or \) given a path
     * @param path The path to examine
     * @return the separator to use
     */
    static char getPathSeparator(const porting::string &path);
    
    /**
     * Gets the position of the folder separator to use (/ or \) in the Uri string
     * @return the position of the separator in the Uri string
     */
    size_t getPathSeparatorPos() const;

    /**
     * Static helper method to concatenate two URIs
     * Implements logic from http://tools.ietf.org/html/rfc3986
     * URIs starting with a path separator are special-cased to replace existing path entries
     *
     * Examples:
     *  "http://server1/path1" + "path2/file" = "http://server1/path1/path2/file"
     *  "http://server1/path1" + "/path2/file" = "http://server1/path2/file"
     *  "http://server1/path1" + "http://server2/path3/file" = "http://server2/path3/file"
     *  "/path1" + "path2/file" = "/path1/path2/file"
     *  "/path1" + "/path2/file" = "/path2/file"
     *  "path1" + "path2/file" = "path1/path2/file"
     *  "path1" + "/path2/file" = "/path2/file"
     *
     * @param first The first part of the URL
     * @param second The second part of the URL
     * @return The concatenated URI string
     */
    static porting::string concatenateURIs(const porting::string &first, const porting::string &second);

    /**
     * Static helper method to join two paths, adding a separator character if not already present
     * @param first The first path
     * @param second The second path
     * @return The joined path
     */
    static porting::string joinPaths(const porting::string &first, const porting::string &second);

    /**
     * Analyse and return the type of this URI.
     * @return The URI type.
     */
    URI_TYPE getType() const;

    /**
     * Return this URI as a string.
     * @return This URI as a string.
     */
    operator const porting::string &() const;
    /**
     * Return this URI as a string.
     * @return This URI as a string.
     */
    const porting::string& toString() const;

    /** 
     * Gets the file extension separator of the current uri.
     * If no extension is present, false is returned.
     * @param[out] ext is the extension separator.
     * @return true for success. Otherwise false.
     */
    char getExtensionSeparator(char& ext) const;

    /** 
     * Return the file extension of the current uri.
     * If no extension is present, an empty string is returned.
     * @return The uri's extension.
     */
    porting::string getExtension() const;

    /** 
     * Removes the file extension of the current uri.
     * @return The uri without the extension.
     */
    Uri removeExtension() const;

    /**
     * Removes end of current uri up to last path separator.
     * @return New URI
     */
    Uri removeFilename() const;

    /**
     * @brief getFileName
     * @return return the file name of the absolute uri
     */
    porting::string getFileName() const;

    /**
     * Attaches path to end of this Uri, adding path separator if necessary.
     * @return New URI
     */
    Uri operator / (const porting::string &path) const;
    /**
     * Attaches relative uri to end of this Uri, adding path separator if necessary.
     * @return New URI
     */
    Uri operator / (const Uri &uri) const;

    /**
     * Ensure Uri ends with a path separator.
     */
    void ensureTrailingSlash();

    /**
     * Apply algorithm from http://tools.ietf.org/html/rfc3986#section-5.2.4 to remove dots from path
     */
    void removeDotSegments();

    /**
     * Returns true if the URI is empty.
     * @return True if the URI is empty.
     */
    bool empty() const;
private:
    /// The URI this object represents.
    porting::string m_uri;
};

/// Helper for passing a pair of Uri's to the same location
/// One absolute and one relative to the owning object
struct UriPair {
    Uri absoluteUri;
    Uri relativeUri;
};

/// Helper to construct a UriPair
UriPair make_pair(const Uri& absolute, const Uri& relative);

} // namespace abr

#endif

