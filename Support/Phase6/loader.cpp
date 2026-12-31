#include "OrientationLib/IO/AngleFileLoader.h"
#include <QCoreApplication>
#include <cmath>
#include <iostream>
int main(int argc,char** argv)
{
  QCoreApplication app(argc,argv);
  if(argc!=3)return 1;
  for(int j=1;j<=2;++j)
  {
    auto loader=AngleFileLoader::New();
    loader->setInputFile(QString::fromLocal8Bit(argv[j]));
    loader->setAngleRepresentation(AngleFileLoader::EulerAngles);
    loader->setFileAnglesInDegrees(j==1);
    loader->setOutputAnglesInDegrees(true);
    loader->setDelimiter(" ");
    auto a=loader->loadData();
    if(loader->getErrorCode()<0 || !a || a->getNumberOfTuples()!=144) return 2;
    for(size_t i=0;i<144;++i)
    {
      double expected[2][3]={{.2,.35,.4},{1.2,.7,1.1}};
      for(int k=0;k<3;++k)
        if(std::abs(a->getComponent(i,k)*std::acos(-1.)/180.-expected[i%12>=9][k])>2.e-6)return 3;
      if(a->getComponent(i,3)!=50 || a->getComponent(i,4)!=1) return 4;
    }
  }
  std::cout<<"Bulk AngleFileLoader PASS degrees and radians, 144 tuples each"<<std::endl;
}
