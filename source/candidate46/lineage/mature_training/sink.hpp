#pragma once
// Research-only binary transport. Normal trading build has no sink, no
// callback, no output file, no allocation and no model fitting.
#ifdef TL_MATURE_STREAM
#include <array>
#include <cstdint>
#include <cerrno>
#include <cstdlib>
#include <stdexcept>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/uio.h>
namespace tl_mature {
constexpr int64_t MAGIC=0x544c4d4154555245LL,VERSION=1;
struct Sink {
 int fd=-1;
 ~Sink(){if(fd>=0)::close(fd);}
 void open_once(){
  if(fd>=0)return;
  const char*path=std::getenv("TL_MATURE_FIFO");if(!path)throw std::logic_error("research sink has no external consumer");
  struct stat st{};if(::lstat(path,&st)||!S_ISFIFO(st.st_mode))throw std::logic_error("research sink must be a named pipe");
  fd=::open(path,O_WRONLY|O_CLOEXEC|O_NOFOLLOW);
  if(fd<0||::fstat(fd,&st)||!S_ISFIFO(st.st_mode))throw std::logic_error("research pipe open");
 }
 template<size_t N>void write(std::array<iovec,N>&v){
  size_t i=0;
  // One syscall per packet in the ordinary case, no concatenation/copy.
  // A short FIFO write advances the original gather-vector precisely.
  while(i<N){
   auto r=::writev(fd,v.data()+i,int(N-i));
   if(r<0&&errno==EINTR)continue;
   if(r<=0)throw std::logic_error("research consumer stopped");
   auto n=size_t(r);
   while(i<N&&n>=v[i].iov_len){n-=v[i].iov_len;++i;}
   if(i<N&&n){v[i].iov_base=static_cast<unsigned char*>(v[i].iov_base)+n;v[i].iov_len-=n;}
  }
 }
};
inline Sink sink;
inline int family=0; // frozen downstream bank, set before the first quote
template<class... T>void send(int stage,int phase,int origin,int d,int f,int kind,int bank,int j,int64_t dt,int64_t ft,int64_t mt,int pop,const T&...payload){
 if(d<0||f<=d||j<f||dt>ft||ft>mt||bank<1||bank>12)throw std::logic_error("invalid matured evidence frontier");
 constexpr size_t n=(sizeof(T)+...+0);
 static_assert(n<=16384,"bounded evidence packet");
 std::array<int64_t,15> h={MAGIC,VERSION,stage,phase,origin,d,f,kind,bank,j,dt,ft,mt,pop,int64_t(n)};
 std::array<iovec,1+sizeof...(T)> v{{{h.data(),sizeof h},{const_cast<void*>(static_cast<const void*>(&payload)),sizeof payload}...}};
 sink.open_once();sink.write(v);
}
}
#endif
