
#include <stdio.h>

#ifdef CONTENT_LIST_TEST_CODE
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"

#include "apisienq.h"
#include "apirtc.h"

#include "rtc.h"

#define MAX_CONTENTS (500)
#define EVENT_NAME_LENGTH (61)
#define MAX_SERVICES (68)


GENRE_SCH_GRID_LIST_EX f_response[MAX_CONTENTS] = {0};
UBYTE f_event_name[MAX_CONTENTS][EVENT_NAME_LENGTH] = {0};
UBYTE f_flag = 0xf8;
UBYTE f_filter_content = 0x10;
SERVICE_REF f_service_list[MAX_SERVICES] = {0};


#define CL_TEST(X) printf("\nCL_TEST: %u %s() ", __LINE__, __FUNCTION__); printf X; printf("\n")


void Test_ContentListCb(CONTENT_LIST_REQ_STATUS request_status,
                        USHORT request_handle);

/****************************************************************************
*
*  Function Name :  AllocateRespBuffer
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void AllocateRespBuffer(void)
{
    USHORT indx = 0;

    memset((void*)f_response, 0, sizeof(f_response));
    memset((void*)f_event_name, 0, sizeof(f_event_name));

    for(indx = 0; indx < MAX_CONTENTS; indx++)
    {
        f_response[indx].event_name = &f_event_name[indx][0];
        f_response[indx].event_name_length = EVENT_NAME_LENGTH;
    }
}

static void SetRequestParams(void)
{
	memset(f_service_list, 0, sizeof(f_service_list));

	f_service_list[0].service_id = 0x1;
	f_service_list[0].transport_stream_id = 0x1;
	f_service_list[0].original_network_id = 0x56;

	f_service_list[1].service_id = 0x2;
	f_service_list[1].transport_stream_id =  0xc8;
	f_service_list[1].original_network_id = 0x56;

	f_service_list[2].service_id = 0x3;
	f_service_list[2].transport_stream_id = 0xc8;
	f_service_list[2].original_network_id = 0x56;

	f_service_list[3].service_id = 0xc8;
	f_service_list[3].transport_stream_id =  0x1;
	f_service_list[3].original_network_id =  0x56;

	f_service_list[4].service_id = 0x1;
	f_service_list[4].transport_stream_id = 0x1;
	f_service_list[4].original_network_id = 0x56;

	f_service_list[5].service_id = 0xc9;
	f_service_list[5].transport_stream_id = 0xc8;
	f_service_list[5].original_network_id = 0x56;

	f_service_list[6].service_id          = 0xca;
	f_service_list[6].transport_stream_id = 0xc8;
	f_service_list[6].original_network_id = 0x56;

	f_service_list[7].service_id          = 0xfb;
	f_service_list[7].transport_stream_id = 0xc8;
	f_service_list[7].original_network_id = 0x56;

	f_service_list[8].service_id          = 0xfa;
	f_service_list[8].transport_stream_id = 0xc8;
	f_service_list[8].original_network_id = 0x56;

	f_service_list[9].service_id          = 0x1f4;
	f_service_list[9].transport_stream_id = 0x1;
	f_service_list[9].original_network_id = 0x56 ;

	f_service_list[10].service_id          = 0x1f5;
	f_service_list[10].transport_stream_id = 0x1;
	f_service_list[10].original_network_id = 0x56;

	f_service_list[11].service_id          = 0x1f6;
	f_service_list[11].transport_stream_id = 0x1;
	f_service_list[11].original_network_id = 0x56 ;

	f_service_list[12].service_id          = 0x1f7;
	f_service_list[12].transport_stream_id = 0x1;
	f_service_list[12].original_network_id = 0x56;

	f_service_list[13].service_id          = 0x1f8;
	f_service_list[13].transport_stream_id = 0xc8;
	f_service_list[13].original_network_id = 0x56;

	f_service_list[14].service_id          = 0x1f9;
	f_service_list[14].transport_stream_id = 0xc8;
	f_service_list[14].original_network_id = 0x56;

	f_service_list[15].service_id          = 0x1fa;
	f_service_list[15].transport_stream_id = 0xc8;
	f_service_list[15].original_network_id = 0x56;

	f_service_list[16].service_id          = 0x1fb;
	f_service_list[16].transport_stream_id = 0xc8;
	f_service_list[16].original_network_id = 0x56;

	f_service_list[17].service_id          = 0x135;
	f_service_list[17].transport_stream_id = 0x3;
	f_service_list[17].original_network_id = 0x56;

	f_service_list[18].service_id          = 0x136;
	f_service_list[18].transport_stream_id = 0x3;
	f_service_list[18].original_network_id = 0x56;

	f_service_list[19].service_id          = 0x1fd;
	f_service_list[19].transport_stream_id = 0xc8;
	f_service_list[19].original_network_id = 0x56;

	f_service_list[20].service_id          = 0x1fe;
	f_service_list[20].transport_stream_id = 0x3;
	f_service_list[20].original_network_id = 0x56;

	f_service_list[21].service_id          = 0x133;
	f_service_list[21].transport_stream_id = 0x3;
	f_service_list[21].original_network_id = 0x56;

	f_service_list[22].service_id          = 0x5a;
	f_service_list[22].transport_stream_id = 0x10;
	f_service_list[22].original_network_id = 0x56;

	f_service_list[23].service_id          = 0x5b;
	f_service_list[23].transport_stream_id = 0x10;
	f_service_list[23].original_network_id = 0x56;

	f_service_list[24].service_id          = 0x5c;
	f_service_list[24].transport_stream_id = 0x11;
	f_service_list[24].original_network_id = 0x56;

	f_service_list[25].service_id          = 0x5d;
	f_service_list[25].transport_stream_id = 0x11;
	f_service_list[25].original_network_id = 0x56;

	f_service_list[26].service_id          = 0x64;
	f_service_list[26].transport_stream_id = 0x1;
	f_service_list[26].original_network_id = 0x56;

	f_service_list[27].service_id          = 0x66;
	f_service_list[27].transport_stream_id = 0xc8;
	f_service_list[27].original_network_id = 0x56;

	f_service_list[28].service_id          = 0x82;
	f_service_list[28].transport_stream_id = 0x82;
	f_service_list[28].original_network_id = 0xff01;

	f_service_list[29].service_id          = 0x90;
	f_service_list[29].transport_stream_id = 0x90;
	f_service_list[29].original_network_id = 0xff01;

	f_service_list[30].service_id          = 0xcb;
	f_service_list[30].transport_stream_id = 0xc8;
	f_service_list[30].original_network_id = 0x56;

	f_service_list[31].service_id          = 0x12d;
	f_service_list[31].transport_stream_id = 0x1;
	f_service_list[31].original_network_id = 0x56;

	f_service_list[32].service_id          = 0x67;
	f_service_list[32].transport_stream_id = 0xc8;
	f_service_list[32].original_network_id = 0x56;

	f_service_list[33].service_id          = 0x190;
	f_service_list[33].transport_stream_id = 0xc8;
	f_service_list[33].original_network_id = 0x56;

	f_service_list[34].service_id          = 0x2bc;
	f_service_list[34].transport_stream_id = 0x1;
	f_service_list[34].original_network_id = 0x56;

	f_service_list[35].service_id          = 0x6e;
	f_service_list[35].transport_stream_id = 0x1;
	f_service_list[35].original_network_id = 0x56;

	f_service_list[36].service_id          = 0x52;
	f_service_list[36].transport_stream_id = 0x22;
	f_service_list[36].original_network_id = 0xa033;

	f_service_list[37].service_id          = 0x262;
	f_service_list[37].transport_stream_id = 0x22;
	f_service_list[37].original_network_id = 0xa033;

	f_service_list[38].service_id          = 0x227;
	f_service_list[38].transport_stream_id = 0x22;
	f_service_list[38].original_network_id = 0xa033;

	f_service_list[39].service_id          = 0x276;
	f_service_list[39].transport_stream_id = 0x22;
	f_service_list[39].original_network_id = 0xa033;

	f_service_list[40].service_id          = 0x53;
	f_service_list[40].transport_stream_id = 0x22;
	f_service_list[40].original_network_id = 0xa033;

	f_service_list[41].service_id          = 0x55;
	f_service_list[41].transport_stream_id = 0x22;
	f_service_list[41].original_network_id = 0xa033;

	f_service_list[42].service_id          = 0x56;
	f_service_list[42].transport_stream_id = 0x22;
	f_service_list[42].original_network_id = 0xa033;

	f_service_list[43].service_id          = 0x277;
	f_service_list[43].transport_stream_id = 0x22;
	f_service_list[43].original_network_id = 0xa033;

	f_service_list[44].service_id          = 0x6d;
	f_service_list[44].transport_stream_id = 0x1;
	f_service_list[44].original_network_id = 0x56;

	f_service_list[45].service_id          = 0x25a;
	f_service_list[45].transport_stream_id = 0x22;
	f_service_list[45].original_network_id = 0xa033;

	f_service_list[46].service_id          = 0x25c;
	f_service_list[46].transport_stream_id = 0x22;
	f_service_list[46].original_network_id = 0xa033;

	f_service_list[47].service_id          = 0x25d;
	f_service_list[47].transport_stream_id = 0x22;
	f_service_list[47].original_network_id = 0xa033;

	f_service_list[48].service_id          = 0x260;
	f_service_list[48].transport_stream_id = 0x22;
	f_service_list[48].original_network_id = 0xa033;

	f_service_list[49].service_id          = 0x261;
	f_service_list[49].transport_stream_id = 0x22;
	f_service_list[49].original_network_id = 0xa033;

	f_service_list[50].service_id          = 0x264;
	f_service_list[50].transport_stream_id = 0x22;
	f_service_list[50].original_network_id = 0xa033;

	f_service_list[51].service_id          = 0x265;
	f_service_list[51].transport_stream_id = 0x22;
	f_service_list[51].original_network_id = 0xa033;

	f_service_list[52].service_id          = 0x266;
	f_service_list[52].transport_stream_id = 0x22;
	f_service_list[52].original_network_id = 0xa033;

	f_service_list[52].service_id          = 0x267;
	f_service_list[52].transport_stream_id = 0x22;
	f_service_list[52].original_network_id = 0xa033;

	f_service_list[53].service_id          = 0x268;
	f_service_list[53].transport_stream_id = 0x22;
	f_service_list[53].original_network_id = 0xa033;

	f_service_list[54].service_id          = 0x269;
	f_service_list[54].transport_stream_id = 0x22;
	f_service_list[54].original_network_id = 0xa033;

	f_service_list[55].service_id          = 0x26a;
	f_service_list[55].transport_stream_id = 0x22;
	f_service_list[55].original_network_id = 0xa033;

	f_service_list[56].service_id          = 0x26b;
	f_service_list[56].transport_stream_id = 0x22;
	f_service_list[56].original_network_id = 0xa033;

	f_service_list[57].service_id          = 0x26c;
	f_service_list[57].transport_stream_id = 0x22;
	f_service_list[57].original_network_id = 0xa033;

	f_service_list[58].service_id          = 0x26d ;
	f_service_list[58].transport_stream_id = 0x22 ;
	f_service_list[58].original_network_id = 0xa033 ;

	f_service_list[59].service_id          = 0x26e;
	f_service_list[59].transport_stream_id = 0x22;
	f_service_list[59].original_network_id = 0xa033;

	f_service_list[60].service_id          = 0x26f;
	f_service_list[60].transport_stream_id = 0x22;
	f_service_list[60].original_network_id = 0xa033 ;

	f_service_list[61].service_id          = 0x270;
	f_service_list[61].transport_stream_id = 0x22;
	f_service_list[61].original_network_id = 0xa033;

	f_service_list[62].service_id          = 0x271;
	f_service_list[62].transport_stream_id = 0x22;
	f_service_list[62].original_network_id = 0xa033;

	f_service_list[63].service_id          = 0x272;
	f_service_list[63].transport_stream_id = 0x22;
	f_service_list[63].original_network_id = 0xa033;

	f_service_list[64].service_id          = 0x273;
	f_service_list[64].transport_stream_id = 0x22;
	f_service_list[64].original_network_id = 0xa033;

	f_service_list[65].service_id          = 0x2bf;
	f_service_list[65].transport_stream_id = 0x22;
	f_service_list[65].original_network_id = 0xa033;

	f_service_list[66].service_id          = 0x2c0;
	f_service_list[66].transport_stream_id = 0x22;
	f_service_list[66].original_network_id = 0xa033;

	f_service_list[67].service_id          = 0x2ca;
	f_service_list[67].transport_stream_id = 0x22;
	f_service_list[67].original_network_id = 0xa033;
}

/****************************************************************************
*
*  Function Name :  ContentListTest
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void ContentListTest(void)
{
    static USHORT request_handle = 0;
    NDS_TIME start_date = {0};
    NDS_TIME end_date = {0};
    SERVICE_REF loc_service_ref = {0};
    UBYTE p_loc_title[1] = {"\0"};
    STATUS api_status = NOT_OK;
	TIME_STAMP time = 0;
	STATUS status = NOT_OK;

    CL_TEST(("Entry"));

	loc_service_ref.service_id = 0x87;
	loc_service_ref.transport_stream_id = 0x87;
	loc_service_ref.original_network_id = 0xff01;

	status = APICancelContentListRequest(request_handle);

	CL_TEST(("ret_status of APICancelContentListRequest 0x%x", status));

	GetUtcNdsCurrentTime(&start_date);
	time = ConvertNdsTimeToTimeStamp(&start_date);
	time = time + (24 * 60 * 60);
	ConvertTimeStampToNdsTime(time, &end_date);

	SetRequestParams();
    AllocateRespBuffer();


    api_status = APIContentListRequest(&f_response[0],
                                       MAX_CONTENTS,
                                       f_flag,
                                       f_filter_content,
                                       &start_date,
                                       &end_date,
                                       &loc_service_ref,
                                       &f_service_list[0],
                                       0,
                                       &p_loc_title,
                                       &request_handle,
                                       Test_ContentListCb);

     CL_TEST(("api_status 0x%x request_handle %u", api_status, request_handle));
}


/****************************************************************************
*
*  Function Name :  Test_ContentListCb
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void Test_ContentListCb(CONTENT_LIST_REQ_STATUS request_status,
                        USHORT request_handle)
{
	USHORT indx = 0;
	NDS_TIME ev_time = {0};
	STATUS status = NOT_OK;

	CL_TEST(("request_status 0x%x events_in_response %u request_handle %u",
			 request_status.status,
			 request_status.max_events,
			 request_handle));

	CL_TEST(("******************* Printing Response ************************"));

	for(indx = 0; indx < request_status.max_events; indx++)
	{
		CL_TEST(("event_name %s name_length %u",
			     f_response[indx].event_name,
			     f_response[indx].event_name_length));

		CL_TEST(("service_ref 0x%x 0x%x 0x%x",
			     f_response[indx].service_ref.service_id,
			     f_response[indx].service_ref.transport_stream_id,
			     f_response[indx].service_ref.original_network_id));

		ev_time.mjd = f_response[indx].event_start_day;
		ev_time.mutc = f_response[indx].event_start_time;

		PrintDateTime(&ev_time);

		CL_TEST(("ev_duration %u", f_response[indx].event_duration));

		CL_TEST(("ev_id %u", f_response[indx].event_id));


	}

	CL_TEST(("*************************** End *******************************"));


}
#endif /* CONTENT_LIST_TEST_CODE */

