#pragma once
#include <vector>
#include <cstdint>
#include <cstddef>
#include <stdexcept>
#include <algorithm>
namespace tl_minute {
// One-hour lifetime = at most 61 concurrently authorized minute keys.
// Capacity grows only with active occupancy, never elapsed market age.
// Removal destroys the actual statistical payload at its retirement, and
// never shifts the live suffix. Delayed maturities insert only in live range.
constexpr int64_t span=60000, horizon=3600000;
inline int64_t next_cutoff(int64_t t){return ((t-1)/span+1)*span+1;}
template<class T> class Buckets {
 std::vector<T> a;size_t head=0,n=0;
 void grow(){if(n>=61)throw std::logic_error("minute evidence horizon exceeded");std::vector<T>b(a.empty()?1:a.size()*2);for(size_t i=0;i<n;++i)b[i]=(*this)[i];for(size_t i=0;i<n;++i)(*this)[i]=T{};a.swap(b);head=0;}
public:
 bool empty()const{return n==0;}size_t size()const{return n;}size_t capacity()const{return a.size();}
 T&operator[](size_t i){return a[(head+i)&(a.size()-1)];}const T&operator[](size_t i)const{return a[(head+i)&(a.size()-1)];}
 T&front(){return (*this)[0];}const T&front()const{return (*this)[0];}T&back(){return (*this)[n-1];}const T&back()const{return (*this)[n-1];}
 void pop_front(){if(!n)throw std::logic_error("empty minute evidence");(*this)[0]=T{};head=(head+1)&(a.size()-1);--n;}
 void clear(){while(n)pop_front();head=0;}
 void push_back(const T&v){if(n>=61)throw std::logic_error("minute evidence horizon exceeded");if(n==a.size())grow();(*this)[n++]=v;}
 size_t lower(int64_t t)const{size_t l=0,r=n;while(l<r){size_t m=l+(r-l)/2;if((*this)[m].t<t)l=m+1;else r=m;}return l;}
 T& find_or_insert(int64_t t,const T&fresh){if(n&&back().t==t)return back();if(!n||back().t<t){push_back(fresh);return back();}auto i=lower(t);if(i<n&&(*this)[i].t==t)return (*this)[i];if(n>=61)throw std::logic_error("minute evidence horizon exceeded");if(n==a.size())grow();++n;for(size_t j=n-1;j>i;j--)(*this)[j]=(*this)[j-1];(*this)[i]=fresh;return (*this)[i];}
};
}
