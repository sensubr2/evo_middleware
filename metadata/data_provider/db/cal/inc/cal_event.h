#ifndef __CAL_EVENT__
#define __CAL_EVENT__


typedef struct push_info
{
    ULONG push_id;
    ULONG push_exp_date;
}PUSH_INFO;

typedef struct cal_event_info
{
    USHORT event_start_day;
    ULONG event_start_time;
    ULONG event_duration;
    USHORT event_id;
    UBYTE event_genre;
    UBYTE event_content;
    UBYTE event_rating;
    UBYTE event_name[MAX_TITLE_LEN];
    MEMORY_OBJECT synopsis_mem_block;
    MEMORY_OBJECT long_synopsis_mem_block;
    ULONG event_title_length;
    ULONG synopsis_length;
    ULONG long_synopsis_length;
    UBYTE user_nibble;
    CRID_INFO crid_info;
    PUSH_INFO push_info;
    ULONG group_type;
    UBYTE free_ca_mode;
    UBYTE record_replay_access_info;
    UBYTE * media_obj;
    USHORT media_obj_length;
    UBYTE  content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    UBYTE  instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
}CAL_EVENT_INFO;

STATUS CalDisableServiceInCDB(SERVICE_REF* serv_ref);
STATUS CalNotifyEventsToCDB(SERVICE_REF* serv_ref, BOOLEAN version_flag, USHORT start_date);
STATUS CalStoreEventInCDB(SERVICE_REF serv_ref, CAL_EVENT_INFO *p_service_events_info);
STATUS Cal_GetOOBEventInfo(CAL_EVENT_INFO *event_info, SERVICE_REF *service_reference, USHORT event_id);

#endif /* __CAL_EVENT__ */

