#include "paging.h"

#define ENTRY_PRESENT 0x001ULL
#define ENTRY_WRITE   0x002ULL
#define ENTRY_USER    0x004ULL
#define ENTRY_PWT     0x008ULL
#define ENTRY_PCD     0x010ULL
#define ENTRY_ACCESSED 0x020ULL
#define ENTRY_DIRTY   0x040ULL
#define ENTRY_LARGE   0x080ULL
#define ENTRY_GLOBAL  0x100ULL
#define ENTRY_LARGE_PAT 0x1000ULL
#define ENTRY_NX (1ULL << 63U)
#define EFER_MSR 0xC0000080U
#define EFER_NXE (1ULL << 11U)
#define CR0_WP (1ULL << 16U)
#define ENTRY_ADDRESS 0x000FFFFFFFFFF000ULL
#define LARGE_ADDRESS 0x000FFFFFFFE00000ULL
#define LARGE_PAGE_SIZE (2ULL * 1024ULL * 1024ULL)
#define LARGE_PAGE_MASK (LARGE_PAGE_SIZE - 1ULL)
#define PAGE_OFFSET_MASK (NEBULA_PAGE_SIZE - 1ULL)
#define ALLOWED_FLAGS (ENTRY_WRITE | ENTRY_USER | ENTRY_PWT | ENTRY_PCD | ENTRY_GLOBAL | NEBULA_PAGE_NO_EXECUTE)
#define LARGE_LEAF_FLAGS (ENTRY_PRESENT | ENTRY_WRITE | ENTRY_USER | ENTRY_PWT | ENTRY_PCD | ENTRY_ACCESSED | ENTRY_DIRTY | ENTRY_GLOBAL | ENTRY_NX)

static uint64_t *root_table;
static uint64_t *directory_pointer;
static uint64_t *directory_table;
static uint64_t *tables;
static size_t tables_capacity;
static size_t tables_used;
static bool paging_ready;
static bool nx_enabled;

static bool aligned_table(const uint64_t *table) {
    return table != NULL && (((uintptr_t)table & PAGE_OFFSET_MASK) == 0U);
}

