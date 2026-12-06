#pragma once

#include "falcon/Api.hpp"

#include <cstdint>
#include <functional>
#include <memory>

namespace falcon {
    class Scheduler {
    public:
        /** Runs once after ticks ticks; 0 runs on the next tick. */
        uint64_t delay(uint64_t ticks, std::function<void()> task) const {
            return schedule(ticks, 0, std::move(task));
        }

        /** Runs every periodTicks ticks, the first time after one period. */
        uint64_t repeat(uint64_t periodTicks, std::function<void()> task) const {
            return schedule(periodTicks, periodTicks, std::move(task));
        }

        /** Runs every periodTicks ticks, the first time after delayTicks. */
        uint64_t repeat(uint64_t delayTicks, uint64_t periodTicks, std::function<void()> task) const {
            return schedule(delayTicks, periodTicks, std::move(task));
        }

        /**
         * Runs work on the plugin worker thread, shared by every plugin, then done on the main thread. work must not
         * touch players, entities or levels.
         */
        uint64_t async(std::function<void()> work, std::function<void()> done = nullptr) const {
            auto *job = new AsyncJob{std::move(work), std::move(done)};
            const uint64_t id = detail::api().runAsync(detail::plugin(), &runWork, &runDone, job);
            if (id == 0)
                delete job;
            return id;
        }

        /** Cancels a delayed or repeating task; an async job always runs. */
        void cancel(uint64_t task) const {
            detail::api().cancelTask(task);
            detail::retire(detail::gTasks, task);
        }

    private:
        struct Task {
            uint64_t mId = 0;
            bool mOnce = false;
            std::function<void()> mAction;
        };

        struct AsyncJob {
            std::function<void()> mWork;
            std::function<void()> mDone;
        };

        static uint64_t schedule(uint64_t delayTicks, uint64_t periodTicks, std::function<void()> action) {
            auto task = std::make_shared<Task>();
            task->mOnce = periodTicks == 0;
            task->mAction = std::move(action);
            task->mId = detail::api().scheduleTask(detail::plugin(), &run, task.get(), delayTicks, periodTicks);
            if (task->mId != 0)
                detail::gTasks[task->mId] = task;
            return task->mId;
        }

        static void run(void *userData) {
            auto *task = static_cast<Task *>(userData);
            const uint64_t id = task->mId;
            const bool once = task->mOnce;
            detail::guarded("A task threw an exception", [&] {
                task->mAction();
            });
            // a task that cancelled itself was already retired
            if (once)
                detail::gTasks.erase(id);
        }

        static void runWork(void *userData) {
            detail::guarded("An asynchronous task threw an exception", [&] {
                static_cast<AsyncJob *>(userData)->mWork();
            });
        }

        static void runDone(void *userData) {
            std::unique_ptr<AsyncJob> job(static_cast<AsyncJob *>(userData));
            if (!job->mDone)
                return;

            detail::guarded("An asynchronous callback threw an exception", [&] {
                job->mDone();
            });
        }
    };
}
