/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef TIMED_WORK_QUEUE
#define TIMED_WORK_QUEUE

#include "WorkQueue.h"
#include "SystemCounter.h"
#include "IsSmartPtr.h"

namespace abr {

    /** Abstract functor base class for use with TimedWorkQueue, allows cancellation. */
    class CancellableWorkFunctor : public WorkFunctor
    {
        mutable porting::mutex m_mutex;
        Primitive<bool, false> m_cancelled;
        Primitive<bool, false> m_executed;
    protected:
        /**
         * Pure virtual member function. 
         * Derived classes should override this to do their work.
         * Only called if work is not cancelled
         */
        virtual void doWork() = 0;
    public:
        /* Virtual destructor. */
        virtual ~CancellableWorkFunctor() {}

        /// @returns true if the task has been executed, too late to cancel
        bool executed() const { 
            porting::mutex::scoped_lock lock(m_mutex);
            return m_executed;
        }
        /// @returns true if the task has been cancelled
        bool cancelled() const { 
            porting::mutex::scoped_lock lock(m_mutex);
            return m_cancelled;
        }
        /// @returns true if the task has not been executed yet, will not be executed if so
        bool cancel() {
            porting::mutex::scoped_lock lock(m_mutex);
            m_cancelled = true; 
            return !m_executed;
        }
        
        /// Operator that checks if task has been cancelled before executing internal item
        virtual void operator()() {
            porting::mutex::scoped_lock lock(m_mutex);
            if(!m_cancelled) {
                m_executed = true;
                lock.unlock();
                doWork();
            }
        }
    };

    /**
     * Wrapper class implementing cancelled pattern to use in TimedWorkQueue
     * If used as the queueItem in a shared_ptr<CancellableItem> then 
     * tasks can be cancelled up until the point they are executed.
     * Requires one layer extra indirection.
     */
    template <typename Item>
    class CancellableItem : private porting::noncopyable
    {
        Item* m_item;
        mutable porting::mutex m_mutex;
        Primitive<bool, false> m_cancelled;
        Primitive<bool, false> m_executed;
    public:
        CancellableItem(Item * item) : m_item(item) {
        }
        virtual ~CancellableItem() {
            delete m_item;
        }
        /// @returns true if the task has been executed, too late to cancel
        bool executed() const { 
            porting::mutex::scoped_lock lock(m_mutex);
            return m_executed;
        }
        /// @returns true if the task has been cancelled
        bool cancelled() const { 
            porting::mutex::scoped_lock lock(m_mutex);
            return m_cancelled;
        }
        /// @returns true if the task has not been executed yet, will not be executed if so
        bool cancel() {
            porting::mutex::scoped_lock lock(m_mutex);
            m_cancelled = true; 
            return !m_executed;
        }
        /// Operator that checks if task has been cancelled before executing internal item
        virtual void operator()() {
            porting::mutex::scoped_lock lock(m_mutex);
            if(!m_cancelled) {
                m_executed = true;
                lock.unlock();
                (*m_item)();
            }
        }
    };
    template <typename Item>
    class CancellableItem2 : public CancellableWorkFunctor
    {
        Item* m_item;
    protected:
        virtual void doWork() {
            if(m_item != NULL) {
                (*m_item)();
            }
        }
    public:
        CancellableItem2(Item * item) : m_item(item) {
        }
        virtual ~CancellableItem2() {
            delete m_item;
        }
        // cancelled() function must be a member of the class used in the TimedWorkQueue
        bool cancelled() const {
            return CancellableWorkFunctor::cancelled();
        }
    };

    namespace detail {
        // complicated template that generates a true/false value depending on 
        // the existance of the member function bool cancelled() const
        // Warning, only works for direct members of class, not inherited functions, use "using" to pull functions into class scope
        template<typename T>
        struct CheckForCancelledFunc
        {
        private:
            typedef char yes;
            typedef struct { char array[2]; } no;
            template<typename U, U> struct type_check;
            template<typename C> static yes test(type_check<bool (T::*)() const, &C::cancelled>*);
            template<typename C> static no test(...);
        public:
            static const bool VALUE = sizeof(test<T>(0)) == sizeof(yes);
        };
        
        // helper for types that don't have a directly accessible cancelled() function, assumes not cancellable
        // NULL pointers / empty pointers are assumed to be cancelled tasks
        template<typename T, bool>
        struct CancelledHelper
        {
            static bool cancelled(const T* val) {  return (val != NULL) ? false : true; }
        };
        // helper to call the function cancelled() if the type has such a function
        // NULL pointers / empty smart pointers are assumed to be cancelled tasks
        template<typename T>
        struct CancelledHelper<T, true>
        {
            static bool cancelled(const T* val) { return (val != NULL) ? val->cancelled() : true; }
        };

