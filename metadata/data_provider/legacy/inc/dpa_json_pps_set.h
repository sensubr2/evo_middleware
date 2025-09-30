#ifndef DPA_JSON_PPS_SET_H_
#define DPA_JSON_PPS_SET_H_

#ifdef __cplusplus
extern  "C"
{
#endif



#define DPA_JSON_PPS_PATH_BOOKING               "/bookings"
#define DPA_JSON_PPS_PATH_REMINDER              "/reminders"
#define DPA_JSON_PPS_PATH_RECURRENCE            "/recurrence"
#define DPA_JSON_PPS_PATH_RECURRENCE_EPISODES   "/recurrence/episodes"
#define DPA_JSON_PPS_PATH_RECURRENCE_RECORDINGS "/recurrence/recordings"
#define DPA_JSON_PPS_PATH_RECURRENCE_BOOKINGS   "/recurrence/bookings"

#define DPA_JSON_PPS_PATH_KEEP                  "/keep"
#define DPA_JSON_PPS_PATH_LOCK                  "/lock"
#define DPA_JSON_PPS_PATH_CATALOGUE         "/catalog"
#define DPA_JSON_PPS_TBR_DEFAULT_SEPARATOR      "_"

#define DPA_JSON_PPS_PATH_CATALOGUE_LEN  8
#define DPA_HOUSEHOLD_ID_LENGTH  32
#define DPA_PPS_RECURRANCE_STR_LEN  16
#define DPA_PPS_SHEDULEINSTANCE_LEN  60
#define DPA_JSON_PPS_TIME_STR_LEN   40
#define DPA_JSON_ERROR_STR_LEN  100
#define DPA_JSON_TBR_TITLE_LEN  (EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN)  /*LPS module has this size*/




typedef struct _DPA_PPS_BOOKINGS_PARAM_
{
  ULONG  eventStartTime;
  UBYTE  recurrence[DPA_PPS_RECURRANCE_STR_LEN];
  ULONG  TBRstartTime;
  ULONG  TBRendTime;
  ULONG  catalog_id;
  USHORT recordingsToKeep;
  USHORT event_id;
  USHORT service_id;
  USHORT transport_stream_id;
  USHORT original_network_id;
  UBYTE  title[DPA_JSON_TBR_TITLE_LEN];
  BOOLEAN keep;
  BOOLEAN lock;
 }DPA_PPS_BOOKINGS_PARAM;


SYSTEM_STATUS DPA_JSON_PPSProcessPostRequest(DPA_JSON_REQUEST_PARAMS *request_params,UBYTE *msg);
SYSTEM_STATUS DPA_JSON_PPSBookSheduleEvent(LOCATOR *evt_locator,ULONG *xtv_prog_id,XTV_BOOKING_TYPE booking_type);
#ifdef FEATURE_MANUAL_RECORDING
SYSTEM_STATUS DPA_JSON_PPSManualRecordBooking(XTV_EVENT_BOOKING_OPTION *xtv_booking_option,LOCATOR *evt_locator,ULONG *xtv_id);
#endif
SYSTEM_STATUS   DPA_JSON_PPSBookSeries(DPA_PPS_BOOKINGS_PARAM *booking_param,XSIGNUP_ID* bookingID, XTV_BOOKING_TYPE booking_type);
SYSTEM_STATUS DPA_JSON_PPSProcessDeleteRequest(DPA_JSON_REQUEST_PARAMS *request_params,UBYTE *msg);


#ifdef __cplusplus
}
#endif

#endif
