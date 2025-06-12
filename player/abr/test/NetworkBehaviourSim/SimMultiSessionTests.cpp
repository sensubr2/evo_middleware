/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "GtestHelper.h"
#include "gmock/gmock.h"

#include "SimOptions.h"

#include "AsyncNetworkFacingBase.h"
#include "AsyncNetworkFacingTestHelper.h"
#include "AsyncCallbackHelper.h"

#include "SimEvents.h"

using namespace abr;
using namespace abr::test;

/// function to report the passage of simulated time
extern void consoleClockTick(AbsoluteTimeValue now);

/// Uses configuration loaded from ini file for session config
struct SimClientStruct : ConfigStruct {
    const size_t m_id;

    SimClientStruct(size_t id) : ConfigStruct(), m_id(id) {
        ConfigOptions::get().setupConfig(config);
    }

    virtual ABR_SESSION getSession() const {
        return reinterpret_cast<ABR_SESSION>(0x100 + m_id);
    }
};

/// Helper that ensures test singleton is set correctly while it is in scope
struct GuardAsyncTestSingleton : private porting::noncopyable
{
    GuardAsyncTestSingleton(IAsyncTestSingleton* test) {
        SetAsyncTestSingleton(test);
    }
    ~GuardAsyncTestSingleton() {
        SetAsyncTestSingleton(NULL);
    }
};

/**
 * Main code for multi-session tests and simulations
 * Provides runTest() function to step the simulation repeatedly
 * Switches between sessions rapidly to appear as if they are running in parallel
 */
class NetworkFacingMultiClientSim
    : public ::testing::Test
    , public LoggingEventExecutor
{
    MockTestCallbacks m_testCallbacks;
    AsyncWebServer m_webServer;

    /**
     * Single client session for multi-client simulation
     * Handles logic for simulating events for a single session
     * Wraps AsyncNetworkFacingBase with calls that set up the current client as active
     */
    class MultiClient
        : public SimClientStruct
        , public AsyncNetworkFacingBase
    {
        MockTestCallbacks& m_testCallbacks;
        AsyncWebServer& m_webServer;
    public:
        MultiClient(size_t id, MockTestCallbacks& callbacks, AsyncWebServer& webServer, EventExecutor& eventExecutor);
        ~MultiClient();

        virtual void SetUp();
        virtual void TearDown(EventExecutor& eventExecutor);

        virtual void addBackgroundActivity(BackgroundActivity::Ptr ba);

        bool isTimeoutReached(const AbsoluteTimeValue now);
        bool isComplete();

        void beforeRun(EventExecutor& executor);
        void afterRun(EventExecutor& executor);

        void step(const AbsoluteTimeValue now, EventExecutor& executor);
        void executeEvents(EventExecutor& executor);
        void stepWebServer(AsyncWebServer& webServer, int numDownloads, EventExecutor& executor);

        virtual void TestBody();
        virtual void runTest();
        virtual void step();
    };

    typedef porting::vector<porting::shared_ptr<MultiClient> > ClientList;
    ClientList m_clients;

    bool isComplete();
public:
    NetworkFacingMultiClientSim() 
        : ::testing::Test()
        , LoggingEventExecutor()
        , m_webServer(this, &m_testCallbacks)
    {
        using namespace ::testing;
        // We are going to get lots of chunkReceived calls (hopefully)
        EXPECT_CALL(m_testCallbacks, chunkReceived(_, _, _, _)).Times(AnyNumber());
        // Ensure there is a default implementation if test forgets to provide one
        ON_CALL(m_testCallbacks, expectedDownload(_, _, _)).WillByDefault(Return(Bad));
    }

    virtual ~NetworkFacingMultiClientSim() {}

    /// @returns reference to fake WebSever, allowing urls to be added
    WebServerBase& WebServer() { return m_webServer; }
    /// @returns mock test callbacks, allowing expectations to be set
    MockTestCallbacks& MockTest() { return m_testCallbacks; }
    /// @returns reference to event queue, allowing events to be queued
    EventExecutor& Expectation() { return *this; }

    /// @see AsyncNetworkFacingBase::addBackgroundActivity
    virtual void addBackgroundActivity(BackgroundActivity::Ptr ba);

    /// Sets up the test fixture.
    virtual void SetUp();

    /// Tears down the test fixture.
    virtual void TearDown();

    /**
     * Adds a client to the list of client sessions
     * @returns (size_t)-1 if adding a client fails, or the id for the newly added client
     */
    size_t addClient();

    /**
     * @param id Client identifier
     * @returns base pointer for the client, or NULL
     */
    abr::test::AsyncNetworkFacingBase* const getClient(size_t id);
    /**
     * @returns number of configured clients, valid IDs are 0 to numClients()-1
     */
    size_t numClients() const;

    /**
     * Runs main test loop, multiplexes multiple client sessions
     */
    void runTest();

    /// @see AsyncNetworkFacingBase::SetTestTimeout
    void SetTestTimeout(AbsoluteTimeValue timeout);
    /// @see AsyncNetworkFacingBase::SetOnTickFunc
    void SetOnTickFunc(AsyncNetworkFacingBase::OnTickFunc func);
    /// @see AsyncNetworkFacingBase::SetTestAssetType
    void SetTestAssetType(AssetType type);
};

