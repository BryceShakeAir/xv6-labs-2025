// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

void freerange(void *pa_start);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct kmem {
  struct spinlock lock;
  struct run *freelist;
} ;

static uint const numCPU = 4;

struct kmem kmem[4];
static int cnt = 0;
void
kinit()
{

  push_off();
  
  int cpu = cpuid();
  char name[16];
  snprintf(name, sizeof(name), "kmem%d", cpu);
  initlock(&kmem[cpu].lock, name);
  // printf("kinit: initialized kmem%d\n", cpu);
  freerange(end);
  pop_off();
}

void *steal(int cpu) {

  // printf("steal: kmem%d is stealing a page\n", cpu);
  for (int i=0;i<numCPU;i++) {
    if (i == cpu) continue;
    acquire(&kmem[i].lock);
    struct run *r = kmem[i].freelist;
    if (r) {
      kmem[i].freelist = r->next;
      cnt--;
      release(&kmem[i].lock);
      // printf("steal: kmem%d stole a page from kmem%d, count %d\n", cpu, i, cnt);
      return r;
    }
    release(&kmem[i].lock);
  }

  return 0;
}

void
freerange(void *pa_start)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);

  uint64 sz = PHYSTOP - (uint64)p;
  printf("free pages : %ld\n", sz / PGSIZE);
  uint64 blocksz = ((sz / PGSIZE) / numCPU) * PGSIZE;
  int cpu = cpuid();
  printf("number of cpus: %d, block size for kmem%d: %ld bytes\n", numCPU, cpu, blocksz);
  p += cpu * blocksz;
  // uint64 pstart = (uint64)p;

  uint64 last = MIN((uint64)p + blocksz, PHYSTOP);
  int cnt = 0;
  for(; (uint64)p + PGSIZE <= last; p += PGSIZE)
    kfree(p), cnt++;

  printf("freerange: kmem%d added %d pages, total %d bytes\n", cpu, cnt, cnt * PGSIZE);

  // for (int i=0;i<cnt;i++) {
  //   kalloc();
  // }

  // for (int i=0;i<cnt;i++) {
  //   kfree((void*)(pstart));
  //   pstart += PGSIZE;
  // }

  // printf("freerange: kmem%d sanity check done\n", cpu);


}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  push_off();
  int cpu = cpuid();  

  acquire(&kmem[cpu].lock);
  r->next = kmem[cpu].freelist;
  kmem[cpu].freelist = r;
  cnt++;
  release(&kmem[cpu].lock);

  pop_off();
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  push_off();

  int cpu = cpuid();
  acquire(&kmem[cpu].lock);
  r = kmem[cpu].freelist;

  if(r) {
    kmem[cpu].freelist = r->next;
    cnt--;
    release(&kmem[cpu].lock);
  } else {
      // printf("kalloc: kmem%d out of memory and count %d\n", cpu, cnt);
      release(&kmem[cpu].lock);
      r = steal(cpu);
      if (r==0) {
        // printf("kalloc: kmem%d steal failed, out of memory\n", cpu);
      }
  }
  pop_off();

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk
  return (void*)r;
}
