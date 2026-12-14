#include "../kernel/heap.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define PAGE 4096U
static uint8_t arena[8192] __attribute__((aligned(16)));
static uint8_t pages[8][PAGE] __attribute__((aligned(4096)));
static size_t supplied;
static void *provider(size_t need,size_t *actual){if(!actual||!need)return NULL;size_t n=(need+PAGE-1U)/PAGE;if(n>8U-supplied)return NULL;void*p=&pages[supplied][0];supplied+=n;*actual=n*PAGE;return p;}
int main(void){
 assert(!nebula_heap_init(NULL,sizeof(arena)));assert(!nebula_heap_init(arena+1,sizeof(arena)-1U));assert(nebula_heap_init(arena,sizeof(arena)));
 size_t initial=nebula_heap_free_bytes();assert(initial>8000U);assert(!nebula_heap_alloc(0U));
 uint8_t*a=nebula_heap_alloc(33U),*b=nebula_heap_alloc(128U),*c=nebula_heap_alloc(257U);assert(a&&b&&c);
 assert(!((uintptr_t)a&15U)&&!((uintptr_t)b&15U)&&!((uintptr_t)c&15U));
 for (size_t i = 0U; i < 33U; ++i) a[i] = (uint8_t)i;
 for (size_t i = 0U; i < 128U; ++i) b[i] = (uint8_t)(i ^ 0x5AU);
 for (size_t i = 0U; i < 257U; ++i) c[i] = (uint8_t)(i + 3U);
 assert(nebula_heap_used_bytes()>=432U&&nebula_heap_free_blocks()==1U);
 assert(nebula_heap_free(b)&&!nebula_heap_free(b)&&!nebula_heap_free(arena));assert(nebula_heap_free(a)&&nebula_heap_free(c));
 assert(nebula_heap_free_blocks()==1U&&nebula_heap_used_bytes()==0U&&nebula_heap_free_bytes()==initial);
 uint8_t*large=nebula_heap_alloc(initial);assert(large&&!nebula_heap_alloc(16U));assert(nebula_heap_free(large)&&nebula_heap_free_bytes()==initial);
 nebula_heap_set_page_provider(provider);uint8_t*x=nebula_heap_alloc(16000U);assert(x&&supplied>=4U);
 assert(!((uintptr_t)x&15U));x[0]=0xA5U;x[15999U]=0x5AU;assert(x[0]==0xA5U&&x[15999U]==0x5AU);
 assert(nebula_heap_free(x)&&nebula_heap_used_bytes()==0U&&nebula_heap_free_bytes()>initial&&nebula_heap_free_blocks()>=2U);
 puts("Kernel heap allocator and PMM page-growth unit tests passed.");return 0;
}
