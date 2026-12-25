#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
// Photo-panel UI: AI photorealistic panel crop as background. Knobs are
// program-drawn TOP-DOWN fluted sprites (Chan 2026-12-25: straight top view
// like his hardware photo), covering the photographed angled knobs. Toggle
// bats animate between up/down states; GR needles use spring ballistics
// (fast attack, slow release, slight overshoot) clipped inside the bezel.
struct PhotoLook : juce::LookAndFeel_V4 {
  void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float,
                        juce::Slider&) override {}
  void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override {}
};
// Explicit, easy-to-grab bottom-right resize handle. JUCE's built-in corner
// is only 16 px and can be hard to find over the dark photo panel, so this
// uses a larger hit area and draws a clear silver grip in the corner.
struct ResizeGrip : juce::ResizableCornerComponent, juce::SettableTooltipClient {
  ResizeGrip(juce::Component* componentToResize,
             juce::ComponentBoundsConstrainer* constrainer)
      : juce::ResizableCornerComponent(componentToResize, constrainer) {
    setTooltip("Drag to resize");
    setAlwaysOnTop(true);
  }
  void paint(juce::Graphics& g) override {
    const float w = (float)getWidth(), h = (float)getHeight();
    const bool active = isMouseOverOrDragging();
    juce::Path corner;
    corner.startNewSubPath(w, 0.f);
    corner.lineTo(w, h);
    corner.lineTo(0.f, h);
    corner.closeSubPath();
    g.setColour(juce::Colours::black.withAlpha(active ? 0.42f : 0.28f));
    g.fillPath(corner);
    g.setColour(juce::Colour(active ? 0xffffffff : 0xffc7d3df)
                    .withAlpha(active ? 0.98f : 0.82f));
    for (float offset : {7.f, 14.f, 21.f}) {
      g.drawLine(w - offset, h - 3.f, w - 3.f, h - offset,
                 active ? 2.2f : 1.7f);
    }
  }
};
class WH3069Editor : public juce::AudioProcessorEditor, private juce::Timer {
public:
  explicit WH3069Editor(WH3069Processor&);
  ~WH3069Editor() override;
  void paint(juce::Graphics&) override;
  void resized() override;
private:
  void timerCallback() override; // 60 Hz: toggle + needle physics, repaint
  float togAnim[13] = {};          // 0 = down, 1 = up (animated)
  float needlePos[2] = {}, needleVel[2] = {}; // GR ballistics state
  double lastTickMs = 0;
  WH3069Processor& proc; PhotoLook look; juce::Image panel, logo, knobImg, togUpImg, togDownImg, meterImg, meterOffImg, jewelImg; // preview25 sprites
  // Static layer (panel texture + ALL labels/scales) rendered as vectors
  // at the editor's exact pixel size and cached; invalidated on resize.
  // Text/ticks are never scaled from a bitmap, so they stay crisp when
  // the window is shrunk (Chan 2026-12-25).
  juce::Image bgCache; int bgCacheW=0, bgCacheH=0; float bgCacheScale=0.f;
  void drawBackground(juce::Graphics& g, float s);
  struct Knob { juce::Slider s;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att; };
  struct Tog { juce::ToggleButton b;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att; };
  std::vector<std::unique_ptr<Knob>> knobs; std::vector<std::unique_ptr<Tog>> togs;
  Knob& addKnob(const char* id, const char* tip, double defaultVal, int kind);
  Tog& addTog(const char* id, const char* tip);
  // Functional top bar (photo decoration made real): INIT reset, preset
  // load, SAVE preset, SIDECHAIN = external control, STEREO LINK = link.
  juce::TextButton initBtn, loadBtn, saveBtn, sideBtn, linkBtn, presetBtn;
  juce::String currentPreset{"PRESET"};
  void applyPreset(int idx);
  std::unique_ptr<juce::FileChooser> chooser;
  std::unique_ptr<ResizeGrip> resizeGrip;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WH3069Editor)
};