NetworkFacingMultiClientSim::MultiClient::MultiClient(size_t id, MockTestCallbacks& callbacks, AsyncWebServer& webServer, EventExecutor& eventExecutor)
    : SimClientStruct(id)
    , AsyncNetworkFacingBase(*this, eventExecutor)
    , m_testCallbacks(callbacks)
    , m_webServer(webServer)
{}

NetworkFacingMultiClientSim::MultiClient::~MultiClient() {}

void NetworkFacingMultiClientSim::MultiClient::runTest() {
    LOG_ASSERT_ALWAYS("Do not call this");
}
void NetworkFacingMultiClientSim::MultiClient::step() {
    LOG_ASSERT_ALWAYS("Do not call this");
}
void NetworkFacingMultiClientSim::MultiClient::TestBody() {
    LOG_ASSERT_ALWAYS("Do not call this");
};


void NetworkFacingMultiClientSim::MultiClient::addBackgroundActivity(BackgroundActivity::Ptr ba) {
    GuardAsyncTestSingleton testSingleton(this);
    AsyncNetworkFacingBase::addBackgroundActivity(ba);
}

void NetworkFacingMultiClientSim::addBackgroundActivity(BackgroundActivity::Ptr ba) {
    for (ClientList::iterator client = m_clients.begin(); client != m_clients.end(); ++client) {
        (*client)->addBackgroundActivity(ba);
    }
}

void NetworkFacingMultiClientSim::MultiClient::SetUp() {
    GuardAsyncTestSingleton testSingleton(this);
    AsyncNetworkFacingBase::SetUp(m_webServer);
}

void NetworkFacingMultiClientSim::SetUp() {
    // does nothing, clients are set up when they are added with addClient
}

size_t NetworkFacingMultiClientSim::addClient() {
    // since the session handle is logged in hex, session handles 0x100, 0x101,... 0x109 are easy to generate in runSim batch file
    // if you need more than 10 active sessions, 1. what are you doing? and 2. update logging output or batch file to aid parsing
    if (m_clients.size() < 10) {
        size_t entry = m_clients.size();
        ABR_SESSION id = reinterpret_cast<ABR_SESSION>(0x100 + entry);
        SessionLogGuard logGuard(id, "addClient");
        m_webServer.setActiveClient(entry);
        EventExecutor::setActiveClient(entry);
        m_clients.push_back(porting::shared_ptr<MultiClient>(new MultiClient(entry, m_testCallbacks, m_webServer, *this)));
        m_clients[entry]->SetUp();
        return entry;
    } else {
        return -1;
    }
}

