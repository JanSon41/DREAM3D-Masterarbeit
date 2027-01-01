#pragma once
#include "CubicRun.hpp"

namespace CubicMatch
{
namespace FZ
{
// Sorted absolute cell indices enumerate the tetrahedral part of the lattice.
inline double fraction(int id)
{
  static constexpr double values[] = {
#include "FZVolumes.inc"
  };
  static_assert(sizeof(values)/sizeof(double)==165, "Incomplete FZ table");
  int ijk[3];
  for(int& i:ijk)
  {
    i=std::abs(2*(id%18)-17)/2;
    id/=18;
  }
  std::sort(ijk,ijk+3);
  const int i=ijk[2], j=ijk[1];
  return values[i*(i+1)*(i+2)/6 + j*(j+1)/2 + ijk[0]];
}

inline const Distribution& flat()
{
  static const Distribution law=[](){
    Histogram h(bins);
    for(int i=0;i<bins;++i) h[i]=fraction(i);
    return Distribution(h);
  }();
  return law;
}

// h^3 = 3(theta-sin(theta))/4. Newton with cancellation-safe residual.
inline Q point(int id,Stream& rng)
{
  static const double step=std::cbrt(.75*(pi/4-std::sin(pi/4)))/9;
  Q q{};
  double r2=0;
  for(int i=0;i<3;i++)
  {
    q[i]=(id%18-9+rng.unit())*step;
    r2+=q[i]*q[i];
    id/=18;
  }
  double r=std::sqrt(r2), t=2*r;
  if(r==0) return {{0,0,0,1}};
  for(int i=0;i<5;i++)
  {
    double d=t<.01 ? t*t*t/6*(1-t*t/20+t*t*t*t/840) : t-std::sin(t);
    double s=std::sin(t/2);
    t-=(d-4*r*r2/3)/(2*s*s);
  }
  const double k=std::sin(t/2)/r;
  for(int i=0;i<3;++i) q[i]*=k;
  q[3]=std::cos(t/2);
  return q;
}

inline bool inside(const Q& q)
{
  const double x=std::abs(q[0]),y=std::abs(q[1]),z=std::abs(q[2]);
  return std::max({x,y,z})<=(std::sqrt(2.)-1)*q[3] && x+y+z<=q[3];
}

// Lift uniformly to the 24 representatives. Passive Bunge ZXZ.
inline Euler lift(Q p,Stream& rng)
{
  const Q q=product(group()[rng.index(24)],p);
  double a=std::atan2(-q[2],q[3]), b=std::atan2(-q[1],-q[0]);
  auto wrap=[](double t){return float(t<0?t+2*pi:t);};
  return {{wrap(a+b),float(2*std::atan2(std::hypot(q[0],q[1]),std::hypot(q[2],q[3]))),wrap(a-b)}};
}

struct Counter
{
  uint64_t accepted=0, rejected=0;
};

inline Euler draw(Stream& rng,Counter& count)
{
  const int id=flat().draw(rng.unit());
  for(int i=0;i<100000;++i)
  {
    const Q p=point(id,rng);
    if(inside(p))
    {
      ++count.accepted;
      return lift(p,rng);
    }
    ++count.rejected;
  }
  throw std::runtime_error("FZ rejection guard reached. No orientation committed.");
}
}
}
