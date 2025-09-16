#ifndef _INCLUDE_STATEMACHINE_H_
#define _INCLUDE_STATEMACHINE_H_

namespace NDS_NS {
	typedef unsigned short SMSignal;
	struct SMEvent {
		SMSignal sig;
		void* data;
	};

	enum {
		SM_EMPTY_SIG = 0,
		SM_INIT_SIG,
		SM_ENTRY_SIG,
		SM_EXIT_SIG,
		SM_USER_SIG
	};

	class StateMachine {
	public:
		typedef void (StateMachine::*SMPseudoState)(SMEvent const*);
		typedef SMPseudoState (StateMachine::*SMState)(SMEvent const*);

		void init(SMEvent const *e = 0);
		void dispatch(SMEvent const *e);
		int isIn(SMState state);

	protected:
		struct Tran {
			SMState chain_[8];
			unsigned short actions_;
		};

		StateMachine(SMPseudoState initial);
		virtual ~StateMachine();

		SMPseudoState top(SMEvent const *e);
		SMState getState() const {
			return state_;
		}

		void tran(SMState target);
		void tranStat(Tran *t, SMState target);
		void _init(SMState target) {
			state_ = target;
		}
#define SM_INIT(target_) _init((SMState)(target_))
#define SM_TRAN(target_) do { \
	static Tran t_; \
	tranStat(&t_, (SMState)(target_));\
		} while (0)
#define SM_TRAN_DYN(target_) tran((SMState)(target_))

	private:
		void tranSetup(Tran *t, SMState target);
		void fromState2Source();

	private:
		SMState state_;
		SMState source_;
	};

	typedef StateMachine::SMPseudoState SMSTATE;
}

#endif /* _INCLUDE_STATEMACHINE_H_ */
