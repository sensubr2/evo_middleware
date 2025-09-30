
#include "db_mock_internal.h"
#include "db_test_internal.h"

#define TOTAL_SERVICE_COUNT         (sizeof(service_data) / sizeof(MOCK_SERVICE_DATA))

typedef ULONG TIME_STAMP;

typedef struct _MOCK_SERVICE_DATA_
{
    UBYTE                   service_type;
    USHORT                  pseudo_channel_number;
    SERVICE_REF             service_reference;
    UBYTE                   name[MAX_SERVICE_NAME];
    SERV_INFO               info;
    DESC_GENRE_INFO         genres;
    SERVICE_MEDIA           serv_media;
    SERVICE_DRM_ATTRIBUTES  drm_attr;
    UBYTE                   service_id[MAX_CMDC_SERVICE_ID_SIZE];
    UBYTE                   service_desc[MAX_CMDC_SERVICE_DESC_LEN];
    BOOLEAN                 is_hidden;
} MOCK_SERVICE_DATA;

static MOCK_SERVICE_DATA service_data[] = {
    0, 101, {1, 1, 2}, "D.G.Patel", {1, 1, 0, 1}, {1, {23}, {20}},
        {"http://tst/1.png", "Application-X", 16, 13, 34, 1},
        {1, 1, 1, 0, 0, 0, 0}, "dvb://1.1.2", "DG Patel Service @ 1.1.2", 0,
    0, 102, {2, 1, 2}, "T.G.Patel", {1, 1, 0, 1}, {1, {24}, {20}},
        {"http://tst/189.png", "Application-T", 18, 13, 35, 0},
        {1, 0, 0, 0, 0, 1, 1}, "abr://2.1.2", "TG Patel Service @ 2.1.2", 0,
    0, 103, {3, 1, 2}, "N.G.Patel", {1, 1, 0, 1}, {1, {23}, {21}},
        {"http://tst/20.png", "Application-T", 17, 13, 36, 0},
        {1, 1, 1, 0, 1, 1, 0}, "dvb://3.1.2", "NG Patel Service @ 3.1.2", 1,
    0, 104, {4, 1, 2}, "G.D.Patel", {1, 1, 0, 1}, {1, {23}, {21}},
        {"http://tst/56.png", "Application-X", 17, 13, 37, 1},
        {0, 1, 1, 1, 0, 0, 0}, "dvb://4.1.2", "GD Patel @ 4.1.2", 0
};

STATUS APIGetDeliveryDescriptorTagByTransportRef(
            const TRANSPORT_REF *transport_ref, UBYTE *desc_tag)
{
    STATUS status = NOT_OK;

    return(status);
}

STATUS APINumBouquetServices(UBYTE service_type, USHORT bouquet_id, USHORT *service_count)
{
    STATUS status = NOT_OK;

    if ( (SRVC_TYPE_NDS_ALL_TYPES != service_type) ||
         (TEST_BOQUET_ID != bouquet_id) )
    {
        status = NOT_OK;
    }
    else
    {
        *service_count = TOTAL_SERVICE_COUNT;
        status = OK;
    }

    return(status);
}

STATUS APIBouquetServiceRef(
            UBYTE               service_type,
            USHORT              bouquet_id,
            USHORT              service_number,
            SERVICE_REF *       service_ref)
{
    STATUS status = NOT_OK;

    if ( (service_number > TOTAL_SERVICE_COUNT - 1) ||
         (SRVC_TYPE_NDS_ALL_TYPES != service_type) ||
         (TEST_BOQUET_ID != bouquet_id) )
    {
        status = NOT_OK;
    }
    else
    {
        *service_ref = service_data[service_number].service_reference;
        status = OK;
    }

    return(status);
}


