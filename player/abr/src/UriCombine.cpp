// Copyright (c) 2019 Synamedia. All rights reserved.
#include "UriCombine.h"
#include <sstream>
#include "StringOverlay.h"
#include "IsSame.h"

#include <cctype>

namespace abr {

porting::string UriCombine::concatenateURIs(const porting::string &first, const porting::string &second) {
    // Initialise the return string
    porting::string concatenatedURI;
    if (first.empty()) {
        //When the first uri is empty just use the second
        concatenatedURI = second;
    } else if (second.empty()) {
       //When the second uri is empty just use the first
       concatenatedURI = first;
    } else {
        concatenatedURI = UriCombine::combine( first, second);
    }
    return concatenatedURI;
}

// ABNF defintion for 'scheme' : ALPHA * (ALPHA / DIGIT / "+" / "-" / ".")
bool UriCombine::schemeIsValid(const StringOverlay &possibleScheme)
{
    // start with alpha.
    if (possibleScheme.empty() || !isalpha(possibleScheme[0])) {
        return false;
    }

    for (StringOverlay::const_iterator it = possibleScheme.begin();
         it != possibleScheme.end(); it ++) {
        if (!(isalpha(*it) || isdigit(*it) || (*it == '+') || (*it == '-') || (*it == '.'))) {
            return false;
        }
    }

    return true;
}

void UriCombine::parser(UriCombine::parts& urlParts, const porting::string& p) {
    urlParts.clear();
    StringOverlay url(p.c_str(), p.length());
    const char *fragmentStart = url.find('#');
    if (fragmentStart != url.end()) {
        StringOverlay fragmentRef = url.substr(fragmentStart, 0);
        url.remove_suffix(fragmentRef.size());
        fragmentRef.remove_prefix(1);
        urlParts.fragment.assign(fragmentRef.begin(), fragmentRef.size());
    }

    //get scheme
    const char *schemeEnd = url.find(':');
    if (schemeEnd != url.end()) {
        StringOverlay schemeRef = url.substr(0, schemeEnd);
        if (schemeIsValid(schemeRef)) {
            urlParts.scheme.assign(schemeRef.begin(), schemeRef.size());
            url.remove_prefix(schemeRef.size() + 1);
        }
    }

    if (!url.empty()) {
        if (url[0] == '/') {
            urlParts.abs_path = true;
            if (url.size() > 1 && url[1] == '/') {
                // net_path (authority)
                url.remove_prefix(2);
                if (!url.empty()) {
                    const char *nextSlash = url.find('/');
                    if (nextSlash == url.end()) {
                        urlParts.net_loc.assign(url.begin(), url.size());
                        url.clear();
                    } else {
                        StringOverlay net_locRef = url.substr(0, nextSlash);
                        url.remove_prefix((nextSlash - url.begin()) + 1);
                        urlParts.net_loc.assign(net_locRef.begin(), net_locRef.size());
                    }
                }
            } else {
                url.remove_prefix(1);
            }
        }
        // rel_path
        if (!url.empty()) {
            const char *queryStart = url.find('?');
            if (queryStart != url.end()) {
                StringOverlay queryRef = url.substr(queryStart, 0);
                url.remove_suffix(queryRef.size());
                queryRef.remove_prefix(1);
                urlParts.query.assign(queryRef.begin(), queryRef.end());
            }
            const char *paramStart = url.find(';');
            if (paramStart != url.end()) {
                StringOverlay paramsRef = url.substr(paramStart, 0);
                url.remove_suffix(paramsRef.size());
                paramsRef.remove_prefix(1);
                urlParts.params.assign(paramsRef.begin(), paramsRef.end());
            }
            while (!url.empty()) {
                const char *endOfSegment = url.find('/');
                if (endOfSegment != url.end()) {
                    StringOverlay segRef = url.substr(0, endOfSegment + 1);
                    url.remove_prefix(segRef.size());
                    urlParts.rel_path.push_back(porting::string(segRef.begin(), segRef.end()));
                    if (url.empty()) {
                        urlParts.rel_path.push_back(porting::string());
                    }
                } else {
                    urlParts.rel_path.push_back(porting::string(url.begin(), url.end()));
                    url.clear();
                }
            }
        }
    }
}

//This function implements section 5.2.2 of rfc3986
porting::string UriCombine::combine(const porting::string &first, const porting::string &second) {
    parts baseParts,newParts;
    parser(baseParts, first);
    parser(newParts, second);

    if( newParts.empty() ) {
        return str(baseParts);
    }
    //While we reach here, both strings are not NULL
    if (!baseParts.empty()) { // step 1
        if (newParts.scheme.empty()) { // step 2c
            newParts.scheme = baseParts.scheme;
            if (newParts.net_loc.empty()) { // step 3
                newParts.net_loc = baseParts.net_loc;
                if (!newParts.abs_path) { // step 4
                    newParts.abs_path = baseParts.abs_path;
                    if (newParts.rel_path.empty()) { // step 5
                        newParts.rel_path = baseParts.rel_path;
                        if (newParts.params.empty()) { // step 5a
                            newParts.params = baseParts.params;
                            if (newParts.query.empty()) { // step 5b
                                newParts.query = baseParts.query;
                            }
                        }
                    } else {
                        // step 6
                        porting::list<porting::string> rel_path = baseParts.rel_path;
                        if (!rel_path.empty()) {
                            rel_path.pop_back();
                        }
                        rel_path.insert(rel_path.end(), newParts.rel_path.begin(), newParts.rel_path.end());
                        newParts.rel_path.clear();
                        porting::list<porting::string>::iterator seg = rel_path.begin();
                        while (seg != rel_path.end()) {
                            if (*seg == "./") {
                                seg = rel_path.erase(seg);
                            } else if (seg->empty()) {
                                seg = rel_path.erase(seg);
                                if (seg == rel_path.end()) {
                                    rel_path.push_back(porting::string());
                                    seg = rel_path.end();
                                }
                            } else {
                                ++seg;
                            }
                        }
                        if (!rel_path.empty() && rel_path.back() == ".") {
                            rel_path.pop_back();
                            rel_path.push_back(porting::string());
                        }
                        seg = rel_path.begin();
                        if (seg != rel_path.end()) {
                            porting::list<porting::string>::iterator prevSeg = seg;
                            ++seg;
                            while (seg != rel_path.end()) {
                                if (*seg == "../" && *prevSeg != "../") {
                                    rel_path.erase(prevSeg);
                                    rel_path.erase(seg);
                                    seg = rel_path.begin();
                                    if (seg != rel_path.end()) {
                                        prevSeg = seg;
                                        ++seg;
                                    } else {
                                        rel_path.push_back(porting::string());
                                    }
                                } else {
                                    prevSeg = seg;
                                    ++seg;
                                }
                            }
                        }
                        if (rel_path.size() >= 2 && rel_path.back() == "..") {
                            seg = rel_path.end();
                            --seg;
                            porting::list<porting::string>::iterator prevSeg = seg;
                            --prevSeg;
                            if (*prevSeg != "../" && *seg == "..") {
                                rel_path.pop_back();
                                rel_path.pop_back();
                                rel_path.push_back(porting::string());
                            }
                         }
                         newParts.rel_path = rel_path;
                    }
                }
            }
        }
    }
    return str(newParts);
}

UriCombine::parts::parts() { clear(); }

void UriCombine::parts::clear() {
    scheme.clear();
    net_loc.clear();
    abs_path = false;
    rel_path.clear();
    params.clear();
    query.clear();
    fragment.clear();
}


bool UriCombine::parts::empty() const {
    return scheme.empty() && net_loc.empty() && !abs_path && rel_path.empty() && params.empty() && query.empty() && fragment.empty();
}

porting::string UriCombine::str(parts& urlParts) {
    std::stringstream ss;
    if (!urlParts.scheme.empty()) {
        ss << urlParts.scheme << ":";
    }
    if (!urlParts.net_loc.empty()) {
        ss << "//" << urlParts.net_loc;
    }
    if (urlParts.abs_path && !urlParts.rel_path.empty()) {
        ss << "/";
    }
    for (porting::list<porting::string>::const_iterator seg = urlParts.rel_path.begin(); seg != urlParts.rel_path.end(); ++seg) {
        ss << *seg;
    }
    if (!urlParts.params.empty()) {
        ss << ";" << urlParts.params;
    }
    if (!urlParts.query.empty()) {
        ss << "?" << urlParts.query;
    }
    if (!urlParts.fragment.empty()) {
        ss << "#" << urlParts.fragment;
    }
    // allow implementations where porting::string is not a std::string
    if (abr::is_same<std::string, porting::string>::value) {
        // if the types are the same, use string directly
        return ss.str();
    } else {
        // different types, so convert to C-string and copy to new string type
        return porting::string(ss.str().c_str());
    }
}

}
