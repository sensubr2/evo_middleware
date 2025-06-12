#ifndef TESTERUTILS_H_
#define TESTERUTILS_H_

#include "ClockProvider.h"
#include "ThreadObject.h"
#include "AbrCommon.h"
#include "StreamPcrDrivenPts.h"
#include "udpsender.h"
#include "WorkThread.h"

#ifndef WIN32
#define MAX_PATH 1024
#endif

template<typename T>
class AsynchronousCall : private abr::ThreadObject<AsynchronousCall<T> > {
public:
  virtual ~AsynchronousCall() {
      // We must ensure the thread handle is cleaned up / closed before we are destroyed
      // detach will cleanup
      this->detach();
  }

  template<typename T1>
  static void makeCall(T1 p1) {
    doMakeCall(new T(p1));
  }

  template<typename T1, typename T2>
  static void makeCall(T1 p1, T2 p2) {
    doMakeCall(new T(p1, p2));
  }

  template<typename T1, typename T2, typename T3, typename T4>
  static void makeCall(T1 p1, T2 p2, T3 p3, T4 p4) {
    doMakeCall(new T(p1, p2, p3, p4));
  }

  void operator()() {
    this->exec();
    this->suicideButNicely();
 }

private:
  static void doMakeCall(T *p) {
    p->takeOwnership();
  }

  void takeOwnership() {
    abr::ThreadObject<AsynchronousCall<T> >::start(*this);
    abr::ThreadObject<AsynchronousCall<T> >::detach();
    abr::porting::mutex::scoped_lock l(m_callIsMoribund);
    m_moribund = true;
    m_condMoribund.notify_one();
  }

  virtual void exec() = 0;

  void suicideButNicely() {
      {
          abr::porting::mutex::scoped_lock l(m_callIsMoribund);
          m_condMoribund.wait(l, abr::porting::make_until_true(m_moribund));
      }
      delete this;
  }

  abr::porting::mutex m_callIsMoribund;
  abr::porting::condition m_condMoribund;
  Primitive<bool, false> m_moribund;
};

class AsyncAbrStop : public AsynchronousCall<AsyncAbrStop> {
public:
    AsyncAbrStop(ABR_SESSION s, const int mode) : m_session(s), m_mode(mode) {
    }

private:
    virtual void exec() {
        AbrStop(m_session, m_mode);
    }

    ABR_SESSION m_session;
    const int m_mode;
};

class AsyncAbrHandleDecoderUnderflow : public AsynchronousCall<AsyncAbrHandleDecoderUnderflow> {
public:
    AsyncAbrHandleDecoderUnderflow(ABR_SESSION s) : m_session(s) {
    }

private:
    virtual void exec() {
        AbrHandleDecoderUnderflow(m_session);
    }

    ABR_SESSION m_session;
};

struct EventQueuer : public BufferLevelChangeListener {
    EventQueuer() : m_sc(0) {}

    virtual void handleBufferLevelChange(const int newBufferLevelMs) {
        m_bufferLevelMs = newBufferLevelMs;
        checkEvents();
    }

    void setAbrSession(ABR_SESSION s) {
        m_session = s;
    }

    void stopOnEmptyBuffer() {
        m_stopOnEmptyBuffer = true;
        checkEvents();
    }

private:
    void checkEvents() {
        if (m_bufferLevelMs == 0 && m_stopOnEmptyBuffer) {
            AsynchronousCall<AsyncAbrStop>::makeCall(m_session, ABR_STOP_DELIVERY);
            m_stopOnEmptyBuffer = false;
        } else if ((!m_firstTime.isDefault()) && ((m_sc.get() - m_firstTime) > 500) && (m_bufferLevelMs == 0)) {
            AsynchronousCall<AsyncAbrHandleDecoderUnderflow>::makeCall(m_session);
        }
        if (m_firstTime.isDefault()) {
            m_firstTime = m_sc.get();
        }
    }

    ABR_SESSION m_session;
    abr::SystemCounter m_sc;
    Primitive<AbsoluteTimeValue, -1> m_firstTime;
    Primitive<int> m_bufferLevelMs;
    Primitive<bool> m_stopOnEmptyBuffer;
};

void localiseBuffer(unsigned char *const dataBuffer, const unsigned long dataLength, const unsigned char xorValue);

class PositionChecker : private abr::ThreadObject<PositionChecker>
{
    abr::porting::mutex m_condMutex;
    abr::porting::condition m_condVar;
    Primitive<bool> m_signalledToStop;
    Primitive<bool> m_stopped;
    ABR_SESSION m_session;
public:
    PositionChecker(ABR_SESSION session);

    ~PositionChecker();

    void stop();

    void operator()();
};

void interruptHandler(int s);

void parseDecryptKey(const std::string& keyStr, std::vector<byte>& key);

/**
 * Decryption based on the ABR_CENC structure.
 * This only supports synchronous decryption.
 */
