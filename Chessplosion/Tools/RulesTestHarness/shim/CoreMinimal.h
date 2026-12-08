// Minimal Unreal shim so the pure rules code can be compiled and tested off-engine.
#pragma once
#include <cstdint>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>
#include <initializer_list>
#include <climits>
#include <cstdlib>
#include <string>
using int32 = int32_t; using uint8 = uint8_t; using uint32 = uint32_t;
#define INDEX_NONE (-1)
#define MAX_int32 INT32_MAX
#define MIN_int32 INT32_MIN
#define USTRUCT(...)
#define UENUM(...)
#define UPROPERTY(...)
#define UFUNCTION(...)
#define UMETA(...)
#define GENERATED_BODY()
#define CHESSPLOSION_API
#define TEXT(x) x
#define UE_LOG(...) do{}while(0)
template<class T> T&& MoveTemp(T& v){ return std::move(v); }
inline uint32 GetTypeHash(int32 v){ return (uint32)v; }
inline uint32 HashCombine(uint32 a, uint32 b){ return a ^ (b + 0x9e3779b9 + (a<<6) + (a>>2)); }
struct FText {};
struct FIntPoint { int32 X=0, Y=0; FIntPoint()=default; FIntPoint(int32 x,int32 y):X(x),Y(y){} };
struct FMath {
  template<class T> static T Abs(T v){ return v<0?-v:v; }
  template<class T> static T Min(T a,T b){ return a<b?a:b; }
  template<class T> static T Max(T a,T b){ return a>b?a:b; }
};
template<class T> class TArray {
public:
  std::vector<T> V;
  TArray()=default; TArray(std::initializer_list<T> l):V(l){}
  int32 Num() const { return (int32)V.size(); }
  int32 Add(const T& x){ V.push_back(x); return Num()-1; }
  void Reset(){ V.clear(); } void Empty(){ V.clear(); }
  void Init(const T& x, int32 n){ V.assign(n,x); }
  bool IsValidIndex(int32 i) const { return i>=0 && i<Num(); }
  bool IsEmpty() const { return V.empty(); }
  T& operator[](int32 i){ return V.at(i); } const T& operator[](int32 i) const { return V.at(i); }
  template<class P> T* FindByPredicate(P p){ for(auto& x:V) if(p(x)) return &x; return nullptr; }
  template<class P> const T* FindByPredicate(P p) const { for(auto& x:V) if(p(x)) return &x; return nullptr; }
  void RemoveAt(int32 i){ V.erase(V.begin()+i); }
  template<class P> int32 RemoveAll(P p){ auto n=V.size(); V.erase(std::remove_if(V.begin(),V.end(),p),V.end()); return (int32)(n-V.size()); }
  void Reserve(int32 n){ V.reserve(n); }
  void Append(const TArray& o){ V.insert(V.end(),o.V.begin(),o.V.end()); }
  auto begin(){ return V.begin(); } auto end(){ return V.end(); }
  auto begin() const { return V.begin(); } auto end() const { return V.end(); }
};
template<class K, class Vv> class TMap {
public:
  std::map<K,Vv> M;
  void Add(const K& k, const Vv& v){ M[k]=v; }
  Vv* Find(const K& k){ auto it=M.find(k); return it==M.end()?nullptr:&it->second; }
  const Vv* Find(const K& k) const { auto it=M.find(k); return it==M.end()?nullptr:&it->second; }
  Vv& FindOrAdd(const K& k, const Vv& d){ auto it=M.find(k); if(it==M.end()) it=M.emplace(k,d).first; return it->second; }
  void Reset(){ M.clear(); }
};
