#include "Engine.h"
#include <cstdio>
#include <limits>
int main(){
 for(int sr:{44100,48000,88200,96000,192000}){
  Engine e;e.prepare(sr,0);Controls p;p.mix=0;
  if(e.tick(1,p,false)!=1)return 1;
  e.prepare(sr,0);p.mix=1;p.trail=.4f;
  double early=0,late=0,held=0;
  for(int i=0;i<sr*2;i++){
   float in=i<sr/2?.4f*std::sin(6.2831853f*440*i/sr):0;
   p.freeze=i>=sr/2 && i<sr;
   float y=e.tick(in,p,false);
   if(!std::isfinite(y)||std::abs(y)>.47f)return 2;
   if(i>=sr/4&&i<sr/2)early+=y*y;
   if(i>=sr*3/4&&i<sr)held+=y*y;
   if(i>=sr*7/4)late+=y*y;
  }
  if(early<.00001||held<.00001||late>held*.01)return 3;
  if(!std::isfinite(e.tick(std::numeric_limits<float>::quiet_NaN(),p,false)))return 4;
  e.prepare(sr,1);if(e.tick(.42f,p,true)!=.42f)return 5;
  std::printf("%d Hz: dry timing, wet bound, freeze sustain, release decay, NaN and bypass passed\n",sr);
 }
}
