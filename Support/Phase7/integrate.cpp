#include <cmath>
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <fstream>
using namespace std;
constexpr int K=65536;
double table[K+1], step=cbrt(.75*(acos(-1.)/4-sqrt(.5)))/9;
double margin(double x,double y,double z){
 double u=(x*x+y*y+z*z)*K/243;
 int i=min(K-1,int(u));
 return table[i]+(u-i)*(table[i+1]-table[i])-max({x*(1+sqrt(2.)),y*(1+sqrt(2.)),z*(1+sqrt(2.)),x+y+z});
}
int main(){
 table[0]=1/step;
 for(int i=1;i<=K;i++){
  double r=step*sqrt(i*243./K),a=2*r;
  for(int j=0;j<6;j++)a-=(a-sin(a)-4*r*r*r/3)/(1-cos(a));
  table[i]=r/tan(a/2)/step;
 }
 for(int n:{32,64,128,256,512,1024}){
  ofstream out("frac"+to_string(n)+".csv");out<<"i,j,k,f\n"<<setprecision(17);
  double sum=0,mn=1;int full=0,partial=0,empty=0;
  for(int i=0;i<9;i++)for(int j=0;j<=i;j++)for(int k=0;k<=j;k++){
   double f=0;int mult=8*(i==k?1:i==j||j==k?3:6);
   if(margin(i+1,j+1,k+1)>=0){full+=mult;f=1;}
   else if(margin(i,j,k)<=0)empty+=mult;
   else{
    partial+=mult;
    for(int u=0;u<n;u++)for(int v=0;v<n;v++){
     double x=j+(u+.5)/n,y=k+(v+.5)/n;
     if(margin(x,y,i)<=0)continue;
     if(margin(x,y,i+1)>=0){f++;continue;}
     double l=i,h=i+1;
     for(int it=0;it<32;it++){
      double z=(l+h)/2;
      if(margin(x,y,z)>0)l=z;else h=z;
     }
     f+=(l+h)/2-i;
    }
    f/=n*n;mn=min(mn,f);
   }
   sum+=mult*f;out<<i<<","<<j<<","<<k<<","<<f<<"\n";
  }
  cout<<n<<" "<<full<<" "<<partial<<" "<<empty<<" "<<setprecision(16)<<mn<<" "<<sum*pow(step,3)<<" "<<sum*pow(step,3)-pow(acos(-1.),2)/24<<endl;
 }
}
