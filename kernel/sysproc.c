#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if(t == SBRK_EAGER || n < 0) {
    if(growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if(addr + n < addr)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64
sys_sigalarm(void)
{
  int n;
  uint64 fn;
  // to do how to get func pointer
  argint(0, &n);
  argaddr(1, &fn);

  myproc()->sigfunc = (void(*)(void))fn;
  myproc()->sigtime = n;
  myproc()->sigcount = n;
  myproc()->siglock = 0;
  myproc()->waitsigret = 0;
  return 0;
}

uint64
sys_sigreturn(void)
{
  // restore registers from saved trapframe
  struct proc *p = myproc();

  p->trapframe->epc = p->trapframe->sig_epc;
  p->trapframe->ra = p->trapframe->sig_ra;
  p->trapframe->sp = p->trapframe->sig_sp;
  p->trapframe->gp = p->trapframe->sig_gp;
  p->trapframe->tp = p->trapframe->sig_tp;
  p->trapframe->t0 = p->trapframe->sig_t0;
  p->trapframe->t1 = p->trapframe->sig_t1;
  p->trapframe->t2 = p->trapframe->sig_t2;
  p->trapframe->s0 = p->trapframe->sig_s0;
  p->trapframe->s1 = p->trapframe->sig_s1;
  p->trapframe->s2 = p->trapframe->sig_s2;
  p->trapframe->s3 = p->trapframe->sig_s3;
  p->trapframe->s4 = p->trapframe->sig_s4;
  p->trapframe->s5 = p->trapframe->sig_s5;
  p->trapframe->s6 = p->trapframe->sig_s6;
  p->trapframe->s7 = p->trapframe->sig_s7;
  p->trapframe->s8 = p->trapframe->sig_s8;
  p->trapframe->s9 = p->trapframe->sig_s9;
  p->trapframe->s10 = p->trapframe->sig_s10;
  p->trapframe->s11 = p->trapframe->sig_s11;
  
  p->trapframe->a0 = p->trapframe->sig_a0;
  p->trapframe->a1 = p->trapframe->sig_a1;
  p->trapframe->a2 = p->trapframe->sig_a2;
  p->trapframe->a3 = p->trapframe->sig_a3;
  p->trapframe->a4 = p->trapframe->sig_a4;
  p->trapframe->a5 = p->trapframe->sig_a5;
  p->trapframe->a6 = p->trapframe->sig_a6;
  p->trapframe->a7 = p->trapframe->sig_a7;

  /* restore temporaries t3-t6 */
  p->trapframe->t3 = p->trapframe->sig_t3;
  p->trapframe->t4 = p->trapframe->sig_t4;
  p->trapframe->t5 = p->trapframe->sig_t5;
  p->trapframe->t6 = p->trapframe->sig_t6;
  p->waitsigret = 0;

  return 0;
}

