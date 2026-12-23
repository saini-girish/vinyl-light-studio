#pragma once
#include <math.h>

// Controller-side effect: exactly 48 keyframes per panel and ONE /effects request.
// Fast pulse choices (2, 3, 4, 5 seconds) use 0.5s transitions for smoothness;
// slower choices (6, 8, 12, 16 seconds) use 1s transitions.
// Independent integer cycle counts and phase offsets ensure the full sequence
// repeats without discontinuities on each of the seven physical panels.
namespace OrganicPulse {
  static constexpr int FRAME_COUNT=48;
  static constexpr float VLS_TWO_PI=6.28318530717958647692f;
  static const int RATE_OFFSETS[7]={-1,0,1,0,-1,1,0};
  static const float PHASES[7]={0.07f,0.39f,0.73f,0.15f,0.57f,0.87f,0.27f};
  static const int MIN_OFFSETS[7]={-9,9,-4,5,-12,3,-6};
  static const int MAX_PERCENT[7]={99,94,100,92,97,100,95};
  inline int clampInt(int n,int lo,int hi){return n<lo?lo:(n>hi?hi:n);}
  inline int timelineSeconds(int nominalSeconds){return nominalSeconds<=5?24:48;}
  inline int frameTicks(int nominalSeconds){return nominalSeconds<=5?5:10;}
  inline int cycles(int panel,int nominalSeconds){
    nominalSeconds=clampInt(nominalSeconds,2,16);
    const int duration=timelineSeconds(nominalSeconds);
    const int base=(duration+nominalSeconds/2)/nominalSeconds;
    return clampInt(base+RATE_OFFSETS[panel],1,24);
  }
  // tSeconds is inside the 24s (fast) or 48s (slow) controller-side loop.
  inline float multiplier(int panel,int nominalSeconds,int minimumPercent,float tSeconds){
    nominalSeconds=clampInt(nominalSeconds,2,16);
    const int bottom=clampInt(minimumPercent+MIN_OFFSETS[panel],20,80);
    const int top=MAX_PERCENT[panel];
    const float duration=(float)timelineSeconds(nominalSeconds);
    const float theta=VLS_TWO_PI*(cycles(panel,nominalSeconds)*tSeconds/duration+PHASES[panel]);
    const float wave=0.5f-0.5f*cosf(theta);
    return (bottom+(top-bottom)*wave)/100.0f;
  }
}
