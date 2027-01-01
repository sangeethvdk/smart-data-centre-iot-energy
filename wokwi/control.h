#ifndef CONTROL_H
#define CONTROL_H
#include <stdint.h>
enum Source { OFF, GRID, UPS, DG };
struct Inputs {
  bool mains, dgAvailable, dgEnabled, auxRequested, forceFan;
  int battery;
  float temp;
  bool tempValid;
};
struct State {
  Source source=OFF;
  bool starting=false, critical=false, aux=false, cooling=false, alarm=false;
  bool hot=false, dgReady=false;
  unsigned loadW=0;
};
class PowerController {
  bool failed=false, started=false, restoring=false, fan=false;
  uint32_t dgSince=0, restoreSince=0;
 public:
  State update(uint32_t now, const Inputs& i) {
    State o;
    if(!i.tempValid || i.temp>=30) fan=true;
    else if(i.temp<=27) fan=false;
    bool effectiveFan=fan||i.forceFan;
    if(!i.mains) {
      failed=true; restoring=false;
    } else if(failed) {
      if(!restoring) { restoring=true; restoreSince=now; }
      if((uint32_t)(now-restoreSince)>=3000) { failed=false; restoring=false; }
    }
    if(failed && i.dgAvailable && i.dgEnabled) {
      if(!started) { started=true; dgSince=now; }
      o.dgReady=(uint32_t)(now-dgSince)>=8000;
      o.starting=!o.dgReady;
    } else { started=false; }
    if(!failed && i.mains) o.source=GRID;
    else if(o.dgReady) o.source=DG;
    else if(i.battery>15) o.source=UPS;
    else o.source=OFF;
    o.critical=o.source!=OFF;
    o.aux=(o.source==GRID||o.source==DG)&&i.auxRequested;
    o.cooling=o.critical&&effectiveFan;
    o.loadW=(o.critical?1000:0)+(o.aux?600:0)+(o.cooling?400:0);
    o.hot=!i.tempValid||i.temp>=35;
    o.alarm=o.hot||i.battery<=15||o.source==OFF||(failed&&!i.dgAvailable);
    return o;
  }
};
inline const char* sourceName(Source s) {
  switch(s) { case GRID:return "GRID"; case UPS:return "UPS"; case DG:return "DG"; default:return "OFF"; }
}
#endif