        /**
         * helper function to call cancelled() function, or do nothing if type doesn't have a cancelled function
         * @param task Task to check to see if cancelled, possibly wrapped in smart pointer
         * @returns true if the task has been cancelled
         */
        template<typename T>
        bool taskCancelled(const T& task) {
            return CancelledHelper<
                typename GetSmartPtr<T>::Type, // unwrap smart ptr types
                CheckForCancelledFunc<typename GetSmartPtr<T>::Type >::VALUE // check for existance of cancelled() function
            >::cancelled(
                GetSmartPtr<T>::extract_ptr(task) // get value from smart ptr or address from non-pointer
            );
        }
    };
    /**
     * Thread-safe queue of work to process.
     *
     * Items can be queued based on absolute system time to be executed
     * Items can be cancelled if time to execute has not been reached, 
     * if wrapped in CancellableItem or otherwise implement cancelled() function
     */
    template <class queueItem>
    class TimedWorkQueue : public WorkQueue<queueItem>
    {
#ifdef ABR_ENABLE_LOGGING
// uncomment this define to enable reporting of queue statistics for the TimedWorkQueue
//#define DEBUG_TIMING
#endif
#ifdef DEBUG_TIMING
        // structure for recording wait times histogram for timed queue
        // every 10 seconds, outputs number of queued items when starting wait
        // outputs length of wait (rounded to 100ms bins)
        // probable output is 0 or 1 queued items, > 1000 ms or no limit for wait time 
        template<int NO_TIMEOUT>
        struct Stats {
            AbsoluteTimeValue lastStatsReport;
            int queueLength[6];
            int waitTime[12];

            Stats() : lastStatsReport(0)
            {
                memset(queueLength, 0, 6 * sizeof(int));
                memset(waitTime, 0, 12 * sizeof(int));
            }
            /// @returns string containing queue length histogram
            porting::string getQueueLengthStats() const {
                porting::string output;
                output.reserve(10 + 5 * 6);
                output = "queue len: ";
                for(int i = 0; i < 5; ++i) {
                    output += porting::lexical_cast<porting::string>(i);
                    output += '=';
                    output += porting::lexical_cast<porting::string>(queueLength[i]);
                    output += ", ";
                }
                output += "5+=";
                output += porting::lexical_cast<porting::string>(queueLength[5]);
                return output;
            }
            /// @returns string containing wait time histogram
            porting::string getWaitTimeStats() const {
                porting::string output;
                output.reserve(10 + 8 * 10);
                output = "wait times: ";
                for(int i = 1; i < 11; ++i) {
                    output += porting::lexical_cast<porting::string>((i-1) * 100);
                    output += "ms+=";
                    output += porting::lexical_cast<porting::string>(waitTime[i]);
                    output += ", ";
                }
                output += ">1000ms=";
                output += porting::lexical_cast<porting::string>(waitTime[11]);
                output += ", no limit=";
                output += porting::lexical_cast<porting::string>(waitTime[0]);
                output += ", ";
                return output;
            }

            /**
             * @param now Current time
             * @param queueLen Length of the queue before waiting
             * @param wait How long we are going to wait for
             * Will log statistics and reset if more than 10 seconds have elapsed.
             */
            void addStats(AbsoluteTimeValue now, int queueLen, int wait) {
                if(now - lastStatsReport > 10000) {
                    // generate histogram log output and reset
                    LOG_LOW("TimedWorkQueue Stats: " + getQueueLengthStats() + ", " + getWaitTimeStats());
                    memset(queueLength, 0, 6 * sizeof(int));
                    memset(waitTime, 0, 12 * sizeof(int));
                    lastStatsReport = now;
                }
                if(queueLen >= 0 && queueLen <= 4) {
                    queueLength[queueLen]++;
                } else {
                    queueLength[5]++;
                }
                if(wait == NO_TIMEOUT) {
                    waitTime[0]++;
                } else if(wait > 0 && wait <= 1000) {
                    // 1-100 go into slot 1, 101-200 go to slot 2
                    waitTime[1 + (wait-1)/100]++;
                } else {
                    waitTime[11]++;
                }
            }
        };
        Stats<WorkQueue<queueItem>::NO_TIMEOUT> m_stats;
#endif // DEBUG_TIMING
    protected:
        /// Clock to use for timing of tasks
        BaseSystemCounter* m_systemCounter;

        struct timedItem {
            AbsoluteTimeValue executeTime;
            queueItem item;
        };

        typedef porting::list<timedItem> TimedList;
        TimedList m_timedWorkItems;

