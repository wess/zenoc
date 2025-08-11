#ifndef ZENOC_ASYNC_H
#define ZENOC_ASYNC_H

#include <stdbool.h>
#include <stdint.h>

// Forward declarations
typedef struct Task Task;
typedef struct EventLoop EventLoop;
typedef struct Future Future;

// Task states for the state machine
typedef enum {
    TASK_STATE_INITIAL = 0,
    TASK_STATE_RUNNING = 1,
    TASK_STATE_WAITING = 2,
    TASK_STATE_READY = 3,
    TASK_STATE_COMPLETED = 4,
    TASK_STATE_ERROR = 5
} TaskState;

// Future status
typedef enum {
    FUTURE_PENDING = 0,
    FUTURE_READY = 1,
    FUTURE_ERROR = 2
} FutureStatus;

// Future structure - represents an async value
struct Future {
    FutureStatus status;
    void* value;
    void* error;
    Task* waiting_task;  // Task waiting on this future
    Future* next;        // For chaining futures
};

// Task structure - represents an async function execution
struct Task {
    int state;           // Current state in state machine
    void* context;       // Preserved local variables
    Future* future;      // Future this task will complete
    void (*run)(Task*);  // State machine function
    Task* next;          // Next task in queue
};

// Event loop structure
struct EventLoop {
    Task* ready_queue_head;
    Task* ready_queue_tail;
    Task* waiting_tasks;
    bool running;
    int task_count;
};

// Global event loop instance
extern EventLoop* zenoc_event_loop;

// Event loop functions
EventLoop* event_loop_create(void);
void event_loop_destroy(EventLoop* loop);
void event_loop_run(EventLoop* loop);
void event_loop_schedule(EventLoop* loop, Task* task);
void event_loop_stop(EventLoop* loop);

// Task functions
Task* task_create(void (*run_func)(Task*), size_t context_size);
void task_destroy(Task* task);
void task_yield(Task* task);
void task_complete(Task* task, void* value);
void task_error(Task* task, void* error);

// Future functions
Future* future_create(void);
void future_destroy(Future* future);
void future_set_value(Future* future, void* value);
void future_set_error(Future* future, void* error);
void* future_get_value(Future* future);
bool future_is_ready(Future* future);
void future_await(Future* future, Task* task);

// Utility macros for state machine generation
#define ASYNC_BEGIN(task) switch((task)->state) { case 0:
#define ASYNC_YIELD(task, new_state) \
    do { \
        (task)->state = (new_state); \
        task_yield(task); \
        return; \
        case (new_state):; \
    } while(0)
#define ASYNC_AWAIT(task, future, state) \
    do { \
        if (!future_is_ready(future)) { \
            future_await((future), (task)); \
            (task)->state = (state); \
            return; \
        } \
        case (state):; \
    } while(0)
#define ASYNC_END(task) \
    default: break; } \
    task_complete((task), NULL)

// Initialize the async runtime
void zenoc_async_init(void);
void zenoc_async_cleanup(void);

#endif // ZENOC_ASYNC_H