// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

// Reference counts for physical pages.
// Indexed by physical address / PGSIZE.
#define NPAGE (PHYSTOP / PGSIZE)
static int refcnt[NPAGE];
static struct spinlock refcnt_lock;

static inline uint64
pa2idx(uint64 pa)
{
  return pa / PGSIZE;
}

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  initlock(&refcnt_lock, "refcnt");
  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE){
    // Mark page as referenced once so kfree() can drop it to zero
    // and add it to the freelist.
    uint64 idx = pa2idx((uint64)p);
    if(idx >= NPAGE)
      panic("freerange");
    acquire(&refcnt_lock);
    refcnt[idx] = 1;
    release(&refcnt_lock);
    kfree(p);
  }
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

  uint64 idx = pa2idx((uint64)pa);
  if(idx >= NPAGE)
    panic("kfree");

  acquire(&refcnt_lock);
  if(refcnt[idx] < 1)
    panic("kfree: refcnt");
  refcnt[idx]--;
  int n = refcnt[idx];
  release(&refcnt_lock);

  // still referenced by someone else.
  if(n > 0)
    return;

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if(r){
    memset((char*)r, 5, PGSIZE); // fill with junk

    uint64 idx = pa2idx((uint64)r);
    if(idx >= NPAGE)
      panic("kalloc");

    acquire(&refcnt_lock);
    refcnt[idx] = 1;
    release(&refcnt_lock);
  }

  return (void*)r;
}

// Increment the reference count for a physical page.
void
kref_inc(uint64 pa)
{
  uint64 idx = pa2idx(pa);
  if(idx >= NPAGE)
    panic("kref_inc");

  acquire(&refcnt_lock);
  if(refcnt[idx] < 1)
    panic("kref_inc: refcnt");
  refcnt[idx]++;
  release(&refcnt_lock);
}

// Return the current reference count for a physical page.
int
kref_get(uint64 pa)
{
  uint64 idx = pa2idx(pa);
  if(idx >= NPAGE)
    panic("kref_get");

  acquire(&refcnt_lock);
  int n = refcnt[idx];
  release(&refcnt_lock);
  return n;
}
