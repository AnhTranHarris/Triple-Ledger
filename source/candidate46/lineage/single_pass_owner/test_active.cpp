#include <vector>
#include <random>
#include <iostream>
#include <array>
#include <stdexcept>
#include <cstring>
#define ActiveSourceRows ReferenceRows
#include "active_source_rows_reference.hpp"
#undef ActiveSourceRows
#include "active_source_rows.hpp"
struct Trade{size_t id;};struct Book{std::vector<Trade> actual;std::vector<int> by_id;size_t first=0;size_t resident()const{return actual.size()-first;}size_t first_index()const{return first;}};
struct Row{std::array<double,160>x{};int i=-1;};
int main(){std::mt19937 g(72);ReferenceRows<Row>a;ActiveSourceRows<Row>b;Book book;book.by_id.assign(200000,-1);uint64_t comparisons=0;for(size_t k=0;k<100000;k++){while(book.resident()&&(g()%3==0||book.resident()>50)){book.by_id[book.actual[book.first].id]=-1;++book.first;}auto&x=a.create(k,book);auto&y=b.create(k,book);if(x.i!=-1||y.i!=-1||x.x!=y.x)return 2;x.i=y.i=int(k);x.x[0]=y.x[0]=g();if(g()%4==0){size_t id=k*2+(g()%2);book.by_id[id]=book.actual.size();book.actual.push_back({id});}if(a.live.size()!=b.live.size()||a.peak!=b.peak)return 3;for(size_t i=k>=60?k-60:0;i<=k;i++){auto*r=a.get(i);auto*s=b.get(i);if(bool(r)!=bool(s)||r&&(r->x!=s->x||r->i!=s->i))return 4;++comparisons;}}
 std::cout<<"record_identity_checks="<<comparisons<<" peak_active="<<b.peak<<" reusable_slots="<<b.slots.size()<<" issued="<<100000<<"\n";}
