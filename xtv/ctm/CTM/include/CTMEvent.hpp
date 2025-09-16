#ifndef _INCLUDE_CTMEVENT_HPP_
#define _INCLUDE_CTMEVENT_HPP_

#include <Singleton.hpp>
#include <OutStream.hpp>
#include <InStream.hpp>
//#include "ImpExpAdapter.hpp"

#ifdef _FILE_NAME_
#undef _FILE_NAME_
#endif /* _FILE_NAME_ */

/* This header file uses the file-name var that is defined in the cpp file that includes it, to prevent duplicate definitions */
//XDEBUG_DEFINE_FILE("CTMEvent.hpp", CTM_FT)

namespace NDS_NS {
    InStream& operator>>(InStream& is, CTM_CONTENT_TYPE& type);
    InStream& operator>>(InStream& is, FT_STATUS& status);
	InStream& operator>>(InStream& is, CTM_NS::CTMListener*& l);
	InStream& operator>>(InStream& is, IMPEXP_CALLBACK_EVENT& l);
	OutStream& operator<<(OutStream& is, CTM_CONTENT_TYPE type);
	OutStream& operator<<(OutStream& is, FT_STATUS status);
	OutStream& operator<<(OutStream& is, CTM_NS::CTMListener*);
	OutStream& operator<<(OutStream& is, IMPEXP_CALLBACK_EVENT l);
}

#include <Tuple.hpp>


#include "Event.hpp"
#include "CTM.hpp"

namespace CTM_NS {

    using namespace NDS_NS;
    
    enum CTMOpcode {				
		CTM_DOWNLOAD_OPCODE = 16,
		CTM_ADD_STATE_LISTENER_OPCODE,
		CTM_ADD_PROGRESS_LISTENER_OPCODE,
		CTM_REMOVE_STATE_LISTENER_OPCODE,
		CTM_REMOVE_PROGRESS_LISTENER_OPCODE,
		CTM_CLOSE_OPCODE,
		CTM_ABORT_OPCODE,
		CTM_STOP_OPCODE,
		CTM_STOPPED_OPCODE,
		CTM_STARTED_OPCODE,
		CTM_PROGRESS_OPCODE,
		CTM_COMPLETE_OPCODE,
		CTM_FAILURE_OPCODE,
		CTM_IMPEXP_CALLBACK_OPCODE,
		CTM_IMPEXP_ABORT_COMPLETE_OPCODE,
		CTM_IMPEXP_SET_PROGRESS_THRESHOLD_OPCODE
	};

    ///////////////////////////////////////////////////////////
#ifdef _MSC_VER
	template <typename Traits, class Payload_ = Traits::Payload>
    class CTMEventBase : public Event {
    public:
		typedef Payload_ Payload;
#else
    template <typename Traits>
    class CTMEventBase : public Event {
    public:
		typedef typename Traits::Payload Payload;
#endif
        bool enqueue(CTM_SESSION_HANDLE session, Payload& p) {
			XDEBUG_DEFINE_FUNC(CTMEventBase::enqueue)
            char msg[Queue::MAX_MSG_LENGTH_SIZE];
            OutStream s(msg, Queue::MAX_MSG_LENGTH_SIZE);
            s << (char)Traits::OPCODE << session << p;
			XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "enqueue Opcode 0x%x session 0x%x", (char)Traits::OPCODE, session);
            getQueue()->postMsg(msg, s.pos());
            return true;
        }

