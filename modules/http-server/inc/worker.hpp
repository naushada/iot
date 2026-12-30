#ifndef __http_server_worker_hpp__
#define __http_server_worker_hpp__

/// Fixed-size ACE_Task pool that handles HTTP requests off the reactor
/// thread (L18 / FUP-L18-1).
///
/// The reactor thread parses requests and submits a job per request. A
/// worker runs the (possibly blocking, e.g. long-poll) handler, builds the
/// response and sends it, so a slow receiver never holds up the reactor.
/// The worker then hands the connection back to the reactor to re-arm or
/// close it. See session.cpp.

#include <cstddef>
#include <functional>
#include <mutex>
#include <vector>

#include <ace/Synch_Traits.h>
#include <ace/Task.h>

namespace http_server {

class WorkerPool : public ACE_Task<ACE_MT_SYNCH> {
public:
    using Job = std::function<void()>;

    /// `threads == 0` makes submit() run the job inline (no pool) — the
    /// original single-threaded behaviour. Otherwise start() spins up
    /// `threads` workers.
    explicit WorkerPool(std::size_t threads);
    ~WorkerPool() override;

    WorkerPool(const WorkerPool&) = delete;
    WorkerPool& operator=(const WorkerPool&) = delete;

    /// Spawn the worker threads (no-op when threads == 0).
    void start();

    /// Stop accepting jobs, finish the queued ones and join all workers.
    /// Idempotent; also called by the destructor.
    void stop();

    /// Hand a job to the pool. When threads == 0 the job runs inline on
    /// the caller's thread (so callers need no special-casing).
    void submit(Job job);

    /// Queue a callback to be executed on the reactor thread. A worker uses
    /// this once it has sent a response, because only the reactor thread may
    /// resume or remove a handler. The reactor loop must call
    /// drain_reactor() once per iteration to run the queued callbacks.
    ///
    /// This deliberately replaces the old `reactor()->notify(this,
    /// EXCEPT_MASK)` handoff: that dispatch dropped ~half its wakeups under
    /// load. A mutex-guarded queue drained by the reactor is reliable; an
    /// optional bare notify() only nudges the reactor awake so the drain
    /// runs without tick latency.
    void post_to_reactor(Job fn);

    /// Run every callback queued via post_to_reactor() since the last call.
    /// MUST be called only from the reactor thread (the callbacks touch
    /// sockets / delete handlers).
    void drain_reactor();

    std::size_t size() const { return m_threads; }

    /// Worker thread body: runs queued jobs until told to stop.
    int svc() override;

private:
    const std::size_t m_threads;
    std::mutex        m_mtx;  // guards m_stop and m_started
    bool              m_stop = false;
    bool              m_started = false;

    // Reactor-thread completion queue (worker → reactor handoff).
    std::vector<Job> m_reactor_jobs;
    std::mutex       m_reactor_mtx;
};

} // namespace http_server

#endif
