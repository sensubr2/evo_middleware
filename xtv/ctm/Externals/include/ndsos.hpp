#ifndef _INCLUDE_NDSOS_HPP_
#define _INCLUDE_NDSOS_HPP_

extern "C" {
#include <xporting.h>
}

namespace NDS_NS {

	class NDSOS {
	public:
		typedef X_NDS_OS_MAIN_FUNCTION MAINFUNCTION;

		static void timeDelay(unsigned long delay);
		static unsigned long timeTickPerSec();
		static unsigned long gettime();
		static int getMessageEx(unsigned long process_handle, char* item, int max_len);
		static int sendMessageEx(unsigned long process_handle, char* item, int len);
		static int createProcess(char *process_abbrivation, MAINFUNCTION *task_main_function,
			int priority_index, unsigned long stack_size,
			unsigned long queue_size, int queue_item_size,
			unsigned long* process_handle);
		static int createSemaphore(void** sem_handle, int init_val);
		static int requestSemaphore(void* sem_handle);
		static int releaseSemaphore(void* sem_handle);

	private:
		static int adaptMsgSize(int size);
	};

//#ifndef _MSC_VER
	inline void NDSOS::timeDelay(unsigned long delay) {
		X_NDS_OS_Time_Delay(delay);
	}
	inline unsigned long NDSOS::timeTickPerSec() {
		return X_NDS_OS_Time_Tick_Per_Sec();
	}
	inline unsigned long NDSOS::gettime() {
		return X_NDS_OS_Get_Time_In_Ticks() * 1000 / X_NDS_OS_Time_Tick_Per_Sec();
	}
	inline int NDSOS::getMessageEx(unsigned long process_handle, char* item, int max_len) {
#ifdef USE_OPENTV_QUEUE
		optv_message msg;
		user_queue_wait_data(&msg);
		memcpy(item, msg.info.c, 8);
		return NDS_OS_STATUS_OK;
#else
		return X_NDS_OS_Get_MessageEx(process_handle, (void*)item, adaptMsgSize(max_len));
#endif
	}
	inline int NDSOS::sendMessageEx(unsigned long process_handle, char* item, int size) {
#ifdef USE_OPENTV_QUEUE
		optv_message msg = {0, 0, 0};
		memcpy(msg.info.c, item, 8);
		return system_queue_put_data(process_handle, sizeof(optv_message), (void*)&msg);
#else
		return X_NDS_OS_Send_MessageEx(process_handle, (void*)item, adaptMsgSize(size));
#endif
	}
	inline int NDSOS::createProcess(char *process_abbrivation, MAINFUNCTION *task_main_function,
					int priority_index, unsigned long stack_size,
					unsigned long queue_size, int queue_item_size,
					unsigned long* process_handle) {
#ifdef USE_OPENTV_QUEUE
		*process_handle = system_process_create(task_main_function,
			NULL, priority_index, stack_size, queue_size, sizeof(optv_message)); 
		return NDS_OS_STATUS_OK;
#else
		return X_NDS_OS_CreateProcess(process_abbrivation, task_main_function,
					priority_index, stack_size, queue_size, queue_item_size, process_handle);
#endif
	}

	inline int NDSOS::adaptMsgSize(int size) {
		static const int MSG_BLOCK_SIZE = 4;
		return (size + MSG_BLOCK_SIZE - 1) / MSG_BLOCK_SIZE * MSG_BLOCK_SIZE;
	}

	inline int NDSOS::createSemaphore(void** sem_handle, int init_val) {
		return X_NDS_OS_CreateSemaphore(sem_handle, init_val);
	}
	inline int NDSOS::requestSemaphore(void* sem_handle) {
		return X_NDS_OS_RequestSemaphore(sem_handle);
	}
	inline int NDSOS::releaseSemaphore(void* sem_handle) {
		return X_NDS_OS_ReleaseSemaphore(sem_handle);
	}

//#endif
}

#endif /* _INCLUDE_NDSOS_HPP_ */