void NetworkFacingMultiClientSim::MultiClient::TearDown(EventExecutor& eventExecutor) {
    GuardAsyncTestSingleton testSingleton(this);
    AsyncNetworkFacingBase::TearDown(eventExecutor);
}

void NetworkFacingMultiClientSim::TearDown() {
    for (ClientList::iterator client = m_clients.begin(); client != m_clients.end(); ++client) {
        (*client)->TearDown(*this);
    }
    m_clients.clear();
}

abr::test::AsyncNetworkFacingBase* const NetworkFacingMultiClientSim::getClient(size_t id) {
    if (id < m_clients.size()) {
        return &(*m_clients[id]);
    }
    return NULL;
}

size_t NetworkFacingMultiClientSim::numClients() const {
    return m_clients.size();
}

bool NetworkFacingMultiClientSim::MultiClient::isComplete() { return AsyncNetworkFacingBase::isComplete(); }

bool NetworkFacingMultiClientSim::isComplete() {
    bool finished = true;
    for (ClientList::iterator client = m_clients.begin(); client != m_clients.end(); ++client) {
        if (!(*client)->isComplete()) {
            finished = false;
            break;
        }
    }
    return finished;
}

bool NetworkFacingMultiClientSim::MultiClient::isTimeoutReached(const AbsoluteTimeValue now) { return AsyncNetworkFacingBase::isTimeoutReached(now); }


void NetworkFacingMultiClientSim::MultiClient::beforeRun(EventExecutor& executor) {
    SessionLogGuard logGuard(getSession());
    GuardAsyncTestSingleton testSingleton(this);
    executor.setActiveClient(m_id);

    AsyncNetworkFacingBase::beforeRun();
}

void NetworkFacingMultiClientSim::MultiClient::afterRun(EventExecutor& executor) {
    SessionLogGuard logGuard(getSession());
    GuardAsyncTestSingleton testSingleton(this);
    executor.setActiveClient(m_id);

    AsyncNetworkFacingBase::afterRun();
    ::testing::Mock::VerifyAndClearExpectations(&m_testCallbacks);
}

void NetworkFacingMultiClientSim::MultiClient::step(const AbsoluteTimeValue now, EventExecutor& executor) {
    SessionLogGuard logGuard(getSession());
    GuardAsyncTestSingleton testSingleton(this);
    executor.setActiveClient(m_id);

    AsyncNetworkFacingBase::step(now, m_testCallbacks);
}

void NetworkFacingMultiClientSim::MultiClient::executeEvents(EventExecutor& executor) {
    SessionLogGuard logGuard(getSession());
    GuardAsyncTestSingleton testSingleton(this);
    executor.setActiveClient(m_id);

    executor.executeEvents();
}

void NetworkFacingMultiClientSim::MultiClient::stepWebServer(AsyncWebServer& webServer, int numDownloads, EventExecutor& executor) {
    SessionLogGuard logGuard(getSession());
    GuardAsyncTestSingleton testSingleton(this);
    executor.setActiveClient(m_id);

    webServer.stepClient(m_id, numDownloads);
}

void NetworkFacingMultiClientSim::runTest() {
    for (ClientList::iterator client = m_clients.begin(); client != m_clients.end(); ++client) {
        (*client)->beforeRun(*this);
    }
    while (!isComplete()) {
        for (ClientList::iterator client = m_clients.begin(); client != m_clients.end(); ++client) {
            ASSERT_NO_FATAL_FAILURE((*client)->executeEvents(*this));
        }

        EventExecutor::step();
        int numDownloads = m_webServer.beginStep();
        if (numDownloads > 0) {
            for (ClientList::iterator client = m_clients.begin(); client != m_clients.end(); ++client) {
                (*client)->stepWebServer(m_webServer, numDownloads, *this);
            }
        }
        const AbsoluteTimeValue now = EventExecutor::get();
        for (ClientList::iterator client = m_clients.begin(); client != m_clients.end(); ++client) {
            (*client)->step(now, *this);

            if ((*client)->isTimeoutReached(now)) {
                LOG_MILESTONE("Test timeout reached");
                break;
            }
        }
    }
    for (ClientList::iterator client = m_clients.begin(); client != m_clients.end(); ++client) {
        (*client)->afterRun(*this);
    }
}

