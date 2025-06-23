#include "stdio.h"

#include "unistd.h"

#include "type.h"
#include "apitype.h"
#include "ucos.h"

#include "device.h"
#include "xtv1_037.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apievent.h"
#include "memcfg.h"
#include "appbase.h"
#include "sdbm.h"

#define SDBMTESTTASK_PRIORITY       (235)
#define SDBMTESTSTACK_SIZE          (2000/4)

static unsigned long sdbmtest_stack[SDBMTESTSTACK_SIZE];

static void PrintInfo (void)
{
    printf ("\r\nA : SDBM_API_GetNumOfServices");
    printf ("\r\nB : SDBM_API_CreateFilteredList");
    printf ("\r\nC : SDBM_API_GetDVBServiceExtendedInfoByLocator");
}
static void ServiceDBManagerTask(void *pdata)
{
    unsigned char c = '\0';
    USHORT cache_index[EPGE_DVBSIM_MAX_NUM_SERVICES] = {0, };
    int i = 0;
    UBYTE text[31];

    SDBM_FILTERED_LIST filtered_list = {0,};
    EPG_SERVICE_LIST_FILTER filter = {0, };
    LOCATOR locator = {0, };
    EXTENDED_DVB_SERVICE_INFO extd_info = {0, };
    LIST_SORT_CRITERIA sort_criteria;


    extd_info.title = text;
    extd_info.title_length = 30;
    extd_info.provider = NULL;

    filtered_list.cache_index = cache_index;
    filtered_list.num_services = EPGE_DVBSIM_MAX_NUM_SERVICES;

    filter.filter_mask = DVB_SERVICE_FILTER_MASK_FAVOURITE_GROUP;
    filter.fav_user_id_mask = USER_INFO_FAV_ID_ALL_MASK;

    printf ("\r\nInside ServiceDBManagerTask");
    while (1)
    {
        PrintInfo ();
        printf ("\r\n\r\nPrompt >>");
        c = getchar ();

        switch (c)
        {
        case 'a':
            printf ("\r\nKey A pressed");
            printf (" %d", SDBM_API_GetNumOfServices (SDBM_BATDB));
            break;

        case 'b':
            printf ("\r\nKey B pressed");

            SDBM_API_CreateFilteredList (&filtered_list, &filter, &sort_criteria, SDBM_BATDB);
            printf ("\r\n Maximum number of filtered services %d", filtered_list.num_services);
            for (i = 0; i < filtered_list.num_services; i++)
            {
                printf ("\r\n Filtered BAT Index at index: %d is %d", i, filtered_list.cache_index[i]);
            }
            break;

        case 'c':
            printf ("\r\n Key C pressed");
            printf ("\r\n Enter Index for which service info to be retrieved");
            scanf ("%d", &i);

            SDBM_API_GetLocatorByIndex (&locator, filtered_list.cache_index[i], SDBM_BATDB);
            SDBM_API_GetDVBServiceExtendedInfoByLocator (&extd_info, &locator, SDBM_BATDB);

            for (i = 0; i< extd_info.title_length; i++)
                printf ("\r\n Service Title is %c", extd_info.title[i]);
            break;

        case 'x':
            printf ("\r\nKey X pressed");
            return;

        default:
            break;
        }
    }
}

void CreateTestThread (void)
{
    OSAddTask(ServiceDBManagerTask, SDBMTESTTASK_PRIORITY, sdbmtest_stack, SDBMTESTSTACK_SIZE);
}

int sdbm_test_main (int argc, char **argv)
{
    (void) argc;
    (void) argv;

    CreateTestThread ();

    return 0;
}

