#include "CppUTestExt/MockSupport.h"

#include "abr_wrapper_http_request_scheduler.hpp"

using namespace AbrWrapper;

HttpRequestScheduler::HttpRequestScheduler()
{
    mock("hrs").actualCall("HttpRequestScheduler");
}

HttpRequestScheduler::~HttpRequestScheduler()
{
    mock("hrs").actualCall("~HttpRequestScheduler");
}

HttpHeaderList::HttpHeaderList()
{
    mock("hrs").actualCall("HttpHeaderList");
}

HttpHeaderList::~HttpHeaderList()
{
    mock("hrs").actualCall("~HttpHeaderList");
}