STATUS APIBouquetServiceType(
            USHORT              bouquet_id,
            const SERVICE_REF * service_ref,
            UBYTE *             service_type)
{
    STATUS  status = NOT_OK;
    USHORT  i;

    for (i = 0; i < TOTAL_SERVICE_COUNT; i++)
    {
        if ( (service_ref->service_id == service_data[i].service_reference.service_id) &&
             (service_ref->transport_stream_id == service_data[i].service_reference.transport_stream_id) &&
             (service_ref->original_network_id == service_data[i].service_reference.original_network_id) )
        {
            *service_type = service_data[i].service_type;
            status = OK;
            break;
        }

    }

    return(status);
}


STATUS APIServiceRefToPseudoCh(
            const SERVICE_REF *         service_ref,
            USHORT *                    ch_no,
            TABLE_TYPE                  table)
{
    STATUS  status = NOT_OK;
    USHORT  i;

    for (i = 0; i < TOTAL_SERVICE_COUNT; i++)
    {
        if ( (service_ref->service_id == service_data[i].service_reference.service_id) &&
             (service_ref->transport_stream_id == service_data[i].service_reference.transport_stream_id) &&
             (service_ref->original_network_id == service_data[i].service_reference.original_network_id) )
        {
            *ch_no = service_data[i].pseudo_channel_number;
            status = OK;
            break;
        }

    }

    return(status);
}

STATUS APIServiceName(
            const SERVICE_REF *     service_ref,
            UBYTE *                 name,
            UBYTE                   max_size)
{
    STATUS  status = NOT_OK;
    USHORT  i;

    for (i = 0; i < TOTAL_SERVICE_COUNT; i++)
    {
        if ( (service_ref->service_id == service_data[i].service_reference.service_id) &&
             (service_ref->transport_stream_id == service_data[i].service_reference.transport_stream_id) &&
             (service_ref->original_network_id == service_data[i].service_reference.original_network_id) )
        {
            strcpy(name, service_data[i].name);
            status = OK;
            break;
        }

    }

    return(status);
}

STATUS APIServiceInfo(
            const SERVICE_REF * service_ref,
            SERV_INFO *         service_info)
{
    STATUS  status = NOT_OK;
    USHORT  i;

    for (i = 0; i < TOTAL_SERVICE_COUNT; i++)
    {
        if ( (service_ref->service_id == service_data[i].service_reference.service_id) &&
             (service_ref->transport_stream_id == service_data[i].service_reference.transport_stream_id) &&
             (service_ref->original_network_id == service_data[i].service_reference.original_network_id) )
        {
            *service_info = service_data[i].info;
            status = OK;
            break;
        }

    }

    return(status);
}

STATUS APIGetDescriptor(
            DESC_TAG            desc,
            TABLE_TYPE          table_id,
            ULONG               priv_desc,
            DESC_INPUT_DATA     desc_input,
            UBYTE *             info_buffer,
            USHORT *            info_buffer_length)
{
    STATUS status = NOT_AVAILABLE;

    return(status);
}

STATUS APIGetGenreInfo(
            SERVICE_REF         service_ref,
            DESC_GENRE_INFO *   desc_data,
            UBYTE               tag)
{
    STATUS  status = NOT_OK;
    USHORT  i;

    for (i = 0; i < TOTAL_SERVICE_COUNT; i++)
    {
        if ( (service_ref.service_id == service_data[i].service_reference.service_id) &&
             (service_ref.transport_stream_id == service_data[i].service_reference.transport_stream_id) &&
             (service_ref.original_network_id == service_data[i].service_reference.original_network_id) )
        {
            *desc_data = service_data[i].genres;
            status = OK;
            break;
        }

    }

    return(status);
}

STATUS APICommenceScheduleOrder(void)
{
    STATUS status = OK;

    return(status);
}

STATUS APIFinishScheduleOrder(void)
{
    STATUS status = OK;

    return(status);
}

STATUS APIDisableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    STATUS status = NOT_OK;

    return(status);
}

STATUS APIEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    STATUS status = NOT_OK;

    return(status);
}

STATUS APICommenceBouquetEnquiry(void)
{
    STATUS status = OK;

    return(status);
}

STATUS APIFinishBouquetEnquiry(void)
{
    STATUS status = OK;

    return(status);
}