static bool enable_nx(void) {
#ifdef NEBULA_PAGING_HOST_TEST
    return true;
#else
    uint32_t eax = 0x80000000U, ebx = 0U, ecx = 0U, edx = 0U;
    __asm__ volatile ("cpuid" : "+a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx));
    if (eax < 0x80000001U) return false;
    eax = 0x80000001U;
    __asm__ volatile ("cpuid" : "+a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx));
    if ((edx & (1U << 20U)) == 0U) return false;
    uint32_t msr_low = 0U, msr_high = 0U;
    __asm__ volatile ("rdmsr" : "=a"(msr_low), "=d"(msr_high) : "c"(EFER_MSR));
    uint64_t efer = ((uint64_t)msr_high << 32U) | msr_low;
    efer |= EFER_NXE;
    msr_low = (uint32_t)efer;
    msr_high = (uint32_t)(efer >> 32U);
    __asm__ volatile ("wrmsr" : : "a"(msr_low), "d"(msr_high), "c"(EFER_MSR));
    return true;
#endif
}

static uint64_t *allocate_table(void) {
    if (tables_used >= tables_capacity) return NULL;
    uint64_t *table = tables + (tables_used * 512U);
    ++tables_used;
    for (size_t i = 0U; i < 512U; ++i) table[i] = 0U;
    return table;
}

static void invalidate_page(uint64_t address) {
#ifndef NEBULA_PAGING_HOST_TEST
    __asm__ volatile ("invlpg (%0)" : : "r"((uintptr_t)address) : "memory");
#else
    (void)address;
#endif
}

static bool split_large_page(uint64_t *directory_entry) {
    const uint64_t old = *directory_entry;
    if ((old & (ENTRY_PRESENT | ENTRY_LARGE)) != (ENTRY_PRESENT | ENTRY_LARGE)) return false;
    uint64_t *table = allocate_table();
    if (table == NULL) return false;

    const uint64_t physical_base = old & LARGE_ADDRESS;
    const uint64_t leaf_flags = old & LARGE_LEAF_FLAGS;
    const uint64_t pat_flag = (old & ENTRY_LARGE_PAT) != 0U ? ENTRY_LARGE : 0U;
    for (uint64_t i = 0U; i < 512U; ++i) {
        table[i] = (physical_base + (i * NEBULA_PAGE_SIZE)) | leaf_flags | pat_flag;
    }

    uint64_t table_flags = ENTRY_PRESENT | ENTRY_WRITE;
    table_flags |= old & (ENTRY_USER | ENTRY_PWT | ENTRY_PCD | ENTRY_ACCESSED);
    *directory_entry = ((uint64_t)(uintptr_t)table & ENTRY_ADDRESS) | table_flags;
    return true;
}

static uint64_t *get_leaf_table(uint64_t virtual_address, bool create, bool user) {
    const uint64_t directory_index = (virtual_address >> 21U) & 0x1FFU;
    uint64_t *entry = &directory_table[directory_index];

    if ((*entry & ENTRY_PRESENT) == 0U) {
        if (!create) return NULL;
        uint64_t *table = allocate_table();
        if (table == NULL) return NULL;
        uint64_t flags = ENTRY_PRESENT | ENTRY_WRITE;
        if (user) flags |= ENTRY_USER;
        *entry = ((uint64_t)(uintptr_t)table & ENTRY_ADDRESS) | flags;
    } else if ((*entry & ENTRY_LARGE) != 0U) {
        if (!split_large_page(entry)) return NULL;
    }

    if (user) *entry |= ENTRY_USER;
    *entry |= ENTRY_WRITE;
    return (uint64_t *)(uintptr_t)(*entry & ENTRY_ADDRESS);
}

bool nebula_paging_init(uint64_t *pml4, uint64_t *pdpt, uint64_t *page_directory,
                        uint64_t *table_pool, size_t table_count, bool activate) {
    paging_ready = false;
    nx_enabled = false;
    if (!aligned_table(pml4) || !aligned_table(pdpt) ||
        !aligned_table(page_directory) || !aligned_table(table_pool) ||
        table_count == 0U || table_count > (SIZE_MAX / 512U)) return false;

    if ((pml4[0] & (ENTRY_PRESENT | ENTRY_ADDRESS)) !=
        (((uint64_t)(uintptr_t)pdpt & ENTRY_ADDRESS) | ENTRY_PRESENT)) return false;
    if ((pdpt[0] & (ENTRY_PRESENT | ENTRY_ADDRESS)) !=
        (((uint64_t)(uintptr_t)page_directory & ENTRY_ADDRESS) | ENTRY_PRESENT)) return false;

    root_table = pml4;
    directory_pointer = pdpt;
    directory_table = page_directory;
    tables = table_pool;
    tables_capacity = table_count;
    tables_used = 0U;
    nx_enabled = enable_nx();
    paging_ready = true;

    if (activate) {
#ifndef NEBULA_PAGING_HOST_TEST
        const uint64_t cr3 = (uint64_t)(uintptr_t)root_table;
        __asm__ volatile ("mov %0, %%cr3" : : "r"(cr3) : "memory");
        uint64_t cr0 = 0U;
        __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
        cr0 |= CR0_WP;
        __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0) : "memory");
#else
        paging_ready = false;
        return false;
#endif
    }
    return true;
}

bool nebula_paging_nx_available(void) {
    return paging_ready && nx_enabled;
}

bool nebula_paging_map(uint64_t virtual_address, uint64_t physical_address, uint64_t flags) {
    if (!paging_ready || (virtual_address & PAGE_OFFSET_MASK) != 0U ||
        (physical_address & PAGE_OFFSET_MASK) != 0U ||
        virtual_address >= NEBULA_PAGING_IDENTITY_LIMIT ||
        physical_address >= NEBULA_PAGING_IDENTITY_LIMIT ||
        (flags & ~ALLOWED_FLAGS) != 0U ||
        ((flags & NEBULA_PAGE_NO_EXECUTE) != 0U && !nx_enabled)) return false;

    if (((virtual_address >> 39U) & 0x1FFU) != 0U ||
        ((virtual_address >> 30U) & 0x1FFU) != 0U) return false;

    uint64_t *table = get_leaf_table(virtual_address, true, (flags & ENTRY_USER) != 0U);
    if (table == NULL) return false;
    const uint64_t table_index = (virtual_address >> 12U) & 0x1FFU;
    uint64_t entry_flags = ENTRY_PRESENT | (flags & (ENTRY_WRITE | ENTRY_USER | ENTRY_PWT | ENTRY_PCD | ENTRY_GLOBAL));
    if ((flags & NEBULA_PAGE_NO_EXECUTE) != 0U) entry_flags |= ENTRY_NX;
    table[table_index] = (physical_address & ENTRY_ADDRESS) | entry_flags;
    invalidate_page(virtual_address);
    return true;
}

