#include "xtvser_common.h"
#include "PSCSer_common.h"
#include "xgeneral.h"
#include "xtv1_037.h"
#include "dump_rec.h"

static void DLM_DebugRecord(E_XCATALOG_DUMP *dump);

static XSTATUS XCATALOG_GetPropNumber_WD(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal);
static XSTATUS XCATALOG_GetPropBool_WD(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XBOOL         *pVal);
static XSTATUS XCATALOG_GetPropString_WD(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XUCHAR         *pVal);
static XSTATUS XCATALOG_GetPropData_WD(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XCDATA         *pVal);


/*Dumping a record from the DB to a structure */
void DLM_DumpRecord( XCATHANDLE cat_handle,XPROGHANDLE prog_handle, E_XCATALOG_DUMP *dump)
{
    printf("starting getting params on address %d\n", sizeof(E_XCATALOG_DUMP));
    DLM_DebugRecord(dump);

    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)&(dump->PROGRAM_ID));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_START_TIME, (XULONG *)&(dump->START_TIME));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_DURATION, (XULONG *)&(dump->DURATION));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_RECORD_TIME, (XULONG *)&(dump->RECORD_TIME));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_DURATION_REAL, (XULONG *)&(dump->DURATION_REAL));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_EIT_START_OFFSET, (XULONG *)&(dump->EIT_START_OFFSET));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG *)&(dump->EIT_END_OFFSET));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_LOCAL_START_TIME, (XULONG *)&(dump->LOCAL_START_TIME));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_LOCAL_RECORD_TIME, (XULONG *)&(dump->LOCAL_RECORD_TIME));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&(dump->EVENT_STATUS));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&(dump->RECORD_REASON));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_PRIORITY, (XULONG *)&(dump->PRIORITY));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_BOOKING_CLIENT_ID, (XULONG *)&(dump->BOOKING_CLIENT_ID));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_CLIENT_BITS, (XULONG *)&(dump->CLIENT_BITS));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_PROGRAM_SIZE_KB, (XULONG *)&(dump->PROGRAM_SIZE_KB));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_DISK_QUOTA_ID, (XULONG *)&(dump->DISK_QUOTA_ID));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_COPY_INDEX, (XULONG *)&(dump->COPY_INDEX));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)&(dump->LOGICAL_CHANNEL));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_SHOW_ITEM, (XULONG *)&(dump->SHOW_ITEM));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_LAST_POSITION, (XULONG *)&(dump->LAST_POSITION));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY, (XULONG *)&(dump->MANUAL_RECORD_FREQUENCY));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_ADDED_AS_LINKED, (XULONG *)&(dump->ADDED_AS_LINKED));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_LINK_ID, (XULONG *)&(dump->LINK_ID));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_STREAM_ENCODING_TYPE, (XULONG *)&(dump->STREAM_ENCODING_TYPE));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (XULONG *)&(dump->STREAM_DEFINITION_TYPE));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_EXPIRATION_TIME, (XULONG *)&(dump->EXPIRATION_TIME));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_RENTAL_PERIOD, (XULONG *)&(dump->RENTAL_PERIOD));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, (XULONG *)&(dump->CA_SERV_DATA_LENGTH));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_WIN_PRICE, (XULONG *)&(dump->WIN_PRICE));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_BUY_WIN_END, (XULONG *)&(dump->BUY_WIN_END));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_BUY_WIN_START, (XULONG *)&(dump->BUY_WIN_START));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_PARENT_CHANNEL_KEY, (XULONG *)&(dump->PARENT_CHANNEL_KEY));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_SERIES_ID, (XULONG *)&(dump->SERIES_ID));
    /*XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_OWNING_CMS, (XULONG *)&(dump->OWNING_CMS));*/
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_SUBGENRE, (XULONG *)&(dump->SUBGENRE));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_GENRE, (XULONG *)&(dump->GENRE));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_RATING, (XULONG *)&(dump->RATING));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_FECM_ID, (XULONG *)&(dump->FECM_ID));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_FLAGS, (XULONG *)&(dump->FLAGS));
    XCATALOG_GetPropNumber_WD(cat_handle, prog_handle , E_XCATALOG_PROP_CA_FLAGS, (XULONG *)&(dump->CA_FLAGS));

    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_COPY, &(dump->COPY));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_COPIED, &(dump->COPIED));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_VIEWED, &(dump->VIEWED));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_KEEP, &(dump->KEEP));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_TAPING_ALLOWED, &(dump->TAPING_ALLOWED));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_CA_VIEWED, &(dump->CA_VIEWED));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_SCHEDULE_CHANGED, &(dump->SCHEDULE_CHANGED));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_CANCELLED, &(dump->CANCELLED));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_PLAYING, &(dump->PLAYING));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_DISAPPEARED, &(dump->DISAPPEARED));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_STRATEGY_RECORD, &(dump->STRATEGY_RECORD));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_STRATEGY_REMIND, &(dump->STRATEGY_REMIND));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_STRATEGY_LINK, &(dump->STRATEGY_LINK));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_STRATEGY_RESUME, &(dump->STRATEGY_RESUME));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_IS_EVENT_TRACKED, &(dump->IS_EVENT_TRACKED));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_IS_EVENT_TRACKED, &(dump->IS_EVENT_TRACKED));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE, &(dump->CONFLICT_INFO_AVAILABLE));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_IPPV, &(dump->PROP_IPPV));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_OPPV, &(dump->PROP_OPPV));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &(dump->PURCHASE_PACKET_VALID));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_MULTI_PART, &(dump->MULTI_PART));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_TEMP, &(dump->TEMP));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_MANUAL_RECORD, &(dump->MANUAL_RECORD));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_REVIEW_BUFFER, &(dump->REVIEW_BUFFER));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_SAVE_FROM_RB, &(dump->SAVE_FROM_RB));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_CONFLICT_MARKED_DELETE, &(dump->CONFLICT_MARKED_DELETE));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_CONFLICT_MARKED_HIDDEN, &(dump->CONFLICT_MARKED_HIDDEN));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, &(dump->SCHEDULE_INFO_AVAILABLE));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE, &(dump->SERVICE_INFO_AVAILABLE));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_STRATEGY_SERIES, &(dump->STRATEGY_SERIES));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_STRATEGY_SERIES, &(dump->STRATEGY_SERIES));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_PARENTAL_LOCK, &(dump->PARENTAL_LOCK));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_RADIO_SERVICE, &(dump->RADIO_SERVICE));
    XCATALOG_GetPropBool_WD(cat_handle, prog_handle , E_XCATALOG_PROP_PARENT_EVENT_VALID, &(dump->PARENT_EVENT_VALID));

    XCATALOG_GetPropString_WD(cat_handle, prog_handle , E_XCATALOG_PROP_EVENT_NAME, (XUCHAR *)&(dump->EVENT_NAME));
    XCATALOG_GetPropString_WD(cat_handle, prog_handle , E_XCATALOG_PROP_CHANNEL_NAME, (XUCHAR *)&(dump->CHANNEL_NAME));
    XCATALOG_GetPropString_WD(cat_handle, prog_handle , E_XCATALOG_PROP_INFO_NAME, (XUCHAR *)&(dump->INFO_NAME));
    dump->LOCATOR_EVENT.data = dump->LOCATOR_EVENT_DATA;
    XCATALOG_GetPropData_WD(cat_handle, prog_handle , E_XCATALOG_PROP_LOCATOR_EVENT, &(dump->LOCATOR_EVENT));
    dump->EVENT_DESCR.data = dump->EVENT_DESCR_DATA;
    XCATALOG_GetPropData_WD(cat_handle, prog_handle , E_XCATALOG_PROP_EXT_EVENT_DESCR, &(dump->EVENT_DESCR));
    dump->CA_SERV_DATA.data = dump->CA_SERV_DATA_DATA;
    XCATALOG_GetPropData_WD(cat_handle, prog_handle , E_XCATALOG_PROP_CA_SERV_DATA, &(dump->CA_SERV_DATA));
    dump->PURCHASE_PACKETS.data = dump->PURCHASE_PACKETS_DATA;
    XCATALOG_GetPropData_WD(cat_handle, prog_handle , E_XCATALOG_PROP_PURCHASE_PACKETS, &(dump->PURCHASE_PACKETS));
    DLM_DebugRecord(dump);
}

