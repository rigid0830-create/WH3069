#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace wh3069;
static juce::StringArray ratios{"1.5:1","2:1","3:1","4:1","6:1"};
static juce::StringArray compRec{"100","400","800","1500","a1","a2"};
static juce::StringArray limRec{"50","100","200","800","a1","a2"};
juce::AudioProcessorValueTreeState::ParameterLayout WH3069Processor::layout(){
  juce::AudioProcessorValueTreeState::ParameterLayout l;
  for(int ch=1;ch<=2;ch++){ auto s=juce::String(ch);
    l.add(std::make_unique<juce::AudioParameterFloat>("limThr"+s,"Limit Thr "+s,juce::NormalisableRange<float>(4,15,0.5f),10.f));
    l.add(std::make_unique<juce::AudioParameterChoice>("limRec"+s,"Limit Rec "+s,limRec,1));
    l.add(std::make_unique<juce::AudioParameterBool>("limIn"+s,"Limit In "+s,false));
    l.add(std::make_unique<juce::AudioParameterBool>("limFast"+s,"Limit Fast "+s,false));
    l.add(std::make_unique<juce::AudioParameterFloat>("thr"+s,"Threshold "+s,juce::NormalisableRange<float>(-20,10,2.f),-10.f));
    l.add(std::make_unique<juce::AudioParameterChoice>("rec"+s,"Recovery "+s,compRec,4));
    l.add(std::make_unique<juce::AudioParameterFloat>("gain"+s,"Gain "+s,juce::NormalisableRange<float>(0,20,2.f),0.f));
    l.add(std::make_unique<juce::AudioParameterChoice>("ratio"+s,"Ratio "+s,ratios,1));
    l.add(std::make_unique<juce::AudioParameterBool>("compIn"+s,"Comp In "+s,true));
    l.add(std::make_unique<juce::AudioParameterBool>("fast"+s,"Attack Fast "+s,false));
    l.add(std::make_unique<juce::AudioParameterBool>("bypass"+s,"Bypass "+s,false));
  }
  l.add(std::make_unique<juce::AudioParameterBool>("stereo","Stereo Link",true));
  l.add(std::make_unique<juce::AudioParameterBool>("external","External Control",false));
  l.add(std::make_unique<juce::AudioParameterBool>("power","Power",true));
  return l;
}
// Parameters that follow each other while STEREO LINK is on (Chan's list:
// threshold / recovery / gain / ratio / limit / comp / attack, both rows,
// plus IN/BYPASS: Chan 2026-12-25 asked the upper/lower IN toggles to
// move together under LINK).
static const char* const kLinkedIds[] = {
  "limThr", "limRec", "limIn", "limFast",
  "thr", "rec", "gain", "ratio", "compIn", "fast", "bypass"
};
WH3069Processor::WH3069Processor()
 : AudioProcessor(BusesProperties().withInput("In",juce::AudioChannelSet::stereo(),true)
                                   .withInput("Sidechain",juce::AudioChannelSet::stereo(),false)
                                   .withOutput("Out",juce::AudioChannelSet::stereo(),true)),
   apvts(*this,nullptr,"WH3069",layout()) {
  apvts.addParameterListener("stereo", this);
  for (auto* base : kLinkedIds)
    for (int ch = 1; ch <= 2; ch++)
      apvts.addParameterListener(juce::String(base) + juce::String(ch), this);
}
WH3069Processor::~WH3069Processor() {
  apvts.removeParameterListener("stereo", this);
  for (auto* base : kLinkedIds)
    for (int ch = 1; ch <= 2; ch++)
      apvts.removeParameterListener(juce::String(base) + juce::String(ch), this);
}
void WH3069Processor::syncLinkedParameters(int sourceChannel) {
  if (syncingLink.exchange(true)) return;
  auto src = juce::String(sourceChannel + 1);
  auto dst = juce::String(2 - sourceChannel);
  for (auto* base : kLinkedIds) {
    auto* from = apvts.getParameter(juce::String(base) + src);
    auto* to   = apvts.getParameter(juce::String(base) + dst);
    if (from != nullptr && to != nullptr
        && !juce::exactlyEqual(from->getValue(), to->getValue()))
      to->setValueNotifyingHost(from->getValue());
  }
  syncingLink.store(false);
}
void WH3069Processor::parameterChanged(const juce::String& parameterID, float newValue) {
  if (syncingLink.load()) return;
  if (parameterID == "stereo") {
    // Turning LINK on: channel 2 snaps to channel 1 so both rows match.
    if (newValue > 0.5f) syncLinkedParameters(0);
    return;
  }
  if (apvts.getRawParameterValue("stereo")->load() < 0.5f) return;
  // Turning either row moves the other row with it.
  if (parameterID.endsWithChar('1') || parameterID.endsWithChar('2')) {
    auto other = parameterID.dropLastCharacters(1)
               + (parameterID.endsWithChar('1') ? "2" : "1");
    if (auto* to = apvts.getParameter(other)) {
      float normalised = to->convertTo0to1(newValue);
      if (!juce::exactlyEqual(to->getValue(), normalised)) {
        syncingLink.store(true);
        to->setValueNotifyingHost(normalised);
        syncingLink.store(false);
      }
    }
  }
}
bool WH3069Processor::isBusesLayoutSupported(const BusesLayout& b) const {
  auto sc = b.getChannelSet(true, 1);
  return b.getMainInputChannelSet()==juce::AudioChannelSet::stereo()
      && b.getMainOutputChannelSet()==juce::AudioChannelSet::stereo()
      && (sc.isDisabled() || sc==juce::AudioChannelSet::stereo()
          || sc==juce::AudioChannelSet::mono());
}
void WH3069Processor::prepareToPlay(double sr,int){
  sampleRate=sr;
  for(int i=0;i<2;i++){comp[i].prepare(sr);lim[i].prepare(sr);rms[i]=0;rmsHp[i]=0;hpX[i]=0;hpY[i]=0;}
}
static float get(juce::AudioProcessorValueTreeState&a,const char*id){return a.getRawParameterValue(id)->load();}
void WH3069Processor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&){
  juce::ScopedNoDenormals nd; auto n=buf.getNumSamples();
  if(get(apvts,"power")<0.5f){ gr1=0; gr2=0; return; }
  static const double ratioV[]={1.5,2,3,4,6};
  static const double compRecV[]={100,400,800,1500,400,800};
  static const double limRecV[]={50,100,200,800,100,200};
  bool link=get(apvts,"stereo")>0.5f;
  bool ext=get(apvts,"external")>0.5f && getBus(true,1)!=nullptr && getBus(true,1)->isEnabled();
  auto scBuf = ext ? getBusBuffer(buf,true,1) : juce::AudioBuffer<float>();
  for(int i=0;i<n;i++){
    double in[2]={buf.getSample(0,i),buf.getSample(1,i)};
    double det[2], detHp[2];
    // 1st-order high-pass at 100 Hz for the slow-attack detector path:
    // |H| falls 6 dB/oct below 100 Hz【reference 規格】, so kick/low peaks
    // trigger the compressor less in SLOW. Fast attack uses the raw RMS.
    const double rc=1.0/(2.0*juce::MathConstants<double>::pi*100.0);
    const double alpha=rc/(rc+1.0/sampleRate);
    for(int c=0;c<2;c++){ double d=in[c];
      if(ext && scBuf.getNumChannels()>0) d=scBuf.getSample(juce::jmin(c,scBuf.getNumChannels()-1),i);
      rms[c]=0.999*rms[c]+0.001*d*d; det[c]=std::sqrt(rms[c]);
      hpY[c]=alpha*(hpY[c]+d-hpX[c]); hpX[c]=d;
      rmsHp[c]=0.999*rmsHp[c]+0.001*hpY[c]*hpY[c]; detHp[c]=std::sqrt(rmsHp[c]); }
    if(link){ // aligned channels: identical detector level L/R
      double m=std::max(det[0],det[1]); det[0]=det[1]=m;
      double mh=std::max(detHp[0],detHp[1]); detHp[0]=detHp[1]=mh; }
    double gr[2]={0,0}; static thread_local double grSum[2]; if(i==0){grSum[0]=grSum[1]=0;}
    for(int c=0;c<2;c++){ auto s=juce::String(c+1);
      if(get(apvts,("bypass"+s).toRawUTF8())>0.5f) continue;
      // LINK on: both channels run channel 1's settings, so audio can never
      // drift apart even if a preset/automation lands mismatched values.
      if(link) s="1";
      int ri=(int)get(apvts,("ratio"+s).toRawUTF8());
      int rc=(int)get(apvts,("rec"+s).toRawUTF8());
      bool compFast=get(apvts,("fast"+s).toRawUTF8())>0.5f;
      CompParams p{get(apvts,("thr"+s).toRawUTF8()),ratioV[ri],get(apvts,("gain"+s).toRawUTF8()),
                   compFast?3.0:6.0,compRecV[rc],rc>=4?rc-3:0, // attack 3/6 ms【規格】, a1/a2
                   get(apvts,("compIn"+s).toRawUTF8())>0.5f};
      double compGr=0, limGr=0;
      if(p.in) compGr=comp[c].detector(compFast?det[c]:detHp[c],p); else comp[c].grDb=0;
      gr[c]+=compGr;
      int lr=(int)get(apvts,("limRec"+s).toRawUTF8());
      LimitParams lp{get(apvts,("limThr"+s).toRawUTF8()),limRecV[lr],lr>=4?lr-3:0,
                     get(apvts,("limFast"+s).toRawUTF8())>0.5f?2.0:4.0, // attack 2/4 ms【規格】
                     get(apvts,("limIn"+s).toRawUTF8())>0.5f};
      // LINK: both limiters see the same peak -> identical GR L/R (aligned).
      double limPeak=link?std::max(std::abs(in[0]),std::abs(in[1])):std::abs(in[c]);
      if(lp.in) limGr=lim[c].detector(limPeak,lp); else lim[c].grDb=0;
      gr[c]+=limGr;
      double g=dbToLin((p.in?p.gainDb:0.0)+kOutputTrimDb-gr[c]); // v1.7 trim +2.6 dB total (v1.3 +1.4, increment +1.2; Chan A/B loudness gap)
      buf.setSample(c,i,(float)colour(in[c]*g, compGr, limGr));
    }
    grSum[0]+=gr[0]; grSum[1]+=gr[1]; if(i==n-1){gr1=(float)(grSum[0]/n);gr2=(float)(grSum[1]/n);}
  }
}
juce::AudioProcessorEditor* WH3069Processor::createEditor(){ return new WH3069Editor(*this); }
void WH3069Processor::getStateInformation(juce::MemoryBlock& d){
  if(auto xml=apvts.copyState().createXml()) copyXmlToBinary(*xml,d);
}
void WH3069Processor::setStateInformation(const void*data,int size){
  if(auto xml=getXmlFromBinary(data,size)) apvts.replaceState(juce::ValueTree::fromXml(*xml));
  if(get(apvts,"stereo")>0.5f) syncLinkedParameters(0);
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new WH3069Processor(); }
