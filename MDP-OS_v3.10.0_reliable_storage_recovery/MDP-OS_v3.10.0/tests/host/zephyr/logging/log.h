#ifndef TEST_ZEPHYR_LOG_H_
#define TEST_ZEPHYR_LOG_H_
#include <stdio.h>
#define LOG_MODULE_REGISTER(name, level)
#define LOG_INF(...) do { if (0) { (void)printf(__VA_ARGS__); } } while (0)
#define LOG_WRN(...) do { if (0) { (void)printf(__VA_ARGS__); } } while (0)
#define LOG_ERR(...) do { if (0) { (void)printf(__VA_ARGS__); } } while (0)
#define LOG_LEVEL_INF 3
#endif