STATUS APICommenceNetworkEnquiry(void)
{
    STATUS status = NOT_OK;

    return(status);
}

STATUS APICommenceServiceEnquiry(void)
{
    STATUS status = NOT_OK;

    return(status);
}

STATUS APIPrevPseudoChNum(USHORT this_ch, USHORT *prev_ch, USHORT bouquet_id, TABLE_TYPE table)
{
    STATUS status = NOT_OK;

    return(status);
}

STATUS APINextPseudoChNum(USHORT this_ch, USHORT *next_ch, USHORT bouquet_id, TABLE_TYPE table)
{
    STATUS status = NOT_OK;

    return(status);
}

STATUS APIPseudoChToServiceRef(USHORT ch_no,
                               SERVICE_REF *service_ref,
                               TABLE_TYPE table)
{
    STATUS status = NOT_OK;

    return(status);
}

STATUS APIFinishNetworkEnquiry(void)
{
    STATUS status = NOT_OK;

    return(status);
}

STATUS APIFinishServiceEnquiry(void)
{
    STATUS status = NOT_OK;

    return(status);
}

STATUS APIGetServiceMedia(
            const SERVICE_REF *     service_ref,
            SERVICE_MEDIA *         media)
{
    STATUS  status = NOT_OK;
    USHORT  i;

    for (i = 0; i < TOTAL_SERVICE_COUNT; i++)
    {
        if ( (service_ref->service_id == service_data[i].service_reference.service_id) &&
             (service_ref->transport_stream_id == service_data[i].service_reference.transport_stream_id) &&
             (service_ref->original_network_id == service_data[i].service_reference.original_network_id) )
        {
            *media = service_data[i].serv_media;
            status = OK;
            break;
        }
    }

    return(status);
}

STATUS APIGetServiceDRMAttributes(
            const SERVICE_REF *         service_ref,
            SERVICE_DRM_ATTRIBUTES *    drm_attributes)
{
    STATUS  status = NOT_OK;
    USHORT  i;

    for (i = 0; i < TOTAL_SERVICE_COUNT; i++)
    {
        if ( (service_ref->service_id == service_data[i].service_reference.service_id) &&
             (service_ref->transport_stream_id == service_data[i].service_reference.transport_stream_id) &&
             (service_ref->original_network_id == service_data[i].service_reference.original_network_id) )
        {
            *drm_attributes = service_data[i].drm_attr;
            status = OK;
            break;
        }
    }

    return(status);
}

STATUS APIGetCMDCServiceID(
            const SERVICE_REF * service_ref,
            UBYTE *             cmdc_serive_id,
            USHORT *            max_size)
{
    STATUS  status = NOT_OK;
    USHORT  i;

    for (i = 0; i < TOTAL_SERVICE_COUNT; i++)
    {
        if ( (service_ref->service_id == service_data[i].service_reference.service_id) &&
             (service_ref->transport_stream_id == service_data[i].service_reference.transport_stream_id) &&
             (service_ref->original_network_id == service_data[i].service_reference.original_network_id) )
        {
            strcpy(cmdc_serive_id, service_data[i].service_id);
            status = OK;
            break;
        }
    }

    return(status);
}

STATUS APIGetServiceDescription(
            const SERVICE_REF *     service_ref,
            UBYTE *                 serv_descr,
            USHORT *                max_length)
{
    STATUS  status = NOT_OK;
    USHORT  i;

    for (i = 0; i < TOTAL_SERVICE_COUNT; i++)
    {
        if ( (service_ref->service_id == service_data[i].service_reference.service_id) &&
             (service_ref->transport_stream_id == service_data[i].service_reference.transport_stream_id) &&
             (service_ref->original_network_id == service_data[i].service_reference.original_network_id) )
        {
            strcpy(serv_descr, service_data[i].service_desc);
            status = OK;
            break;
        }
    }

    return(status);
}

