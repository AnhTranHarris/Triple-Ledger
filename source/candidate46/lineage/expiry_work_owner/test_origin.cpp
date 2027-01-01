#include "../native_source_graph/staged_origin.hpp"
#include <cassert>
#include <iostream>
#include <map>
#include <random>
int main(){StagedOrigin<std::array<int,2>> book;std::map<int,std::array<int,2>> ref;std::mt19937 rng(559);unsigned tests=0;int family=1;book.bind(family,0);for(int i=0;i<1000000;++i){if(i%193731==0){family=family%9+1;book.bind(family,0);ref.clear();}if(rng()%3==0){std::array<int,2> v{i,i+1};assert(book.emplace(i,v).second);ref.emplace(i,v);}auto it=ref.find(i-12);if(it!=ref.end()){assert(book.at(it->first)==it->second);book.erase(it->first);ref.erase(it);++tests;}assert(book.resident()==ref.size());++tests;}assert(book.high_water()<=13);std::cout<<"PASS "<<tests<<" checks; peak "<<book.high_water()<<" bounded staged origins\n";}
