/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef WORKTHREADUTILS_H
#define WORKTHREADUTILS_H

#include "WorkThread.h"
#include "AbrCommon.h"
#include "PortableObjects.h"

namespace abr {

    typedef porting::shared_ptr<CancellableWorkFunctor> SharedWorkItem;

    namespace detail {
        /// @TODO: calculate and record work queue tasks/second, backlog, events/second to help detect exponential task growth or slow task bottlenecks
#ifdef DEBUG_TASKS
        static int id = -1;
#endif
        /**
         * Helper function to make WorkItem for queue
         * @param caller pointer to call function through
         * @param func member function to call when item is removed from queue
         * @returns WorkItem for abr::WorkThreadTypes<abr::CancelTask>::TimedQueue
         */
        template<typename C, typename MemFunPtr>
        SharedWorkItem make_work(C* caller, MemFunPtr func, const porting::string& name) {

            /// Helper struct that calls function when item is removed from queue and processed
            struct helper : public CancellableWorkFunctor, public Allocatable
            {
                C* m_caller;
                MemFunPtr m_functor;
#ifdef DEBUG_TASKS
                int m_id;
                porting::string m_name;

                helper(C* c, MemFunPtr &f, int _id, const porting::string& _name) : m_caller(c), m_functor(f),m_id(_id),m_name(_name) {
                    LOG_LOW("Creating task : " + m_name + " id :" + porting::lexical_cast<porting::string>(m_id));
                }
#else
                helper(C* c, MemFunPtr &f) : m_caller(c), m_functor(f) {
                }
#endif

                virtual void doWork() {
#ifdef DEBUG_TASKS
                    LOG_LOW("Executing task : " + m_name + " id :" + porting::lexical_cast<porting::string>(m_id));
#endif
                    m_functor(m_caller);
                }
            };
            return SharedWorkItem(static_cast<CancellableWorkFunctor*>(
#ifdef DEBUG_TASKS
                new helper(caller, func, ++id, name)
#else
                new helper(caller, func)
#endif
                ));
        }
        
    } // namespace detail

    /**
     * Helper function for calling functions from work queue background thread
     * @param workQueue Queue to post function to
     * @param caller pointer to call function through
     * @param func member function to call when item is removed from queue
     * @param priorityTask is LOW bydefault if HIGH workItem will be posted as high priority item in the workQueue
     * @returns work item that allows task to be cancelled
     */
    template<typename WQ, typename C, typename MemFunPtr>
    SharedWorkItem callOnBackgroundThread(WQ& workQueue, C* caller, MemFunPtr func, const porting::string& name, PriorityQueue::priority priorityTask = PriorityQueue::PRIO_LOW) {
#ifdef DEBUG_TASKS
          LOG_LOW("Posting background task: " + name);
#endif
        SharedWorkItem worker = detail::make_work(caller, func, name);
        workQueue.post(worker, priorityTask);

        return worker;
    }

    /**
     * Helper function for calling functions from work queue background thread
     * @param workQueue Queue to post function to
     * @param caller pointer to call function through
     * @param func member function to call when item is removed from queue
     * @param timeToTrigger Time from now to call task
     * @returns work item that allows task to be cancelled
     */
    template<typename WQ, typename C, typename MemFunPtr>
    SharedWorkItem queueTimedActionDeferredBy(WQ& workQueue, C* caller, MemFunPtr func, const porting::string& name, DurationMs timeToTrigger) {
#ifdef DEBUG_TASKS
        LOG_LOW("Posting delayed background task: " + name + ", triggered in " + porting::lexical_cast<porting::string>(timeToTrigger) + "ms");
#endif
        SharedWorkItem worker = detail::make_work(caller, func, name);
        workQueue.postDeferredBy(timeToTrigger, worker);
        return worker;
    }

    /**
     * Helper function for calling functions from work queue background thread
     * @param workQueue Queue to post function to
     * @param caller pointer to call function through
     * @param func member function to call when item is removed from queue
     * @param timeOfTrigger Absolute time to call task
     * @returns work item that allows task to be cancelled
     */
    template<typename WQ, typename C, typename MemFunPtr>
    SharedWorkItem queueTimedActionDeferredTo(WQ& workQueue, C* caller, MemFunPtr func, const porting::string& name, AbsoluteTimeValue timeOfTrigger) {
#ifdef DEBUG_TASKS
        LOG_LOW("Posting delayed background task: " + name + ", triggered at " + porting::lexical_cast<porting::string>(timeOfTrigger));
#endif
        SharedWorkItem worker = detail::make_work(caller, func, name);
        workQueue.postDeferredTo(timeOfTrigger, worker);
        return worker;
    }

    /**
     * Class for ensuring there are only 0 or 1 active tasks
     */
    class OnlyOneWorkItem
    {
        SharedWorkItem workItem;
    public:
        OnlyOneWorkItem() {}
        OnlyOneWorkItem(const SharedWorkItem& item) : workItem(item) {}
        OnlyOneWorkItem(OnlyOneWorkItem& o) : workItem(o.workItem) {
            o.workItem.reset();
        }
        ~OnlyOneWorkItem() { cancel(); }

        OnlyOneWorkItem& operator=(const SharedWorkItem& item) {
            cancel();
            workItem = item;
            return *this;
        }
        OnlyOneWorkItem& operator=(OnlyOneWorkItem& o) {
            if(&o == this) {
                // do nothing, self assignment
            } else {
                cancel();
                workItem = o.workItem;
                o.workItem.reset();
            }
            return *this;
        }
        /// @returns true if the task has not been executed yet, will not be executed if so
        bool cancel() {
            bool not_executing = true;
            if(workItem) {
                not_executing = workItem->cancel();
                workItem.reset();
            }
            return not_executing;
        }

        bool hasTask() {
            return (workItem && !workItem->executed());
        }

    };

} // namespace abr

#endif // WORKTHREADUTILS_H