/*Building a DB record  from a strucutre of event information */
void DLM_BuildRecord( XCATHANDLE   cat_handle,XPROGHANDLE *prog_handle, E_XCATALOG_DUMP *dump, char *contentname)
{
    MW_EVENT_REF                mw_event_ref;
    XLOCATOR                    event_locator;
    XTIME                       event_time    = XTIME_ZERO;
    XDURATION                   event_duration = 200*MILI_PER_MIN;
    int stat ;

    mw_event_ref.service_ref.channel_key = 2;
    mw_event_ref.service_ref.svl_id = 2; /* This is the unique BSkyB's system SVL TODO - define it in a general location */
    mw_event_ref.event_id = 10;

    stat = XMW_LOCATOR_MakeEvent(XTRUE, mw_event_ref, &event_locator);
    printf("the stat make = %d\n", stat);

    stat = XCATALOG_AddItem(cat_handle,
                                    prog_handle,
                                    &event_locator.type.event,
                                    &event_time,
                                    event_duration,
                                   	F_XBOOKING_STRATEGY_RECORD);
    printf("the stat add = %d\n", stat);
    XCATALOG_SetPropString(cat_handle, *prog_handle, E_XCATALOG_PROP_FILE_NAME, contentname);


    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_PROGRAM_ID, (XULONG)(dump->PROGRAM_ID));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_START_TIME, (XULONG)(dump->START_TIME));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_DURATION, (XULONG)(dump->DURATION));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_RECORD_TIME, (XULONG)(dump->RECORD_TIME));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_DURATION_REAL, (XULONG)(dump->DURATION_REAL));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_EIT_START_OFFSET, (XULONG)(dump->EIT_START_OFFSET));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG)(dump->EIT_END_OFFSET));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_LOCAL_START_TIME, (XULONG)(dump->LOCAL_START_TIME));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_LOCAL_RECORD_TIME, (XULONG)(dump->LOCAL_RECORD_TIME));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_EVENT_STATUS, (XULONG)(dump->EVENT_STATUS));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_RECORD_REASON, (XULONG)(dump->RECORD_REASON));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_PRIORITY, (XULONG)(dump->PRIORITY));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_BOOKING_CLIENT_ID, (XULONG)(dump->BOOKING_CLIENT_ID));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_CLIENT_BITS, (XULONG)(dump->CLIENT_BITS));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_PROGRAM_SIZE_KB, (XULONG)(dump->PROGRAM_SIZE_KB));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_DISK_QUOTA_ID, (XULONG)(dump->DISK_QUOTA_ID));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_COPY_INDEX, (XULONG)(dump->COPY_INDEX));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG)(dump->LOGICAL_CHANNEL));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_SHOW_ITEM, (XULONG)(dump->SHOW_ITEM));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_LAST_POSITION, (XULONG)(dump->LAST_POSITION));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY, (XULONG)(dump->MANUAL_RECORD_FREQUENCY));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_ADDED_AS_LINKED, (XULONG)(dump->ADDED_AS_LINKED));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_LINK_ID, (XULONG)(dump->LINK_ID));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_STREAM_ENCODING_TYPE, (XULONG)(dump->STREAM_ENCODING_TYPE));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (XULONG)(dump->STREAM_DEFINITION_TYPE));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_EXPIRATION_TIME, (XULONG)(dump->EXPIRATION_TIME));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_RENTAL_PERIOD, (XULONG)(dump->RENTAL_PERIOD));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, (XULONG)(dump->CA_SERV_DATA_LENGTH));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_WIN_PRICE, (XULONG)(dump->WIN_PRICE));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_BUY_WIN_END, (XULONG)(dump->BUY_WIN_END));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_BUY_WIN_START, (XULONG)(dump->BUY_WIN_START));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_PARENT_CHANNEL_KEY, (XULONG)(dump->PARENT_CHANNEL_KEY));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_SERIES_ID, (XULONG)(dump->SERIES_ID));
    /*XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_OWNING_CMS, (XULONG)(dump->OWNING_CMS));*/
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_SUBGENRE, (XULONG)(dump->SUBGENRE));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_GENRE, (XULONG)(dump->GENRE));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_RATING, (XULONG)(dump->RATING));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_FECM_ID, (XULONG)(dump->FECM_ID));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_FLAGS, (XULONG)(dump->FLAGS));
    XCATALOG_SetPropNumber(cat_handle, *prog_handle , E_XCATALOG_PROP_CA_FLAGS, (XULONG)(dump->CA_FLAGS));

    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_COPY, (dump->COPY));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_COPIED, (dump->COPIED));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_VIEWED, (dump->VIEWED));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_KEEP, (dump->KEEP));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_TAPING_ALLOWED, (dump->TAPING_ALLOWED));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_CA_VIEWED, (dump->CA_VIEWED));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_SCHEDULE_CHANGED, (dump->SCHEDULE_CHANGED));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_CANCELLED, (dump->CANCELLED));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_PLAYING, (dump->PLAYING));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_DISAPPEARED, (dump->DISAPPEARED));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_STRATEGY_RECORD, (dump->STRATEGY_RECORD));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_STRATEGY_REMIND, (dump->STRATEGY_REMIND));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_STRATEGY_LINK, (dump->STRATEGY_LINK));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_STRATEGY_RESUME, (dump->STRATEGY_RESUME));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_IS_EVENT_TRACKED, (dump->IS_EVENT_TRACKED));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_IS_EVENT_TRACKED, (dump->IS_EVENT_TRACKED));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE, (dump->CONFLICT_INFO_AVAILABLE));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_IPPV, (dump->PROP_IPPV));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_OPPV, (dump->PROP_OPPV));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_PURCHASE_PACKET_VALID, (dump->PURCHASE_PACKET_VALID));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_MULTI_PART, (dump->MULTI_PART));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_TEMP, (dump->TEMP));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_MANUAL_RECORD, (dump->MANUAL_RECORD));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_REVIEW_BUFFER, (dump->REVIEW_BUFFER));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_SAVE_FROM_RB, (dump->SAVE_FROM_RB));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_CONFLICT_MARKED_DELETE, (dump->CONFLICT_MARKED_DELETE));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_CONFLICT_MARKED_HIDDEN, (dump->CONFLICT_MARKED_HIDDEN));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, (dump->SCHEDULE_INFO_AVAILABLE));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE, (dump->SERVICE_INFO_AVAILABLE));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_STRATEGY_SERIES, (dump->STRATEGY_SERIES));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_STRATEGY_SERIES, (dump->STRATEGY_SERIES));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_PARENTAL_LOCK, (dump->PARENTAL_LOCK));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_RADIO_SERVICE, (dump->RADIO_SERVICE));
    XCATALOG_SetPropBool(cat_handle, *prog_handle , E_XCATALOG_PROP_PARENT_EVENT_VALID, (dump->PARENT_EVENT_VALID));

    XCATALOG_SetPropString(cat_handle, *prog_handle , E_XCATALOG_PROP_EVENT_NAME, (XUCHAR *)&(dump->EVENT_NAME));
    XCATALOG_SetPropString(cat_handle, *prog_handle , E_XCATALOG_PROP_CHANNEL_NAME, (XUCHAR *)&(dump->CHANNEL_NAME));
    XCATALOG_SetPropString(cat_handle, *prog_handle , E_XCATALOG_PROP_INFO_NAME, (XUCHAR *)&(dump->INFO_NAME));
    dump->LOCATOR_EVENT.data = dump->LOCATOR_EVENT_DATA;
    XCATALOG_SetPropData(cat_handle, *prog_handle , E_XCATALOG_PROP_LOCATOR_EVENT, &(dump->LOCATOR_EVENT));
    dump->EVENT_DESCR.data = dump->EVENT_DESCR_DATA;
    XCATALOG_SetPropData(cat_handle, *prog_handle , E_XCATALOG_PROP_EXT_EVENT_DESCR, &(dump->EVENT_DESCR));
    dump->CA_SERV_DATA.data = dump->CA_SERV_DATA_DATA;
    XCATALOG_SetPropData(cat_handle, *prog_handle , E_XCATALOG_PROP_CA_SERV_DATA, &(dump->CA_SERV_DATA));
    dump->PURCHASE_PACKETS.data = dump->PURCHASE_PACKETS_DATA;
    XCATALOG_SetPropData(cat_handle, *prog_handle , E_XCATALOG_PROP_PURCHASE_PACKETS, &(dump->PURCHASE_PACKETS));

    stat = XCATALOG_FinishProcess (cat_handle, *prog_handle, XTRUE);
    printf("the stat finish = %d\n", stat);
    DLM_DebugRecord(dump);
}

