#ifndef NEBULA_PAGING_H
#define NEBULA_PAGING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NEBULA_PAGE_SIZE 4096ULL
#define NEBULA_PAGING_IDENTITY_LIMIT (1ULL << 30)
#define NEBULA_PAGE_WRITE 0x002ULL
#define NEBULA_PAGE_USER  0x004ULL
#define NEBULA_PAGE_PWT   0x008ULL
#define NEBULA_PAGE_PCD   0x010ULL
#define NEBULA_PAGE_GLOBAL 0x100ULL
#define NEBULA_PAGE_NO_EXECUTE 0x200ULL

bool nebula_paging_init(uint64_t *pml4, uint64_t *pdpt, uint64_t *page_directory,
                        uint64_t *table_pool, size_t table_count, bool activate);
bool nebula_paging_map(uint64_t virtual_address, uint64_t physical_address, uint64_t flags);
bool nebula_paging_unmap(uint64_t virtual_address);
bool nebula_paging_translate(uint64_t virtual_address, uint64_t *physical_address);
bool nebula_paging_get_flags(uint64_t virtual_address, uint64_t *flags);
bool nebula_paging_nx_available(void);

#endif
