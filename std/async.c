#include "async.h"
#include <stdlib.h>
#include <stdio.h>

// Global event loop
EventLoop* zenoc_event_loop = NULL;

// Event loop implementation
EventLoop* event_loop_create(void) {
    EventLoop* loop = (EventLoop*)malloc(sizeof(EventLoop));
    if (!loop) return NULL;
    
    loop->ready_queue_head = NULL;
    loop->ready_queue_tail = NULL;
    loop->waiting_tasks = NULL;
    loop->running = false;
    loop->task_count = 0;
    
    return loop;
}

void event_loop_destroy(EventLoop* loop) {
    if (!loop) return;
    
    // Clean up any remaining tasks
    Task* task = loop->ready_queue_head;
    while (task) {
        Task* next = task->next;
        task_destroy(task);
        task = next;
    }
    
    task = loop->waiting_tasks;
    while (task) {
        Task* next = task->next;
        task_destroy(task);
        task = next;
    }
    
    free(loop);
}

void event_loop_schedule(EventLoop* loop, Task* task) {
    if (!loop || !task) return;
    
    task->next = NULL;
    
    if (loop->ready_queue_tail) {
        loop->ready_queue_tail->next = task;
        loop->ready_queue_tail = task;
    } else {
        loop->ready_queue_head = task;
        loop->ready_queue_tail = task;
    }
    
    loop->task_count++;
}

void event_loop_run(EventLoop* loop) {
    if (!loop) return;
    
    loop->running = true;
    
    while (loop->running && (loop->ready_queue_head || loop->waiting_tasks)) {
        // Process ready tasks
        if (loop->ready_queue_head) {
            Task* task = loop->ready_queue_head;
            loop->ready_queue_head = task->next;
            
            if (!loop->ready_queue_head) {
                loop->ready_queue_tail = NULL;
            }
            
            task->next = NULL;
            
            // Run the task's state machine
            if (task->run) {
                task->run(task);
            }
            
            // If task is still running, reschedule it
            if (task->state != TASK_STATE_COMPLETED && 
                task->state != TASK_STATE_ERROR) {
                event_loop_schedule(loop, task);
            } else {
                loop->task_count--;
                // Task completed, clean up if no one is holding a reference
                if (!task->future || !task->future->waiting_task) {
                    task_destroy(task);
                }
            }
        }
        
        // Check waiting tasks to see if any are ready
        Task* prev = NULL;
        Task* current = loop->waiting_tasks;
        
        while (current) {
            Task* next = current->next;
            
            // Check if the task's future is ready
            if (current->future && future_is_ready(current->future)) {
                // Remove from waiting list
                if (prev) {
                    prev->next = next;
                } else {
                    loop->waiting_tasks = next;
                }
                
                // Add to ready queue
                current->next = NULL;
                event_loop_schedule(loop, current);
            } else {
                prev = current;
            }
            
            current = next;
        }
    }
    
    loop->running = false;
}

void event_loop_stop(EventLoop* loop) {
    if (loop) {
        loop->running = false;
    }
}

// Task implementation
Task* task_create(void (*run_func)(Task*), size_t context_size) {
    Task* task = (Task*)malloc(sizeof(Task));
    if (!task) return NULL;
    
    task->state = TASK_STATE_INITIAL;
    task->context = context_size > 0 ? calloc(1, context_size) : NULL;
    task->future = future_create();
    task->run = run_func;
    task->next = NULL;
    
    return task;
}

void task_destroy(Task* task) {
    if (!task) return;
    
    if (task->context) {
        free(task->context);
    }
    
    if (task->future) {
        future_destroy(task->future);
    }
    
    free(task);
}

void task_yield(Task* task) {
    // This function returns control to the event loop
    // The actual yielding is handled by returning from the run function
    task->state = TASK_STATE_READY;
}

void task_complete(Task* task, void* value) {
    if (!task) return;
    
    task->state = TASK_STATE_COMPLETED;
    
    if (task->future) {
        future_set_value(task->future, value);
    }
}

void task_error(Task* task, void* error) {
    if (!task) return;
    
    task->state = TASK_STATE_ERROR;
    
    if (task->future) {
        future_set_error(task->future, error);
    }
}

// Future implementation
Future* future_create(void) {
    Future* future = (Future*)malloc(sizeof(Future));
    if (!future) return NULL;
    
    future->status = FUTURE_PENDING;
    future->value = NULL;
    future->error = NULL;
    future->waiting_task = NULL;
    future->next = NULL;
    
    return future;
}

void future_destroy(Future* future) {
    if (!future) return;
    free(future);
}

void future_set_value(Future* future, void* value) {
    if (!future) return;
    
    future->value = value;
    future->status = FUTURE_READY;
    
    // Wake up waiting task if any
    if (future->waiting_task && zenoc_event_loop) {
        event_loop_schedule(zenoc_event_loop, future->waiting_task);
        future->waiting_task = NULL;
    }
}

void future_set_error(Future* future, void* error) {
    if (!future) return;
    
    future->error = error;
    future->status = FUTURE_ERROR;
    
    // Wake up waiting task if any
    if (future->waiting_task && zenoc_event_loop) {
        event_loop_schedule(zenoc_event_loop, future->waiting_task);
        future->waiting_task = NULL;
    }
}

void* future_get_value(Future* future) {
    if (!future || future->status != FUTURE_READY) return NULL;
    return future->value;
}

bool future_is_ready(Future* future) {
    return future && (future->status == FUTURE_READY || future->status == FUTURE_ERROR);
}

void future_await(Future* future, Task* task) {
    if (!future || !task) return;
    
    if (!future_is_ready(future)) {
        future->waiting_task = task;
        task->state = TASK_STATE_WAITING;
        
        // Remove task from ready queue and add to waiting list
        if (zenoc_event_loop) {
            // Add to waiting tasks
            task->next = zenoc_event_loop->waiting_tasks;
            zenoc_event_loop->waiting_tasks = task;
        }
    }
}

// Initialize and cleanup
void zenoc_async_init(void) {
    if (!zenoc_event_loop) {
        zenoc_event_loop = event_loop_create();
    }
}

void zenoc_async_cleanup(void) {
    if (zenoc_event_loop) {
        event_loop_destroy(zenoc_event_loop);
        zenoc_event_loop = NULL;
    }
}