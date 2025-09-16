#ifndef _INCLUDE_FTTASK_HPP_
#define _INCLUDE_FTTASK_HPP_

#include <Singleton.hpp>
#include "Task.hpp"

namespace FT_NS {

    using namespace NDS_NS;

    class FTTaskClass : public Task {
	public:
		bool run(int priority, unsigned long stackSize);
		bool shutdown();

	protected:
		FTTaskClass();

#ifdef CTM_MW_OTV
		void registerWithOtvfs();
#endif /* CTM_MW_OTV */
		static void main(void* data);
	};
	typedef Singleton<FTTaskClass> FTTask;
}

#endif /* _INCLUDE_FTTASK_HPP_ */
