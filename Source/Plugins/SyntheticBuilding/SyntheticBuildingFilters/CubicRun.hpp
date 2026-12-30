#pragma once
#include "CubicMatch.hpp"
#include "OrientationLib/LaueOps/LaueOps.h"
#include "OrientationLib/Texture/Texture.hpp"
#include <random>

namespace CubicMatch
{
// Explicit mappings keep streams reproducible across standard library distributions.
struct Stream
{
  std::mt19937_64 engine;
  explicit Stream(uint64_t seed) : engine(seed) {}

  uint64_t index(uint64_t n)
  {
    if(!n) throw std::invalid_argument("Empty sampling range");
    const uint64_t reject = (uint64_t(0) - n) % n;
    uint64_t x;
    do { x = engine(); } while(x < reject);
    return x % n;
  }

  double unit() { return double(engine() >> 11) / 9007199254740992.0; }
};

inline std::pair<int,int> selectPair(const std::vector<int>& ids, bool swap, Stream& rng)
{
  if(ids.empty() || (swap && ids.size() < 2)) return {0,0};
  size_t i = rng.index(ids.size());
  if(!swap) return {ids[i],0};
  size_t j = rng.index(ids.size()-1);
  if(j >= i) ++j;
  return {ids[i],ids[j]};
}

inline Euler sample(LaueOps& ops, const Distribution& odf, Stream& rng)
{
  const int chosen = odf.draw(rng.unit());
  auto ea = ops.determineEulerAngles(rng.engine(), chosen);
  // Same left multiplication as CubicOps::randomizeEulerAngles without a clock reseed.
  QuatF symmetry{}, result{};
  ops.getQuatSymOp(int(rng.index(24)), symmetry);
  FOrientArrayType q(4);
  FOrientTransformsType::eu2qu(ea, q);
  QuatF initial = q.toQuaternion();
  QuaternionMathF::Multiply(symmetry, initial, result);
  q.fromQuaternion(result);
  FOrientTransformsType::qu2eu(q, ea);
  return {{ea[0], ea[1], ea[2]}};
}

template<class Cancel, class Observe>
void optimize(State& state, LaueOps& ops, const Distribution& odf, const Distribution& mdf,
              uint64_t seed, int limit, Cancel cancel, Observe observe,double weight=0.5)
{
  Stream rng(seed);
  int failures = 0;
  if(state.eligible.empty()) return;
  for(int step=0; step<limit && failures<limit/10; ++step)
  {
    if(cancel()) return;
    const bool swap = state.eligible.size()>1 && rng.index(2)!=0;
    const auto ids = selectPair(state.eligible, swap, rng);
    const Euler candidate = swap ? Euler{} : sample(ops, odf, rng);
    const Trial trial = state.propose(ids.first, ids.second, candidate, odf.target, mdf.target, weight);
    if(trial.improves())
    {
      state.commit(trial);
      failures = 0;
    }
    else ++failures;
    observe(step+1, ids.first, ids.second, candidate, trial);
  }
}
}