static void DLM_DebugRecord(E_XCATALOG_DUMP *dump)
{
    int i;
    printf("dumping a record\n");
    for (i=0 ; i< sizeof(E_XCATALOG_DUMP)/4 -4 ; i++)
        printf("%x ", *(dump+i));
    printf("finish dumping a record\n");

}

static XSTATUS XCATALOG_GetPropNumber_WD(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal)
{
    XSTATUS ret_val ;
    printf("callling for prop %d %d %d %d  \n", prop_num ,E_XCATALOG_PROP_EIT_START_OFFSET , E_XCATALOG_PROP_TEMP, E_XCATALOG_PROP_BUY_WIN_START);
    ret_val =  XCATALOG_GetPropNumber(
            cat_handle,
            prog_handle,
            prop_num,
            pVal)    ;
    printf("and the result is %d\n" , pVal);
    return ret_val;
}
static XSTATUS XCATALOG_GetPropBool_WD(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XBOOL         *pVal)
{
    XSTATUS ret_val ;
    printf("callling for prop %d %d %d %d  \n", prop_num ,E_XCATALOG_PROP_EIT_START_OFFSET , E_XCATALOG_PROP_TEMP, E_XCATALOG_PROP_BUY_WIN_START);
    ret_val =  XCATALOG_GetPropBool(
            cat_handle,
            prog_handle,
            prop_num,
            pVal)    ;
    printf("and the result is %d\n" , pVal);
    return ret_val;
}
static XSTATUS XCATALOG_GetPropString_WD(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XUCHAR         *pVal)
{
    XSTATUS ret_val ;
    printf("callling for prop %d %d %d %d  \n", prop_num ,E_XCATALOG_PROP_EIT_START_OFFSET , E_XCATALOG_PROP_TEMP, E_XCATALOG_PROP_BUY_WIN_START);
    ret_val =  XCATALOG_GetPropString(
            cat_handle,
            prog_handle,
            prop_num,
            pVal)    ;
    printf("and the result is %d\n" , pVal);
    return ret_val;

}
static XSTATUS XCATALOG_GetPropData_WD(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XCDATA         *pVal)
{
    XSTATUS ret_val ;
    printf("callling for prop %d %d %d %d  \n", prop_num ,E_XCATALOG_PROP_EIT_START_OFFSET , E_XCATALOG_PROP_TEMP, E_XCATALOG_PROP_BUY_WIN_START);
    ret_val =  XCATALOG_GetPropData(
            cat_handle,
            prog_handle,
            prop_num,
            pVal)    ;
    printf("and the result is %d\n" , pVal);
    return ret_val;

}

