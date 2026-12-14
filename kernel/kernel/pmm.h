#ifndef NEBULA_PMM_H
#define NEBULA_PMM_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define NEBULA_PMM_PAGE_SIZE 4096ULL
extern volatile uint32_t nebula_pmm_debug_stage;
bool nebula_pmm_init(const void *, size_t, uint64_t, uint64_t, uint64_t, uint64_t);
uint64_t nebula_pmm_alloc_frame(void);
bool nebula_pmm_free_frame(uint64_t);
uint64_t nebula_pmm_free_frames(void);
uint64_t nebula_pmm_total_frames(void);
#endif
