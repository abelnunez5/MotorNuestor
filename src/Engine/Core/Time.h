#pragma once

#include <cstdint>

// Real-time clock
namespace Time {

enum class PlayState { Playing, Paused, Stopped };

void Init();
void Tick();            // call once per frame, at the start

// Real-time clock
float RealDeltaTime();
float RealTimeSinceStartup();
float FPS();            // instantaneous frames per second
uint64_t FrameCount();  // frames since Init()

// Game clock
float DeltaTime();      // seconds of the last frame
float GameTime();
uint64_t GameFrameCount();

float TimeScale();
void SetTimeScale(float scale);

PlayState State();
bool IsPlaying();
bool IsPaused();
bool IsStopped();

void Play();
void Pause();
void Resume();
void Stop();
void Step();

inline constexpr int kHistorySize = 100;
const float* FpsHistory();
const float* FrameTimeHistory();
int HistoryOffset();

}
