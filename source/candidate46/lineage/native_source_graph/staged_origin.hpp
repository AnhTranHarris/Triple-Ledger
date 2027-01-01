#pragma once
#include <array>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
// V19/V20 resolve stage 2 by ordinal +12; V21 stage 1 by +4.
// A power-of-two directory of 32 live identities therefore has no legitimate
// simultaneous alias. A collision fails closed, not a lossy overwrite.
template<class T> class StagedOrigin {
 struct Slot {int id=-1;T value{};};
 std::array<Slot,32> slots{};
 int family=-1;size_t live=0,peak=0;
 Slot& slot(int id){if(id<0)throw std::logic_error("negative origin");return slots[unsigned(id)&31];}
public:
 void clear(){for(auto&s:slots){s.id=-1;s.value=T{};}live=0;family=-1;}
 void bind(int m,int k){if(family!=m){if(k!=0)throw std::logic_error("origin family transition without stage zero");clear();family=m;}}
 std::pair<T*,bool> emplace(int id,const T&v){auto&s=slot(id);if(s.id==id)return {&s.value,false};if(s.id!=-1)throw std::logic_error("staged origin capacity/expiry violation");s.id=id;s.value=v;++live;peak=std::max(peak,live);return {&s.value,true};}
 T& at(int id){auto&s=slot(id);if(s.id!=id)throw std::logic_error("missing staged origin");return s.value;}
 void erase(int id){auto&s=slot(id);if(s.id!=id)throw std::logic_error("missing staged origin retirement");s.id=-1;s.value=T{};--live;}
 size_t resident()const{return live;}size_t high_water()const{return peak;}
};
