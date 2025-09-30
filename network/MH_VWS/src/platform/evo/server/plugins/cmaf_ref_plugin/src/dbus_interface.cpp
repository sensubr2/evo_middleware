
#include <string.h>
#include "dbus_interface.h"
#include <sstream>

#ifdef __cplusplus
extern "C"
{
#endif
#include <unistd.h>
#include "vws_mem.h"
#include "vwss_diag.h"
#ifdef __cplusplus
}
#endif

using namespace std;

static int counter = 0;


DbusInterface::~DbusInterface()
{
   while(!req_map.empty())
   {
       map<int,VWSS_SP_REQUEST_PARAMS*>::iterator it = req_map.begin();
       VWSS_SP_REQUEST_PARAMS* val = it->second;
       req_map.erase(it);
       delete(val);
   }
}


void DbusInterface::ref_api_call(VWSS_SP_REQUEST_PARAMS* request)
{
    VWSS_LOG_FN_ENTRY();
    
    req_map[counter] = request;
    
    ostringstream s;
    s << counter;
    const string context(s.str());
    counter++;

    const string method = (request->method != NULL) ? (const char*)request->method : string();
    const string path = (request->path != NULL) ?  (const char*)request->path : string();
    const string payload = (request->payload != NULL) ?  (const char*)request->payload : string();

    receive(method, path, payload , context);
    return;
}

void DbusInterface::answer(const string& context, const int32_t& httpReturnCode, const string& payload)
{
    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("DbusInterface::answer with ctx: %s and httpcode: %d\n", context.c_str(), httpReturnCode ));
    VWSS_LOG_INFO(("DbusInterface::answer with payload: %s\n", payload.c_str()));
     
    int index;

    istringstream s(context);
    s >> index;

    map<int,VWSS_SP_REQUEST_PARAMS*>::iterator it = req_map.find(index);

    if(it == req_map.end())
    {
        //just output an error as we can't reply to ref api call
        VWSS_LOG_INFO(("DbusInterface::answer. context doesn't match any entry. Can't reply to ref api client for that call!\n"));
        return;
    }

    VWSS_SP_REQUEST_PARAMS * request = req_map[index];

    //request will be freed in ProcessSPRequest 
    request->response_callback((void*)request->user_data,
                  VWS_HTTP_Status_Code_e(httpReturnCode),
                  payload.length(),
                  VWSS_SP_CONTENT_TYPE_APPLICATION_JSON,
                  true,
                  NULL,
                  payload.data(),
                  payload.length(),
                  false);

   // free the structure
   req_map.erase(index);
   VWS_free(request);
   return;
}