        /// Checks m_timedWorkItems for cancelled tasks and removes them from list
        void removeCancelledTasks();
    public:
        TimedWorkQueue() : m_systemCounter(NULL) {}
        ~TimedWorkQueue() {}

        /**
         * Attach clock to queue, must be called before items are queued
         * @param systemCounter Clock to use, must outlive this queue
         */
        void setSystemCounter(BaseSystemCounter& systemCounter) {
            m_systemCounter = &systemCounter;
        }
        
        /**
         * Common clock reference for absolute time values
         * @returns clock output for 'NOW'
         */
        AbsoluteTimeValue getNow() {
            return m_systemCounter->get();
        }
        
        /**
         * Posts work to be executed as soon as possible.
         * Cancellation is likely to be too late.
         */
        using WorkQueue<queueItem>::post;

        /**
         * Post work to the queue, delay execution.
         * @param timeUntilTriggering Number of milliseconds from now wait before performing work
         * @param item The item to post.
         */
        void postDeferredBy(DurationMs timeUntilTriggering, queueItem & item) {
            if(m_systemCounter != NULL && timeUntilTriggering > 0) {
                postDeferredTo(getNow() + timeUntilTriggering, item);
            } else {
                post(item);
            }
        }

        /**
         * Post work to the queue, delay execution.
         * @param timeToTrigger Absolute system time to trigger work request at
         * @param item The item to post.
         */
        void postDeferredTo(AbsoluteTimeValue timeToTrigger, queueItem & item);
        
        /**
         * Block the calling thread for up to the given period until a work item has
         * been added to the queue or the wait is interrupted.
         * If work item execution time is reached during wait it will be moved to execution queue in preparation for execution
         * @warning may wake up before the timeout has elapsed due to spurious interruptions
         * @param timeMs The number of milliseconds to block waiting or NO_TIMEOUT.
         * @returns true if there is new work available
         */
        bool waitForWork(const int timeMs);
    };

    template <class queueItem>
    void TimedWorkQueue<queueItem>::removeCancelledTasks() {
        typename TimedList::iterator it = m_timedWorkItems.begin();
        while(it != m_timedWorkItems.end()) {
            if(detail::taskCancelled(it->item)) {
                it = m_timedWorkItems.erase(it);
            } else {
                ++it;
            }
        }
    }

    template <class queueItem>
    void TimedWorkQueue<queueItem>::postDeferredTo(AbsoluteTimeValue timeToTrigger, queueItem & item) {
        if(m_systemCounter != NULL) {
            porting::mutex::scoped_lock lock(WorkQueue<queueItem>::m_mutex);
            // create new time entry
            timedItem tItem = {timeToTrigger, item};
            
            bool inserted = false;
            // find place to insert new work, keeping everything ordered by time, handle rollover
            typename TimedList::iterator it = m_timedWorkItems.begin();
            while(it != m_timedWorkItems.end()) {
                if(detail::taskCancelled(it->item)) {
                    // remove cancelled task, not needed any more
                    it = m_timedWorkItems.erase(it);
                } else {
                    // check for cancellation
                    const DurationMs timeToNextWork = timeToTrigger - it->executeTime;
                    if(timeToNextWork < 0) {
                        // this task should be triggered before task in list
                        m_timedWorkItems.insert(it, tItem);
                        inserted = true;
                        break;
                    }
                    ++it;
                }
            }
            if(!inserted) {
                m_timedWorkItems.push_back(tItem);
            }
            WorkQueue<queueItem>::m_conditionAdded.notify_one();
        } else {
            post(item);
        }
    }

