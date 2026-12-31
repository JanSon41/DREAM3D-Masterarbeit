#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <stdexcept>
#include <vector>

// Single-phase Cubic High. Grain indices are positive, zero is reserved.
namespace CubicMatch
{
constexpr int bins = 5832;

constexpr double tolerance = 1.e-12;
constexpr double pi = 3.14159265358979323846;
using Euler = std::array<float,3>;
using Q = std::array<double,4>;
using Histogram = std::vector<double>;

inline Q product(const Q& a, const Q& b)
{
  Q p{};
  for(int i=0;i<3;++i)
  {
    int j=(i+1)%3, k=(i+2)%3;
    p[i]=a[3]*b[i]+b[3]*a[i]+a[j]*b[k]-a[k]*b[j];
  }
  p[3]=a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2];
  return p;
}

inline Q rotation(Euler e)
{
  const double a=-0.5*e[0], b=-0.5*e[1], c=-0.5*e[2];
  return product({0,0,sin(c),cos(c)},product({sin(b),0,0,cos(b)},{0,0,sin(a),cos(a)}));
}

inline const std::vector<Q>& group()
{
  static const std::vector<Q> operations=[](){
    std::vector<Q> g;
    for(int i=0;i<4;i++)
    {
      Q q{};
      q[i]=1;
      g.push_back(q);
      for(int j=0;j<i;j++)
      {
        q[i]=sqrt(0.5);
        q[j]=q[i];
        g.push_back(q);
        q[j]=-q[i];
        g.push_back(q);
        q[j]=0;
      }
    }
    for(int i=0;i<8;i++)
      g.push_back({i&1 ? .5:-.5,i&2 ? .5:-.5,i&4 ? .5:-.5,.5});
    return g;
  }();
  return operations;
}

// Minimum angle under left cubic action. Unordered contacts additionally
// permit cubic conjugation and reversal of the rotation axis.
inline int bin(Q q,bool contact=false)
{
  Q best{};
  double maximum=-1;
  for(const Q& s:group())
  {
    Q p=product(s,q);
    if(p[3]<0) for(double& v:p) v=-v;
    if(p[3]<maximum-1.e-13) continue;
    if(contact)
    {
      for(int i=0;i<3;i++) p[i]=std::abs(p[i]);
      std::sort(p.begin(),p.begin()+3,std::greater<double>());
    }
    if(p[3]>maximum+1.e-13 || p<best) best=p;
    maximum=std::max(maximum,p[3]);
  }
  const double l=sqrt(best[0]*best[0]+best[1]*best[1]+best[2]*best[2]);
  const double t=2*atan2(l,best[3]);
  const double d=t<.001 ? t*t*t/6*(1-t*t/20+t*t*t*t/840) : t-sin(t);
  static const double half=cbrt(.75*(pi/4-sin(pi/4)));
  double scale=l==0 ? 0 : 9*cbrt(.75*d)/half/l;
  int result=0;
  for(int i=2;i>=0;i--)
  {
    double u=9+best[i]*scale;
    if(std::abs(u-round(u))<1.e-11) u=round(u);
    result=result*18+std::max(0,std::min(17,int(floor(u))));
  }
  return result;
}

inline int miso(Q a,Q b)
{
  for(int i=0;i<3;i++) b[i]=-b[i];
  return bin(product(a,b),true);
}

struct Distribution
{
  Histogram target,cdf;
  explicit Distribution(Histogram h):target(h)
  {
    if(h.size()!=bins) throw std::invalid_argument("Invalid cubic histogram size");
    double total=0;
    for(double x:h)
    {
      if(!std::isfinite(x)||x<0) throw std::invalid_argument("Invalid target mass");
      cdf.push_back(total+=x);
    }
    if(!std::isfinite(total)||total<=0) throw std::invalid_argument("Empty target");
    for(double& x:target) x/=total;
  }
  int draw(double u) const
  {
    if(!(u>=0 && u<=1)) throw std::invalid_argument("Invalid variate");
    const double x=std::min(u*cdf.back(),std::nextafter(cdf.back(),0.0));
    return int(std::upper_bound(cdf.begin(),cdf.end(),x)-cdf.begin());
  }
};

struct Grain
{
  Euler e{};
  double volume=0;
  bool surface=true;
  Q q{};
  int id=0;
};
struct Edge {int i,j; double area; int id;};
using Changes=std::map<int,double>;
struct Trial
{
  std::map<int,Grain> grains;
  std::map<int,int> contacts;
  Changes odf,mdf;
  double gainO=0,gainM=0;
  double weight=0.5;
  double gain() const { return weight==0 ? gainM : weight==1 ? gainO : weight*gainO+(1-weight)*gainM; }
  bool improves() const { return std::isfinite(gain()) && gain()>tolerance; }
};

