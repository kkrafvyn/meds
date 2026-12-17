#ifndef TEST_ZEPHYR_KERNEL_H_
#define TEST_ZEPHYR_KERNEL_H_
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
typedef int32_t k_timeout_t;
#define K_NO_WAIT ((k_timeout_t)0)
#define K_FOREVER ((k_timeout_t)-1)
struct k_mutex { int locked; };
#define K_MUTEX_DEFINE(name) static struct k_mutex name = { 0 }
static inline void k_mutex_init(struct k_mutex *m) { m->locked = 0; }
static inline int k_mutex_lock(struct k_mutex *m, k_timeout_t timeout)
{ (void)timeout; if (m->locked) return -16; m->locked = 1; return 0; }
static inline void k_mutex_unlock(struct k_mutex *m) { m->locked = 0; }
static inline int snprintk(char *buf, size_t size, const char *fmt, ...) { va_list ap; va_start(ap, fmt); int n = vsnprintf(buf, size, fmt, ap); va_end(ap); return n; }
#ifdef MDP_TEST_CLOCK
extern int64_t mdp_test_uptime_ms;
static inline int64_t k_uptime_get(void) { return mdp_test_uptime_ms; }
#else
static inline int64_t k_uptime_get(void) { static int64_t now = 100; return ++now; }
#endif
struct k_msgq { size_t msg_size, max_msgs, used, head, tail; unsigned char *buffer; };
#define K_MSGQ_DEFINE(name, size, max, align) \
    static unsigned char name##_buffer[(size) * (max)]; \
    static struct k_msgq name = { (size), (max), 0U, 0U, 0U, name##_buffer }
static inline int k_msgq_put(struct k_msgq *q, const void *data, k_timeout_t timeout)
{
    (void)timeout;
    if (q->used == q->max_msgs) return -11;
    memcpy(q->buffer + (q->tail * q->msg_size), data, q->msg_size);
    q->tail = (q->tail + 1U) % q->max_msgs;
    q->used++;
    return 0;
}
static inline int k_msgq_get(struct k_msgq *q, void *data, k_timeout_t timeout)
{
    (void)timeout;
    if (q->used == 0U) return -11;
    memcpy(data, q->buffer + (q->head * q->msg_size), q->msg_size);
    q->head = (q->head + 1U) % q->max_msgs;
    q->used--;
    return 0;
}
#endif
