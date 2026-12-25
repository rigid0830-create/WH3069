#include "PluginEditor.h"
#include "BinaryData.h"
using Att = juce::AudioProcessorValueTreeState::SliderAttachment;
using BAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
namespace {
// Preview10 clean layout, design units 1500x430. Background panel.png has
// ONLY panel texture/boxes/top-bar shapes: no baked knobs, toggles, LEDs,
// labels or scales. Labels/scales are drawn as vectors in drawBackground()
// at the editor's exact pixel size (cached, rebuilt on resize), so text
// stays crisp at any window size and scales never rotate with knobs. Texture/colour reference: Chan-approved photorealistic
// panel (deep blue brushed metal, cream meters, orange LEDs).
constexpr float kKnobX[6] = {110.f, 226.f, 428.f, 540.f, 652.f, 764.f}; // preview23: COMPRESS spacing 112
constexpr float kRowY[2] = {168.f, 336.f};
constexpr float kKnobR = 28.f;
constexpr float kTogX[4] = {298.f, 340.f, 846.f, 890.f}; // preview26: LIMIT toggles +8 clear of RECOVERY scale
constexpr float kSwX[2] = {962.f, 1024.f};
// Preview22/25 hardware semicircular arc over the top of each knob:
// pointer travel matches the printed arc exactly.
constexpr float kAngMin[6] = {-118.f,-102.f,-120.f,-102.f,-108.f,-98.f};
constexpr float kAngMax[6] = { 118.f,  98.f, 120.f,  98.f, 108.f, 98.f};
constexpr int kMinor[6] = {0,0,1,0,1,0}; // minor ticks (thr/gain detents)
constexpr juce::uint32 kKnobCol[6] = {0xff7a1622,0xff80868c,0xff7a1622,0xff80868c,0xff1c1c20,0xff1c1c20};
juce::Colour shade(juce::Colour c, float f) {
  return juce::Colour::fromRGB((juce::uint8)juce::jlimit(0,255,(int)(c.getRed()*f)),
    (juce::uint8)juce::jlimit(0,255,(int)(c.getGreen()*f)),
    (juce::uint8)juce::jlimit(0,255,(int)(c.getBlue()*f)));
}
// Top-down fluted knob, realistic shading: fixed light (top-left), ribs and
// pointer rotate with value; printed scale stays on the background.
void drawKnob(juce::Graphics& g, float cx, float cy, float r, juce::Colour col, float angDeg) {
  // Soft layered contact shadow (light from top-left)
  for (int i=5;i>0;--i) {
    g.setColour(juce::Colours::black.withAlpha(0.10f));
    g.fillEllipse(cx-r-i*1.2f+3.f, cy-r+6.f+i*1.1f, (r+i*1.2f)*2, (r+i*1.2f)*2);
  }
  // Tall side wall with vertical falloff
  for (int off=8; off>0; --off) {
    float f=0.18f+0.05f*(8-off);
    g.setColour(shade(col,f));
    g.fillEllipse(cx-r, cy-r+(float)off, r*2, r*2);
  }
  g.setColour(juce::Colours::black.withAlpha(0.65f));
  g.drawEllipse(cx-r, cy-r+8.f, r*2, r*2, 1.4f);
  // 36 deep flutes: bright rib + dark groove, rotating with value,
  // shading fixed to top-left light so it reads as a real turned knob.
  for (int i=0;i<36;i++) {
    float a=(i/36.f)*juce::MathConstants<float>::twoPi
            +juce::degreesToRadians(angDeg);
    float light=0.5f+0.5f*std::cos(a-2.25f);
    g.setColour(shade(col,0.35f+0.95f*light));
    g.drawLine(cx+std::cos(a)*r*0.78f, cy+std::sin(a)*r*0.78f,
               cx+std::cos(a)*r*0.995f, cy+std::sin(a)*r*0.995f, r*0.24f);
    float ga=a+juce::MathConstants<float>::pi/36.f;
    g.setColour(juce::Colours::black.withAlpha(0.38f));
    g.drawLine(cx+std::cos(ga)*r*0.80f, cy+std::sin(ga)*r*0.80f,
               cx+std::cos(ga)*r*0.99f, cy+std::sin(ga)*r*0.99f, r*0.07f);
  }
  // Bevel ring between skirt and cap
  juce::ColourGradient bevel(shade(col,1.45f), cx-r*0.6f, cy-r*0.7f,
                             shade(col,0.55f), cx+r*0.6f, cy+r*0.7f, false);
  g.setGradientFill(bevel);
  g.fillEllipse(cx-r*0.86f, cy-r*0.86f, r*1.72f, r*1.72f);
  // Matte cap with radial falloff
  juce::ColourGradient cap(shade(col,1.35f), cx-r*0.35f, cy-r*0.45f,
                           shade(col,0.68f), cx+r*0.55f, cy+r*0.65f, true);
  g.setGradientFill(cap);
  g.fillEllipse(cx-r*0.79f, cy-r*0.79f, r*1.58f, r*1.58f);
  // Fine circular brushing on cap
  for (float rr=0.72f; rr>0.25f; rr-=0.09f) {
    g.setColour(juce::Colours::white.withAlpha(0.045f));
    g.drawEllipse(cx-r*rr, cy-r*rr, r*rr*2, r*rr*2, 1.f);
    g.setColour(juce::Colours::black.withAlpha(0.05f));
    g.drawEllipse(cx-r*(rr-0.04f), cy-r*(rr-0.04f), r*(rr-0.04f)*2, r*(rr-0.04f)*2, 1.f);
  }
  g.setColour(juce::Colours::black.withAlpha(0.55f));
  g.drawEllipse(cx-r*0.79f, cy-r*0.79f, r*1.58f, r*1.58f, 1.4f);
  // Specular highlight + rim lights
  juce::ColourGradient spec(juce::Colours::white.withAlpha(0.34f), cx-r*0.42f, cy-r*0.52f,
                            juce::Colours::white.withAlpha(0.f), cx-r*0.05f, cy-r*0.15f, true);
  g.setGradientFill(spec);
  g.fillEllipse(cx-r*0.62f, cy-r*0.70f, r*0.62f, r*0.44f);
  g.setColour(juce::Colours::white.withAlpha(0.40f));
  juce::Path rim; rim.addArc(cx-r*0.86f,cy-r*0.86f,r*1.72f,r*1.72f,
                             juce::degreesToRadians(195.f),juce::degreesToRadians(325.f),true);
  g.strokePath(rim, juce::PathStrokeType(1.8f));
  g.setColour(juce::Colours::white.withAlpha(0.16f));
  juce::Path rim2; rim2.addArc(cx-r*0.86f,cy-r*0.86f,r*1.72f,r*1.72f,
                               juce::degreesToRadians(15.f),juce::degreesToRadians(110.f),true);
  g.strokePath(rim2, juce::PathStrokeType(1.4f));
  // Inset pointer notch: dark groove + white fill
  float a=juce::degreesToRadians(angDeg);
  g.setColour(juce::Colours::black.withAlpha(0.65f));
  g.drawLine(cx+std::sin(a)*r*0.40f+1.2f, cy-std::cos(a)*r*0.40f+1.2f,
             cx+std::sin(a)*r*0.76f+1.2f, cy-std::cos(a)*r*0.76f+1.2f, 5.f);
  g.setColour(juce::Colour(0xfff7fafc));
  g.drawLine(cx+std::sin(a)*r*0.40f, cy-std::cos(a)*r*0.40f,
             cx+std::sin(a)*r*0.76f, cy-std::cos(a)*r*0.76f, 3.6f);
}

// Photo-crop knob sprite (Chan image-e952329a, preview21/25): ALL knobs
// same 3069 deep blue, no colour split. v2.1 (Chan video 2026-12-25):
// lighting/shading must NOT rotate with the knob -- sprite is the
// pointer-less crop (knob_blue_nopointer.png) drawn FIXED, and only the
// white pointer line rotates with value.
void drawKnobSprite(juce::Graphics& g, const juce::Image& img, float cx, float cy, float r, float angDeg) {
  // preview28 realism: soft contact shadow offset down (fixed top-left light)
  for (int i=6;i>0;--i){ g.setColour(juce::Colours::black.withAlpha(0.09f));
    g.fillEllipse(cx-r-i*1.1f+1.5f, cy-r+6.f+i*1.0f, (r+i*1.1f)*2, (r+i*1.1f)*2); }
  if (!img.isValid()) return;
  // JUCE drawImage uses current opacity: shadow loop left black alpha 0.10,
  // which made sprites render at 10% opacity (black knobs in v1.4). Reset.
  g.setOpacity(1.0f);
  g.drawImage(img, juce::Rectangle<float>(cx-r,cy-r,r*2,r*2)); // fixed light
  // AO ring where knob meets panel + fixed rim light (top-left bright,
  // bottom-right dark) -- none of this rotates with the value.
  g.setColour(juce::Colours::black.withAlpha(0.42f));
  g.drawEllipse(cx-r-0.5f, cy-r-0.5f, (r+0.5f)*2, (r+0.5f)*2, juce::jmax(1.f,r*0.055f));
  { juce::Path rim; rim.addArc(cx-r+1.f,cy-r+1.f,(r-1.f)*2,(r-1.f)*2,
      juce::degreesToRadians(140.f),juce::degreesToRadians(295.f),true);
    g.setColour(juce::Colours::white.withAlpha(0.45f));
    g.strokePath(rim, juce::PathStrokeType(juce::jmax(1.f,r*0.05f))); }
  { juce::Path rim; rim.addArc(cx-r+1.f,cy-r+1.f,(r-1.f)*2,(r-1.f)*2,
      juce::degreesToRadians(320.f),juce::degreesToRadians(70.f),true);
    g.setColour(juce::Colours::black.withAlpha(0.34f));
    g.strokePath(rim, juce::PathStrokeType(juce::jmax(1.f,r*0.05f))); }
  // cap sheen: soft fixed highlight upper-left of cap
  { juce::ColourGradient sheen(juce::Colours::white.withAlpha(0.13f), cx-r*0.30f, cy-r*0.48f,
                               juce::Colours::white.withAlpha(0.f), cx+r*0.10f, cy-r*0.02f, true);
    g.setGradientFill(sheen);
    g.fillEllipse(cx-r*0.62f, cy-r*0.78f, r*0.80f, r*0.73f); }
  // Rotating pointer only: dark groove shadow + white line, proportions
  // measured from the source crop (inner 0.14r, outer 0.62r).
  float a=juce::degreesToRadians(angDeg);
  float dx=std::sin(a), dy=-std::cos(a);
  float wdt=juce::jmax(1.6f, r*0.075f);
  g.setColour(juce::Colours::black.withAlpha(0.62f));
  g.drawLine(cx+dx*r*0.14f+wdt*0.5f, cy+dy*r*0.14f+wdt*0.45f,
             cx+dx*r*0.62f+wdt*0.5f, cy+dy*r*0.62f+wdt*0.65f, wdt*1.25f);
  g.setColour(juce::Colour(0xfff7fafc));
  g.drawLine(cx+dx*r*0.14f, cy+dy*r*0.14f,
             cx+dx*r*0.62f, cy+dy*r*0.62f, wdt);
}
// reference-style toggle: black oval slot, metal ball-head bat, red mark.
// Sized down per Chan (was 20x48 slot / r9.5 ball; now 16x40 / r7.8).
void drawToggle(juce::Graphics& g, float cx, float cy, float anim, float s) {
  g.setColour(juce::Colours::white.withAlpha(0.22f));
  g.fillRoundedRectangle(cx-8*s, cy-20*s+1.2f*s, 16*s, 40*s, 8*s);
  juce::ColourGradient slot(juce::Colour(0xff05070a), cx, cy-20*s,
                            juce::Colour(0xff23282e), cx, cy+20*s, false);
  g.setGradientFill(slot);
  g.fillRoundedRectangle(cx-8*s, cy-20*s, 16*s, 40*s, 8*s);
  g.setColour(juce::Colours::black.withAlpha(0.8f));
  g.drawRoundedRectangle(cx-8*s, cy-20*s, 16*s, 40*s, 8*s, 1.1f*s);
  float dy=juce::jmap(anim, 12.5f, -12.5f)*s;
  g.setColour(juce::Colours::black.withAlpha(0.5f));
  g.drawLine(cx+1.6f*s, cy+1.6f*s, cx+1.6f*s, cy+dy+1.6f*s, 5.6f*s);
  juce::ColourGradient shaft(juce::Colour(0xff6d747c), cx-3.2f*s, cy,
                             juce::Colour(0xffe8edf2), cx, cy, false);
  shaft.addColour(1.0, juce::Colour(0xff565d64));
  g.setGradientFill(shaft);
  g.fillRoundedRectangle(cx-3.2f*s, juce::jmin(cy,cy+dy), 6.4f*s, std::abs(dy)+3.2f*s, 2.6f*s);
  float r=7.8f*s, by=cy+dy;
  g.setColour(juce::Colours::black.withAlpha(0.55f));
  g.fillEllipse(cx-r+2.f*s, by-r+2.8f*s, r*2, r*2);
  juce::ColourGradient ball(juce::Colour(0xfff2f5f8), cx-r*0.45f, by-r*0.55f,
                            juce::Colour(0xff4a5058), cx+r*0.7f, by+r*0.8f, true);
  g.setGradientFill(ball); g.fillEllipse(cx-r, by-r, r*2, r*2);
  g.setColour(juce::Colours::black.withAlpha(0.6f));
  g.drawEllipse(cx-r, by-r, r*2, r*2, 1.f*s);
  g.saveState(); juce::Path clip; clip.addEllipse(cx-r,by-r,r*2,r*2);
  g.reduceClipRegion(clip);
  g.setColour(juce::Colour(0xffc0272d));
  g.fillRect(cx-r, by-1.3f*s, r*2, 2.6f*s);
  g.restoreState();
  g.setColour(juce::Colours::white.withAlpha(0.85f));
  g.fillEllipse(cx-r*0.55f, by-r*0.65f, r*0.5f, r*0.32f);
}
// Preview18 toggle photo sprites (Chan image-b5a75fab): black oval housing
// + silver flat paddle; crossfade up/down with animation.
void drawToggleSprite(juce::Graphics& g, const juce::Image& upImg,
                      const juce::Image& downImg, float cx, float cy,
                      float anim, float s) {
  float w=27.f*s, h=37.f*s;
  // preview29: oval contact shadow (rounded-rect shadow left square
  // blocks around the toggle -- Chan); sprite alpha is a true oval too.
  for (int i=4;i>0;--i){ g.setColour(juce::Colours::black.withAlpha(0.11f));
    g.fillEllipse(cx-w/2+(2.f+i*0.6f)*s, cy-h/2+(4.f+i*0.7f)*s,
                  w+i*1.2f*s, h+i*1.2f*s); }
  juce::Rectangle<float> r(cx-w/2, cy-h/2, w, h);
  if (downImg.isValid()) { g.setOpacity(1.f-anim); g.drawImage(downImg, r); }
  if (upImg.isValid())   { g.setOpacity(anim);     g.drawImage(upImg, r); }
  g.setOpacity(1.f);
  // housing rim light (fixed) + paddle top highlight following anim
  { juce::Path rim; rim.addArc(cx-w/2+1.f*s,cy-h/2+1.f*s,w-2.f*s,h-2.f*s,
      juce::degreesToRadians(150.f),juce::degreesToRadians(300.f),true);
    g.setColour(juce::Colours::white.withAlpha(0.34f));
    g.strokePath(rim, juce::PathStrokeType(juce::jmax(0.8f,1.2f*s))); }
  float py = cy + juce::jmap(anim, 10.5f, -10.5f)*s;
  g.setColour(juce::Colours::white.withAlpha(0.20f));
  g.fillEllipse(cx-4.5f*s, py-2.5f*s, 9.f*s, 5.f*s);
}
void drawLed(juce::Graphics& g, float cx, float cy, float on, float s) {
  g.setColour(juce::Colour(0xff0a1826));
  g.fillEllipse(cx-6.2f*s, cy-6.2f*s, 12.4f*s, 12.4f*s);
  if (on>0.02f) {
    g.setColour(juce::Colour(0xffff8c1a).withAlpha(0.40f*on));
    g.fillEllipse(cx-9.5f*s, cy-9.5f*s, 19.f*s, 19.f*s);
    g.setColour(juce::Colour(0xffffa63d).withAlpha(on));
    g.fillEllipse(cx-5*s, cy-5*s, 10*s, 10*s);
    g.setColour(juce::Colour(0xffffe8c8).withAlpha(on));
    g.fillEllipse(cx-2.2f*s, cy-3.2f*s, 4.f*s, 3.2f*s);
  } else {
    g.setColour(juce::Colour(0xff4a3226));
    g.fillEllipse(cx-5*s, cy-5*s, 10*s, 10*s);
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.fillEllipse(cx-2.2f*s, cy-3.2f*s, 4.f*s, 3.2f*s);
  }
}
} // namespace
WH3069Editor::Knob& WH3069Editor::addKnob(const char* id, const char* tip, double def, int kind) {
  auto k = std::make_unique<Knob>();
  k->s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
  k->s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  k->s.setRotaryParameters(juce::degreesToRadians(kAngMin[kind]),
                           juce::degreesToRadians(kAngMax[kind]), true);
  static const char* limRecL[6] = {"50 MS","100 MS","200 MS","800 MS","A1","A2"};
  static const char* recL[6] = {"100 MS","400 MS","800 MS","1500 MS","A1","A2"};
  static const char* ratioL[5] = {"1.5:1","2:1","3:1","4:1","6:1"};
  k->s.textFromValueFunction = [kind](double v) {
    switch (kind) {
      case 0: return juce::String::formatted("%+.1f DBU", v);
      case 1: return juce::String(limRecL[juce::jlimit(0, 5, (int)std::lround(v))]);
      case 2: return juce::String::formatted("%+.0f DBU", v);
      case 3: return juce::String(recL[juce::jlimit(0, 5, (int)std::lround(v))]);
      case 4: return juce::String::formatted("%.0f DB", v);
      default: return juce::String(ratioL[juce::jlimit(0, 4, (int)std::lround(v))]);
    }
  };
  k->s.setPopupDisplayEnabled(true, true, this);
  k->s.setMouseDragSensitivity(240);
  k->s.setVelocityBasedMode(false);
  k->s.setDoubleClickReturnValue(true, def);
  k->s.setScrollWheelEnabled(true);
  k->s.setTooltip(tip);
  addAndMakeVisible(k->s);
  k->att = std::make_unique<Att>(proc.apvts, id, k->s);
  knobs.push_back(std::move(k)); return *knobs.back();
}
WH3069Editor::Tog& WH3069Editor::addTog(const char* id, const char* tip) {
  auto t = std::make_unique<Tog>(); t->b.setTooltip(tip);
  addAndMakeVisible(t->b);
  t->att = std::make_unique<BAtt>(proc.apvts, id, t->b);
  togs.push_back(std::move(t)); return *togs.back();
}
namespace {
// Editor size memory (Chan: set it once, it stays). Stored in the plugin
// state (saved with the project/preset) AND in a per-user settings file,
// so a fresh instance in any project opens at the last size used.
juce::File sizeSettingsFile() {
  return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
      .getChildFile("WhiteHouseAudio/WH3069/editor-size.txt");
}
int clampEditorWidth(int w) { return juce::jlimit(1000, 2200, w); }
int loadSavedEditorWidth(WH3069Processor& proc) {
  int w = (int)proc.apvts.state.getProperty("editorWidth", 0);
  if (w <= 0) w = sizeSettingsFile().loadFileAsString().getIntValue();
  return w > 0 ? clampEditorWidth(w) : 1500;
}
void saveEditorWidth(WH3069Processor& proc, int w) {
  w = clampEditorWidth(w);
  proc.apvts.state.setProperty("editorWidth", w, nullptr);
  auto f = sizeSettingsFile();
  f.getParentDirectory().createDirectory();
  f.replaceWithText(juce::String(w));
}
} // namespace
// Factory presets transcribed frame-by-frame from Chan's reference reference unit
// video (2026-12-25) + Drum Bus Smash screenshot. Pointer positions read
// against printed scales; channels identical in all presets.
// limRec: 50,100,200,800,A1,A2 / rec: 100,400,800,1500,A1,A2
// ratio: 1.5,2,3,4,6
namespace {
struct Preset { const char* cat; const char* name;
  float limThr; int limRec; bool limIn, limFast;
  float thr; int rec; float gain; int ratio; bool compIn, fast;
  bool stereo, external; };
const Preset kPresets[] = {
 {"INIT","Init",                 10,1,true,false,  -6,4,4,1,true,false, true,false},
 {"MIX BUS","Mix Bus Glue",      15,4,false,false, -10,4,2,1,true,false, true,false},
 {"MIX BUS","Mix Bus Gentle",    15,4,false,false, -6,5,2,0,true,false, true,false},
 {"MIX BUS","Mix Bus Punch",     14,1,true,true,   -8,1,4,2,true,false, true,false},
 {"MIX BUS","Mix Bus Tape Glue", 13,5,true,false,  -6,3,2,1,true,false, true,false},
 {"MIX BUS","Transparent Leveller",15,5,false,false,-4,5,2,0,true,false, true,false},
 {"DRUMS","Drum Bus Glue",       14,1,false,false, -12,4,4,2,true,false, true,false},
 {"DRUMS","Drum Bus Smash",      10,1,true,false, -16,0,12,3,true,true, true,false},
 {"DRUMS","Parallel Crush",      10,0,true,true,  -20,0,20,4,true,true, true,false},
 {"DRUMS","Room Mics Crush",     10,0,true,true,  -18,0,14,3,true,true, true,false},
 {"DRUMS","Snare Crack",         13,1,true,true,  -10,0,6,2,true,true, false,true},
 {"BASS","Bass DI Even",         10,4,true,false, -12,2,6,2,true,true, false,false},
 {"BASS","Bass Amp Thick",       12,4,true,false, -14,4,6,3,true,false, false,false},
 {"VOCALS","Lead Vocal Smooth",  10,4,true,true,  -12,4,6,2,true,true, false,false},
 {"VOCALS","Vocal Forward",      11,1,true,true,  -14,1,8,3,true,true, false,false},
 {"VOCALS","Backing Vocals Tuck",12,4,true,false, -10,5,4,3,true,true, true,false},
 {"VOCALS","Broadcast Voice",    10,0,true,true,  -16,4,10,4,true,true, false,false},
 {"VOCALS","Podcast Level",      11,4,true,true,  -14,5,8,2,true,true, false,false},
 {"INSTRUMENTS","Acoustic Guitar Even",13,2,true,false,-10,2,4,1,true,false,true,false},
 {"INSTRUMENTS","Electric Guitar Sustain",12,3,true,false,-16,3,10,4,true,true,true,false},
 {"INSTRUMENTS","Piano Gentle",  14,4,true,false,  -8,5,2,0,true,false, true,false},
 {"INSTRUMENTS","Strings Swell", 14,5,false,false, -6,3,2,1,true,false, true,false},
 {"INSTRUMENTS","Synth Pad Glue",14,4,false,false,-10,4,2,1,true,false, true,false},
 {"INSTRUMENTS","Brass Tame",    12,1,true,true,   -8,1,4,3,true,true, true,false},
 {"MASTERING","Mastering Limit", 12,4,true,true,   -4,5,2,0,true,false, true,false},
 {"MASTERING","Loud Master",     11,4,true,true,   -8,4,4,1,true,false, true,false},
 {"MASTERING","Peak Limiter Only",12,4,true,true, -20,4,0,1,false,false,true,false},
 {"MASTERING","Brickwall Safety",14,0,true,true,  -20,4,0,1,false,false,true,false},
 {"SPECIAL","Dual Mono Tracks",  12,4,true,false, -10,4,4,2,true,false, false,false},
 {"SPECIAL","Side-Chain Pump",   14,0,false,true, -10,0,4,4,true,true, true,false},
 {"USER","3069",                 10,1,false,false, -8,4,0,2,true,false, true,false},
};
} // namespace
void WH3069Editor::applyPreset(int idx) {
  const auto& pr = kPresets[idx];
  auto setNorm=[this](const juce::String& id, float norm){
    if (auto* p=proc.apvts.getParameter(id)) p->setValueNotifyingHost(norm); };
  // stereo link first so linked sync does not fight per-channel writes
  setNorm("stereo", pr.stereo?1.f:0.f);
  for (int ch=1; ch<=2; ch++) {
    auto s=juce::String(ch);
    setNorm("limThr"+s, (pr.limThr-4.f)/11.f);
    setNorm("limRec"+s, pr.limRec/5.f);
    setNorm("limIn"+s, pr.limIn?1.f:0.f);
    setNorm("limFast"+s, pr.limFast?1.f:0.f);
    setNorm("thr"+s, (pr.thr+20.f)/30.f);
    setNorm("rec"+s, pr.rec/5.f);
    setNorm("gain"+s, pr.gain/20.f);
    setNorm("ratio"+s, pr.ratio/4.f);
    setNorm("compIn"+s, pr.compIn?1.f:0.f);
    setNorm("fast"+s, pr.fast?1.f:0.f);
    setNorm("bypass"+s, 0.f);
  }
  setNorm("external", pr.external?1.f:0.f);
  setNorm("power", 1.f);
  currentPreset = pr.name;
  repaint();
}
WH3069Editor::WH3069Editor(WH3069Processor& p) : AudioProcessorEditor(p), proc(p) {
  setLookAndFeel(&look);
  panel = juce::ImageCache::getFromMemory(BinaryData::panel_png, BinaryData::panel_pngSize);
  logo = juce::ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize);
  knobImg=juce::ImageCache::getFromMemory(BinaryData::knob_blue_nopointer_png, BinaryData::knob_blue_nopointer_pngSize);
  togUpImg=juce::ImageCache::getFromMemory(BinaryData::toggle_up_png, BinaryData::toggle_up_pngSize);
  togDownImg=juce::ImageCache::getFromMemory(BinaryData::toggle_down_png, BinaryData::toggle_down_pngSize);
  meterImg=juce::ImageCache::getFromMemory(BinaryData::meter_black_png, BinaryData::meter_black_pngSize);
  meterOffImg=juce::ImageCache::getFromMemory(BinaryData::meter_black_off_png, BinaryData::meter_black_off_pngSize);
  jewelImg=juce::ImageCache::getFromMemory(BinaryData::jewel_red_png, BinaryData::jewel_red_pngSize);
  const char* ids[6] = {"limThr", "limRec", "thr", "rec", "gain", "ratio"};
  const char* tips[6] = {"LIMIT THRESHOLD DBU", "LIMIT RECOVERY", "THRESHOLD DBU",
                         "RECOVERY", "GAIN DB", "RATIO"};
  const double defs[6] = {10, 1, -10, 4, 0, 1};
  for (int ch = 1; ch <= 2; ch++) {
    auto s = juce::String(ch);
    for (int i = 0; i < 6; i++) addKnob((ids[i] + s).toRawUTF8(), tips[i], defs[i], i);
    addTog(("limIn" + s).toRawUTF8(), "LIMIT IN");
    addTog(("limFast" + s).toRawUTF8(), "LIMIT ATTACK FAST/SLOW");
    addTog(("compIn" + s).toRawUTF8(), "COMP IN");
    addTog(("fast" + s).toRawUTF8(), "ATTACK FAST/SLOW");
  }
  addTog("bypass1", "BYPASS 1"); addTog("stereo", "MONO/STEREO");
  addTog("bypass2", "BYPASS 2"); addTog("external", "INTERNAL/EXTERNAL CONTROL");
  addTog("power", "POWER");
  for (int i = 0; i < 13; i++) togAnim[i] = togs[(size_t)i]->b.getToggleState() ? 1.f : 0.f;
  for (auto* b : {&initBtn, &loadBtn, &saveBtn, &linkBtn, &presetBtn}) {
    b->setAlpha(0.f); addAndMakeVisible(*b);
  }
  sideBtn.setVisible(false); // preview27: SIDECHAIN pill removed from top bar
  initBtn.setTooltip("INIT: RESET ALL CONTROLS");
  loadBtn.setTooltip("LOAD PRESET FILE");
  presetBtn.setTooltip("FACTORY PRESETS");
  saveBtn.setTooltip("SAVE PRESET FILE");
  sideBtn.setTooltip("SIDECHAIN: INTERNAL / EXTERNAL CONTROL");
  linkBtn.setTooltip("STEREO LINK ON/OFF");
  initBtn.onClick = [this] {
    for (auto* param : proc.getParameters())
      if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(param))
        rp->setValueNotifyingHost(rp->getDefaultValue());
  };
  presetBtn.onClick = [this] {
    juce::PopupMenu menu; juce::String lastCat;
    for (int i=0;i<(int)(sizeof(kPresets)/sizeof(kPresets[0]));i++) {
      if (lastCat != kPresets[i].cat) { menu.addSectionHeader(kPresets[i].cat); lastCat=kPresets[i].cat; }
      menu.addItem(i+1, kPresets[i].name, true, currentPreset==kPresets[i].name);
    }
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetBtn),
      [this](int r){ if (r>0) applyPreset(r-1); });
  };
  sideBtn.onClick = [this] {
    auto* v = proc.apvts.getRawParameterValue("external");
    if (auto* param = proc.apvts.getParameter("external"))
      param->setValueNotifyingHost(v->load() > 0.5f ? 0.f : 1.f);
  };
  linkBtn.onClick = [this] {
    auto* v = proc.apvts.getRawParameterValue("stereo");
    if (auto* param = proc.apvts.getParameter("stereo"))
      param->setValueNotifyingHost(v->load() > 0.5f ? 0.f : 1.f);
  };
  saveBtn.onClick = [this] {
    chooser = std::make_unique<juce::FileChooser>("Save WH3069 preset",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
            .getChildFile("WH3069-preset.xml"), "*.xml");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode |
                         juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc) {
          auto f = fc.getResult(); if (f == juce::File{}) return;
          if (auto xml = proc.apvts.copyState().createXml()) xml->writeTo(f);
        });
  };
  loadBtn.onClick = [this] {
    chooser = std::make_unique<juce::FileChooser>("Load WH3069 preset",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.xml");
    chooser->launchAsync(juce::FileBrowserComponent::openMode |
                         juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc) {
          auto f = fc.getResult(); if (f == juce::File{}) return;
          if (auto xml = juce::XmlDocument::parse(f)) {
            proc.apvts.replaceState(juce::ValueTree::fromXml(*xml));
            if (proc.apvts.getRawParameterValue("stereo")->load() > 0.5f)
              proc.syncStereoLink();
          }
        });
  };
  // Host resizing plus our own visible bottom-right grip. Do not enable
  // JUCE's built-in corner as well, or two resizers would overlap.
  setResizable(true, false);
  if (auto* c = getConstrainer()) {
    c->setFixedAspectRatio(1500.0 / 430.0);
    c->setSizeLimits(1000, 287, 2200, 631);
  }
  resizeGrip = std::make_unique<ResizeGrip>(this, getConstrainer());
  addAndMakeVisible(*resizeGrip);
  { int w = loadSavedEditorWidth(proc);   // reopen at the size Chan left it
    setSize(w, juce::roundToInt(w * 430.0 / 1500.0)); }
  startTimerHz(60);
}
WH3069Editor::~WH3069Editor() { saveEditorWidth(proc, getWidth()); setLookAndFeel(nullptr); }
void WH3069Editor::timerCallback() {
  double now = juce::Time::getMillisecondCounterHiRes();
  float dt = lastTickMs > 0 ? (float)juce::jlimit(0.001, 0.05, (now - lastTickMs) / 1000.0) : 1.f / 60.f;
  lastTickMs = now;
  for (int i = 0; i < 13; i++) {
    float target = togs[(size_t)i]->b.getToggleState() ? 1.f : 0.f;
    togAnim[i] += (target - togAnim[i]) * (1.f - std::exp(-dt * 28.f));
    if (std::abs(target - togAnim[i]) < 0.002f) togAnim[i] = target;
  }
  bool powered = togs[12]->b.getToggleState();
  const float targets[2] = {powered ? proc.gr1.load() : 0.f, powered ? proc.gr2.load() : 0.f};
  for (int i = 0; i < 2; i++) { // underdamped spring: fast attack, slow release
    bool rising = targets[i] > needlePos[i];
    float k = rising ? 90.f : 35.f, c = rising ? 19.f : 12.f; // v1.1 critically damped, no overshoot past actual GR
    needleVel[i] += (k * (targets[i] - needlePos[i]) - c * needleVel[i]) * dt;
    needlePos[i] = juce::jlimit(-0.6f, 21.f, needlePos[i] + needleVel[i] * dt);
  }
  repaint();
}

