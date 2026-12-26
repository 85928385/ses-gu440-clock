#include "../../eink-mcp-gateway/gateway/include/astro_calendar.h"
int main(){
 for(int y=2000;y<=2100;++y){
  int jan=astro::cstDay(astro::jdOf(y,1,1));
  for(auto t:astro::yearTerms(y))printf("%d ",t.dn-jan);
  puts("");
 }
 for(int d=10933;d<=47500;d++){
  int k=astro::nmLe(d+2440588);
  double t=astro::nmJd(k)-2440587.5+8./24;
  if(int(t)==d)printf("%d %d\n",d,int((t-d)*4));
 }
}
