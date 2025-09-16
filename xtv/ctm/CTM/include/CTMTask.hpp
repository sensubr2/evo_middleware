#ifndef _INCLUDE_CTMTASK_HPP_
#define _INCLUDE_CTMTASK_HPP_

#include <Singleton.hpp>
#include "Task.hpp"

namespace CTM_NS {
    using namespace NDS_NS;

	class CTMTaskClass : public Task {
	public:

		/** Creates the CTM task process.
		 * @param[in] priority The CTM task relative priority. 
		 *		   Priorities are defined by NDS and are platform specific.
		 * @param[in] stackSize the CTM task stack size.
		 * @return true if completed successfully, false if error occurred.
		 */
		bool run(int priority, unsigned long stackSize);

		/**
		 * Graceful shutdown.
		 * @return true if completed successfully, false if error occurred.
		 **/
		bool shutdown();

	protected:
		CTMTaskClass();
#ifdef CTM_MW_OTV
		void registerWithOtvfs();
#endif /* CTM_MW_OTV */
		static void main(void* data);

	private:

		/* synchronization object that blocks the main function until task is 
		fully created */
		static void * ctm_task_sync_sem_handle; 
	};
    typedef Singleton<CTMTaskClass> CTMTask;
}
#endif /* _INCLUDE_CTMTASK_HPP_ */
