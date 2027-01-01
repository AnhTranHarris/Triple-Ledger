#pragma once
#include <vector>
#include <utility>
#include <cstddef>
#include <algorithm>
// A reusable circular allocation, sized to concurrent retained state rather
// than replay length. Active objects alone are addressable; expired slots
// are overwritten with zero/default state immediately. No per-block churn.
template<class T>class ResidentRing {
 std::vector<T> data;
 size_t start=0,count=0;
 void grow(){
  std::vector<T> next(data.empty()?16:2*data.size());
  for(size_t i=0;i<count;i++)next[i]=std::move((*this)[i]);
  data.swap(next);start=0;
 }
public:
 size_t size()const{return count;}bool empty()const{return !count;}
 T& operator[](size_t i){return data[(start+i)&(data.size()-1)];}
 const T& operator[](size_t i)const{return data[(start+i)&(data.size()-1)];}
 T& front(){return (*this)[0];}const T&front()const{return (*this)[0];}
 T& back(){return (*this)[count-1];}const T&back()const{return (*this)[count-1];}
 void push_back(const T&v){if(count==data.size())grow();(*this)[count++]=v;}
 template<class... A>void emplace_back(A&&...a){T z(std::forward<A>(a)...);push_back(z);}
 void pop_front(){front()=T{};start=(start+1)&(data.size()-1);--count;}
 void pop_back(){back()=T{};--count;}
 struct iterator{ResidentRing*p;size_t i;T&operator*()const{return (*p)[i];}iterator&operator++(){++i;return*this;}bool operator!=(const iterator&o)const{return i!=o.i;}};
 iterator begin(){return {this,0};}iterator end(){return {this,count};}
};
