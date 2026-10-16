#ifndef SAMYAK_CONFIG_H
#define SAMYAK_CONFIG_H

/* ============================================================
 * Samyak OS — Compile-Time Profile Configuration
 *
 * Select via Makefile:
 *   make PROFILE=NANO      (2 KB boards)   CH32V003
 *   make PROFILE=MICRO     (8 KB boards)   CH32V006
 *   make PROFILE=SMALL     (32 KB boards)  GD32VF103
 *   make PROFILE=STANDARD  (256 KB boards) ARIES ECO  [DEFAULT]
 *   make PROFILE=FULL      (400 KB boards) ESP32-C3
 * ============================================================ */

/* Fixed addresses — same for all profiles */
#define CFG_USER_CODE_BASE   0x80400000UL
#define CFG_TASK_REGION_BASE 0x80500000UL

#if defined(PROFILE_NANO)
  #define CFG_PROFILE_NAME    "NANO"
  #define CFG_MAX_TASKS       2
  #define CFG_TASK_DATA_SIZE  256U
  #define CFG_TASK_GUARD_SIZE 256U
  #define CFG_TASK_STACK_SIZE 512U
  #define CFG_TASK_STRIDE     2048U
  #define CFG_IPC_QUEUE_DEPTH 2
  #define CFG_HEAP_BLOCK_SIZE 32U
  #define CFG_HEAP_BLOCKS     8
#elif defined(PROFILE_MICRO)
  #define CFG_PROFILE_NAME    "MICRO"
  #define CFG_MAX_TASKS       4
  #define CFG_TASK_DATA_SIZE  512U
  #define CFG_TASK_GUARD_SIZE 512U
  #define CFG_TASK_STACK_SIZE 1024U
  #define CFG_TASK_STRIDE     4096U
  #define CFG_IPC_QUEUE_DEPTH 2
  #define CFG_HEAP_BLOCK_SIZE 64U
  #define CFG_HEAP_BLOCKS     8
#elif defined(PROFILE_SMALL)
  #define CFG_PROFILE_NAME    "SMALL"
  #define CFG_MAX_TASKS       8
  #define CFG_TASK_DATA_SIZE  1024U
  #define CFG_TASK_GUARD_SIZE 1024U
  #define CFG_TASK_STACK_SIZE 2048U
  #define CFG_TASK_STRIDE     4096U
  #define CFG_IPC_QUEUE_DEPTH 4
  #define CFG_HEAP_BLOCK_SIZE 64U
  #define CFG_HEAP_BLOCKS     16
#elif defined(PROFILE_FULL)
  #define CFG_PROFILE_NAME    "FULL"
  #define CFG_MAX_TASKS       32
  #define CFG_TASK_DATA_SIZE  4096U
  #define CFG_TASK_GUARD_SIZE 4096U
  #define CFG_TASK_STACK_SIZE 4096U
  #define CFG_TASK_STRIDE     16384U
  #define CFG_IPC_QUEUE_DEPTH 4
  #define CFG_HEAP_BLOCK_SIZE 128U
  #define CFG_HEAP_BLOCKS     32
#else
  /* STANDARD (default) */
  #define CFG_PROFILE_NAME    "STANDARD"
  #define CFG_MAX_TASKS       16
  #define CFG_TASK_DATA_SIZE  2048U
  #define CFG_TASK_GUARD_SIZE 2048U
  #define CFG_TASK_STACK_SIZE 2048U
  #define CFG_TASK_STRIDE     8192U
  #define CFG_IPC_QUEUE_DEPTH 4
  #define CFG_HEAP_BLOCK_SIZE 128U
  #define CFG_HEAP_BLOCKS     16
#endif

/* Derived */
#define CFG_TASK_REGION_END \
    (CFG_TASK_REGION_BASE + (CFG_MAX_TASKS * CFG_TASK_STRIDE))

#define CFG_TASK_DATA_BASE(i)  (CFG_TASK_REGION_BASE + ((i) * CFG_TASK_STRIDE))
#define CFG_TASK_STACK_BASE(i) (CFG_TASK_DATA_BASE(i) + CFG_TASK_DATA_SIZE + CFG_TASK_GUARD_SIZE)
#define CFG_TASK_STACK_TOP(i)  (CFG_TASK_STACK_BASE(i) + CFG_TASK_STACK_SIZE)

/* NAPOT encoding: (size >> 3) - 1 */
#define CFG_NAPOT_BITS(size)   (((size) >> 3) - 1U)

#endif
