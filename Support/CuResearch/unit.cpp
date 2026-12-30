#include "CubicMatch.hpp"
#include <cassert>
#include <iostream>
using namespace CubicMatch;
int main(){
 Trial extreme;extreme.weight=0;extreme.gainM=1;extreme.gainO=NAN;assert(extreme.improves());
 extreme.weight=1;extreme.gainM=NAN;extreme.gainO=1;assert(extreme.improves());
 Histogram target(bins);
 target[3087]=.49999; target[3090]=.49999;
 Distribution dist(target);
 assert(dist.draw(0)==3087 && dist.draw(.999999)==3090 && dist.draw(1)==3090);
 std::vector<Grain> g(5);
 for(int i=1;i<=4;i++){g[i].surface=i>2;g[i].volume=i;}
 g[1].e={.011f,.013f,.012f};g[2].e={.0111f,.013f,.012f};
 g[3].e=g[1].e;g[4].e={.61f,0,0};
 std::map<std::pair<int,int>,double> edges={{{1,2},2},{{2,1},2},{{2,3},5},{{3,2},5},{{3,4},11},{{4,3},11}};
 State s(g,edges);
 assert(s.volume==3 && s.area==7 && s.edges.size()==2);
 assert(s.grains[1].id==s.grains[2].id);
 auto o=s.o,m=s.m;
 for(auto& x:o)x/=s.volume;
 for(auto& x:m)x/=s.area;
 auto t=s.propose(1,2,{},o,m);
 assert(t.gainO==0 && !t.contacts.count(0) && !t.improves());
 auto r=s.propose(2,0,{.7f,.8f,.3f},o,m);
 assert(!r.improves() && r.gainM<0 && r.gainO<0);
 assert(r.contacts.size()==2);
 s.commit(r);
 auto back=s.propose(2,0,g[2].e,o,m);
 assert(back.improves());
 for(double mass:s.o)assert(mass>=0);
 for(double mass:s.m)assert(mass>=0);
 assert(s.edges[0].id==s.edges[1].id);
 assert(s.m[s.edges[0].id]==7);
 try{State noContact(g,{});return 1;}catch(const std::invalid_argument& ){}
 auto allSurface=g;for(auto& a:allSurface)a.surface=true;
 try{State invalid(allSurface,edges);return 1;}catch(const std::invalid_argument& ){}
 State valid(allSurface,edges,Scope::Whole);assert(valid.area==18);
 edges.erase({2,1});
 try{State invalid(g,edges);return 1;}catch(const std::invalid_argument&){}
 for(auto& x:g)x.surface=true;
 try{State empty(g,{});return 1;}catch(const std::invalid_argument&){}
 std::cout<<"CDF, same bin, adjacent swap, exact targets, shared destination, invalid support OK\n";
}
