#define _GNU_SOURCE
#include <signal.h>
#include <sys/time.h>
#include <ucontext.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <dlfcn.h>
#include <stdint.h>
#include <fcntl.h>
#define MAX 250000
static uintptr_t pc[MAX]; static volatile sig_atomic_t n;
static void tick(int sig,siginfo_t *info,void *p){(void)sig;(void)info;sig_atomic_t k=n;if(k<MAX){pc[k]=((ucontext_t*)p)->uc_mcontext.gregs[REG_RIP];n=k+1;}}
__attribute__((constructor)) static void setup(void){if(!getenv("TL_EXT_SAMPLE"))return;struct sigaction s={0};s.sa_sigaction=tick;s.sa_flags=SA_SIGINFO|SA_RESTART;sigaction(SIGPROF,&s,NULL);struct itimerval t={{0,777},{0,777}};setitimer(ITIMER_PROF,&t,NULL);}
__attribute__((destructor)) static void finish(void){if(!getenv("TL_EXT_SAMPLE"))return;struct itimerval t={0};setitimer(ITIMER_PROF,&t,NULL);char name[256];snprintf(name,sizeof name,"%s.%d.tsv",getenv("TL_EXT_SAMPLE"),getpid());FILE*f=fopen(name,"w");if(!f)return;for(int k=0;k<n;k++){Dl_info d;if(dladdr((void*)pc[k],&d))fprintf(f,"%s\t%lx\t%s\n",d.dli_fname,(unsigned long)(pc[k]-(uintptr_t)d.dli_fbase),d.dli_sname?d.dli_sname:"");}fclose(f);}
