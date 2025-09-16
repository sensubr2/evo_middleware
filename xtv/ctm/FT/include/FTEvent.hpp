#ifndef _INCLUDE_FTEVENT_HPP_
#define _INCLUDE_FTEVENT_HPP_

#include "FTTransferProxy.hpp"
#include <Singleton.hpp>
#include <OutStream.hpp>
#include <InStream.hpp>
#include "ms.h"
#include "ft_status.h"

#ifdef _FILE_NAME_
#undef _FILE_NAME_
#endif /* _FILE_NAME_ */

/* This header file uses the file-name var that is defined in the cpp file that includes it, to prevent duplicate definitions */
//XDEBUG_DEFINE_FILE("FTEvent.hpp", CTM_FT)

namespace NDS_NS {
    InStream& operator>>(InStream& is, MS_STATUS& status);
    InStream& operator>>(InStream& is, FT_NS::FTListener *& l);
    InStream& operator>>(InStream& is, FT_NS::FTSource *& l);
    InStream& operator>>(InStream& is, FT_NS::FTSink *& l);
	OutStream& operator<<(OutStream& is, MS_STATUS status);
    OutStream& operator<<(OutStream& is, FT_NS::FTListener*);
    OutStream& operator<<(OutStream& is, FT_NS::FTSource*);
    OutStream& operator<<(OutStream& is, FT_NS::FTSink*);
}

#include <Tuple.hpp>


#include "Event.hpp"
#include "FT.hpp"
#include "ms.h"

namespace FT_NS {
    using namespace NDS_NS;
    
	enum FTOpcode {		
		FT_OPEN_OPCODE = 64,
		FT_SET_LISTENER_OPCODE,
		FT_ADD_MONITOR_OPCODE,
		FT_REM_MONITOR_OPCODE,
		FT_CLOSE_OPCODE,
		FT_STOP_OPCODE,
		FT_MS_OPENED_OPCODE,
		FT_MS_PREPARED_OPCODE,
		FT_MS_STARTED_OPCODE,
		FT_MS_PROGRESS_OPCODE,
		FT_MS_PROGRESS_STOPPED_OPCODE,
		FT_MS_COMPLETE_OPCODE,
		FT_MS_FAILURE_OPCODE,
		FT_MS_CLOSED_OPCODE,
		FT_MS_STOPPED_OPCODE,
		FT_MS_INFO_NFY_OPCODE,
		FT_MS_MON_STOPPED_OPCODE
	};

    ///////////////////////////////////////////////////////////
#ifdef _MSC_VER
	template <class Traits, class Payload_ = Traits::Payload>
    class FTEventBase : public Event {
    public:
		typedef Payload_ Payload;
#else
    template <typename Traits>
    class FTEventBase : public Event {
    public:
		typedef typename Traits::Payload Payload;
#endif
		bool enqueue(FT_TransferHandle transfer, Payload& p) {
			XDEBUG_DEFINE_FUNC(FTEventBase::enqueue)
			char msg[Queue::MAX_MSG_LENGTH_SIZE];
            OutStream s(msg, Queue::MAX_MSG_LENGTH_SIZE);
            s << (char)Traits::OPCODE << transfer << p;
			XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "enqueue Opcode 0x%x transfer 0x%x", (char)Traits::OPCODE, transfer);
            getQueue()->postMsg(msg, s.pos());
            return true;
        }