STATUS APIGetServiceHiddenInfo(
            const SERVICE_REF *     service_ref,
            BOOLEAN *               hidden)
{
    STATUS  status = NOT_OK;
    USHORT  i;

    for (i = 0; i < TOTAL_SERVICE_COUNT; i++)
    {
        if ( (service_ref->service_id == service_data[i].service_reference.service_id) &&
             (service_ref->transport_stream_id == service_data[i].service_reference.transport_stream_id) &&
             (service_ref->original_network_id == service_data[i].service_reference.original_network_id) )
        {
            *hidden = service_data[i].is_hidden;
            status = OK;
            break;
        }

    }

    return(status);
}

STATUS APIGetFrontEndTypes(
            FRONTEND_TYPE *     frontend_type,
            UBYTE *             num_of_frontend_types)
{
    *num_of_frontend_types = 1;
    *frontend_type = IP_FRONTEND;

    return (OK);
}

UBYTE ConvertCoreDelTagToApiDelTag(UBYTE core_tag)
{
    UBYTE api_tag;
    /* ULive01464264
     * Some of the core delivery descriptors were not mapped properly to APP
     * delivery descriptors.
     */
    switch (core_tag)
    {
        default:
        case DT_SAT_DELIVERY_SYSTEM:
        case DT_DMV_SAT_DELIVERY_SYSTEM:
        case DT_DMV_S2_SAT_DELIVERY_SYSTEM:
            api_tag = SATELLITE_DELIVERY_TAG;
            break;
        case DT_CABLE_DELIVERY_SYSTEM:
        case DT_PRIVATE_CABLE_DELIVERY_SYSTEM:
        case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
            api_tag = CABLE_DELIVERY_TAG;
            break;
        case DT_TERRESTRIAL_DELIVERY_SYSTEM:
            api_tag = TERRESTRIAL_DELIVERY_TAG;
            break;
        case DT_SC_SAT_DELIVERY_SYSTEM:
            api_tag = SC_SATELLITE_DELIVERY_TAG;
            break;
        case DT_SC_CABLE_DELIVERY_SYSTEM:
            api_tag = SC_CABLE_DELIVERY_TAG;
            break;
        case DT_IP_ABR_DELIVERY_SYSTEM:
        case DT_IP_NTW_TS_STREAMING:
        case DT_IP_NTW_NON_TS_STREAMING:
        case DT_IP_DELIVERY_SYSTEM:
        case DT_IP_STREAM:
        case DT_PRIVATE_IP_DELIVERY_SYSTEM:
        case DT_IP_NTW_UDP_PLAYBACK:
            api_tag = IP_DELIVERY_TAG;
            break;
        case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
            api_tag = T2_TERRESTRIAL_DELIVERY_TAG;
            break;
        case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
            api_tag = ISDBTb_DELIVERY_TAG;
            break;
        case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
            api_tag = ATSC_TERRESTRIAL_DELIVERY_TAG;
            break;
    }

    return(api_tag);
}

STATUS APIGetDeliveryDescriptor(const SERVICE_REF *transport_ref, DELIVERY_DESC *delivery)
{
    STATUS status = NOT_OK;

    return(status);
}

STATUS GetDeliverySystemDescriptorTag(TRANSPORT_REF *transport_ref, UBYTE *delivery_tag)
{
    STATUS status = NOT_OK;

    return(status);
}

void* APIMalloc(size_t size)
{
    return malloc(size);
}

void APIFree(void* ptr)
{
    free(ptr);
}

STATUS APISendSelfEvent (ULONG event, void *payload, int payload_length)
{
    return OK;
}

 /*******************************************************************************
 * ConvertTimeStampToNdsTime
 *
 * This function converts a 32-bit TIME_STAMP value to an NDS_TIME structure.
 * Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
 * SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 *
 * Inputs:        time_stamp     a 32-bit TIME_STAMP
 *                p_ndsTime      points to an NDS_TIME structure in which
 *                               the converted time is returned
 * Returns:       none
 * Side effects:  none
 ******************************************************************************/
