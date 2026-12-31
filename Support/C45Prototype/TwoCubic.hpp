#pragma once
#include "CubicRun.hpp"
#include <memory>

// Experimental, two primary populations of cubic-high material.
// Unit, equally sized voxels. Contacts are physical shared areas in one common unit.
namespace C45Study {
using namespace CubicMatch;
using Pair = std::pair<int,int>;
using Areas = std::map<Pair,double>;
struct Input {
  std::vector<int> phase, cells; // phase[0] reserved
  Areas directed;
};
struct Target {
  int symmetry;
  Distribution odf,mdf;
};
struct Pool {
  std::vector<int> global{0};
  Areas directed;
  std::unique_ptr<State> state;
  int attempts=0,accepted=0;
};
class Model {
  std::vector<int> phase,local;
  std::vector<Target> targets;
  // A cross-phase contact is diagnostic only. Both endpoint groups are cubic high.
  void refresh(int p) {
    for(auto& c:crossBins) if(phase[c.first.first]==p || phase[c.first.second]==p)
      c.second=miso(at(c.first.first).q,at(c.first.second).q);
  }
  static uint64_t stream(uint64_t seed,int p) {
    return p==1?seed:seed^0x9e3779b97f4a7c15ULL;
  }
public:
  std::vector<Pool> pools;
  Areas crossAreas;
  std::map<Pair,int> crossBins;
  const Grain& at(int id) const {
    if(id<=0) throw std::invalid_argument("background");
    return pools.at(phase.at(id)).state->grains.at(local.at(id));
  }
  Model(const Input& in,std::vector<Target> t,LaueOps& ops,uint64_t seed)
    : phase(in.phase),local(phase.size()),targets(std::move(t)),pools(targets.size()+1) {
    if(targets.empty() || targets.size()>2 || phase.empty() || phase[0]!=0 ||
       ops.getNumSymOps()!=24 || ops.getODFSize()!=bins) throw std::invalid_argument("cubic setup");
    std::vector<double> count(phase.size());
    for(int id:in.cells) {
      if(id<0 || size_t(id)>=phase.size()) throw std::invalid_argument("voxel id");
      if(id) ++count[id];
    }
    for(size_t id=1;id<phase.size();++id) {
      int p=phase[id];
      if(p<1 || size_t(p)>=pools.size() || count[id]==0) throw std::invalid_argument("inactive or invalid phase");
      local[id]=int(pools[p].global.size());
      pools[p].global.push_back(int(id));
    }
    for(auto item:in.directed) {
      int a=item.first.first,b=item.first.second;
      double area=item.second;
      auto back=in.directed.find({b,a});
      if(a<=0||b<=0||a==b||size_t(a)>=phase.size()||size_t(b)>=phase.size()||
          !(area>0)||!std::isfinite(area)||back==in.directed.end()||back->second!=area)
        throw std::invalid_argument("contact");
      if(phase[a]==phase[b]) pools[phase[a]].directed[{local[a],local[b]}]=area;
      else if(a<b) { crossAreas[item.first]=area; crossBins[item.first]=-1; }
    }
    for(size_t p=1;p<pools.size();++p) {
      auto& pool=pools[p];
      auto& target=targets[p-1];
      if(target.symmetry!=1 || pool.global.size()<3 || pool.directed.empty())
        throw std::invalid_argument("require cubic high with internal MDF support per phase");
      Stream rng(stream(seed,p));
      std::vector<Grain> grains(pool.global.size());
      for(size_t j=1;j<grains.size();++j) {
        grains[j].volume=count[pool.global[j]];
        grains[j].e=sample(ops,target.odf,rng);
      }
      pool.state.reset(new State(std::move(grains),pool.directed,Scope::Whole));
    }
    for(size_t p=1;p<pools.size();++p) refresh(p);
  }
  template<class Observer>
  void run(LaueOps& ops,uint64_t seed,int limit,Observer observe) {
    if(limit<0 || ops.getNumSymOps()!=24 || ops.getODFSize()!=bins)
      throw std::invalid_argument("invalid optimization");
    for(size_t p=1;p<pools.size();++p) {
      Pool& pool=pools[p];
      auto& t=targets[p-1];
      optimize(*pool.state,ops,t.odf,t.mdf,stream(seed,p),limit,[]{return false;},
        [&](int,int i,int j,Euler,const Trial& trial){
          ++pool.attempts;
          if(trial.improves()) { ++pool.accepted; refresh(p); }
          observe(int(p),pool.global.at(i),pool.global.at(j),trial);
        });
    }
  }
};
}
