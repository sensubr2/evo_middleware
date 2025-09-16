#ifndef _INCLUDE_QUEUE_HPP_
#define _INCLUDE_QUEUE_HPP_

#include "MsgProcessor.hpp"

namespace NDS_NS {

	class Task;
	/** @brief Wrapper for message queue of a task.
	*/
	class Queue {
	public:
		/** @brief Maximum number of messages in the queue */
		enum { QUEUE_SIZE = 32 };
		enum { MAX_MSG_LENGTH_SIZE = 36 };
		/** @brief Maximum length of a message in the queue */
		/** @brief Sets the task of the queue.
			@param[in] task        The task to be set.
			@return void
		*/
		void setTask(Task* task) { task_  = task; }
		/** @brief Retrieves a message from the queue.
					Function will block until a message is received.
			@param[in] msg   The message to be retrieved.
			@param[in] length Length of msg.
			@return true if message successfully retrieved.
			@return false if failed to retrieve message.
		*/
		bool getMsg(char* msg, unsigned short length);
		/** @brief Posts a message to the queue.
			@param[in] msg  Message to be sent.
			@param[in] length Length of msg.
			@return true if message successfully posted.
			@return false if failed to post message.
		*/
		bool postMsg(const char* msg, unsigned short length);
		/** @brief Retrieves the next message in the queue and processes it.
			@return true if message successfully retrieved and processed.
			@return false if failed to retrieve or process message.
		*/
		bool processNextMsg();
		/** @brief Retrieves the message processor of the queue.
			@return pointer to the message processor of the queue.
		*/
		MsgProcessor* getMsgProcessor() { return &msgProcessor_; }

	private:
		Task* task_; /**< @brief The task to which the queue relates */
		MsgProcessor msgProcessor_; /**< The message processor of the queue. */
	};
}
#endif /* _INCLUDE_QUEUE_HPP_ */
