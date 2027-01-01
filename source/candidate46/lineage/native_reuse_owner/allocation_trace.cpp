// Diagnostic-only glibc allocation turnover counter. Interpose the main
// replay thread during native advance, not interpreter/bootstrap/setup.
// Counts allocation requests (not resident bytes), including C++ new via malloc.
#include <cstdlib>
#include <cstdio>
#include <cstdint>
extern "C" void* __libc_malloc(size_t);
extern "C" void* __libc_calloc(size_t,size_t);
extern "C" void* __libc_realloc(void*,size_t);
extern "C" void __libc_free(void*);
static thread_local bool active=false;
static thread_local uint64_t requests=0,bytes=0,frees=0;
extern "C" void tl_audit_begin(){active=true;}
extern "C" void tl_audit_end(){active=false;}
extern "C" void tl_audit_report(){active=false;std::fprintf(stderr,"ALLOCATION_AUDIT requests=%llu bytes=%llu frees=%llu\n",(unsigned long long)requests,(unsigned long long)bytes,(unsigned long long)frees);}
extern "C" void* malloc(size_t n){if(active){++requests;bytes+=n;}return __libc_malloc(n);}
extern "C" void* calloc(size_t a,size_t b){if(active){++requests;bytes+=a*b;}return __libc_calloc(a,b);}
extern "C" void* realloc(void*p,size_t n){if(active){++requests;bytes+=n;}return __libc_realloc(p,n);}
extern "C" void free(void*p){if(active&&p)++frees;__libc_free(p);}
