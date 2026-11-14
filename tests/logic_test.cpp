#include <cassert>
#include <cstdio>
#include <initializer_list>
#include "../outputs/메이커톤/WeatherBird_C3/Logic.h"

int main() {
  // Known stale/missing values must never drive wings.
  assert(!highDust(-1,-1,0));
  assert(!highDust(80,35,0));
  assert(highDust(81,-1,0));
  assert(highDust(-1,36,0));
  assert(highDust(100,50,10800));
  assert(!highDust(100,50,10801));
  assert(!highDust(100,50,-1));
  assert(ageFresh(1800,1800));
  assert(!ageFresh(1801,1800));
  assert(!ageFresh(-1,1800));

  // Check every millisecond through two full flap/rest cycles at all centers.
  // Passing an excessive amplitude must still never exceed the confirmed range.
  for (int center : {15,90,165}) {
    for (uint32_t t=0;t<10000;t++) {
      int l=wingTarget(center,t,true,false,100);
      int r=wingTarget(center,t,true,true,100);
      assert(l>=center-15 && l<=center+15);
      assert(r>=center-15 && r<=center+15);
      assert(l+r==2*center);
      if(t%5000>=2000) assert(l==center && r==center);
      assert(wingTarget(center,t,false,false,15)==center);
    }
  }
  assert(wingTarget(90,250,true,false,15)==105);
  assert(wingTarget(90,750,true,false,15)==75);
  assert(wingTarget(90,250,true,true,15)==75);
  assert(wingTarget(90,250,true,false,-1)==90);
  puts("PASS: freshness, missing data, dust thresholds, mirrored +/-15 limits, rest");
}
