#ifndef SNAKEOS_TYPES_H
#define SNAKEOS_TYPES_H

/*
 * SnakeOS — Core type definitions
 * Standard fixed-width integer types for kernel use.
 * We define our own to avoid reliance on hosted libc headers.
 */

typedef unsigned char       uint8_t;
typedef unsigned short      uint16_t;
typedef unsigned int        uint32_t;
typedef unsigned long long  uint64_t;

typedef signed char         int8_t;
typedef signed short        int16_t;
typedef signed int          int32_t;
typedef signed long long    int64_t;

typedef uint32_t            size_t;
typedef int32_t             ssize_t;
typedef uint32_t            uintptr_t;

/* Boolean type */
typedef enum { false = 0, true = 1 } bool;

/* NULL pointer */
#define NULL ((void *)0)

#endif /* SNAKEOS_TYPES_H */
