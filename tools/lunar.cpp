#include "../../eink-mcp-gateway/gateway/include/astro_calendar.h"
int main(){
 for(int d=10957-31;d<47482;d++){
  time_t t=(time_t)d*86400; auto a=gmtime(&t);
  auto l=astro::lunar(a->tm_year+1900,a->tm_mon+1,a->tm_mday);
  if(l.ld==1)std::printf("%d %d %d\n",d,l.lm,l.leap);
 }
}