    template <class queueItem>
    bool TimedWorkQueue<queueItem>::waitForWork(const int timeMs) {
        porting::mutex::scoped_lock lock(WorkQueue<queueItem>::m_mutex);

        // if there is nothing to do, need to wait for more work
        if (WorkQueue<queueItem>::m_workItems.empty()) {
            const AbsoluteTimeValue now = getNow(); // any task executing at or before this time will be processed now
            bool doWait = true;
            DurationMs minWakeupTime = timeMs;
            // find first active task and adjust timeout based on execution time
            typename TimedList::iterator it = m_timedWorkItems.begin();
            while(it != m_timedWorkItems.end()) {
                if(detail::taskCancelled(it->item)) {
                    // remove cancelled task, not needed any more
                    it = m_timedWorkItems.erase(it);
                } else {
                    // check for wakeup time of timed tasks, handle rollover
                    const AbsoluteTimeValue earliestTimedWork = m_timedWorkItems.front().executeTime;
                    const DurationMs timeToNextWork = earliestTimedWork - now;
                    if(timeToNextWork <= 0) {
                        // task time has been reached
                        doWait = false;
                    } else {
                        // wakeup once next task is ready to execute, reduce timeout to match
                        if(minWakeupTime == WorkQueue<queueItem>::NO_TIMEOUT || minWakeupTime > timeToNextWork) {
                            minWakeupTime = timeToNextWork;
                        }
                    }
                    // tasks are time ordered so we can stop now
                    break;
                }
            }
            // wait until new task added or timed task is due
            if(doWait) {
#ifdef DEBUG_TIMING
                m_stats.addStats(now, m_timedWorkItems.size(), minWakeupTime);
#endif
                struct predicate : public porting::ConditionPredicate::Predicate {
                    /// reference back to owner
                    TimedWorkQueue<queueItem>& self;
                    /// flag set to true if the queue had a timed item when this object was constructed
                    const bool hadTimedItem;
                    /// if hadTimedItem is true, this is the first timed item in the queue when this object was constructed
                    const AbsoluteTimeValue firstItemExecuteTime;

                    predicate(TimedWorkQueue<queueItem>& _self)
                        : self(_self)
                        , hadTimedItem(!_self.m_timedWorkItems.empty())
                        , firstItemExecuteTime(!_self.m_timedWorkItems.empty() ? _self.m_timedWorkItems.front().executeTime : 0)
                    {}

                    bool operator ()() {
                        bool waitCompleted = !self.m_workItems.empty() || self.m_waitInterrupted;
                        if(!waitCompleted && !self.m_timedWorkItems.empty()) {
                            const AbsoluteTimeValue currentTime = self.getNow();
                            // see if the first task trigger time has been reached
                            const AbsoluteTimeValue earliestTimedWork = self.m_timedWorkItems.front().executeTime;
                            const DurationMs timeToNextWork = earliestTimedWork - currentTime;
                            if(timeToNextWork <= 0) {
                                // task time has been reached
                                waitCompleted = true;
                            } else {
                                // check for other changes
                                const DurationMs timeToOriginalWork = hadTimedItem ? (firstItemExecuteTime - currentTime) : 0;
                                if(!hadTimedItem || timeToOriginalWork > timeToNextWork) {
                                    // new timed item has been added to the queue, before the one that was used to construct timeout
                                    // exiting now will lead to a spurious wakeup but the timeout will then be recalculated to account for the new wait time
                                    // this avoids the following scenario:
                                    // 1. queue event A to occur 10 seconds in the future
                                    // 2. start waiting for 10 seconds
                                    // 3. queue another event B to occur 3 seconds in the future
                                    // 4. need to wake up and recalculate wait even though neither event is due yet - otherwise event B will be delayed by wait for event A
#ifdef DEBUG_TIMING
                                    LOG_LOW("Waking up TimedWorkQueue because earlier event queued");
#endif
                                    waitCompleted = true;
                                }
                            }
                        }
                        return waitCompleted;
                    }
                };
                predicate p(*this);
                if (minWakeupTime != WorkQueue<queueItem>::NO_TIMEOUT) {
                    WorkQueue<queueItem>::m_conditionAdded.timed_wait(lock, porting::milliseconds(minWakeupTime), porting::ConditionPredicate(p));
                } else {
                    WorkQueue<queueItem>::m_conditionAdded.wait(lock, porting::ConditionPredicate(p));
                }
            }
        }

        // check if any timed task is ready and move to main task queue
        if(!m_timedWorkItems.empty()) {
            const AbsoluteTimeValue now = getNow(); // any task executing at or before this time will be processed now

            typename TimedList::iterator it = m_timedWorkItems.begin();
            while(it != m_timedWorkItems.end()) {
                if(detail::taskCancelled(it->item)) {
                    // remove cancelled task, not needed any more
                    it = m_timedWorkItems.erase(it);
                } else {
                    const DurationMs timeToNextWork = it->executeTime - now;
                    if(timeToNextWork <= 0) {
                        // task time has been reached
                        typename WorkQueue<queueItem>::PriorityQueueItem pItem = {it->item, PriorityQueue::PRIO_LOW};
                        WorkQueue<queueItem>::m_workItems.push_back(pItem);
                        it = m_timedWorkItems.erase(it);
                    } else {
                        // tasks are time ordered so we can stop now
                        break;
                    }
                }
            }
        }
        // remove any cancelled tasks
        typename porting::list<typename WorkQueue<queueItem>::PriorityQueueItem>::iterator it = WorkQueue<queueItem>::m_workItems.begin();
        while(it != WorkQueue<queueItem>::m_workItems.end()) {
            if(detail::taskCancelled(it->item)) {
                it = WorkQueue<queueItem>::m_workItems.erase(it);
            } else {
                ++it;
            }
        }
        // check if we have some work now
        return !WorkQueue<queueItem>::m_workItems.empty();
    }

} // namespace abr

#endif // TIMED_WORK_QUEUE
