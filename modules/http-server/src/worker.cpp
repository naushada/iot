#include "worker.hpp"

#include <utility>

#include <ace/Log_Msg.h>
#include <ace/Message_Block.h>

namespace http_server {

namespace {

/// A queued job. An MB_STOP block ends the worker that takes it.
class JobBlock : public ACE_Message_Block {
public:
    explicit JobBlock(WorkerPool::Job fn) : job(std::move(fn)) {}
    JobBlock() { msg_type(ACE_Message_Block::MB_STOP); }

    WorkerPool::Job job;
};

}  // namespace

WorkerPool::WorkerPool(std::size_t threads) : m_threads(threads) {}

WorkerPool::~WorkerPool() { stop(); }

void WorkerPool::start() {
    std::lock_guard<std::mutex> lk(m_mtx);
    if (m_threads == 0 || m_started || m_stop) return;
    if (activate(THR_NEW_LWP | THR_JOINABLE,
                 static_cast<int>(m_threads)) == -1) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D httpd:thread:%t %M %N:%l worker activate "
                            "failed: %p\n"),
                   ACE_TEXT("activate")));
        return;  // submit() then runs jobs inline
    }
    m_started = true;
}

void WorkerPool::stop() {
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        if (m_stop) return;
        m_stop = true;
        if (!m_started) return;
        // One per worker, behind every job already queued.
        for (std::size_t i = 0; i < m_threads; ++i) putq(new JobBlock());
    }
    wait();
}

void WorkerPool::submit(Job job) {
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        if (m_started && !m_stop) {
            putq(new JobBlock(std::move(job)));
            return;
        }
    }
    // No pool, not started or shutting down → run on the caller's thread.
    job();
}

void WorkerPool::post_to_reactor(Job fn) {
    std::lock_guard<std::mutex> lk(m_reactor_mtx);
    m_reactor_jobs.push_back(std::move(fn));
}

void WorkerPool::drain_reactor() {
    // Swap out under the lock, then run unlocked so a callback may re-enter
    // post_to_reactor() (or block on I/O) without deadlocking the workers.
    std::vector<Job> jobs;
    {
        std::lock_guard<std::mutex> lk(m_reactor_mtx);
        jobs.swap(m_reactor_jobs);
    }
    for (auto& j : jobs) j();
}

int WorkerPool::svc() {
    for (;;) {
        ACE_Message_Block* mb = nullptr;
        if (getq(mb) == -1) return 0;
        const bool stop = mb->msg_type() == ACE_Message_Block::MB_STOP;
        if (!stop) static_cast<JobBlock*>(mb)->job();
        mb->release();
        if (stop) return 0;
    }
}

} // namespace http_server
