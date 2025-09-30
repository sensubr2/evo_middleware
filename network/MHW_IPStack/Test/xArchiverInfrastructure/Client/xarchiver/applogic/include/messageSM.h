#pragma once

#include <messaging.h>

namespace xArchiver {

	class MessageSM;

	class MessageState {
	public:
		virtual void handle(Message& msg, MessageSM& sm) = 0;
		virtual ~MessageState() {}
	protected:
		inline void setState(MessageSM& sm, MessageState& state);
	};

	class MessageSM: public MessageHandler {
	public:
		MessageSM(MessageState& initState) : pState_(&initState) {
		}

		virtual void handle(Message& msg) {
			pState_->handle(msg, *this);
		}

	protected:
		friend class MessageState;
		void setState(MessageState& state) {
			pState_ = &state;
		}
	private:
		MessageState* pState_;
	};

	inline void MessageState::setState(MessageSM& sm, MessageState& state) {
		sm.setState(state);
	}


};
