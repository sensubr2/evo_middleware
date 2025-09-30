#ifndef __CAL_EVENT__
#define __CAL_EVENT__

#define MAX_TITLE_LENGTH    35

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
    UBYTE event_name[MAX_TITLE_LENGTH]; /*Max 35 but should add one for null terminator */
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
}CAL_EVENT_INFO;

STATUS CalEnableServiceInCDB(SERVICE_REF* serv_ref);
STATUS CalDisableServiceInCDB(SERVICE_REF* serv_ref);
STATUS CalNotifyEventsToCDB(SERVICE_REF* serv_ref, BOOLEAN version_flag, USHORT start_date);
STATUS CalStoreEventInCDB(SERVICE_REF serv_ref, CAL_EVENT_INFO *p_service_events_info, USHORT subtable_start_date);

#endif /* __CAL_EVENT__ */