void WH3069Editor::drawBackground(juce::Graphics& g, float s) {
  auto X=[&](float v){return v*s;};
  g.fillAll(juce::Colour(0xff24486e));
  if (panel.isValid())
    g.drawImage(panel, juce::Rectangle<float>(0.f,0.f,X(1500.f),X(430.f)));
  { // preview28 realism: brushed-metal streaks + top-light falloff +
    // soft centre light / edge vignette (fixed light from top-left).
    // Deterministic pseudo-random horizontal streaks, cached layer only.
    juce::uint32 seed=3069u;
    for (int y=0;y<430;y+=2) {
      seed=seed*1664525u+1013904223u;
      float a=((seed>>24)&0xff)/255.f-0.5f;
      g.setColour(a>0?juce::Colours::white.withAlpha(a*0.10f)
                     :juce::Colours::black.withAlpha(-a*0.12f));
      g.fillRect(0.f,X((float)y),X(1500.f),juce::jmax(1.f,X(1.4f)));
    }
    juce::ColourGradient top(juce::Colours::white.withAlpha(0.10f),0.f,0.f,
                             juce::Colours::black.withAlpha(0.13f),0.f,X(430.f),false);
    g.setGradientFill(top); g.fillRect(0.f,0.f,X(1500.f),X(430.f));
    juce::ColourGradient vig(juce::Colours::white.withAlpha(0.05f),X(630.f),X(200.f),
                             juce::Colours::black.withAlpha(0.20f),X(1500.f),X(430.f),true);
    g.setGradientFill(vig); g.fillRect(0.f,0.f,X(1500.f),X(430.f));
    // panel edge light / shadow + top-bar divider bevel
    g.setColour(juce::Colours::white.withAlpha(0.32f));
    g.fillRect(0.f,0.f,X(1500.f),juce::jmax(1.f,X(1.4f)));
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillRect(0.f,X(428.f),X(1500.f),juce::jmax(1.f,X(2.f)));
    g.setColour(juce::Colours::white.withAlpha(0.28f));
    g.fillRect(0.f,X(72.f),X(1500.f),juce::jmax(1.f,X(1.2f)));
    g.setColour(juce::Colours::black.withAlpha(0.42f));
    g.fillRect(0.f,X(74.f),X(1500.f),juce::jmax(1.f,X(1.2f)));
  }
  // Slight size boost when shrunk so small numerals stay legible; the
  // glyphs themselves are vector-rendered at final pixel size (no blur).
  const float boost = s < 1.f ? 1.18f : 1.f;
  auto text=[&](float x,float y,const char* str,float sz,bool bold=true,
                juce::Colour col=juce::Colour(0xffebf0f6),
                juce::Justification just=juce::Justification::centred,
                bool serif=false){
    float h=sz*s*boost;
    juce::Font f = serif ? juce::Font("Times New Roman", h, juce::Font::bold)
                         : juce::Font(h, bold?juce::Font::bold:juce::Font::plain);
    g.setFont(f);
    float w=X(260.f);
    juce::Rectangle<float> r(just==juce::Justification::centredLeft ? X(x) : X(x)-w/2.f,
                             X(y)-h*0.62f, w, h*1.24f);
    g.setColour(juce::Colour(0xff0a1c30).withAlpha(0.85f));   // print shadow
    g.drawText(str, r.translated(0.f, juce::jmax(1.f,X(1.1f))), just);
    g.setColour(col);
    g.drawText(str, r, just);
  };
  const auto dim=juce::Colour(0xffb4c4d6);
  { // preview28 frame bevels + inner shadow (measured frame coords)
    static const float fr[8][4]={{36,87,360,242},{369,87,916,242},{925,87,1064,242},
      {36,255,360,410},{369,255,916,410},{925,255,1064,410},{1073,87,1430,410},{1441,87,1488,410}};
    for (auto& f:fr) {
      float x0=f[0],y0=f[1],x1=f[2],y1=f[3];
      g.setColour(juce::Colours::black.withAlpha(0.45f));
      g.drawRoundedRectangle(X(x0-1.f),X(y0-1.f),X(x1-x0+2.f),X(y1-y0+2.f),X(9.f),juce::jmax(1.f,X(1.4f)));
      g.setColour(juce::Colours::white.withAlpha(0.36f));
      g.fillRect(X(x0+8.f),X(y0+1.5f),X(x1-x0-16.f),juce::jmax(1.f,X(1.2f)));
      g.setColour(juce::Colours::white.withAlpha(0.24f));
      g.fillRect(X(x0+1.5f),X(y0+8.f),juce::jmax(1.f,X(1.2f)),X(y1-y0-16.f));
      g.setColour(juce::Colours::black.withAlpha(0.50f));
      g.fillRect(X(x0+8.f),X(y1-1.5f),X(x1-x0-16.f),juce::jmax(1.f,X(1.4f)));
      g.setColour(juce::Colours::black.withAlpha(0.36f));
      g.fillRect(X(x1-1.5f),X(y0+8.f),juce::jmax(1.f,X(1.2f)),X(y1-y0-16.f));
    }
  }
  // Top bar
  // Preview25: top-left NO logo, only WH3069 (version small beside it).
  text(24,35,"WH3069",22,true,juce::Colour(0xffebf0f6),juce::Justification::centredLeft,true);
  text(150,42,"v" WH3069_VERSION,10,false,dim,juce::Justification::centredLeft);
  // Preview27 top bar: cover baked pills, redraw separated pills with
  // clear gaps -- INIT 400-480, preset 500-830, SAVE 850-940,
  // STEREO LINK 1235-1425. SIDECHAIN removed (Chan 2026-12-25).
  { // feathered textured cover over baked pills (edges blend into panel)
    for (int i=6;i>=0;--i) {
      g.setColour(juce::Colour(0xff657172).withAlpha(i==0?1.f:0.16f));
      g.fillRoundedRectangle(X(320.f-i*2.2f),X(10.f-i*1.1f),X(1125.f+i*4.4f),X(50.f+i*2.2f),X(24.f));
    }
    juce::uint32 seed=7u;
    for (int y=12;y<58;y+=3) { seed=seed*1664525u+1013904223u;
      float a=((seed>>24)&0xff)/255.f-0.5f;
      g.setColour(a>0?juce::Colours::white.withAlpha(a*0.12f):juce::Colours::black.withAlpha(-a*0.14f));
      g.fillRect(X(330.f),X((float)y),X(1105.f),juce::jmax(1.f,X(1.6f))); }
  }
  auto pill=[&](float x0,float x1){
    // preview28 recessed pill: vertical gradient, dark inner top,
    // bevel highlight along bottom edge
    juce::Rectangle<float> r(X(x0),X(18.f),X(x1-x0),X(34.f));
    juce::ColourGradient grad(juce::Colour(0xff06101e),r.getX(),r.getY(),
                              juce::Colour(0xff162c47),r.getX(),r.getBottom(),false);
    g.setGradientFill(grad); g.fillRoundedRectangle(r,X(16.f));
    g.setColour(juce::Colour(0xff050c14));
    g.drawRoundedRectangle(r,X(16.f),juce::jmax(1.f,X(1.6f)));
    g.setColour(juce::Colour(0xffcde1f5).withAlpha(0.52f));
    g.fillRect(X(x0+16.f),X(50.5f),X(x1-x0-32.f),juce::jmax(1.f,X(1.2f)));
    g.setColour(juce::Colours::black.withAlpha(0.60f));
    g.fillRect(X(x0+16.f),X(19.5f),X(x1-x0-32.f),juce::jmax(1.f,X(1.2f)));
  };
  pill(400.f,480.f); pill(500.f,830.f); pill(850.f,940.f); pill(1235.f,1425.f);
  text(440,35,"INIT",11);
  text(895,35,"SAVE",11);               text(1330,35,"STEREO LINK  OFF  ON",11);
  // Preview25 hardware scales: semicircular arc + inside ticks + numerals.
  static const char* scaleLabels[6][12]={
    {"+4","5","6","7","8","9","10","11","12","13","14","+15"},
    {"50","100","200","800","A1","A2"},
    {"-20","-16","-12","-8","-4","0","+4","+10"},
    {"100","400","800","1500","A1","A2"},
    {"0","4","8","12","16","20"},
    {"1.5:1","2:1","3:1","4:1","6:1"}};
  static const int scaleCount[6]={12,6,8,6,6,5};
  // preview31 (Chan): no DBU / MS suffixes on knob labels.
  static const char* knobLabels[6]={"THRESHOLD","RECOVERY","THRESHOLD",
                                    "RECOVERY","GAIN","RATIO"};
  for (int ch=0;ch<2;ch++) {
    float ySec = ch?254.f:86.f, cy=kRowY[ch];
    for (int i=0;i<6;i++) {
      float cx=kKnobX[i];
      text(cx,cy-62.f,knobLabels[i],11.5f);
      int n=scaleCount[i];
      // Hardware semicircular white arc (r=37, top only), ticks inside
      // pointing inward (longer at ends), numerals outside. Nothing below.
      {
        juce::Path arc;
        arc.addArc(X(cx-37.f),X(cy-37.f),X(74.f),X(74.f),
                   juce::degreesToRadians(kAngMin[i]),juce::degreesToRadians(kAngMax[i]),true);
        g.setColour(juce::Colour(0xff0a1c30).withAlpha(0.8f));
        g.strokePath(arc,juce::PathStrokeType(juce::jmax(1.f,X(2.6f))),
                     juce::AffineTransform::translation(X(0.6f),X(0.8f)));
        g.setColour(juce::Colour(0xfff0f5fa));
        g.strokePath(arc,juce::PathStrokeType(juce::jmax(1.f,X(2.2f))));
      }
      auto tick=[&](float angDeg,float rIn,float wdt){
        float ang=juce::degreesToRadians(angDeg);
        float dx=std::sin(ang), dy=-std::cos(ang);
        g.setColour(juce::Colour(0xff0a1c30).withAlpha(0.8f));
        g.drawLine(X(cx+dx*rIn)+X(0.6f),X(cy+dy*rIn)+X(1.f),
                   X(cx+dx*37.f)+X(0.6f),X(cy+dy*37.f)+X(1.f),juce::jmax(1.f,X(wdt)));
        g.setColour(juce::Colour(0xfff0f5fa));
        g.drawLine(X(cx+dx*rIn),X(cy+dy*rIn),X(cx+dx*37.f),X(cy+dy*37.f),
                   juce::jmax(1.f,X(wdt)));
      };
      for (int k=0;k<n;k++) {
        float aDeg=kAngMin[i]+(kAngMax[i]-kAngMin[i])*k/(n-1);
        tick(aDeg,(k==0||k==n-1)?31.5f:32.5f,(k==0||k==n-1)?2.4f:2.0f);
        if (kMinor[i] && k<n-1)
          for (int m=1;m<=kMinor[i];m++)
            tick(aDeg+(kAngMax[i]-kAngMin[i])/(n-1)*m/(kMinor[i]+1),33.5f,1.6f);
        float ang=juce::degreesToRadians(aDeg);
        float dx=std::sin(ang), dy=-std::cos(ang);
        const char* lab=scaleLabels[i][k];
        float lr = i==5?44.f:46.f;
        text(cx+dx*lr, cy+dy*lr, lab, (std::strlen(lab)>3||i==5)?9.5f:10.5f);
      }
    }
    text(198,ySec+140,ch?"LIMIT 2":"LIMIT 1",15);
    text(642,ySec+140,ch?"COMPRESS 2":"COMPRESS 1",15);
    // Toggle/switch state labels are drawn live in paint() (preview12):
    // active label bright, inactive dimmed, crossfading with the bat.
  }
  // Meter section text (frames/faces drawn live in paint). Whole group
  // centred in its box (1072..1430 x 86..410, centre 1251,248): meters
  // at x=1090 and x=1258 (w=154) leave equal 18-unit margins to the
  // white frame on both sides -- meter 2 no longer presses the frame --
  // and the label/meter block is shifted down so top/bottom margins
  // match too. Brand column centred over meter 2, model text aligned
  // with meter 1's left edge.
  text(1167,126,"GAIN REDUCTION 1",12);
  text(1335,256,"GAIN REDUCTION 2",12);
  // Preview24/25: meter logo shrunk (150 wide), WH3069 wordmark removed
  // from meter area (now top-left only).
  if (logo.isValid()) g.drawImage(logo, juce::Rectangle<float>(X(1260.f),X(106.f),X(150.f),X(26.f)));
  text(1335,144,"STUDIO RECORDING EQUIPMENT",7.f,false,dim);
  // preview29 (Chan): three lines moved down, aligned with VU2 centre.
  text(1090,302,"DISCRETE",11,true,juce::Colour(0xffebf0f6),juce::Justification::centredLeft);
  text(1090,328,"PRECISION STEREO",11,true,juce::Colour(0xffebf0f6),juce::Justification::centredLeft);
  text(1090,354,"LIMITER/COMPRESSOR",11,true,juce::Colour(0xffebf0f6),juce::Justification::centredLeft);
}