        bool call(char* msg) {
			XDEBUG_DEFINE_FUNC(CTMEventBase::call)
            unsigned char opcode;
            CTM_SESSION_HANDLE session;
            typename Traits::Payload p;
            InStream s(msg, Queue::MAX_MSG_LENGTH_SIZE);
            s >> opcode >> session >> p;
			XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "call opcode 0x%x session 0x%x", opcode, session);
            Traits::execute((CTMSessionProxy*)CTM::getInstance()->getSessionByHandle(session), p);
            return true;
        }
    protected:
		CTMEventBase() {}
        virtual Queue* getQueue() {
            return CTM::getInstance()->getQueue();
        }
    };
    /////////////////////////////////////////////////////////////
    class DownloadEventTraits {
    public:
		enum {OPCODE = CTM_DOWNLOAD_OPCODE};
        typedef CTM_CONTENT_TYPE Payload;
        static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
            sessionProxy->getAsset()->download(p);
        }
    private:
        DownloadEventTraits() {}
    };

    typedef Singleton< CTMEventBase<DownloadEventTraits> > CTMDownloadEvent;
    
    //////////////////////////////////////////////////////////////////////////
	class ProgressEventTraits {
	public:
		enum {OPCODE = CTM_PROGRESS_OPCODE};
		typedef Tuple_7<CTM_CONTENT_TYPE, XULONG, XLONG, XULONG, XULONG, XLONG, XULONG> Payload;
		static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
			XI64 byteCount, totalFileBytes;
			XI64SetLong(&byteCount, p._3(),p._4());
			XI64SetLong(&totalFileBytes, p._6(),p._7());
			sessionProxy->getAsset()->progress(p._1(), p._2(),byteCount,p._5(),totalFileBytes);
		}
	private:
		ProgressEventTraits() {}
	};

	typedef Singleton< CTMEventBase<ProgressEventTraits> > CTMProgressEvent;

	//////////////////////////////////////////////////////////////////////////

	class CompleteEventTraits {
    public:
		enum {OPCODE = CTM_COMPLETE_OPCODE};
        typedef Tuple_3<CTM_CONTENT_TYPE, XLONG, XULONG> Payload;
        static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
			XI64 byteCount;
			XI64SetLong(&byteCount, p._2(), p._3());
            sessionProxy->getAsset()->complete(p._1(), byteCount);
        }
    private:
        CompleteEventTraits() {}
    };

    typedef Singleton< CTMEventBase<CompleteEventTraits> > CTMCompleteEvent;

    //////////////////////////////////////////////////////////////////////////
    class FailureEventTraits {
    public:
		enum {OPCODE = CTM_FAILURE_OPCODE};
		typedef Tuple_2<CTM_CONTENT_TYPE, XSTATUS> Payload;
        static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
            sessionProxy->getAsset()->failure(p._1(), p._2());
        }
    private:
        FailureEventTraits() {}
    };

    typedef Singleton< CTMEventBase<FailureEventTraits> > CTMFailureEvent;

    //////////////////////////////////////////////////////////////////////////
    class CloseEventTraits {
    public:
		enum {OPCODE = CTM_CLOSE_OPCODE};
        typedef Tuple_0 Payload;
        static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
            sessionProxy->getAsset()->close();
			sessionProxy->getServant()->close();
			sessionProxy->release();
        }
    private:
        CloseEventTraits() {}
    };

    typedef Singleton< CTMEventBase<CloseEventTraits> > CTMCloseEvent;

    //////////////////////////////////////////////////////////////////////////
    class AbortEventTraits {
    public:
		enum {OPCODE = CTM_ABORT_OPCODE};
        typedef Tuple_0 Payload;
        static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
            //TODO: temporary imp until abort functionality 
            sessionProxy->getAsset()->close();
        }
    private:
        AbortEventTraits() {}
    };

    typedef Singleton< CTMEventBase<AbortEventTraits> > CTMAbortEvent;

	//////////////////////////////////////////////////////////////////////////
	class ImpexpCallbackEventTraits {
	public:
		enum {OPCODE = CTM_IMPEXP_CALLBACK_OPCODE};
		typedef IMPEXP_CALLBACK_EVENT Payload;
		static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
			sessionProxy->getServant()->handleImpExpEvent(p);
		}
	private:
		ImpexpCallbackEventTraits() {}
	};

	typedef Singleton< CTMEventBase<ImpexpCallbackEventTraits> > CTMImpexpCallbackEvent;

    //////////////////////////////////////////////////////////////////////////
    class ImpexpAbortCompleteEventTraits {
    public:
		enum {OPCODE = CTM_IMPEXP_ABORT_COMPLETE_OPCODE};
        typedef Tuple_0 Payload;
        static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
            //TODO: temporary imp until abort functionality 
        }
    private:
        ImpexpAbortCompleteEventTraits() {}
    };

    typedef Singleton< CTMEventBase<ImpexpAbortCompleteEventTraits> > CTMImpExpAbortCompleteEvent;


    //////////////////////////////////////////////////////////////////////////
    class SetImpexpProgressThresholdEventTraits {
    public:
		enum {OPCODE = CTM_IMPEXP_SET_PROGRESS_THRESHOLD_OPCODE};
        typedef unsigned int Payload;
        static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
            sessionProxy->getServant()->setImpexpProgressThreshold(p);
        }
    private:
        SetImpexpProgressThresholdEventTraits() {}
    };

    typedef Singleton< CTMEventBase<SetImpexpProgressThresholdEventTraits> > 
        CTMSetImpexpProgressThresholdEvent;


    ///////////////////////////////////////////////////////////
	class AddStateListenerEventTraits {
	public:
		enum {OPCODE = CTM_ADD_STATE_LISTENER_OPCODE};
		typedef CTM_LISTENER_HANDLE Payload;
		static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
			sessionProxy->getServant()->
				addCTMStateListener(p);
		}
	private:
		AddStateListenerEventTraits() {}
	};

	typedef Singleton< CTMEventBase<AddStateListenerEventTraits> > CTMAddStateListenerEvent;

	///////////////////////////////////////////////////////////
	class AddProgressListenerEventTraits {
	public:
		enum {OPCODE = CTM_ADD_PROGRESS_LISTENER_OPCODE};
		typedef CTM_LISTENER_HANDLE Payload;
		static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
			sessionProxy->getServant()->
				addCTMProgressListener(p);
		}
	private:
		AddProgressListenerEventTraits() {}
	};

	typedef Singleton< CTMEventBase<AddProgressListenerEventTraits> > CTMAddProgressListenerEvent;

	///////////////////////////////////////////////////////////
	class RemoveStateListenerEventTraits {
	public:
		enum {OPCODE = CTM_REMOVE_STATE_LISTENER_OPCODE};
		typedef CTM_LISTENER_HANDLE Payload;
		static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
			sessionProxy->getServant()->
				removeCTMStateListener(p);
		}
	private:
		RemoveStateListenerEventTraits() {}
	};

	typedef Singleton< CTMEventBase<RemoveStateListenerEventTraits> > CTMRemoveStateListenerEvent;

	///////////////////////////////////////////////////////////
	class RemoveProgressListenerEventTraits {
	public:
		enum {OPCODE = CTM_REMOVE_PROGRESS_LISTENER_OPCODE};
		typedef CTM_LISTENER_HANDLE Payload;
		static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
			sessionProxy->getServant()->
				removeCTMProgressListener(p);
		}
	private:
		RemoveProgressListenerEventTraits() {}
	};

	typedef Singleton< CTMEventBase<RemoveProgressListenerEventTraits> > CTMRemoveProgressListenerEvent;

	///////////////////////////////////////////////////////////

	class StopEventTraits {
	public:
		enum {OPCODE = CTM_STOP_OPCODE};
		typedef Tuple_0 Payload;
		static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
			//TODO: temporary imp until abort functionality 
			sessionProxy->getAsset()->stop();
		}
	private:
		StopEventTraits() {}
	};

	typedef Singleton< CTMEventBase<StopEventTraits> > CTMStopEvent;

	///////////////////////////////////////////////////////////

	class StoppedEventTraits {
	public:
		enum {OPCODE = CTM_STOPPED_OPCODE};
		typedef Tuple_0 Payload;
		static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
			//TODO: temporary imp until abort functionality 
			sessionProxy->getAsset()->stopped();
		}
	private:
		StoppedEventTraits() {}
	};

	typedef Singleton< CTMEventBase<StoppedEventTraits> > CTMStoppedEvent;
	///////////////////////////////////////////////////////////

	class StartedEventTraits {
	public:
		enum {OPCODE = CTM_STARTED_OPCODE};
		typedef Tuple_0 Payload;
		static void execute(CTMSessionProxy* sessionProxy, Payload& p) {
			//TODO: temporary imp until abort functionality 
			sessionProxy->getAsset()->started();
		}
	private:
		StartedEventTraits() {}
	};

	typedef Singleton< CTMEventBase<StartedEventTraits> > CTMStartedEvent;
}
#endif /* _INCLUDE_CTMEVENT_HPP_ */
