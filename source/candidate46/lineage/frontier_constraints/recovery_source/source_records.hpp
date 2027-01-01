#pragma once
#include "tl_reuse.hpp"
#include <deque>
#include <array>
#include <map>
#include <stdexcept>
#include <utility>
#include <cstddef>
#include <algorithm>
namespace tl_source_records {
template<class T>struct Sequence {
 tl_reuse::Deque<T> live; size_t first=0,peak=0;
 size_t size()const{return first+live.size();}
 size_t first_index()const{return first;}
 size_t resident()const{return live.size();}
 bool empty()const{return live.empty();}
 void clear(){live.clear();first=0;}
 T& at(size_t id){return (*this)[id];} const T& at(size_t id)const{return (*this)[id];}
 bool contains(size_t id)const{return id>=first&&id<size();}
 T& operator[](size_t id){if(!contains(id))throw std::out_of_range("expired source ordinal");return live[id-first];}
 const T& operator[](size_t id)const{if(!contains(id))throw std::out_of_range("expired source ordinal");return live[id-first];}
 auto begin()const{return live.begin();}auto end()const{return live.end();}
 auto rbegin()const{return live.rbegin();}auto rend()const{return live.rend();}
 T& back(){return live.back();}const T& back()const{return live.back();}
 T& front(){return live.front();}const T& front()const{return live.front();}
 void push_back(const T&z){live.push_back(z);peak=std::max(peak,live.size());}
 void push_back(T&&z){live.push_back(std::move(z));peak=std::max(peak,live.size());}
 T& emplace_back(){live.emplace_back();peak=std::max(peak,live.size());return live.back();}
 void pop_front(){if(empty())throw std::logic_error("empty source sequence");live.pop_front();++first;}
};
// Current-only stage arena: ordinal size is monotonic even when the
// acknowledged batch becomes empty. No replay-sized allocation or deallocation.
template<class T,size_t N>struct CurrentBatch {
 std::array<T,N> storage{};size_t first=0,head=0,tail=0,peak=0;
 size_t size()const{return first+tail-head;}
 size_t first_index()const{return first;}
 size_t resident()const{return tail-head;}
 bool empty()const{return head==tail;}
 bool contains(size_t k)const{return k>=first&&k<size();}
 T& operator[](size_t k){if(!contains(k))throw std::out_of_range("expired current ordinal");return storage[head+k-first];}
 const T& operator[](size_t k)const{if(!contains(k))throw std::out_of_range("expired current ordinal");return storage[head+k-first];}
 T& at(size_t k){return (*this)[k];}const T& at(size_t k)const{return (*this)[k];}
 T& front(){return at(first);}const T& front()const{return at(first);}
 T& emplace_back(){if(tail==N)throw std::logic_error("current batch bound exceeded");auto&r=storage[tail++];r=T{};peak=std::max(peak,resident());return r;}
 void release(size_t end){if(end!=size())throw std::logic_error("unacknowledged event batch");first=end;head=tail=0;}
 void pop_front(){if(empty())throw std::logic_error("empty current batch");++head;++first;if(empty())head=tail=0;}
};
template<class T>struct Sparse {
 tl_reuse::Map<size_t,T> live;size_t capacity=0,peak=0,issued=0,retired=0,last=0;
 size_t size()const{return capacity;}
 size_t resident()const{return live.size();}
 bool contains(size_t k)const{return live.count(k)!=0;}
 void resize(size_t n){if(n<capacity)throw std::logic_error("source capacity shrink");capacity=n;}
 template<class... Args> T& activate(size_t k,Args&&...args){if(k>=capacity||(issued&&k<=last))throw std::logic_error("invalid source identity");last=k;++issued;auto&z=live.try_emplace(k,std::forward<Args>(args)...).first->second;peak=std::max(peak,live.size());return z;}
 T& at(size_t k){return live.at(k);}const T& at(size_t k)const{return live.at(k);}
 T& operator[](size_t k){return at(k);}const T& operator[](size_t k)const{return at(k);}
 void pop_front(){live.erase(live.begin());++retired;}
};
}