void WH3069Editor::paint(juce::Graphics& g) {
  const float W=(float)getWidth(), s=W/1500.f;
  auto X=[&](float v){return v*s;};
  { // Cached static layer rendered at exact device pixels: labels/scales
    // are vector-drawn per size, never bitmap-scaled -> crisp when shrunk.
    float dsf=juce::Component::getApproximateScaleFactorForComponent(this);
    if (!bgCache.isValid() || bgCacheW!=getWidth() || bgCacheH!=getHeight()
        || std::abs(bgCacheScale-dsf)>0.01f) {
      bgCacheW=getWidth(); bgCacheH=getHeight(); bgCacheScale=dsf;
      bgCache=juce::Image(juce::Image::ARGB,
                          juce::jmax(1,(int)std::lround(getWidth()*dsf)),
                          juce::jmax(1,(int)std::lround(getHeight()*dsf)), true);
      juce::Graphics cg(bgCache);
      cg.addTransform(juce::AffineTransform::scale(dsf));
      drawBackground(cg, s);
    }
    g.drawImage(bgCache, getLocalBounds().toFloat());
  }
  // Knobs (independent of printed scales on background)
  for (int ch=0;ch<2;ch++) for (int i=0;i<6;i++) {
    auto& sl=knobs[ch*6+i]->s;
    float ang=kAngMin[i]+(kAngMax[i]-kAngMin[i])*(float)sl.valueToProportionOfLength(sl.getValue());
    drawKnobSprite(g, knobImg, X(kKnobX[i]), X(kRowY[ch]), X(kKnobR), ang); // all 3069 blue
  }
  // Toggle animated positions: up=1. Semantics per printed labels.
  float up[12];
  for (int ch=0;ch<2;ch++) for (int i=0;i<4;i++) up[ch*4+i]=togAnim[ch*4+i];
  up[8]=1.f-togAnim[8];   // bypass1: up=IN
  up[9]=1.f-togAnim[9];   // up=MONO, down=STEREO
  up[10]=1.f-togAnim[10]; // bypass2: up=IN
  up[11]=togAnim[11];     // up=EXTERNAL, down=INTERNAL
  for (int ch=0;ch<2;ch++) for (int i=0;i<4;i++)
    drawToggleSprite(g, togUpImg, togDownImg, X(kTogX[i]), X(kRowY[ch]), up[ch*4+i], s);
  drawToggleSprite(g, togUpImg, togDownImg, X(kSwX[0]), X(kRowY[0]), up[8], s);
  drawToggleSprite(g, togUpImg, togDownImg, X(kSwX[1]), X(kRowY[0]), up[9], s);
  drawToggleSprite(g, togUpImg, togDownImg, X(kSwX[0]), X(kRowY[1]), up[10], s);
  drawToggleSprite(g, togUpImg, togDownImg, X(kSwX[1]), X(kRowY[1]), up[11], s);
  { // Preview12 state labels: ALL UPPERCASE, active bright / inactive
    // dimmed, crossfading with the animated bat. Up = IN / FAST everywhere.
    // Triangles are drawn as paths (font glyph coverage for U+25B2/25BC
    // is not guaranteed on Windows).
    const float boost = s < 1.f ? 1.18f : 1.f;
    auto label=[&](float cx,float y,const char* str,float sz,float active,int tri){
      float h=sz*s*boost;
      juce::Font f(h, active>0.5f?juce::Font::bold:juce::Font::plain);
      g.setFont(f);
      float tw=f.getStringWidthFloat(str);
      float triW = tri!=0 ? h*0.85f : 0.f;
      float x0=X(cx)-(tw+triW)/2.f;
      auto col=juce::Colour(0xff76869a).interpolatedWith(juce::Colour(0xffebf0f6),
                                                         juce::jlimit(0.f,1.f,active));
      if (tri!=0) {
        float tcx=x0+triW*0.42f, tcy=X(y), tr=h*0.34f;
        juce::Path tp;
        if (tri>0) { tp.startNewSubPath(tcx,tcy-tr); tp.lineTo(tcx+tr,tcy+tr*0.8f);
                     tp.lineTo(tcx-tr,tcy+tr*0.8f); }
        else       { tp.startNewSubPath(tcx,tcy+tr); tp.lineTo(tcx+tr,tcy-tr*0.8f);
                     tp.lineTo(tcx-tr,tcy-tr*0.8f); }
        tp.closeSubPath();
        g.setColour(juce::Colour(0xff0a1c30).withAlpha(0.85f));
        g.fillPath(tp, juce::AffineTransform::translation(0.f,juce::jmax(1.f,X(1.1f))));
        g.setColour(col); g.fillPath(tp);
      }
      juce::Rectangle<float> r(x0+triW, X(y)-h*0.62f, tw+2.f, h*1.24f);
      g.setColour(juce::Colour(0xff0a1c30).withAlpha(0.85f));
      g.drawText(str, r.translated(0.f,juce::jmax(1.f,X(1.1f))),
                 juce::Justification::centredLeft);
      g.setColour(col);
      g.drawText(str, r, juce::Justification::centredLeft);
    };
    for (int ch=0;ch<2;ch++) {
      float ySec = ch?254.f:86.f;
      // preview29-33 (Chan): no up/down arrows; IN aligned with FAST
      // (ySec+36), OFF aligned with SLOW (ySec+124, clear of frame);
      // LIMIT/COMP centred over the IN toggle below, ATK centred over
      // the attack toggle -- each word separately centred on its toggle.
      label(kTogX[0], ySec+16.f, "LIMIT", 10.f, 1.f, 0);
      label(kTogX[1], ySec+16.f, "ATK",   10.f, 1.f, 0);
      label(kTogX[2], ySec+16.f, "COMP",  10.f, 1.f, 0);
      label(kTogX[3], ySec+16.f, "ATK",   10.f, 1.f, 0);
      for (int tx : {0,2}) {           // LIMIT IN / COMP IN: up=IN, down=OFF
        float u=up[ch*4+tx];
        label(kTogX[tx], ySec+36.f,  "IN",  11.f, u,      0);
        label(kTogX[tx], ySec+124.f, "OFF", 11.f, 1.f-u,  0);
      }
      for (int tx : {1,3}) {           // ATK: up=FAST, down=SLOW
        float u=up[ch*4+tx];
        label(kTogX[tx], ySec+36.f,  "FAST", 11.f, u,      0);
        label(kTogX[tx], ySec+124.f, "SLOW", 11.f, 1.f-u,  0);
      }
    }
    // Switch column (LEDs kept here only): IN top / BYPASS bottom so
    // ball-up = IN, consistent with the IN toggles (preview12).
    label(kSwX[0], 86.f+24.f,  "IN",     11.f, up[8],      0);
    label(kSwX[0], 86.f+132.f, "BYPASS", 11.f, 1.f-up[8],  0);
    label(kSwX[1], 86.f+24.f,  "MONO",   11.f, up[9],      0);
    label(kSwX[1], 86.f+132.f, "STEREO", 11.f, 1.f-up[9],  0);
    label(kSwX[0], 254.f+24.f,  "IN",     11.f, up[10],     0);
    label(kSwX[0], 254.f+132.f, "BYPASS", 11.f, 1.f-up[10], 0);
    label(kSwX[1]+4.f, 254.f+24.f,  "EXTERNAL", 10.5f, up[11],     0);
    label(kSwX[1]+4.f, 254.f+122.f, "INTERNAL", 11.f,   1.f-up[11], 0);
    label(kSwX[1]+4.f, 254.f+140.f, "CONTROL",  11.f,   1.f-up[11], 0);
  }
  { // LEDs ONLY in the switch column (Chan preview12: none in LIMIT/COMP
    // boxes), synced to animated bat; power off = all dark.
    float pwr=togs[12]->b.getToggleState()?1.f:0.f;
    auto ledPair=[&](float cx,float cy,float u){
      drawLed(g, X(cx+28.f), X(cy-16.f), u*pwr, s); // preview30 LED further right
      drawLed(g, X(cx+28.f), X(cy+16.f), (1.f-u)*pwr, s);
    };
    ledPair(kSwX[0],kRowY[0],up[8]); ledPair(kSwX[1],kRowY[0],up[9]);
    ledPair(kSwX[0],kRowY[1],up[10]); ledPair(kSwX[1],kRowY[1],up[11]);
  }
  { // top-bar state chips over printed OFF/EXT, OFF/ON
    bool link=proc.apvts.getRawParameterValue("stereo")->load()>0.5f;
    auto chip=[&](float cx,const char* txt,bool on){
      juce::Rectangle<float> r(X(cx-34.f),X(20.f),X(68.f),X(30.f));
      g.setColour(juce::Colour(0xff0a1c33)); g.fillRoundedRectangle(r,X(15.f));
      juce::Rectangle<float> in=r.reduced(X(4.f),X(4.f));
      g.setColour(on?juce::Colour(0xffe8eef4):juce::Colour(0xff22384f));
      g.fillRoundedRectangle(in,X(11.f));
      g.setColour(on?juce::Colour(0xff14304f):juce::Colour(0xff9fb4c8));
      g.setFont(juce::Font(X(12.f),juce::Font::bold));
      g.drawText(txt,in,juce::Justification::centred);
    };
    chip(1378.f, link?"ON":"OFF", link);
    g.setColour(link?juce::Colour(0xff4da3ff):juce::Colour(0xff33506e));
    g.fillEllipse(X(1246.f),X(31.f),X(8.f),X(8.f));
  }
  { // current factory preset name in top bar
    juce::Rectangle<float> r(X(500.f),X(18.f),X(330.f),X(34.f)); // preview27 preset pill
    juce::ColourGradient grad(juce::Colour(0xff06101e),r.getX(),r.getY(),
                              juce::Colour(0xff162c47),r.getX(),r.getBottom(),false);
    g.setGradientFill(grad); g.fillRoundedRectangle(r,X(16.f));
    g.setColour(juce::Colour(0xff050c14));
    g.drawRoundedRectangle(r,X(16.f),juce::jmax(1.f,X(1.6f)));
    g.setColour(juce::Colour(0xffcde1f5).withAlpha(0.52f));
    g.fillRect(X(516.f),X(50.5f),X(298.f),juce::jmax(1.f,X(1.2f)));
    g.setColour(juce::Colour(0xffebf0f6)); g.setFont(juce::Font(X(12.5f),juce::Font::bold));
    g.drawText(currentPreset.toUpperCase()+"  \u25bc", r, juce::Justification::centred);
  }
  // GR meters preview19/25: black housing photo sprite (Chan
  // image-aa49c81d crop, needle erased) + white needle redrawn, tick x
  // measured from reference. Pivot crop (60,79), face crop x5-119 y6-49.
  auto meter=[&](float mx,float my,float gr){
    juce::Rectangle<float> box(X(mx),X(my),X(154.f),X(104.f));
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillRoundedRectangle(box.translated(X(3.f),X(5.f)),X(7.f));
    g.setOpacity(1.f);
    bool pwrOn=togs[12]->b.getToggleState(); // preview26: lamp off = VU dark
    auto& mImg = pwrOn ? meterImg : meterOffImg;
    if (mImg.isValid()) g.drawImage(mImg, box);
    const float tickX[6]={19.f,43.f,59.f,75.f,91.f,105.f};
    float v=juce::jlimit(0.f,20.f,gr);
    int i=juce::jmin(4,(int)(v/4.f)); float f=(v-4.f*i)/4.f;
    float tipCropX=tickX[i]*(1.f-f)+tickX[i+1]*f;
    float sx=154.f/123.f, sy=104.f/98.f;
    juce::Point<float> piv(X(mx+60.f*sx), X(my+79.f*sy));
    juce::Point<float> tip(X(mx+tipCropX*sx), X(my+22.f*sy));
    float faceBot=X(my+49.f*sy);
    float tt=(faceBot-piv.y)/(tip.y-piv.y);
    juce::Point<float> start(piv.x+(tip.x-piv.x)*tt, faceBot);
    // needle shadow on face, then needle
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawLine(start.x+X(2.2f),start.y+X(2.6f),tip.x+X(2.2f),tip.y+X(2.6f),juce::jmax(1.f,X(1.8f)));
    g.setColour(pwrOn?juce::Colour(0xfff0f2f5):juce::Colour(0xff3a4048));
    g.drawLine(start.x,start.y,tip.x,tip.y,juce::jmax(1.f,X(1.8f)));
    { // preview28 VU glass: diagonal reflection streaks + inner top/left
      // shadow, clipped to face; bezel top/left light
      float fx0=mx+6.f, fy0=my+6.f, fx1=mx+148.f, fy1=my+52.f;
      g.saveState();
      g.reduceClipRegion(juce::Rectangle<int>((int)X(fx0),(int)X(fy0),
                                             (int)X(fx1-fx0),(int)X(fy1-fy0)));
      auto streak=[&](float a,float b,float alpha){
        juce::Path p;
        p.startNewSubPath(X(fx0+a),X(fy1)); p.lineTo(X(fx0+b),X(fy0));
        p.lineTo(X(fx0+b+30.f),X(fy0)); p.lineTo(X(fx0+a+30.f),X(fy1));
        p.closeSubPath();
        g.setColour(juce::Colour(0xffd2e6f5).withAlpha(alpha));
        g.fillPath(p);
      };
      streak(18.f,62.f,pwrOn?0.13f:0.08f);
      streak(104.f,132.f,pwrOn?0.09f:0.05f);
      g.setColour(juce::Colours::black.withAlpha(0.36f));
      g.fillRect(X(fx0),X(fy0),X(fx1-fx0),X(7.f));
      g.setColour(juce::Colours::black.withAlpha(0.24f));
      g.fillRect(X(fx0),X(fy0),X(5.f),X(fy1-fy0));
      g.restoreState();
      g.setColour(juce::Colours::white.withAlpha(0.34f));
      g.fillRect(X(mx+3.f),X(my+1.5f),X(148.f),juce::jmax(1.f,X(1.2f)));
      g.setColour(juce::Colours::white.withAlpha(0.22f));
      g.fillRect(X(mx+1.5f),X(my+3.f),juce::jmax(1.f,X(1.2f)),X(98.f));
    }
  };
  meter(1090.f,142.f,needlePos[0]);
  meter(1258.f,272.f,needlePos[1]);
  { // Power jewel preview20/25: realistic red lamp sprite (metal bezel,
    // radial dome, specular, glow); dark when off.
    bool on=togs[12]->b.getToggleState();
    float cx=X(1464.f), cy=X(236.f), sz=X(62.f);
    if (jewelImg.isValid()) {
      g.setOpacity(on?1.f:0.30f);
      g.drawImage(jewelImg, juce::Rectangle<float>(cx-sz/2,cy-sz/2,sz,sz));
      g.setOpacity(1.f);
    }
  }
}
void WH3069Editor::resized() {
  // Remember the size as soon as it changes (state + settings file),
  // so closing/reopening never resets it.
  if (getWidth() > 0 && (int)proc.apvts.state.getProperty("editorWidth", 0) != getWidth())
    saveEditorWidth(proc, getWidth());
  const float s=(float)getWidth()/1500.f;
  auto B=[&](juce::Component& c,float cx,float cy,float w,float h){
    c.setBounds((int)((cx-w/2)*s),(int)((cy-h/2)*s),(int)(w*s),(int)(h*s)); };
  for (int ch=0;ch<2;ch++) for (int i=0;i<6;i++)
    B(knobs[ch*6+i]->s, kKnobX[i], kRowY[ch], 84.f, 84.f);
  for (int ch=0;ch<2;ch++) for (int i=0;i<4;i++)
    B(togs[ch*4+i]->b, kTogX[i], kRowY[ch], 34.f, 58.f);
  B(togs[8]->b,kSwX[0],kRowY[0],34.f,58.f); B(togs[9]->b,kSwX[1],kRowY[0],34.f,58.f);
  B(togs[10]->b,kSwX[0],kRowY[1],34.f,58.f); B(togs[11]->b,kSwX[1],kRowY[1],34.f,58.f);
  B(togs[12]->b,1464.f,236.f,44.f,44.f);
  auto bar=[&](juce::TextButton& b,float x0,float x1){
    b.setBounds((int)(x0*s),(int)(16*s),(int)((x1-x0)*s),(int)(38*s)); };
  // preview27: INIT/preset/SAVE separated, no SIDECHAIN; load keeps a
  // small unlabelled click area right of SAVE (as before, tooltip only).
  bar(initBtn,400.f,480.f); bar(presetBtn,500.f,830.f);
  bar(saveBtn,850.f,940.f); bar(loadBtn,950.f,1000.f); bar(linkBtn,1235.f,1425.f);
  if (resizeGrip!=nullptr) {
    constexpr int gripSize=36;
    resizeGrip->setBounds(getWidth()-gripSize,getHeight()-gripSize,gripSize,gripSize);
    resizeGrip->toFront(false);
  }
}