class CencDecrypt {
    ABR_SESSION m_session;
    ABR_CENC* m_cenc;
    unsigned long m_cencCount;
    ABR_TS_PACKET_PAYLOAD_PORTION* m_data;
    unsigned long m_dataLength;
public:
    CencDecrypt(ABR_SESSION s, ABR_CENC* cenc, unsigned long cencCount, ABR_TS_PACKET_PAYLOAD_PORTION* data, unsigned long dataLength)
        : m_session(s)
        , m_cenc(cenc)
        , m_cencCount(cencCount)
        , m_data(data)
        , m_dataLength(dataLength) {}

    ~CencDecrypt() {}

    void decrypt();
};

class AsyncOperation
{
protected:
    ABR_SESSION m_session;
public:
    AsyncOperation(ABR_SESSION s)
        : m_session(s)
    {}
    virtual ~AsyncOperation() {}
    virtual void operator()() = 0;
};

/**
 * class to run async preprocess
 */
class AsyncDecrypt : public AsyncOperation
{
    ABR_PREPROCESS_INFO m_preprocessInfo;
    unsigned char *m_dataBuffer;
    unsigned long m_dataLength;
    const unsigned long m_startTime;
    bool m_ctrModeDecryption;
    bool m_clearContent;

    unsigned char m_inIV[16];
    unsigned char m_outIV[16];

    std::vector<unsigned char> m_keyId;
    std::string m_keyUri;
#ifdef ABR_INTERNAL_DRM_HANDLING
    // define nothing (Didn't use #ifndef for the consistency)
#else
    /// Copy of the DRM metadata;
    std::vector<std::string> m_hlsKeyTags;
    std::string m_hlsCsmLicense;
    std::string m_cencAlgorithm;
    std::vector< std::vector<unsigned char> > m_dashPssh;
#endif
    // tracks value used for each chunk - assumes audio and video are not interleaved!
    Primitive<unsigned char, 1> nextXorPreprocessValue;
public:
    AsyncDecrypt(ABR_SESSION s,
        const ABR_PREPROCESS_INFO *const preProcessInfo,
        unsigned char *const dataBuffer,
        const unsigned long dataLength);
    ~AsyncDecrypt();
    void operator()();
};

/**
 * class to simulate async license acquisition
 */
class AsyncLicense : public AsyncOperation
{
    struct info {
        std::vector< std::vector<unsigned char> > keyId;
        std::vector< std::vector<unsigned char> > pssh;
    };
    std::map<int, info> streamToInfo;
public:
    AsyncLicense(ABR_SESSION s,
        const ABR_PREPROCESS_INFO *const preProcessInfo,
        int numberOfPreProcessInfo);
    ~AsyncLicense();
    void operator()();
};

#ifdef WIN32
#define FOREGROUND_YELLOW  (FOREGROUND_RED | FOREGROUND_GREEN) 
#define FOREGROUND_MAGENTA (FOREGROUND_RED | FOREGROUND_BLUE)
#define FOREGROUND_CYAN    (FOREGROUND_GREEN | FOREGROUND_BLUE)
#define FOREGROUND_WHITE   (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)
#else
enum {
    FOREGROUND_RED = 31,
    FOREGROUND_GREEN = 32,
    FOREGROUND_YELLOW = 33,
    FOREGROUND_BLUE = 34,
    FOREGROUND_MAGENTA = 35,
    FOREGROUND_CYAN = 36,
    FOREGROUND_WHITE = 37,
    FOREGROUND_INTENSITY = 128
};
#endif

struct ColorOutput
{
    ColorOutput(int color)
    {
#ifdef WIN32
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), static_cast<WORD>(color));
#else
        if (color & FOREGROUND_INTENSITY) {
            std::cout << "\033[1;" << (color & ~FOREGROUND_INTENSITY) << "m";
        }
        else {
            std::cout << "\033[0;" << color << "m";
        }
#endif
    }
    ~ColorOutput() {
#ifdef WIN32
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), FOREGROUND_WHITE | FOREGROUND_INTENSITY);
#else
        std::cout << "\033[0m";
#endif
    }
};

//sampling frequencies (N.B. 7350 is only in MP4)
static const unsigned long frequencies[] = {
    96000, 88200, 64000, 48000, 44100, 32000, 24000, 22050, 16000, 12000, 11025, 8000, 7350
};

static const char *const levels[][6] = {
    {
        "   ERROR",
        "    WARN",
        "     MIL",
        "     MSG",
        "   TRACE",
        "     UNK"
    },
    {
        "ERROR(P)",
        " WARN(P)",
        "  MIL(P)",
        "  MSG(P)",
        "TRACE(P)",
        "  UNK(P)"
    },
};

abr::porting::string deliveryModeString(const ABR_DELIVERY_MODE status);
int getLogColor(int logLevel);

// thread for decrypting buffers asynchronously
extern abr::WorkThread<abr::WorkQueue<abr::porting::shared_ptr<AsyncOperation> > > _asyncDecryptThread;
extern abr::porting::mutex _decryptMutex;


#endif /* TESTERUTILS_H_ */
