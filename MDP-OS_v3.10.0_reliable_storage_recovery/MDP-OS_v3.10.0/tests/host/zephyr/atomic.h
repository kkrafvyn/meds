#ifndef TEST_ZEPHYR_ATOMIC_H_
#define TEST_ZEPHYR_ATOMIC_H_
typedef int atomic_t;
static inline void atomic_clear(atomic_t *value) { *value = 0; }
static inline atomic_t atomic_inc(atomic_t *value) { return ++(*value); }
static inline atomic_t atomic_get(const atomic_t *value) { return *value; }
#endif
