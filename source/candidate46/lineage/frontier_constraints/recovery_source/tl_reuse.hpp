#pragma once
#include <memory>
#include <memory_resource>
#include <map>
#include <set>
#include <deque>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>
// Per-owner pool, never indexed by historical quote or trade identity.
// Each node is destroyed at retirement, and only raw storage is kept for
// reuse up to the active high water. The owning allocator also travels with
// allocate_shared control blocks, so snapshots cannot dangle.
namespace tl_reuse {
struct Resource {
 std::pmr::unsynchronized_pool_resource memory{std::pmr::pool_options{8,65536}};
};
template<class T>struct A {
 using value_type=T;
 template<class U>friend struct A;
 using propagate_on_container_move_assignment=std::true_type;
 using propagate_on_container_swap=std::true_type;
 std::shared_ptr<Resource> resource;
 A():resource(std::make_shared<Resource>()){}
 A(const A&)=default;
 A& operator=(const A&)=default;
 template<class U>A(const A<U>&o)noexcept:resource(o.resource){}
 A select_on_container_copy_construction()const{return A();}
 T* allocate(std::size_t n){return static_cast<T*>(resource->memory.allocate(n*sizeof(T),alignof(T)));}
 void deallocate(T*p,std::size_t n)noexcept{resource->memory.deallocate(p,n*sizeof(T),alignof(T));}
 template<class U>bool operator==(const A<U>&o)const noexcept{return resource==o.resource;}
 template<class U>bool operator!=(const A<U>&o)const noexcept{return !(*this==o);}
};
template<class K,class T,class C=std::less<K>>using Map=std::map<K,T,C,A<std::pair<const K,T>>>;
template<class K,class C=std::less<K>>using Set=std::set<K,C,A<K>>;
template<class T>using Deque=std::deque<T,A<T>>;
}
