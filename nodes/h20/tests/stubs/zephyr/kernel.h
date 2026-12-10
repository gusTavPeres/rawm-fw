/* stubs minimos para compilar a logica pura no PC */
#pragma once
#include <stdbool.h>
#include <stdint.h>
struct k_spinlock { int x; };
typedef int k_spinlock_key_t;
static inline k_spinlock_key_t k_spin_lock(struct k_spinlock *l) { (void)l; return 0; }
static inline void k_spin_unlock(struct k_spinlock *l, k_spinlock_key_t k) { (void)l; (void)k; }
struct device;
