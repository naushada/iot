# iot-httpd: how a request reaches a worker

One **main thread** runs the ACE reactor. It accepts connections, reads and
parses requests, and owns every change to a connection's registration. A pool
of **worker threads** (`WorkerPool`, an `ACE_Task`) runs the handlers and
sends the responses.

`http.workers` sets the pool size (default 8, 0 = no pool). A change restarts
`iot-httpd`.

| Piece | Code |
|---|---|
| Accept loop and reactor tick | `modules/http-server/src/main.cpp` |
| Connection (`HttpSession`, an `ACE_Svc_Handler`) | `modules/http-server/src/session.cpp` |
| Job queue and workers | `modules/http-server/src/worker.cpp` |

## The two queues

| Queue | Direction | How |
|---|---|---|
| Job queue | main → worker | `submit()` puts a `JobBlock` (an `ACE_Message_Block` holding a function) with `putq`. A free worker takes it with `getq` in `svc()`. |
| Completion queue | worker → main | `post_to_reactor()` adds a function to a mutex-guarded list. The main loop runs it in `drain_reactor()`. |

`reactor()->notify()` only wakes the main thread early. If it is lost, the
completion still runs on the next tick (50 ms at most).

## Flowchart

```mermaid
flowchart TD
    subgraph main["Main thread (ACE reactor)"]
        A[accept connection] --> B[register HttpSession for READ]
        B --> C[handle_input: recv, TLS decrypt, parse]
        C --> D{request complete?}
        D -- no --> W[wait for more bytes]
        D -- yes --> E{needs a session<br/>and has none?}
        E -- yes --> F[send 401]
        E -- no --> G{pool size > 0?}
        G -- no --> H[route and send on this thread]
        G -- yes --> I[suspend_handler]
        I --> J["submit(job): putq"]
        R["drain_reactor: complete_response(sent)"] --> S{sent and keep-alive?}
        S -- yes --> T[resume_handler]
        S -- no --> U[remove_handler, close, delete session]
    end

    J --> Q[(job queue)]

    subgraph pool["Worker thread (svc)"]
        K["getq"] --> L["route(request) builds the response"]
        L --> M["send_n to the client<br/>gives up after 10 min with no room to write"]
        M --> N["post_to_reactor, then notify"]
    end

    Q --> K
    N --> P[(completion queue)]
    P --> R
    T --> W
```

## Sequence

```mermaid
sequenceDiagram
    participant C as Client
    participant M as Main thread (reactor)
    participant Q as Job queue
    participant W as Worker
    participant D as Completion queue

    W->>Q: getq (blocks while empty)
    C->>M: connect
    M->>M: register HttpSession (READ)
    C->>M: request bytes
    M->>M: recv, parse, check the session cookie
    M->>M: suspend_handler
    M->>Q: submit(job)
    Note over M: free to serve other connections
    Q-->>W: job
    W->>W: route(request)
    W->>C: send_n(response)
    Note over W,C: a slow client holds only this worker
    W->>D: post_to_reactor(complete_response)
    W-->>M: notify (wake up)
    M->>D: drain_reactor
    D-->>M: complete_response(sent)
    alt sent and keep-alive
        M->>M: resume_handler
    else failed or close
        M->>M: remove_handler, close, delete session
        M-->>C: connection closed
    end
```

## Why it is safe without a lock on the connection

While a worker owns a connection, its handler is suspended: the main thread
reads nothing from it and cannot close it. Ownership passes to the worker
through the job queue and back through the completion queue.

## What still runs on the main thread

The TLS handshake, parse errors, the `401` reply and, with no pool, the whole
request. All but the last send only a few bytes.

## Limits

- One request at a time per connection.
- A long-poll holds a worker while it waits, and a download holds one while it
  sends. When all are held, new requests wait in the job queue.
- On shutdown `stop()` queues one `MB_STOP` block per worker, behind the jobs
  already waiting, and joins the workers.
