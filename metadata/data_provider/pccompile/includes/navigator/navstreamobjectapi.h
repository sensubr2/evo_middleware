

#ifndef _INCLUDE_API_NAVIGATOR_STREAMOBJECT_H_DEFINED
#define _INCLUDE_API_NAVIGATOR_STREAMOBJECT_H_DEFINED

#define NAV_STROBJ_INVALID_HANDLE       0xFFFFFFFF

#define NAV_STROBJ_MAX_SIMULTANEOUS_REQUESTS         10

typedef enum nav_browse_param
{
    NAV_BROWSE_PARAM_NONE ,
    NAV_BROWSE_PARAM_OBJECT_ID,
    NAV_BROWSE_PARAM_BROWSE_FLAG,
    NAV_BROWSE_PARAM_SEARCH_CRITERIA ,
    NAV_BROWSE_PARAM_FILTER,
    NAV_BROWSE_PARAM_STARTING_ID,
    NAV_BROWSE_PARAM_REQESTED_COUNT,
    NAV_BROWSE_PARAM_SORT_CRITERIA,
    NAV_BROWSE_PARAM_PROPERTY_FILTERS,
    NAV_BROWSE_PARAM_PLAYLIST_FILTERS,
    NAV_BROWSE_PARAM_ACCEPT_LANGUAGE,
    NAV_BROWSE_PARAM_MAX
}NAV_BROWSE_PARAM;

typedef union nav_param_val
{
    NAV_UBYTE          *param_str_value;
    NAV_ULONG           param_ulong_value;
    void*               param_generic;
}NAV_PARAM_VALUE;

/* Browse Action parameters */
typedef struct nav_browse_param_info
{
    NAV_BROWSE_PARAM   param_name;
    NAV_PARAM_VALUE    param_value;

}NAV_BROWSE_PARAM_INFO;


typedef enum _nav_strobj_notify_type
{
    NAV_STROBJ_NOTIFY_TYPE_OK,
    NAV_STROBJ_NOTIFY_TYPE_NOT_OK,
    NAV_STROBJ_NOTIFY_TYPE_EMPTY
}NAV_STROBJ_NOTIFY_TYPE;


typedef enum _nav_strobj_response_type
{
    NAV_STR_OBJ_MEDIASHARE_RESPONSE,
    NAV_STR_OBJ_MRDVR_RESPONSE
}NAV_STROBJ_RESPONSE_TYPE;


typedef enum _nav_strobj_browse_notify_type
{
    NAV_STROBJ_BROWSE_OK,
    NAV_STROBJ_BROWSE_NOT_OK,
    NAV_STROBJ_BROWSE_EMPTY
}NAV_STROBJ_BROWSE_NOTIFY_TYPE;

typedef struct _nav_strobj_browse_response
{
    NAV_STROBJ_RESPONSE_TYPE      type;              /* Type of response(mediashare/mrdvr) */
    void* p_dlna_object;      /* Array of Objects Returned */
    NAV_ULONG             mrdvr_resp_handle;  /* Response handle for MRDVR */
    NAV_ULONG             number_returned;    /* Number of Objects Returned */
    NAV_ULONG             total_count;        /* Total Number of Objects in browse response */
    NAV_USHORT            containers_returned;/* Number of Containers in current response */
    NAV_USHORT            items_returned;      /* Number of Items in current response */
    NAV_ULONG             update_id;           /* changes when earlier given search response changes */
}NAV_STROBJ_BROWSE_RESPONSE;

  typedef enum _nav_strobj_api_type
  {
      NAV_STROBJ_API_TYPE_DISCOVERY,
      NAV_STROBJ_API_TYPE_BROWSE,
      NAV_STROBJ_API_TYPE_SEARCH,
      NAV_STROBJ_API_TYPE_GENERIC
  } NAV_STROBJ_API_TYPE;

typedef NAV_ULONG NAV_STROBJ_USER_COOKIE;


typedef NAV_API_STATUS  (*NAV_StreamObj_BrowseCallBackFn)
                                         (NAV_ULONG   browse_session_handle,
                                          void *browse_response,
                                          NAV_STROBJ_BROWSE_NOTIFY_TYPE ntfy_type,
                                          NAV_STROBJ_API_TYPE api_type,
                                          NAV_INT32 upnp_error_code,
                                          NAV_STROBJ_USER_COOKIE user_ctx);

NAV_API_STATUS  NAV_API_CreateStreamObjectForBrowse(
                            NAV_IN      NAV_StreamObj_BrowseCallBackFn  client_cb_fp,
                            NAV_OUT     NAV_ULONG*             hStreamObject);


NAV_API_STATUS NAV_API_SetBrowseParamsInStreamObject(
                                NAV_IN NAV_ULONG                hStreamObject,
                                NAV_IN NAV_ULONG                num_of_browse_params,
                                NAV_IN NAV_BROWSE_PARAM_INFO    *pbrowseParams);


NAV_API_STATUS NAV_API_InvokeStreamObjectBrowseAction(
                            NAV_IN NAV_ULONG        hStreamObject,
                            NAV_IN NAV_ULONG 		device_id,
                            NAV_IN NAV_UBYTE*       device_udn,
                            NAV_IN NAV_ULONG 		user_cookie);

void NAV_API_FreeStreamObject(NAV_IN NAV_ULONG handle);

NAV_API_STATUS NAV_API_ChangeBrowseParamsInStreamObject(
                                NAV_IN ULONG              hStreamObject,
                                NAV_IN ULONG              num_of_browse_params,
                                NAV_IN NAV_BROWSE_PARAM_INFO *	  pbrowseParams);


#endif
