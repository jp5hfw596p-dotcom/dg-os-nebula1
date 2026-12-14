#include "heap.h"
#define MAGIC UINT64_C(0x4E4542554C414850)
#define MAX_REGIONS 128U
typedef struct block{size_t size;uint64_t magic;uint32_t free,reserved;struct block*prev,*next;uint64_t pad;}block_t;
typedef struct{uintptr_t start,end;}region_t;
_Static_assert(sizeof(block_t)%NEBULA_HEAP_ALIGNMENT==0U,"header alignment");
static region_t regions[MAX_REGIONS];static size_t region_count;static block_t*first;static bool ready;static nebula_heap_page_provider_t provider;
static bool aligned_size(size_t n,size_t*out){if(!out||n>SIZE_MAX-15U)return false;*out=(n+15U)&~(size_t)15U;return true;}
static bool valid(const block_t*b){uintptr_t a=(uintptr_t)b;if(a>UINTPTR_MAX-sizeof(block_t))return false;for(size_t i=0;i<region_count;i++)if(a>=regions[i].start&&a+sizeof(block_t)<=regions[i].end)return true;return false;}
static bool contiguous(const block_t*a,const block_t*b){return (uintptr_t)(a+1)+a->size==(uintptr_t)b;}
static void merge(block_t*b){block_t*n=b->next;if(n&&n->free&&valid(n)&&n->magic==MAGIC&&contiguous(b,n)){b->size+=sizeof(block_t)+n->size;b->next=n->next;if(b->next)b->next->prev=b;n->magic=0;}}
void nebula_heap_set_page_provider(nebula_heap_page_provider_t p){provider=p;}
bool nebula_heap_add_region(void*mem,size_t size){
 if(!ready||!mem||((uintptr_t)mem&15U)||size<=sizeof(block_t)+16U||(uintptr_t)mem>UINTPTR_MAX-size||region_count==MAX_REGIONS)return false;
 uintptr_t start=(uintptr_t)mem,end=start+size;for(size_t i=0;i<region_count;i++)if(start<regions[i].end&&end>regions[i].start)return false;
 size_t pos=0;while(pos<region_count&&regions[pos].start<start)pos++;for(size_t i=region_count;i>pos;i--)regions[i]=regions[i-1U];regions[pos]=(region_t){start,end};region_count++;
 block_t*b=mem;b->size=size-sizeof(block_t);b->magic=MAGIC;b->free=1;b->reserved=0;b->pad=0;
 block_t*prev=NULL,*next=first;while(next&&(uintptr_t)next<start){prev=next;next=next->next;}b->prev=prev;b->next=next;if(prev)prev->next=b;else first=b;if(next)next->prev=b;
 if (prev != NULL) { merge(prev); }
 if (b->magic == MAGIC) { merge(b); }
 return true;
}
bool nebula_heap_init(void*mem,size_t size){ready=false;first=NULL;region_count=0;provider=NULL;ready=true;if(!nebula_heap_add_region(mem,size)){ready=false;first=NULL;region_count=0;return false;}return true;}
void*nebula_heap_alloc(size_t n){
 if (!ready || !n) return NULL;
 size_t need;
 if (!aligned_size(n, &need)) return NULL;
 for(;;){for(block_t*b=first;b;b=b->next){if(!valid(b)||b->magic!=MAGIC)return NULL;if(!b->free||b->size<need)continue;size_t rem=b->size-need;if(rem>=sizeof(block_t)+16U){block_t*s=(block_t*)((uint8_t*)(b+1)+need);s->size=rem-sizeof(block_t);s->magic=MAGIC;s->free=1;s->reserved=0;s->prev=b;s->next=b->next;s->pad=0;if(s->next)s->next->prev=s;b->next=s;b->size=need;}b->free=0;return b+1;}
  if (!provider || need > SIZE_MAX - sizeof(block_t)) return NULL;
  size_t actual = 0U;
  void *mem = provider(need + sizeof(block_t), &actual);
  if (!mem || actual < need + sizeof(block_t) || !nebula_heap_add_region(mem, actual)) return NULL;
 }
}
bool nebula_heap_free(void*p){if(!ready||!p)return false;block_t*b=first;while(b&&(void*)(b+1)!=p){if(!valid(b)||b->magic!=MAGIC)return false;b=b->next;}if(!b||!valid(b)||b->magic!=MAGIC||b->free)return false;b->free=1;merge(b);if(b->prev&&b->prev->free&&contiguous(b->prev,b)){b=b->prev;merge(b);}return true;}
size_t nebula_heap_free_bytes(void){size_t n=0;if(!ready)return 0;for(block_t*b=first;b;b=b->next){if(!valid(b)||b->magic!=MAGIC)return 0;if(b->free)n+=b->size;}return n;}
size_t nebula_heap_used_bytes(void){size_t n=0;if(!ready)return 0;for(block_t*b=first;b;b=b->next){if(!valid(b)||b->magic!=MAGIC)return 0;if(!b->free)n+=b->size;}return n;}
size_t nebula_heap_free_blocks(void){size_t n=0;if(!ready)return 0;for(block_t*b=first;b;b=b->next){if(!valid(b)||b->magic!=MAGIC)return 0;if(b->free)n++;}return n;}
