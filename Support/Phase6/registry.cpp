#include <QCoreApplication>
#include <QJsonObject>
#include <QDebug>
#include "SIMPLib/Filtering/FilterFactory.hpp"
#include "SIMPLib/Filtering/FilterManager.h"
#include "SIMPLib/Filtering/QMetaObjectUtilities.h"
#include "SIMPLib/Plugin/SIMPLibPluginLoader.h"
int main(int argc,char** argv)
{
  QCoreApplication app(argc,argv);
  auto manager=FilterManager::Instance();
  SIMPLibPluginLoader::LoadPluginFilters(manager);
  QMetaObjectUtilities::RegisterMetaTypes();
  const QStringList names={"ReadAngData","RotateSampleRefFrame","RotateEulerRefFrame","MultiThresholdObjects","ConvertOrientations",
    "IdentifySample","BadDataNeighborOrientationCheck","NeighborOrientationCorrelation","GenerateIPFColors","EBSDSegmentFeatures",
    "FindFeaturePhases","FindAvgOrientations","FindFeatureCentroids","FindShapes","FindNeighbors","FindSizes","MinSize","MinNeighbors",
    "WriteStatsGenOdfAngleFile","StatsGeneratorFilter","PackPrimaryPhases","MatchCrystallography","InsertTransformationPhases"};
  int missing=0;
  for(const auto& name:names)
  {
    auto factory=manager->getFactoryFromClassName(name);
    if(!factory){ qWarning()<<"missing"<<name; ++missing; continue; }
    auto f=factory->create();
    qInfo()<<name<<f->getUuid();
    if(name=="InsertTransformationPhases" && f->getUuid()!=QUuid("{fd6da27d-0f2c-5c35-802f-7d6ce1ad0ca1}"))return 3;
    if(name=="MatchCrystallography")
    {
      QJsonObject obj;
      f->writeFilterParameters(obj);
      if(obj.value("OrientationMode").toInt(-1)!=0 || obj.value("MaxIterations").toInt()!=100000)return 4;
      for(int mode=0;mode<3;++mode)
      {
        QJsonObject settings{{"OrientationMode",mode},{"AngleFile","angles.txt"},{"MaxIterations",137},{"InitialOrientationSeed",923},{"OptimizationSeed",51},
          {"IncludeSurfaceFeatures",0},{"EnableOrientationOptimization",0},{"UseFixedRandomSeeds",1},{"ODFWeight",.375}};
        auto fresh=factory->create();
        fresh->readFilterParameters(settings);
        QJsonObject saved;
        fresh->writeFilterParameters(saved);
        auto restored=factory->create();
        restored->readFilterParameters(saved);
        QJsonObject actual;
        restored->writeFilterParameters(actual);
        for(auto i=settings.begin();i!=settings.end();++i)
          if(i.value()!=actual.value(i.key())){qWarning()<<i.key()<<i.value()<<actual.value(i.key());return 5;}
      }
      qInfo()<<"Mode round trips PASS";
    }
  }
  qInfo()<<"ITKImageWriter availability"<<bool(manager->getFactoryFromClassName("ITKImageWriter"));
  return missing;
}
