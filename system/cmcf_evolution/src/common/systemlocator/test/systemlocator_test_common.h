 /*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:
    SYSTEMLOCATOR test common functions

    Change History

    Date        Author      Description
    3/5/06      Andy Bolt   Initial version created
*/

#ifndef SYSTEMLOCATOR_TEST_COMMON_H_
#define SYSTEMLOCATOR_TEST_COMMON_H_

/* @Temporary change for porting */
#define startThreads(_X_,_Y_) testLifeCycle(_Y_)

/* @brief if thread issue, this bit mask is set */
#define TEST_THREAD_BIT_MASK 0x80000000UL

/* @brief Max number of threads supported */
#define TEST_MAX_NUM_THREADS 20U

/* @brief uri min integer string */
#define TEST_URI_MIN_NUM_STRING "1"

/* @brief uri max integer string */
#define TEST_URI_MAX_NUM_STRING    "FFFFFFFF"
#define TEST_URI_MAX_16_NUM_STRING "FFFF"

/* @brief uri min test string */
#define TEST_URI_MIN_STRING "X"

/* @brief uri min test check string */
#define TEST_URI_MIN_STRING_CHECK "X"

/* @brief test string pre-amble */
#define TEST_STRING_PREAMBLE     "ABCDEFGHIJKLM01234"

/* @brief test string post-amble */
#define TEST_STRING_POSTAMBLE    "56789nopqrstuvwxyz"

/* @brief uri max test string    "%  :  /  ?  #  [  ]  @  !  $  &  '  (  )  *  +  ,  ;  =  " */
#define TEST_STRING_RES_CHARS    "%25%3A%2F%3F%23%5B%5D%40%21%24%26%27%28%29%2A%2B%2C%3B%3D"

/* @brief uri max test string */
#define TEST_URI_MAX_STRING      TEST_STRING_PREAMBLE""TEST_STRING_RES_CHARS""TEST_STRING_POSTAMBLE

/* @brief uri max test check string */
#define TEST_URI_MAX_STRING_CHECK TEST_STRING_PREAMBLE"%:/?#[]@!$&'()*+,;="TEST_STRING_POSTAMBLE

/* Fix to add back defines that have been removed */

#ifndef SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID
#define SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID     SYSTEMLOCATOR_GENERATE_PROP_ID_I((SYSTEMLOCATOR_PROPID_MAX_NUM_PROPS+2U)) /**< channel object id */
#endif

#ifndef SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID
#define SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID  SYSTEMLOCATOR_GENERATE_PROP_ID_I((SYSTEMLOCATOR_PROPID_MAX_NUM_PROPS+3U)) /**< programme object id */
#endif

#ifndef SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID
#define SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID   SYSTEMLOCATOR_GENERATE_PROP_ID_I((SYSTEMLOCATOR_PROPID_MAX_NUM_PROPS+4U)) /**< schedule object id */
#endif

extern DIAG_LOG_uiSegmentId_t testDiagSegId;

/* @brief empty test locator definition */
#define NO_PROPERTIES   0U,\
                        NULL,\
                        NULL,\
                        {0U,\
                            {\
                                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,             false},\
                                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,              false},\
                                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,    false},\
                                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,         false},\
                                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,        false},\
                                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,       false},\
                                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,             false},\
                                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,             false},\
                                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},\
                                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,      false},\
                                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,  false},\
                                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID, false},\
                                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,        false},\
                                {SYSTEMLOCATOR_PROPID_I_PORT_ID,              false},\
                                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,  false},\
                                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,         false},\
                                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,          false},\
                                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,   false},\
                                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,            false},\
                                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,           false},\
                                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,          false},\
                                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,            false},\
                                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,       false},\
                                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,  false},\
                                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,            false},\
                                {SYSTEMLOCATOR_PROPID_S_FILE,                 false},\
                                {SYSTEMLOCATOR_PROPID_S_URI,                  false},\
                                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},\
                                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},\
                                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},\
                                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},\
                                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,            false},\
                                {SYSTEMLOCATOR_PROPID_I_BEM_OUTPUT_HANDLE,       false},\
                                {SYSTEMLOCATOR_PROPID_I_BEM_VIDEO_PLANE_HANDLE,  false},\
                                {SYSTEMLOCATOR_PROPID_I_BEM_AUDIO_TRACK_HANDLE,  false},\
                                {SYSTEMLOCATOR_PROPID_S_CRID_URI,                false},\
                                {SYSTEMLOCATOR_PROPID_S_IMI_URI,                 false},\
                                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,            false},\
                                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,     false},\
                                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,             false},\
                                {SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID,       false},\
                                {SYSTEMLOCATOR_PROPID_I_RANK_ID,                 false},\
                                {SYSTEMLOCATOR_PROPID_I_CONTENT_TYPE_ID,         false},\
                                {SYSTEMLOCATOR_PROPID_I_CONTENT_ID,              false},\
                                {SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID,   false},\
                                {SYSTEMLOCATOR_PROPID_S_PEER_CONNECTION_MANAGER, false},\
                                {SYSTEMLOCATOR_PROPID_S_CDS_ID,                  false}\
                            }\
                        }


/* @brief number of properties to test = numvber in SYSTLOCATOR.h + XSI2.h */
#define MAX_NUMBER_OF_PROPERTIES_TO_TEST    (SYSTEMLOCATOR_PROPID_MAX_NUM_PROPS  + 1U + 3U)