// Raw measures avoid repeated rounding of normalized increments.
enum class Scope { InteriorIncident, Whole };

struct State
{
  Scope scope;
  std::vector<int> eligible;
  std::vector<Grain> grains;
  std::vector<Edge> edges;
  std::vector<std::vector<int>> incident;
  Histogram o=Histogram(bins),m=Histogram(bins);
  double volume=0,area=0;

  State(std::vector<Grain> input,const std::map<std::pair<int,int>,double>& directed,
        Scope policy = Scope::InteriorIncident, bool requireArea = true)
  :scope(policy),grains(std::move(input)),incident(grains.size())
  {
    for(size_t i=1;i<grains.size();++i)
    {
      auto& g=grains[i];
      for(float x:g.e) if(!std::isfinite(x)) throw std::invalid_argument("Invalid orientation");
      g.q=rotation(g.e);
      g.id=bin(g.q);
      if(g.volume==0) continue;
      if(!std::isfinite(g.volume) || g.volume<0) throw std::invalid_argument("Invalid grain volume");
      if(scope==Scope::Whole || !g.surface)
      {
        eligible.push_back(int(i));
        volume+=g.volume;
        o[g.id]+=g.volume;
      }
    }
    for(const auto& item:directed)
    {
      int i=item.first.first,j=item.first.second;
      double a=item.second;
      auto reverse=directed.find({j,i});
      if(i<=0||j<=0||size_t(i)>=grains.size()||size_t(j)>=grains.size()||i==j||
         !(a>0)||reverse==directed.end()||reverse->second!=a)
        throw std::invalid_argument("Invalid reciprocal grain boundary");
      if(!grains[i].volume || !grains[j].volume) throw std::invalid_argument("Inactive boundary endpoint");
      if(i>j || (scope==Scope::InteriorIncident && grains[i].surface && grains[j].surface)) continue;
      int b=miso(grains[i].q,grains[j].q);
      incident[i].push_back(edges.size());
      incident[j].push_back(edges.size());
      edges.push_back({i,j,a,b});
      m[b]+=a;
      area+=a;
    }
    if(!(volume>0 && (!requireArea || area>0) && std::isfinite(volume) && std::isfinite(area)))
      throw std::invalid_argument("No valid volume or contact area for selected scope");
  }

  static double reduction(const Histogram& h,double sum,const Changes& changes,const Histogram& target)
  {
    double result=0;
    for(auto p:changes)
    {
      if(h[p.first]+p.second<0) throw std::runtime_error("Negative proposed bin mass");
      double d=p.second/sum;
      result+=d*(2*(target[p.first]-h[p.first]/sum)-d);
    }
    return result;
  }

  Trial propose(int x,int y,Euler candidate,const Histogram& to,const Histogram& tm,double weight=0.5) const
  {
    Trial t; t.weight=weight;
    auto change=[&](int i,Euler e){
      const auto& g=grains.at(i);
      if((scope==Scope::InteriorIncident && g.surface) || i==0 || !g.volume) throw std::invalid_argument("Ineligible grain");
      for(float v:e) if(!std::isfinite(v)) throw std::invalid_argument("Nonfinite candidate");
      Grain next=g;
      next.e=e;
      next.q=rotation(e);
      next.id=bin(next.q);
      t.grains[i]=next;
      if(g.id!=next.id)
      {
        t.odf[g.id]-=g.volume;
        t.odf[next.id]+=g.volume;
      }
    };
    if(y==x) throw std::invalid_argument("Repeated grain");
    change(x,y ? grains.at(y).e:candidate);
    if(y) change(y,grains.at(x).e);
    for(const auto& p:t.grains)
    {
      for(int k:incident[p.first])
      {
        const auto& edge=edges[k];
        int other=edge.i==p.first ? edge.j:edge.i;
        if(t.grains.count(other)) continue; // shared edge only reverses direction
        int b=miso(p.second.q,grains[other].q);
        if(b==edge.id) continue;
        t.contacts[k]=b;
        t.mdf[edge.id]-=edge.area;
        t.mdf[b]+=edge.area;
      }
    }
    t.gainO=reduction(o,volume,t.odf,to);
    t.gainM=area>0 ? reduction(m,area,t.mdf,tm) : 0;
    return t;
  }

  void commit(const Trial& t)
  {
    for(const auto& p:t.grains) grains[p.first]=p.second;
    for(auto p:t.contacts) edges[p.first].id=p.second;
    for(auto p:t.odf) o[p.first]+=p.second;
    for(auto p:t.mdf) m[p.first]+=p.second;
  }
};
}
