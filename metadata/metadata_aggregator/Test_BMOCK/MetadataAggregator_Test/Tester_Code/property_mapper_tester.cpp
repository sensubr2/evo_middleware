#include "stdafx.h"
#include <bmock/bmock.hpp>

#include "systemlocator.h"
#include "systemstring.h"
#include "systemtime.h"
#include "systemutil_xml.h"
#include "data_util_api.h"
#include "navt_port.h"
#include "navtools.h"
#include "magtype.h"
#include "ma_db_api.h"
#include "pcdbif.h"

using namespace bmock;
using namespace std;

extern "C" DATA_UTIL_STATUS Convert_Util_Prop_To_Nav_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                               NAVT_REQ_PROPERTY_TYPE *nav_prop_id);
extern "C" DATA_UTIL_STATUS Convert_Util_Prop_To_Ma_Db_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                              MA_DB_PROPERTY_ID *ma_db_prop_id);
extern "C" DATA_UTIL_STATUS Convert_Util_Prop_To_PCDB_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                              PCDB_PROP *pcdb_prop_id);
extern "C" DATA_UTIL_STATUS Convert_Nav_Prop_To_Util_Prop(NAVT_REQ_PROPERTY_TYPE nav_prop_id,
                                            DATA_PROPERTY_ID *data_util_prop_id);
extern "C" DATA_UTIL_STATUS Convert_Ma_Db_PropTo_Util_Prop(MA_DB_PROPERTY_ID ma_db_prop_id,
                                             DATA_PROPERTY_ID *data_util_prop_id);
extern "C" DATA_UTIL_STATUS Convert_Pcdb_Prop_To_Util_Prop(PCDB_PROP pcdb_prop_id,
                                                DATA_PROPERTY_ID *data_util_prop_id);

struct property_mapper_tester
{
    DATA_PROPERTY_ID data_util_prop_id;
    NAVT_REQ_PROPERTY_TYPE nav_tools_prop_id;
    PCDB_PROP pcdb_property;
    MA_DB_PROPERTY_ID  ma_db_prop_id;
    DATA_UTIL_STATUS ret_status;
    property_mapper_tester()
    {
        data_util_prop_id = DATA_UTIL_PROPERTY_UNDEFINED;
        pcdb_property = E_PCDB_PROP_UNDEF;
        ma_db_prop_id = MA_DB_PROPERTY_UNDEF;
    }
};

BMOCK_TEST(property_mapper_tester, test_pcdb_property_map)
{
    data_util_prop_id = DATA_UTIL_PROPERTY_LOCATOR_EVENT;

    ret_status = Convert_Util_Prop_To_PCDB_Prop(data_util_prop_id, &pcdb_property);
    BOOST_CHECK_EQUAL(ret_status, DATA_UTIL_STATUS_OK);
    BOOST_CHECK_EQUAL(pcdb_property, E_PCDB_PROP_LOCATOR_EVENT);

    ret_status = Convert_Pcdb_Prop_To_Util_Prop(pcdb_property, &data_util_prop_id);
    BOOST_CHECK_EQUAL(ret_status, DATA_UTIL_STATUS_OK);
    BOOST_CHECK_EQUAL(data_util_prop_id, DATA_UTIL_PROPERTY_LOCATOR_EVENT);

}

BMOCK_TEST(property_mapper_tester, test_nav_property_map)
{
    data_util_prop_id = DATA_UTIL_PROPERTY_LOCATOR_EVENT;

    ret_status = Convert_Util_Prop_To_Nav_Prop(data_util_prop_id, &nav_tools_prop_id);
    BOOST_CHECK_EQUAL(ret_status, DATA_UTIL_STATUS_OK);
    BOOST_CHECK_EQUAL(nav_tools_prop_id, PARAM_TYPE_PROGRAM_ID);

    ret_status = Convert_Nav_Prop_To_Util_Prop(nav_tools_prop_id, &data_util_prop_id);
    BOOST_CHECK_EQUAL(ret_status, DATA_UTIL_STATUS_OK);
    BOOST_CHECK_EQUAL(data_util_prop_id, DATA_UTIL_PROPERTY_LOCATOR_EVENT);

}

BMOCK_TEST(property_mapper_tester, test_ma_db_property_map)
{
    data_util_prop_id = DATA_UTIL_PROPERTY_LOCATOR_EVENT;

    ret_status = Convert_Util_Prop_To_Ma_Db_Prop(data_util_prop_id, &ma_db_prop_id);
    BOOST_CHECK_EQUAL(ret_status, DATA_UTIL_STATUS_OK);
    BOOST_CHECK_EQUAL(ma_db_prop_id, MA_DB_PROPERTY_EVENT_REF);

    ret_status = Convert_Ma_Db_PropTo_Util_Prop(ma_db_prop_id, &data_util_prop_id);
    BOOST_CHECK_EQUAL(ret_status, DATA_UTIL_STATUS_OK);
    BOOST_CHECK_EQUAL(data_util_prop_id, DATA_UTIL_PROPERTY_LOCATOR_EVENT);

}