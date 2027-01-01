#include "../wokwi/control.h"
#include <cassert>
#include <cstdio>
int main(){
  PowerController p; Inputs i{true,true,true,true,false,80,25,true};
  auto s=p.update(0,i);assert(s.source==GRID&&s.critical&&s.aux&&!s.cooling);
  i.mains=false;s=p.update(100,i);assert(s.source==UPS&&s.starting&&s.critical&&!s.aux);
  s=p.update(8099,i);assert(s.source==UPS);s=p.update(8100,i);assert(s.source==DG&&s.aux);
  i.mains=true;s=p.update(10000,i);assert(s.source==DG);s=p.update(13000,i);assert(s.source==GRID);
  i.temp=31;s=p.update(13100,i);assert(s.cooling);i.temp=28;s=p.update(13200,i);assert(s.cooling);i.temp=26;s=p.update(13300,i);assert(!s.cooling);
  i.mains=false;i.battery=15;i.dgAvailable=false;s=p.update(14000,i);assert(s.source==OFF&&s.alarm&&!s.critical);
  i.battery=60;s=p.update(14100,i);assert(s.source==UPS&&!s.aux);
  i.tempValid=false;s=p.update(14200,i);assert(s.cooling&&s.alarm);
  i.dgAvailable=true;i.dgEnabled=false;s=p.update(15000,i);assert(s.source==UPS&&!s.starting);
  i.dgEnabled=true;s=p.update(15100,i);assert(s.starting);s=p.update(23100,i);assert(s.source==DG);
  i.auxRequested=false;s=p.update(23200,i);assert(!s.aux);
  puts("PASS: normal/failure/backup/recovery/battery cutoff/thermal and command logic");
}
