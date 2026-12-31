#include "TwoCubic.hpp"
#include "OrientationLib/LaueOps/CubicOps.h"
#include <iostream>
#include <numeric>
using namespace C45Study;
void require(bool ok){if(!ok) throw std::runtime_error("invariant failed");}
template<class F> void reject(const char* label,F f){
  try{ f(); } catch(const std::invalid_argument&){std::cout<<"rejected "<<label<<std::endl;return;}
  throw std::runtime_error(label);
}
// A line of unit cubes. Repeated ids give controlled grain volumes.
Input make(std::vector<int> phases,std::vector<int> lengths){
  Input x; x.phase=phases;
  for(size_t i=1;i<phases.size();i++){
    x.cells.insert(x.cells.end(),lengths.at(i-1),int(i));
    if(i>1) x.directed[{int(i)-1,int(i)}]=x.directed[{int(i),int(i)-1}]=1;
  }
  return x;
}
Target target(int p){
  Histogram o(bins,1.),m(bins,1.);
  for(int i=p;i<bins;i+=7)o[i]=40;
  for(int i=p;i<bins;i+=3)m[i]=100;
  return {1,Distribution(o),Distribution(m)};
}
std::vector<Euler> angles(const Model& model,const Input& x){
  std::vector<Euler> e;
  for(size_t i=1;i<x.phase.size();i++) e.push_back(model.at(i).e);
  return e;
}
double verify(const Model& model,const Input& x,const std::vector<Target>& t){
  double loss=0;
  auto e=angles(model,x);
  int cross=0;
  for(size_t p=1;p<model.pools.size();p++){
    const auto& pool=model.pools[p]; const auto& state=*pool.state;
    Histogram o(bins),m(bins);double volume=0,area=0;
    for(int id:x.cells) if(id && x.phase.at(id)==int(p)){
      o[bin(rotation(e[id-1]))]++;volume++;
    }
    for(auto a:x.directed){
      int i=a.first.first,j=a.first.second;
      if(i>=j || x.phase[i]!=int(p)) continue;
      int b=miso(rotation(e[i-1]),rotation(e[j-1]));
      if(x.phase[j]==int(p)){m[b]+=a.second;area+=a.second;}
      else {require(model.crossBins.at(a.first)==b && model.crossAreas.at(a.first)==a.second);++cross;}
    }
    for(const auto& edge:state.edges)
      require(edge.id==miso(state.grains[edge.i].q,state.grains[edge.j].q));
    require(state.o==o && state.m==m && state.volume==volume && state.area==area);
    for(int k=0;k<bins;++k){
      double a=o[k]/volume-t[p-1].odf.target[k],b=m[k]/area-t[p-1].mdf.target[k];
      loss+=.5*(a*a+b*b);
    }
  }
  require(size_t(cross)==model.crossBins.size());
  return loss;
}
void rotations(const Model& model,const Input& x){
  std::vector<Euler> cells;
  std::vector<int> labels;
  for(int id:x.cells){cells.push_back(id?model.at(id).e:Euler{});labels.push_back(x.phase[id]);}
  for(size_t p=1;p<model.pools.size();++p){
    const Pool& pool=model.pools[p];
    for(size_t i=1;i<pool.global.size();i++){
      int id=pool.global[i];auto& g=pool.state->grains[i];
      require(x.phase[id]==int(p));
      for(size_t n=0;n<cells.size();++n) if(x.cells[n]==id) require(cells[n]==g.e && labels[n]==int(p));
      FOrientArrayType eu(g.e[0],g.e[1],g.e[2]),q(4),a(9),b(9);
      FOrientTransformsType::eu2qu(eu,q);
      FOrientTransformsType::eu2om(eu,a);
      FOrientTransformsType::qu2om(q,b);
      double dot=0,norm=0;
      for(int k=0;k<4;k++){dot+=q[k]*g.q[k];norm+=q[k]*q[k];}
      require(fabs(norm-1)<1e-5 && fabs(fabs(dot)-1)<1e-5);
      for(int k=0;k<9;k++)require(fabs(a[k]-b[k])<1e-5);
    }
  }
}
void packed(CubicOps& ops){
  Input x;
  int n,m;
  if(!(std::cin>>n>>m) || n<1 || n>10000 || m<0 || m>1000000) throw std::invalid_argument("header");
  for(int i=0;i<n;++i){
    int p,k;
    if(!(std::cin>>p>>k) || k<0 || x.cells.size()+k>10000000)throw std::invalid_argument("volume");
    x.phase.push_back(p);
    x.cells.insert(x.cells.end(),k,i);
  }
  for(int k=0;k<m;++k){
    int i,j;double a;
    if(!(std::cin>>i>>j>>a)||!x.directed.emplace(Pair{i,j},a).second)throw std::invalid_argument("edge");
  }
  Model model(x,{target(1),target(2)},ops,731);
  model.run(ops,11,1000,[](int,int,int,const Trial&){});
  std::cout.precision(17);
  for(int i=1;i<n;i++){
    for(auto y:model.at(i).e) std::cout<<y<<" ";
    std::cout<<"\n";
  }
  for(int p:{1,2}){
    const auto& pool=model.pools[p];
    std::cerr<<p<<" attempts "<<pool.attempts<<" accepted "<<pool.accepted<<"\n";
    for(auto h:{&pool.state->o,&pool.state->m}){
      for(auto y:*h)std::cout<<y<<" ";
      std::cout<<"\n";
    }
  }
  for(auto item:model.crossBins) std::cout<<item.second<<" ";
  std::cout<<"\n";
}
int main(int argc,char**){
 CubicOps ops;
 if(argc==2){packed(ops);return 0;}
 auto one=make({0,1,1,1,1,1,1},{1,2,3,4,5,6});
 auto a=target(1),b=target(2);
 std::vector<Target> t{a,b};
 Model single(one,{a},ops,731);
 Stream rng(731);std::vector<Grain> direct(7);
 for(int i=1;i<=6;++i){direct[i].volume=i;direct[i].e=sample(ops,a.odf,rng);require(direct[i].e==single.at(i).e);}
 State base(direct,one.directed,Scope::Whole);
 std::vector<bool> decisions;
 optimize(base,ops,a.odf,a.mdf,11,1000,[]{return false;},[&](int,int,int,Euler,const Trial& z){decisions.push_back(z.improves());});
 size_t step=0;
 single.run(ops,11,1000,[&](int,int,int,const Trial& z){require(z.improves()==decisions.at(step++));});
 require(step==decisions.size() && base.o==single.pools[1].state->o && base.m==single.pools[1].state->m);
 for(int i=1;i<=6;i++)require(single.at(i).e==base.grains[i].e && single.at(i).q==base.grains[i].q);
 rotations(single,one);
 std::cout<<"single identical "<<step<<" proposals"<<std::endl;
 auto x=make({0,1,1,2,2,1,1,2,2},{1,4,2,3,3,2,4,1});
 auto run=[&](uint64_t initial,uint64_t seed,int limit){
  Model model(x,t,ops,initial);
  require(model.pools[1].state->volume==10 && model.pools[2].state->volume==10);
  auto before=angles(model,x);auto cross=model.crossBins;
  double prev=verify(model,x,t);int updates=0,denied=0;
  model.run(ops,seed,limit,[&](int p,int i,int j,const Trial& z){
    require(i>0&&x.phase[i]==p&&(!j||x.phase[j]==p));
    auto now=angles(model,x);
    double loss=verify(model,x,t);
    if(!z.improves()){require(now==before && model.crossBins==cross && loss==prev);denied++;}
    else{
      require(loss<prev && fabs(prev-loss-z.gain())<1.e-12);
      if(cross!=model.crossBins)updates++;
      for(int k=1;k<=8;k++)if(k!=i&&k!=j)require(before[k-1]==now[k-1]);
    }
    prev=loss;before=now;cross=model.crossBins;
  });
  rotations(model,x);
  std::cout<<"50/50 init "<<initial<<" opt "<<seed<<" limit "<<limit<<" steps/accepted ";
  for(int p:{1,2})std::cout<<model.pools[p].attempts<<"/"<<model.pools[p].accepted<<" ";
  std::cout<<"cross updates "<<updates<<" rejected "<<denied<<" Jsum "<<prev<<std::endl;
  if(limit)require(updates>0 && denied>0);
  return before;
 };
 auto zero=run(731,11,0),fixed=run(731,11,1000);
 require(fixed!=zero && fixed==run(731,11,1000) && fixed!=run(731,31,1000) && zero!=run(137,11,0));
 run(731,53,100000);
 auto skew=make({0,1,1,2,2,1},{98,99,1,1,1});
 skew.cells.push_back(0);
 Model asym(skew,t,ops,731);verify(asym,skew,t);rotations(asym,skew);
 require(asym.pools[1].state->volume==198 && asym.pools[2].state->volume==2 && asym.pools[1].state->incident[3].empty());
 std::cout<<"99/1 isolated grain and zero background PASS"<<std::endl;
 reject("empty phase",[&]{Model m(one,t,ops,1);});
 reject("one grain",[&]{Model m(make({0,1,1,2},{1,1,1}),t,ops,1);});
 reject("only cross",[&]{Model m(make({0,1,2,1,2},{1,1,1,1}),t,ops,1);});
 reject("phase index",[&]{auto y=x;y.phase[2]=3;Model m(y,t,ops,1);});
 reject("noncubic",[&]{auto c=t;c[1].symmetry=6;Model m(x,c,ops,1);});
 reject("zero histogram",[&]{Distribution z(Histogram(bins,0));});
 reject("NaN target",[&]{Distribution z(Histogram(bins,NAN));});
 reject("Inf area",[&]{auto y=x;y.directed[{2,3}]=INFINITY;Model m(y,t,ops,1);});
 reject("background edge",[&]{auto y=x;y.directed[{0,1}]=1;Model m(y,t,ops,1);});
 reject("missing reverse",[&]{auto y=x;y.directed.erase({3,2});Model m(y,t,ops,1);});
 std::cout<<"PASS"<<std::endl;
}
