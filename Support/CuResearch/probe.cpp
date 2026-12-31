#include <iostream>
#include <QCoreApplication>
#include <QJsonObject>
#include <QDebug>
#include "SIMPLib/Filtering/FilterFactory.hpp"
#include "SIMPLib/Filtering/FilterManager.h"
#include "SIMPLib/Filtering/QMetaObjectUtilities.h"
#include "SIMPLib/Plugin/SIMPLibPluginLoader.h"

int main(int argc, char** argv)
{
  QCoreApplication app(argc, argv);
  auto manager = FilterManager::Instance();
  SIMPLibPluginLoader::LoadPluginFilters(manager);
  QMetaObjectUtilities::RegisterMetaTypes();
  const QUuid id("{7bfb6e4a-6075-56da-8006-b262d99dff30}");
  auto factory = manager->getFactoryFromUuid(id);
  if(!factory) return 1;
  auto filter = factory->create();
  if(!filter || filter->getUuid() != id || filter->getNameOfClass() != "MatchCrystallography") return 2;
  QJsonObject obj;
  filter->writeFilterParameters(obj);
  qInfo() << obj;
  if(obj.value("MaxIterations").toInt()!=1 || obj.contains("ODFWeight"))return 3;
  for(int i=1;i<argc;++i)
    if(!manager->getFactoryFromClassName(QString::fromLatin1(argv[i]))) { std::cerr << "Missing public filter " << argv[i] << std::endl; return 5; }
  std::cout << "MatchCrystallography UUID, defaults and " << argc-1 << " public filters verified" << std::endl;
  return 0;
}
