#include "reuse.hpp"
#include <cassert>
#include <iostream>
int main(){
 using namespace tl_reuse;
 A<int> a;A<int> b(std::move(a));assert(a==b);
 auto p=a.allocate(1);a.deallocate(p,1);
 Map<int,int> m;m.emplace(2,3);auto n=std::move(m);assert(n.at(2)==3);m.emplace(4,5);assert(m.at(4)==5);
 Deque<int> d;d.push_back(1);auto e=std::move(d);assert(e.front()==1);d.push_back(2);assert(d.back()==2);d=std::move(e);assert(d.front()==1);e.push_back(3);assert(e.back()==3);
 std::shared_ptr<int> x;{A<int> z;x=std::allocate_shared<int>(z,42);}assert(*x==42);x.reset();
 std::cout<<"Allocator moved-from reuse and shared ownership verified\n";
}
