#include "CubicMatch.hpp"
#include <iostream>
#include <cassert>
using namespace CubicMatch;
int main()
{
  std::vector<Grain> g(2);
  g[1].volume=1;
  State single(g,{},Scope::Whole,false);
  const auto q=rotation({{0,0,0}});
  assert(q[0]==0&&q[1]==0&&q[2]==0&&q[3]==1);
  assert(single.volume==1 && single.area==0 && single.o[bin(q)]==1);
  assert(group().size()==24);
  for(auto a:group()) assert(bin(a)==bin(q));
  const auto z=rotation({{float(std::acos(-1.)/2),0,0}});
  assert(std::abs(z[2]+std::sqrt(.5))<1e-6 && std::abs(z[3]-std::sqrt(.5))<1e-6);
  auto x=rotation({{0,float(std::acos(-1.)/3),0}});
  assert(std::abs(x[0]+.5)<1e-6 && std::abs(x[3]-std::sqrt(.75))<1e-6);
  auto e=Euler{{.7f,.45f,.34f}};
  auto p=rotation(e);
  for(auto a:group()) assert(bin(product(a,p))==bin(p));
  Histogram target(bins,0),empty(bins,0);
  target[bin(p)]=1;
  auto t=single.propose(1,0,e,target,empty,1);
  assert(t.improves() && t.gainO==2 && t.gainM==0);
  single.commit(t);
  assert(single.o==target);
  auto r=single.propose(1,0,{},target,empty,1);
  assert(!r.improves() && r.gain()==-2 && single.o==target);
  std::cout<<"Identity, 90 Z, 60 X, cubic group, one active grain, ODF only PASS\n";
}
