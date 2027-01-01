#pragma once
#include <vector>
#include <cstddef>
#include <stdexcept>
#include <utility>
// Circular reusable storage sized by live occupancy, not replay length.
// Only trivial market aggregate coordinates live here. Logical retirement
// destroys access; raw storage is reused, never used as a history directory.
namespace tl_frontier {
template<class T> class Ring {
 std::vector<T> a; size_t head=0,n=0;
 void grow(){
  std::vector<T>b(a.empty()?16:a.size()*2);
  for(size_t i=0;i<n;++i)b[i]=std::move((*this)[i]);
  a.swap(b);head=0;
 }
public:
 size_t size()const{return n;}
 bool empty()const{return !n;}
 T&operator[](size_t i){return a[(head+i)&(a.size()-1)];}
 const T&operator[](size_t i)const{return a[(head+i)&(a.size()-1)];}
 T&front(){return (*this)[0];}const T&front()const{return (*this)[0];}
 T&back(){return (*this)[n-1];}const T&back()const{return (*this)[n-1];}
 void clear(){n=0;head=0;}
 void pop_front(){head=(head+1)&(a.size()-1);--n;}
 void pop_back(){--n;}
 void push_back(const T&x){if(n==a.size())grow();(*this)[n++]=x;}
 void push_back(T&&x){if(n==a.size())grow();(*this)[n++]=std::move(x);}
 size_t capacity()const{return a.size();}
};
}
