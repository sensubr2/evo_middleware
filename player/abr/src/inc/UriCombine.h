// Copyright (c) 2019 Synamedia. All rights reserved.
#ifndef URI_COMBINE_H
#define URI_COMBINE_H

#include "AbrCommon.h"
#include "StringOverlay.h"

namespace abr {

//This class implements the alogorithm mentioned
//in RFC3986 section 5.2.2
class UriCombine {

public:
    UriCombine() {} ;
    static porting::string concatenateURIs(const porting::string &first, const porting::string &second);
private:
    struct parts {
        //RFC 3986 section 3 suggests an URI consists of 5 parts, they
        //are scheme, authority, path, query and fragment.
        porting::string scheme;
        porting::string net_loc;
        bool abs_path;
        porting::list<porting::string> rel_path;
        porting::string params;
        porting::string query;
        porting::string fragment;

        parts();
        void clear();

        bool empty() const;
    };
    static porting::string str(parts& urlParts);
    static bool schemeIsValid(const StringOverlay& possibleScheme);
    static void parser(parts& urlParts, const porting::string& p);
    static porting::string combine(const porting::string &first, const porting::string &second);
};

} // namespace abr
#endif
