#pragma once
#include <cmath>
#include <algorithm>
// WH3069 DSP core (JUCE-independent, unit-testable)
// v1.3 (2026-12-25): Chan same-settings A/B vs his reference reference hardware:
// hardware GR ~4 dB, VST (v1.2) GR <2 dB, integrated loudness hardware
// -22.9 LUFS vs VST -24.3 LUFS (VST 1.4 dB quieter despite less GR).
// Calibration: compressor effective threshold shifted down 4 dB
// (kCompThresholdOffsetDb) so programme GR rises by ~2 dB at 2:1
// (deltaGR = 4*(1-1/ratio): 1.5:1 +1.3, 2:1 +2.0, 3:1 +2.7, 4:1 +3.0),
// taking the observed <2 dB to ~4 dB; output trim +1.4 dB
// (kOutputTrimDb) covers the measured integrated gap. Limiter ceiling
// calibration is unchanged (the A/B gap was in compressor GR/loudness).
// Note: exact ratio/threshold/programme of Chan's A/B were not stated, so
// the -4 dB shift is centred on the common 2:1 bus setting and needs his
// next A/B to confirm; sine-case GR (tests) rises accordingly.
// v1.2 reference reference spec-calibrated variant (Chan approved 2026-12-25):
// parameters follow published reference specifications (see
// ../COMPARISON-reference unit.md). This is SPEC-BASED INFERENCE, not a measurement
// of a real reference unit: no reference hardware was captured, so closeness to a
// real reference unit is unverified. Earlier versions modelled the reference hardware
// captures (../MEASUREMENTS.md); v1.2 moves the calibration toward reference
// spec behaviour (fixed limiter ceiling, aligned channels, spec attack /
// auto-recovery times, slow-attack LF desensitisation, distortion ceilings).
// Calibration: bypass gain avg +2.0 dB (L+1.7/R+2.3, channels averaged per plan).
// dBu<->dBFS: 0 dBFS peak = +18 dBu reproduces measured GR:
//  A thr-10 r2 in-3dBFS -> ~11dB GR (meas L10.8/R7.7 avg 9.3)
//  B thr-6  r1.5      -> ~6dB  (meas avg 5.4)
//  C thr-16 r4        -> ~21dB (meas avg 19.9)
namespace wh3069 {
constexpr double kRefDbU = 18.0;      // 0 dBFS peak
constexpr double kBypassGainDb = 2.0; // measured average, applied as colour gain trim (unity-compensated in plugin output? see README)
inline double dbToLin(double db){ return std::pow(10.0, db/20.0); }
inline double linToDb(double x){ return 20.0*std::log10(std::max(x,1e-12)); }

// Chan A/B v1.0 2026-12-25: Integrated hardware -25.4 LUFS vs VST -27.6
// (VST 2.2 dB quieter) while VST GR meter peaked 4 dB vs hardware max 2 dB.
// The earlier +2 dB GR offset (added when the loudness gap was attributed to
// under-compression) therefore over-compressed on programme material: it is
// removed in v1.1 so actual GR returns to the measured sine calibration, and
// a +0.7 dB output trim (kOutputTrimDb, processor) covers the remaining
// integrated gap. Meter now shows block-average GR with a critically damped
// needle (no overshoot), aligning display with actual sustained GR.
constexpr double kOutputTrimDb = 2.6; // v1.3 +1.4 dB (hardware -22.9 vs
// VST -24.3 LUFS), v1.6 +1.5 dB more (Chan: VST still 1-2 dB quieter
// than hardware), v1.7 increment reduced to +1.2 dB (Chan: v1.6
// over-compensated). Applied whenever the channel is IN (not in bypass).
constexpr double kCompThresholdOffsetDb = -4.0; // v1.3: effective comp
// threshold = panel threshold + this offset (see header note).
inline double grCalibrated(double target){ return target; }
struct CompParams{
  double thresholdDbU=-10, ratio=2, gainDb=0;
  double attackMs=6, releaseMs=400; int autoMode=0; bool in=true; // autoMode: 0 manual, 1 = a1, 2 = a2
};
struct LimitParams{
  double thresholdDbU=10, releaseMs=100; int autoMode=0; // 0 manual, 1 = a1, 2 = a2
  double attackMs=4; bool in=false;
};

// reference spec auto recovery【規格】: a1 = 100 ms / 2 s, a2 = 50 ms / 5 s
// (fast for transient peaks, slow for persistent high levels). Modelled
//【推論】as release tau interpolating between the two spec endpoints with
// GR depth: shallow GR recovers at the fast endpoint, deep/sustained GR
// approaches the slow endpoint.
inline double autoReleaseMs(int autoMode, double grDb){
  double fast = (autoMode==2) ? 50.0 : 100.0;
  double slow = (autoMode==2) ? 5000.0 : 2000.0;
  return fast + (slow-fast) * (1.0 - std::exp(-std::max(0.0,grDb)/12.0));
}
// Diode-bridge style: soft knee, program-dependent release, gentle 2nd/3rd harmonics.
struct Channel{
  double env=0, grDb=0, sr=48000;
  void prepare(double s){sr=s;env=0;grDb=0;}
  static double coeff(double ms,double sr){ return std::exp(-1.0/(0.001*ms*sr)); }
  // detector level = RMS linear (processor feeds smoothed RMS)
  double detector(double peak, const CompParams& p){
    double levelDb = linToDb(peak) + kRefDbU; // dBu
    double over = levelDb - (p.thresholdDbU + kCompThresholdOffsetDb);
    const double knee = 6.0; // soft knee width dB (diode bridge inference)
    double target;
    if (over <= -knee/2) target = 0;
    else if (over >= knee/2) target = over * (1.0 - 1.0/p.ratio);
    else { double x = over + knee/2; target = (1.0-1.0/p.ratio) * x*x/(2*knee); }
    target = grCalibrated(target);
    double rel = p.autoMode ? autoReleaseMs(p.autoMode, grDb) : p.releaseMs;
    double c = (target > grDb) ? coeff(p.attackMs,sr) : coeff(rel,sr);
    grDb = c*grDb + (1-c)*target;
    return grDb;
  }
};
// Limiter, reference spec【規格】: threshold +4..+15 dBu; input raised
// +10 -> +20 dBu changes output by only 0.1 +/- 0.1 dB, i.e. a fixed
// ceiling (infinite ratio, GR slope exactly 1.0). v1.2 therefore uses
// target = max(0, peak_dBu - thr) with the shared 0 dBFS = +18 dBu
// reference, so the output ceiling sits at thr-18 dBFS regardless of
// input level. (v1.1 modelled the reference unit: slope 1.15, ref 17.2, ceiling
// falling with level on the right channel.) Attack fast 2 ms / slow 4 ms
//【規格】is set by the processor. Channels share identical calibration
// (aligned); under STEREO LINK the processor also feeds both limiters the
// same (max) detector peak so GR is identical L/R.
struct Limiter{
  double grDb=0, env=0, sr=48000; void prepare(double s){sr=s;grDb=0;env=0;}
  double detector(double peak, const LimitParams& p){
    // rectifier smoothing (peak-hold decay ~2.5ms): keeps 1kHz GR ripple
    // from following every sample peak【推論】
    env = std::max(peak, env * Channel::coeff(2.5, sr));
    double levelDb = linToDb(env) + kRefDbU;
    double target = std::max(0.0, levelDb - p.thresholdDbU); // fixed ceiling
    double rel = p.autoMode ? autoReleaseMs(p.autoMode, grDb) : p.releaseMs;
    double c = (target>grDb)? Channel::coeff(p.attackMs,sr) : Channel::coeff(rel,sr);
    grDb = c*grDb + (1-c)*target; return grDb;
  }
};
// Harmonics are GR-dependent, not static: bypass H2 -88dB, comp A/B -63dB,
// limiter (GR~8-11) H2 -56/-50dB, H3 -59/-65dB at 1kHz -3dB in.
// Coefficients scale with comp/limiter GR (limiter weighted heavier: fast
// attack ripple). Zero GR -> clean, matching bypass.
inline double colour(double x, double compGrDb=0.0, double limGrDb=0.0){
  // reference distortion ceilings【規格】: bypass <0.075% (-62.5 dB THD),
  // comp <0.2% (-54 dB, 6:1/gain max/thr-18), limit <0.45% (-46.9 dB,
  // +22 dBu in). Coefficients are GR-weighted【推論】and capped so the
  // modelled harmonic level stays under those ceilings at full scale:
  // a2 cap 0.004 (H2 ~ a2/2 = -54 dB at 0 dBFS sine), a3 cap 0.002
  // (H3 ~ a3/4 = -66 dB). Zero GR -> clean, inside the bypass ceiling.
  double a2 = std::min(0.004, 0.00035*compGrDb + 0.0008*limGrDb);
  double a3 = std::min(0.002, 0.00015*compGrDb + 0.0003*limGrDb);
  return x + a2*x*x + a3*x*x*x;
}
} // namespace