/* @brief description of test locator property */
typedef struct test_system_locator_property
{
    const SYSTEMLOCATOR_Propid     propertyID;    /**< expected property id */
    const bool                     propertyValid; /**< is this property valid for this locator? */
} TEST_SYSTEMLOCATOR_PROPERTY;

/* @brief description of test locator object */
typedef struct test_system_locator_object
{
    const uint8_t                       numberValidProps; /**< number of properties expected in object */
    const TEST_SYSTEMLOCATOR_PROPERTY   properties[MAX_NUMBER_OF_PROPERTIES_TO_TEST]; /**< pointer to an array of properties */
} TEST_SYSTEMLOCATOR_OBJECT;

/* @brief description of test locator entity */
typedef struct test_system_locator_entity
{
    const SYSTEMLOCATOR_Type         type;      /**< locator type */
    const bool                       typeValid; /**< is this object type valid? */
    const uint32_t                   requiredBufferSize; /**< size of required buffer for this locator */
    const uint32_t                   maxStringSize; /**< maximum size that a string can take for obj that contain a string */
    char *                     minUri;        /**< min uri */
    char *                     maxUri;        /**< max uri */
    const TEST_SYSTEMLOCATOR_OBJECT  object;    /**< test locator object */
} TEST_SYSTEMLOCATOR_ENTITY;

/* @brief Type of test to complete */
typedef enum
{
    TEST_TYPE_HANDLE_VALID_CREATE,
    TEST_TYPE_HANDLE_INVALID_CREATE,
    TEST_TYPE_HANDLE_VALID_PROP_SET,
    TEST_TYPE_HANDLE_INVALID_PROP_SET,
    TEST_TYPE_HANDLE_ILLEGAL_STRING_SET,
    TEST_HANDLE_TYPE_SERIALIZE,
    TEST_TYPE_HANDLE_SERIALIZE_INVALID_BUFFER,
    TEST_TYPE_HANDLE_CLONE_COMPARE,
    TEST_TYPE_BUFFER_INIT,
    TEST_TYPE_BUFFER_BAD_INIT,
    TEST_TYPE_BUFFER_GET_PROT_TYPE,
    TEST_TYPE_BUFFER_VALID_PROP_SET,
    TEST_TYPE_BUFFER_INVALID_PROP_SET,
    TEST_TYPE_BUFFER_TO_HANDLE_TO_BUFFER,
    TEST_TYPE_URI_VALID_HANDLE_CREATE,
    TEST_TYPE_URI_INVALID_HANDLE_CREATE
} TEST_TYPE;

/* @brief type of locator */
typedef enum
{
    TEST_LOCATOR_HANDLE,
    TEST_LOCATOR_BUFFER,
    TEST_LOCATOR_URI
} TEST_LOCATOR_TYPE;

/* @brief direction of test count increments */
typedef enum
{
    TEST_INCREMENT,
    TEST_DECREMENT,
    TEST_ODD_EVEN,
    TEST_EVEN_ODD
} TEST_COUNT_DIRECTION;

/* @brief type of uri */
typedef enum
{
    TEST_MIN_URI,
    TEST_MAX_URI
} TEST_URI_TYPE;

/* @brief locator test parameters */
typedef struct
{
    TEST_LOCATOR_TYPE locatorType;
    SYSTEMLOCATOR_Handle locator;
    TEST_COUNT_DIRECTION countDirection;
} TEST_LOCATOR_PARAM;

/* @brief params carried in to testLifeCycle */
typedef struct
{
    int  threadId;
    uint32_t  numRecordToCreate;
    TEST_TYPE testType;
    SYSTEMLOCATOR_Protocol protocol;
    const TEST_SYSTEMLOCATOR_ENTITY * pEntityList;
    uint8_t   numberOfEntities;
} threadParam;

/* @ brief Initialise the test suite
   @ return 0 if ok, 1 if error
*/
int TEST_InitTestHarness(void);

/* @ brief Initialise the system locator
   @ return 0 if ok, 1 if error
*/
int TEST_InitSystemLocator(void);

/*
 * @brief Retrieve test diagnostics segment id
 * @return Diag seg id
 */
DIAG_LOG_uiSegmentId_t TEST_GetDiagSegId(void);

/*
 * @brief test life cycle
 * @param[in] param thread parameters for this test
 */
int testLifeCycle(threadParam* param);
#if USE_START_THREAD_IN_EVOLUTION /*Temporary change for Porting*/
/*
 * @brief start test threads
 * @param[in] numberThreadsToCreate number of threads to create
 * @param[in] param thread parameters for this test
 */
uint32_t startThreads(uint8_t numberThreadsToCreate, threadParam * param);
#endif /*USE_START_THREAD_IN_EVOLUTION */

/*
 * @brief check object creation function
 * @param[in] param Thread parameters
 */
int CheckHandleValidCreation(const threadParam * pParam);

/*
 * @brief check invalid object creation function
 * @param[in] param Thread parameters
 */
int CheckHandleInvalidCreation(const threadParam * pParam);

/*
 * @brief check set/get for valid properties
 * @param[in] param Thread parameters
 */
int CheckHandleIllegalStringSet(const threadParam * pParam);

/*
 * @brief check serialize/deserialize functions
 * @param[in] param Thread parameters
 */
int CheckSerializeDeserialize(const threadParam * pParam);


#endif /* SYSTEMLOCATOR_TEST_COMMON_H_ */

