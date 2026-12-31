#pragma once
#include "CubicRun.hpp"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>

namespace CubicMatch
{
// Normalized Haar measure in ZXZ coordinates: d(phi1) d(-cos(Phi)) d(phi2)/(8 pi^2).
inline Euler haar(Stream& rng)
{
  const double tau = 2 * std::acos(-1.);
  return {{float(tau * rng.unit()), float(std::acos(1 - 2 * rng.unit())), float(tau * rng.unit())}};
}

// Empirical measure. Sigma is metadata, not a second probability weight.
struct Empirical
{
  std::vector<Euler> angles;
  std::vector<double> cumulative;
  void load(const QString& path)
  {
    QFile f(path);
    if(!f.open(QIODevice::ReadOnly | QIODevice::Text)) throw std::invalid_argument("Cannot open ODF angle file");
    QTextStream in(&f);
    double scale = 0, mass = 0;
    int rows = -1;
    const QRegularExpression separator("[,;:\\s\"]+");
    while(!in.atEnd())
    {
      const QString line = in.readLine().trimmed();
      if(line.isEmpty()) continue;
      if(line.startsWith('#'))
      {
        if(line.startsWith("# Euler angles are expressed in "))
        {
          if(scale || rows >= 0) throw std::invalid_argument("Ambiguous angle units");
          if(line.endsWith("degrees")) scale = std::acos(-1.) / 180.;
          if(line.endsWith("radians")) scale = 1.;
        }
        continue;
      }
      if(line.startsWith("Angle Count:") && rows == -1)
      {
        bool ok = false;
        rows = line.mid(12).trimmed().toInt(&ok);
        if(!ok || rows < 1 || !scale) throw std::invalid_argument("Expected units and positive Angle Count");
        continue;
      }
      auto fields = line.split(separator, Qt::SkipEmptyParts);
      if(rows <= 0 || fields.size() != 5) throw std::invalid_argument("Expected Euler0 Euler1 Euler2 Weight Sigma");
      double x[5];
      for(int k=0;k<5;++k)
      {
        bool ok = false;
        x[k] = fields[k].toDouble(&ok);
        if(!ok || !std::isfinite(x[k])) throw std::invalid_argument("Invalid angle file number");
      }
      for(int k=0;k<3;++k)
      {
        x[k] *= scale;
        if(std::abs(x[k]) > (k==1 ? 3.14161 : 6.28321)) throw std::invalid_argument("Check Bunge angle units");
      }
      if(x[3]<0 || x[4]<0) throw std::invalid_argument("Negative weight or sigma");
      --rows;
      if(!x[3]) continue;
      mass += x[3];
      angles.push_back({{float(x[0]), float(x[1]), float(x[2])}});
      cumulative.push_back(mass);
    }
    if(rows || !std::isfinite(mass) || !mass) throw std::invalid_argument("Invalid angle count or total weight");
  }
  Euler draw(Stream& rng) const
  {
    const auto i = std::upper_bound(cumulative.begin(), cumulative.end(), rng.unit()*cumulative.back());
    return i == cumulative.end() ? angles.back() : angles[size_t(i-cumulative.begin())];
  }
};
}
