#pragma once
#include <deque>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
struct TLRetainedOrdinals {
 std::deque<int> ids;size_t first=0,total=0;
 size_t size()const{return total;}
 void push_back(int d){ids.push_back(d);++total;}
 bool valid(size_t k)const{return k>=first&&k<total;}
 int operator[](size_t k)const{return ids.at(k-first);}
 template<class Map>void retire(const Map& rows){while(!ids.empty()&&!rows.count(ids.front())){ids.pop_front();++first;}}
};
