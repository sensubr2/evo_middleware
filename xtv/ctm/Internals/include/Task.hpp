#ifndef _INCLUDE_TASK_HPP_
#define _INCLUDE_TASK_HPP_

#include "ndsos.hpp"
#include "Queue.hpp"

namespace NDS_NS {
	
	/** @brief Wrapper for task management.
	*/
	class Task {
	public:
		/** @brief Task status */
		typedef enum _TaskStatus {
			TASK_NOT_INITIALIZED, /**< @brief Task wasn't yet initialized */
			TASK_INITIALIZED, /**< @brief Task was initialized */
			TASK_RUNNING /**< @brief Task is currently running */
		} TaskStatus;

		/** @brief Maximum length of task name */
		enum { TASK_NAME_LENGTH = 16 };
		/** @brief Constructor of Task.
			@param[in] name Task name.
		*/
		Task(char* name);

		/** @brief Initializes a task.
			@return true if initialization successful.
			@return false if task already initialized.
		*/
		bool init();
		/** @brief Runs the task.
			@param[in] main   The main funciton of the task.
			@param[in] priority The priority of the task.
			@param[in] stackSize The stack size for that task.
			@return true if task successfully created.
			@return false if failed to create task.
		*/
		bool run(NDSOS::MAINFUNCTION main, int priority, unsigned long stackSize);

		/** @brief Retrieve task handle.
			@return task handle.
		*/
		unsigned long getHandle() { return handle_; }
		/** @brief Retrieve task status.
			@return task status.
		*/
		unsigned short getStatus() { return status_; }
		/** @brief Retrieve task message queue wrapper.
			@return pointer to task message queue wrapper.
		*/
		Queue* getQueue() { return &queue_; }

	protected:
		unsigned long handle_; /**< @brief Task handle */
		char name_[TASK_NAME_LENGTH]; /**< @brief Task name */
		Queue queue_; /**< @brief Task message queue wrapper */
		TaskStatus status_; /**< @brief Task status */
	};

}
#endif /* _INCLUDE_TASK_HPP_ */
