#pragma once
#include <vector>
#include <cstddef>
#include <algorithm>
#include <stdexcept>
// Compact chronological identity directory. Records occupy reusable slots;
// removing an identity destroys its evidence. No historical index or tree nodes.
template<class T> struct ActiveSourceRows {
 struct Slot{size_t id=size_t(-1);T value{};};
 struct Live {
  std::vector<size_t> ids;
  size_t size()const{return ids.size();}
 } live;
 std::vector<Slot> slots;std::vector<size_t> free_slots;
 size_t last=size_t(-1),peak=0;
 void retire(size_t slot){slots[slot].value=T{};slots[slot].id=size_t(-1);free_slots.push_back(slot);}
 template<class Ledger> T& create(size_t k,const Ledger&b){
  if(last!=size_t(-1)&&k<=last)throw std::logic_error("source offer reversal");
  auto&a=live.ids;size_t n=0;
  if(b.resident()==0)n=a.size();
  else{size_t first=b.actual[b.first_index()].id/2;while(n<a.size()&&slots[a[n]].id<first)++n;}
  for(size_t i=0;i<n;++i)retire(a[i]);if(n)a.erase(a.begin(),a.begin()+n);
  if(!a.empty()&&slots[a.back()].id==last&&b.by_id[2*last]<0&&b.by_id[2*last+1]<0){retire(a.back());a.pop_back();}
  size_t p;if(free_slots.empty()){p=slots.size();slots.emplace_back();}else{p=free_slots.back();free_slots.pop_back();}
  slots[p].id=k;a.push_back(p);last=k;peak=std::max(peak,a.size());return slots[p].value;
 }
 const T* get(size_t k)const{auto&a=live.ids;if(a.empty()||k<slots[a.front()].id||k>slots[a.back()].id)return nullptr;
  if(slots[a.back()].id==k)return &slots[a.back()].value;
  auto i=std::lower_bound(a.begin(),a.end(),k,[&](size_t s,size_t id){return slots[s].id<id;});return i==a.end()||slots[*i].id!=k?nullptr:&slots[*i].value;}
 T& at(size_t k){return const_cast<T&>(static_cast<const ActiveSourceRows&>(*this).at(k));}
 const T& at(size_t k)const{auto*p=get(k);if(!p)throw std::out_of_range("expired source identity");return *p;}
};