bool nebula_paging_unmap(uint64_t virtual_address) {
    if (!paging_ready || (virtual_address & PAGE_OFFSET_MASK) != 0U ||
        virtual_address >= NEBULA_PAGING_IDENTITY_LIMIT) return false;
    if (((virtual_address >> 39U) & 0x1FFU) != 0U ||
        ((virtual_address >> 30U) & 0x1FFU) != 0U) return false;

    const uint64_t directory_index = (virtual_address >> 21U) & 0x1FFU;
    uint64_t *directory_entry = &directory_table[directory_index];
    if ((*directory_entry & ENTRY_PRESENT) == 0U) return false;
    if ((*directory_entry & ENTRY_LARGE) != 0U && !split_large_page(directory_entry)) return false;

    uint64_t *table = (uint64_t *)(uintptr_t)(*directory_entry & ENTRY_ADDRESS);
    const uint64_t table_index = (virtual_address >> 12U) & 0x1FFU;
    if ((table[table_index] & ENTRY_PRESENT) == 0U) return false;
    table[table_index] = 0U;
    invalidate_page(virtual_address);
    return true;
}

bool nebula_paging_translate(uint64_t virtual_address, uint64_t *physical_address) {
    if (!paging_ready || physical_address == NULL ||
        virtual_address >= NEBULA_PAGING_IDENTITY_LIMIT) return false;
    if (((virtual_address >> 39U) & 0x1FFU) != 0U ||
        ((virtual_address >> 30U) & 0x1FFU) != 0U) return false;

    const uint64_t directory_index = (virtual_address >> 21U) & 0x1FFU;
    const uint64_t directory_entry = directory_table[directory_index];
    if ((directory_entry & ENTRY_PRESENT) == 0U) return false;
    if ((directory_entry & ENTRY_LARGE) != 0U) {
        *physical_address = (directory_entry & LARGE_ADDRESS) | (virtual_address & LARGE_PAGE_MASK);
        return true;
    }

    const uint64_t *table = (const uint64_t *)(uintptr_t)(directory_entry & ENTRY_ADDRESS);
    const uint64_t table_index = (virtual_address >> 12U) & 0x1FFU;
    const uint64_t leaf = table[table_index];
    if ((leaf & ENTRY_PRESENT) == 0U) return false;
    *physical_address = (leaf & ENTRY_ADDRESS) | (virtual_address & PAGE_OFFSET_MASK);
    return true;
}

bool nebula_paging_get_flags(uint64_t virtual_address, uint64_t *flags) {
    if (!paging_ready || flags == NULL || virtual_address >= NEBULA_PAGING_IDENTITY_LIMIT) return false;
    if (((virtual_address >> 39U) & 0x1FFU) != 0U ||
        ((virtual_address >> 30U) & 0x1FFU) != 0U) return false;

    const uint64_t directory_entry = directory_table[(virtual_address >> 21U) & 0x1FFU];
    if ((directory_entry & ENTRY_PRESENT) == 0U) return false;
    uint64_t leaf = directory_entry;
    if ((directory_entry & ENTRY_LARGE) == 0U) {
        const uint64_t *table = (const uint64_t *)(uintptr_t)(directory_entry & ENTRY_ADDRESS);
        leaf = table[(virtual_address >> 12U) & 0x1FFU];
        if ((leaf & ENTRY_PRESENT) == 0U) return false;
    }
    uint64_t result = leaf & (ENTRY_WRITE | ENTRY_USER | ENTRY_PWT | ENTRY_PCD | ENTRY_GLOBAL);
    if ((leaf & ENTRY_NX) != 0U) result |= NEBULA_PAGE_NO_EXECUTE;
    *flags = result;
    return true;
}