        bool call(char* msg) {
 			XDEBUG_DEFINE_FUNC(FTEventBase::call)
			unsigned char opcode;
			unsigned int opcode_var=0;
            FT_TransferHandle transfer;
            typename Traits::Payload p;
            InStream s(msg, Queue::MAX_MSG_LENGTH_SIZE);
            s >> opcode >> transfer >> p;
	     opcode_var = opcode;
			XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "call Opcode 0x%x transfer 0x%x", opcode_var, transfer);
            Traits::execute((FTTransferProxy*)FT::getInstance()->getTransferByHandle(transfer), p);
            return true;
        }
    protected:
		FTEventBase() {}
        virtual Queue* getQueue() {
            return FT::getInstance()->getQueue();
        }
    };

    /////////////////////////////////////////////////////////////
    class OpenEventTraits {
    public:
		enum {OPCODE = FT_OPEN_OPCODE};
        typedef Tuple_3<FTSource*, FTSink*, XCONNECTION> Payload;
        static void execute(FTTransferProxy* transferProxy, Payload& p) {
			const TransferOpenData data = {p._1(), p._2(), p._3()};
			const SMEvent ev = {FTS_OPEN_SIG, (void*)&data};
			transferProxy->getController()->dispatch(&ev);
        }
    private:
        OpenEventTraits() {}
    };

    typedef Singleton< FTEventBase<OpenEventTraits> > FTOpenEvent;

	/////////////////////////////////////////////////////////////
    class CloseEventTraits {
    public:
		enum {OPCODE = FT_CLOSE_OPCODE};
        typedef Tuple_0 Payload;
        static void execute(FTTransferProxy* transferProxy, Payload& p) {
			static const SMEvent ev = {FTS_CLOSE_SIG, 0};
			transferProxy->getController()->dispatch(&ev);
			transferProxy->release();
        }
    private:
        CloseEventTraits() {}
    };

    typedef Singleton< FTEventBase<CloseEventTraits> > FTCloseEvent;
    
	/////////////////////////////////////////////////////////////
	class StopEventTraits {
	public:
		enum {OPCODE = FT_STOP_OPCODE};
		typedef Tuple_0 Payload;
		static void execute(FTTransferProxy* transferProxy, Payload& p) {
			static const SMEvent ev = {FTS_STOP_SIG, 0};
			transferProxy->getController()->dispatch(&ev);
		}
	private:
		StopEventTraits() {}
	};

	typedef Singleton< FTEventBase<StopEventTraits> > FTStopEvent;
	/////////////////////////////////////////////////////////////
	class StoppedEventTraits {
	public:
		enum {OPCODE = FT_MS_STOPPED_OPCODE};
		typedef Tuple_0 Payload;
		static void execute(FTTransferProxy* transferProxy, Payload& p) {
			static const SMEvent ev = {FTS_TRANSFER_STOPPED_SIG, 0};
			transferProxy->getController()->dispatch(&ev);
		}
	private:
		StoppedEventTraits() {}
	};

	typedef Singleton< FTEventBase<StoppedEventTraits> > FTMsStoppedEvent;

	/////////////////////////////////////////////////////////////
	class ClosedEventTraits {
	public:
		enum {OPCODE = FT_MS_CLOSED_OPCODE};
		typedef Tuple_0 Payload;
		static void execute(FTTransferProxy* transferProxy, Payload& p) {
			static const SMEvent ev = {FTS_TRANSFER_CLOSED_SIG, 0};
			transferProxy->getController()->dispatch(&ev);
		}
	private:
		ClosedEventTraits() {}
	};

	typedef Singleton< FTEventBase<ClosedEventTraits> > FTMsClosedEvent;

	/////////////////////////////////////////////////////////////
	class StartedEventTraits {
	public:
		enum {OPCODE = FT_MS_STARTED_OPCODE};
		typedef Tuple_0 Payload;
		static void execute(FTTransferProxy* transferProxy, Payload& p) {
			static const SMEvent ev = {FTS_TRANSFER_STARTED_SIG, 0};
			transferProxy->getController()->dispatch(&ev);
		}
	private:
		StartedEventTraits() {}
	};

	typedef Singleton< FTEventBase<StartedEventTraits> > FTMsStartedEvent;
	/////////////////////////////////////////////////////////////
	class OpenedEventTraits {
	public:
		enum {OPCODE = FT_MS_OPENED_OPCODE};
		typedef Tuple_0 Payload;
		static void execute(FTTransferProxy* transferProxy, Payload& p) {
			static const SMEvent ev = {FTS_TRANSFER_OPENED_SIG, 0};
			transferProxy->getController()->dispatch(&ev);
		}
	private:
		OpenedEventTraits() {}
	};

	typedef Singleton< FTEventBase<OpenedEventTraits> > FTMsOpenedEvent;
	/////////////////////////////////////////////////////////////
	class PreparedEventTraits {
	public:
		enum {OPCODE = FT_MS_PREPARED_OPCODE};
		typedef Tuple_0 Payload;
		static void execute(FTTransferProxy* transferProxy, Payload& p) {
			static const SMEvent ev = {FTS_TRANSFER_PREPARED_SIG, 0};
			transferProxy->getController()->dispatch(&ev);
		}
	private:
		PreparedEventTraits() {}
	};

	typedef Singleton< FTEventBase<PreparedEventTraits> > FTMsPreparedEvent;
	/////////////////////////////////////////////////////////////
	class InfoNfyEventTraits {
	public:
		enum {OPCODE = FT_MS_INFO_NFY_OPCODE};
		typedef Tuple_0 Payload;
		static void execute(FTTransferProxy* transferProxy, Payload& p) {
			static const SMEvent ev = {FTS_TRANSFER_INFO_NFY_SIG, 0};
			transferProxy->getController()->dispatch(&ev);
		}
	private:
		InfoNfyEventTraits() {}
	};

	typedef Singleton< FTEventBase<InfoNfyEventTraits> > FTMsInfoNfyEvent;
	//////////////////////////////////////////////////////////////////////////
	class SetListenerEventTraits {
    public:
		enum {OPCODE = FT_SET_LISTENER_OPCODE};
        typedef Tuple_4<FTListener*,XULONG, XDURATION, XDURATION> Payload;
        static void execute(FTTransferProxy* transferProxy, Payload& p) {
			transferProxy->getServant()->setFTListener(p._1(), p._2(), p._3(), p._4());
        }
    private:
        SetListenerEventTraits() {}
    };

    typedef Singleton< FTEventBase<SetListenerEventTraits> > FTSetListenerEvent;

	//////////////////////////////////////////////////////////////////////////
	class AddMonitorEventTraits {
	public:
		enum {OPCODE = FT_ADD_MONITOR_OPCODE};
		typedef Tuple_4<XULONG, XULONG, XDURATION, XDURATION> Payload;
		static void execute(FTTransferProxy* transferProxy, Payload& p) {
			transferProxy->getServant()->addFTProgressMonitor(p._1(), p._2(), p._3(), p._4());
		}
	private:
		AddMonitorEventTraits() {}
	};

	typedef Singleton< FTEventBase<AddMonitorEventTraits> > FTAddMonitorEvent;

	//////////////////////////////////////////////////////////////////////////
	class RemMonitorEventTraits {
	public:
		enum {OPCODE = FT_REM_MONITOR_OPCODE};
		typedef XULONG Payload;
		static void execute(FTTransferProxy* transferProxy, Payload& p) {
			static const SMEvent ev = {FTS_STOP_MON_SIG, (void*)&p};
			transferProxy->getController()->dispatch(&ev);
		}
	private:
		RemMonitorEventTraits() {}
	};

	typedef Singleton< FTEventBase<RemMonitorEventTraits> > FTRemMonitorEvent;


	//////////////////////////////////////////////////////////////////////////
    class MsProgressEventTraits {
    public:
		enum {OPCODE = FT_MS_PROGRESS_OPCODE};
		typedef Tuple_4<XULONG, XLONG, XULONG, XULONG> Payload;
        static void execute(FTTransferProxy* transferProxy, Payload& p) {
			const XI64_Size byteCount = {p._2(), p._3()};
			const ProgressReportData data = {p._1(), byteCount, p._4()};
			const SMEvent ev = {FTS_TRANSFER_PROGRESS_SIG, (void*)&data};
			transferProxy->getController()->dispatch(&ev);
        }
    private:
        MsProgressEventTraits() {}
    };

    typedef Singleton< FTEventBase<MsProgressEventTraits> > FTMsProgressEvent;

    //////////////////////////////////////////////////////////////////////////
    class MsCompleteEventTraits {
    public:
		enum {OPCODE = FT_MS_COMPLETE_OPCODE};
		typedef Tuple_2<XLONG, XULONG> Payload;
        static void execute(FTTransferProxy* transferProxy, Payload& p) {
			const XI64_Size data = {p._1(), p._2()};
			const SMEvent ev = {FTS_TRANSFER_COMPLETE_SIG, (void*)&data};
			transferProxy->getController()->dispatch(&ev);
        }
    private:
        MsCompleteEventTraits() {}
    };

    typedef Singleton< FTEventBase<MsCompleteEventTraits> > FTMsCompleteEvent;

    //////////////////////////////////////////////////////////////////////////
    class MsFailureEventTraits {
    public:
		enum {OPCODE = FT_MS_FAILURE_OPCODE};
        typedef XSTATUS Payload;
        static void execute(FTTransferProxy* transferProxy, Payload& p) {
			const SMEvent ev = {FTS_TRANSFER_FAILURE_SIG, (void*)&p};
			transferProxy->getController()->dispatch(&ev);
        }
    private:
        MsFailureEventTraits() {}
    };

    typedef Singleton< FTEventBase<MsFailureEventTraits> > FTMsFailureEvent;

	/////////////////////////////////////////////////////////////
	class monStoppedEventTraits {
	public:
		enum {OPCODE = FT_MS_MON_STOPPED_OPCODE};
		typedef XULONG Payload;
		static void execute(FTTransferProxy* transferProxy, Payload& p) {
			static const SMEvent ev = {FTS_TRANSFER_MON_STOPPED_SIG, (void*)&p};
			transferProxy->getController()->dispatch(&ev);
		}
	private:
		monStoppedEventTraits() {}
	};

	typedef Singleton< FTEventBase<monStoppedEventTraits> > FTMsMonStoppedEvent;
	//////////////////////////////////////////////////////////////////////////

}


#endif /* _INCLUDE_FTEVENT_HPP_ */
