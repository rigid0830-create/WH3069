#include "../Source/Dsp.h"
#include <cstdio>
#include <cmath>
int main(){
  using namespace wh3069;
  struct Case{const char*n;CompParams p;double measAvg;};
  Case cases[]={{"A",{-10,2,0,6,400,1,true},9.3},
                {"B",{-6,1.5,0,6,400,1,true},5.4},
                {"C",{-16,4,0,3,300,0,true},19.9}};
  for(auto&c:cases){ Channel ch; ch.prepare(48000); double gr=0;
    double peak=dbToLin(-6); // RMS of -3dBFS sine
    for(int i=0;i<48000*2;i++) gr=ch.detector(peak,c.p);
    printf("%s GR model %.1f dB measured-avg %.1f dB\n",c.n,gr,c.measAvg); }
  // harmonic estimate at 0dBFS sine via DFT bins 1k/2k/3k
  int N=48000; double re[4]={},im[4]={};
  for(int i=0;i<N;i++){double x=std::sin(2*M_PI*1000*i/48000.0);double y=colour(x,11.0,0.0); // comp A GR~11
    for(int k=1;k<4;k++){re[k]+=y*std::cos(2*M_PI*1000*k*i/48000.0);im[k]-=y*std::sin(2*M_PI*1000*k*i/48000.0);}}
  for(int k=2;k<4;k++) printf("H%d %.1f dB rel fund\n",k,20*std::log10(std::hypot(re[k],im[k])/std::hypot(re[1],im[1])));
  // v1.2 reference spec limiter: thr+6, fixed ceiling at 6-18 = -12 dBFS peak
  // regardless of input (spec: +10->+20 dBu in, output changes 0.1 dB)
  for(double inDb:{-12.,-6.,-3.}){
    Limiter lim; lim.prepare(48000); LimitParams lp{6,100,0,2,true};
    double A=dbToLin(inDb), gr=0, pk=0;
    for(int i=0;i<48000*3;i++){ double x=A*std::sin(2*M_PI*1000*i/48000.);
      gr=lim.detector(std::abs(x),lp);
      if(i>=48000*2) pk=std::max(pk,std::abs(colour(x*dbToLin(-gr),0,gr))); }
    printf("LIM in %.0f GR %.2f dB outPeak %.2f dBFS\n",inDb,gr,linToDb(pk));
  }
  // v1.3 programme A/B calibration check: ratio 2:1, detector level
  // 3.6 dB over panel threshold gave GR 1.8 dB in v1.2 (<2 observed);
  // with the -4 dB threshold offset it should read ~3.8 dB (~4 hardware).
  { Channel ch; ch.prepare(48000); CompParams p{-10,2,0,6,400,0,true};
    double peak=dbToLin(-10+3.6-kRefDbU), gr=0;
    for(int i=0;i<48000*2;i++) gr=ch.detector(peak,p);
    printf("v1.3 prog GR %.2f dB (v1.2 model 1.80, hardware ~4) trim %.1f dB\n",gr,kOutputTrimDb); }
  printf("autoRelease a1 GR0 %.0fms GR12 %.0fms | a2 GR0 %.0fms GR12 %.0fms\n",
         autoReleaseMs(1,0),autoReleaseMs(1,12),autoReleaseMs(2,0),autoReleaseMs(2,12));
  return 0;
}
