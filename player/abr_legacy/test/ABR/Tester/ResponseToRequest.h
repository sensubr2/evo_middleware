#ifndef RESPONSETOREQUEST_H
#define RESPONSETOREQUEST_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include <boost/shared_ptr.hpp>

/**
 * A common base class for HTTP responses.
 */
class ResponseToRequest {
public:
    virtual ~ResponseToRequest() {}
};

/// A typedef for shared pointer of ResponseToRequest.
typedef boost::shared_ptr<ResponseToRequest> ResponseToRequestPtr;

#endif // TESTER_ENABLE_WEB_INTERFACE

#endif