void ConvertTimeStampToNdsTime(const TIME_STAMP time_stamp, NDS_TIME *p_ndsTime)
{
  p_ndsTime->mjd = (USHORT)(time_stamp / SECONDS_PER_DAY) + MJD_01JAN1970;
  p_ndsTime->mutc = time_stamp % SECONDS_PER_DAY;
}

STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)
{
    if((ansi_time_t != NULL) && (nds_time != NULL))
    {
        ConvertTimeStampToNdsTime(*ansi_time_t, nds_time);
        return(OK);
    }
    return(ERROR);
}

STATUS APIStrCpy(UBYTE *dest, const UBYTE *src)
{
    strcpy(dest, src);
    return OK;
}

STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    strncpy(dest, src, count);
    return OK;
}

STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    nds_time->mjd = 40587;
    nds_time->mutc = 0;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : APIGetUtcNdsCurrentTime
 *  Description   : Gets Utc current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    return (GetUtcNdsCurrentTime(nds_time));
}

 /*******************************************************************************
 * ConvertNdsTimeToTimeStamp
 *
 * This function converts an NDS_TIME structure to a 32-bit TIME_STAMP value.
 * Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
 * SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 *
 * Inputs:        p_ndsTime      points to the NDS_TIME structure to be
 *                               converted
 * Returns:       32-bit TIME_STAMP
 * Side effects:  none
 ******************************************************************************/
TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
  /* Avoid overflow by basing dates on 01Jan1970 */
  return (p_ndsTime->mutc + (p_ndsTime->mjd - MJD_01JAN1970) * SECONDS_PER_DAY);
}

/*******************************************************************************
 *
 *  Function Name : APINdsTimeToAnsiTimeType
 *  Description   : This function will convert an NDS_TIME to an ANSI time
 *                : (seconds since 1/1/1970)
 *
 *  Parameters    : const NDS_TIME *nds_time
 *                : ULONG *ansi_time_t
 *
 *  Changes       : ansi_time_t
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
    if((ansi_time_t != NULL) && (nds_time != NULL))
    {
        *ansi_time_t = ConvertNdsTimeToTimeStamp(nds_time);
        return(OK);
    }
    return(ERROR);
}

 /*******************************************************************************
 *
 *  Function Name : AddSecondsToNdsTime
 *  Description   : Adds seconds to the time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *                    seconds
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS AddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds)
{
    nds_time->mjd += (USHORT)((seconds / END_OF_DAY) - 1);
    nds_time->mutc = (ULONG)((LONG)nds_time->mutc + (END_OF_DAY + (seconds % END_OF_DAY)));
    nds_time->mjd +=  (USHORT)(nds_time->mutc / END_OF_DAY);
    nds_time->mutc %= END_OF_DAY;
    return (OK);
}

 /*******************************************************************************
 *
 *  Function Name : APIAddSecondsToNdsTime
 *  Description   : Gets Utc current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *                  seconds
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS APIAddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds)
{
    return (AddSecondsToNdsTime(nds_time, seconds));
}

/*******************************************************************************
 *
 *  Function Name : APIConvertUtcTimeToLocalTime
 *  Description   : Gets Utc current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/


STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
    return OK;
}

 /*******************************************************************************
 *
 *  Function Name : APIConvertNdsTimeToAnsiTime
 *  Description   : Gets Utc current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *                  ansi_time
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS APIConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time)
{
    return OK;
}

STATUS APIDisableAllEitServices(TABLE_TYPE table)
{
    return OK;
}

STATUS APISetCoreConfigParam(CORE_CONFIG_PARAM param, TAG config_data)
{
    return OK;
}

STATUS APIRegisterSupplementarySection(UBYTE *section)
{
    return ERROR;
}


/*******************************************************************************
               FUNCTIONS USED INTERNALLY WITH IN GLOBALSEARCH MODULE
*******************************************************************************/
GS_STATUS GLOBALSEARCH_GetNotificationHandler(_in_out_ NotifySearchStatusHandler *gs_handler)
{
    return GS_STATUS_OK;
}