void NetworkFacingMultiClientSim::SetTestTimeout(AbsoluteTimeValue timeout) {
    for (size_t id = 0; id < numClients(); ++id) {
        EventExecutor::setActiveClient(id);
        m_clients[id]->SetTestTimeout(timeout);
    }
}
void NetworkFacingMultiClientSim::SetOnTickFunc(AsyncNetworkFacingBase::OnTickFunc func) {
    // only wire up the first client tick function to avoid repeated logs
    EventExecutor::setActiveClient(0);
    m_clients[0]->SetOnTickFunc(func);
}
void NetworkFacingMultiClientSim::SetTestAssetType(AssetType type) {
    for (size_t id = 0; id < numClients(); ++id) {
        EventExecutor::setActiveClient(id);
        m_clients[id]->SetTestAssetType(type);
    }
}

TEST_F(NetworkFacingMultiClientSim, Test) {

    if (ConfigOptions::get().option().bandwidthStrategy == ABR_STRATEGY_COOPERATIVE) {
        TestSetPandaSettings(PANDA_APPLY_VOD, ConfigOptions::get().option().pandaSettingsVod);
        TestSetPandaSettings(PANDA_APPLY_LIVE, ConfigOptions::get().option().pandaSettingsLive);
    }

    for (int i = 0; i < ConfigOptions::get().getNumberOfClients(); ++i) {
        ASSERT_NE(addClient(), static_cast<size_t>(-1));
    }

    SetOnTickFunc(consoleClockTick); // wire up tick function to simulation logger

    LOG_MILESTONE("Starting Multi-Client " + (ConfigOptions::get().option().testType == ABR_ASSET_TYPE_VOD ? "VOD" : "Live") + " Simulation");
    // Live test ends when timeout reached, without failing the test
    SetTestTimeout(999999999);
    SetTestAssetType(ConfigOptions::get().option().contentType);

    for (size_t id = 0; id < numClients(); ++id) {
        EventExecutor::setActiveClient(id);
        if (ConfigOptions::get().option().stopSimulationAfter > 0) {
            Expectation() << At(ConfigOptions::get().option().stopSimulationAfter) << EndTest(getClient(id));
        } else {
            Expectation() << At(ConfigOptions::get().option().testTimeout) << EndTest(getClient(id));
        }
    }

    if (ConfigOptions::get().option().previousSessionBandwidth > 0) {
        // Restore previous session before test starts
        for (size_t id = 0; id < numClients(); ++id) {
            EventExecutor::setActiveClient(id);
            Expectation() << At(0) << RestoreSession(getClient(id), ConfigOptions::get().option().previousSessionBandwidth);
        }
    }

    const DurationMs baseOffset = ConfigOptions::get().option().timeOffset;
    const DurationMs stride = ConfigOptions::get().option().nextClientTimeOffset;
    EventExecutor::setActiveClient(0);
    ConfigOptions::get().setupTestNetwork(WebServer(), Expectation());
    for (size_t id = 0; id < numClients(); ++id) {
        EventExecutor::setActiveClient(id);
        ConfigOptions::get().setBaseUri("http://test/" + porting::lexical_cast<porting::string>(id) + "/");
        ConfigOptions::get().setTimeOffset(baseOffset + id * stride);
        ConfigOptions::get().setupTestAfterNetwork(WebServer(), Expectation(), MockTest(), getClient(id)->MockCallback());
    }
    
    runTest();
}
