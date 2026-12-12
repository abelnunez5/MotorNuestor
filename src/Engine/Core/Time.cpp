#include "Core/Time.h"

#include <algorithm>

#include <SDL3/SDL_timer.h>

namespace {

constexpr float kMinTimeScale = 0.0f;
constexpr float kMaxTimeScale = 4.0f;
constexpr float kMaxGameDelta = 0.1f;

Uint64 lastTicksNS = 0;
float realDeltaTime = 0.0f;
float realTimeSinceStartup = 0.0f;
float fps = 0.0f;
uint64_t frameCount = 0;

Time::PlayState playState = Time::PlayState::Stopped;
float gameDeltaTime = 0.0f;
float gameTime = 0.0f;
float timeScale = 1.0f;
uint64_t gameFrameCount = 0;
bool stepRequested = false;

float fpsHistory[Time::kHistorySize] = {};
float frameTimeHistory[Time::kHistorySize] = {};
int historyOffset = 0;

}

void Time::Init()
{
    lastTicksNS = SDL_GetTicksNS();
    realDeltaTime = 0.0f;
    realTimeSinceStartup = 0.0f;
    fps = 0.0f;
    frameCount = 0;

	playState = PlayState::Stopped;
	gameDeltaTime = 0.0f;
	gameTime = 0.0f;
	timeScale = 1.0f;
	gameFrameCount = 0;
	stepRequested = false;

    for (int i = 0; i < kHistorySize; ++i)
        fpsHistory[i] = frameTimeHistory[i] = 0.0f;
    historyOffset = 0;
}

void Time::Tick()
{
    const Uint64 now = SDL_GetTicksNS();
    realDeltaTime = static_cast<float>(now - lastTicksNS) / 1.0e9f;
    lastTicksNS = now;

	realTimeSinceStartup += realDeltaTime;
    fps = realDeltaTime > 0.0f ? 1.0f / realDeltaTime : 0.0f;
    ++frameCount;

    fpsHistory[historyOffset] = fps;
    frameTimeHistory[historyOffset] = realDeltaTime * 1000.0f;
    historyOffset = (historyOffset + 1) % kHistorySize;

    if (playState == PlayState::Playing || stepRequested)
    {
        const float baseDt = realDeltaTime > 0.0f ? std::min(realDeltaTime, kMaxGameDelta) : (1.0f / 60.0f);
		gameDeltaTime = baseDt * timeScale;
		gameTime += gameDeltaTime;
		++gameFrameCount;
		stepRequested = false;
    }
    else
    {
		gameDeltaTime = 0.0f;
    }
}

float Time::RealDeltaTime() { return realDeltaTime; }
float Time::RealTimeSinceStartup() { return realTimeSinceStartup; }
float Time::FPS() { return fps; }
uint64_t Time::FrameCount() { return frameCount; }

float Time::DeltaTime() { return gameDeltaTime; }
float Time::GameTime() { return gameTime; }
uint64_t Time::GameFrameCount() { return gameFrameCount; }

float Time::TimeScale() { return timeScale; }

void Time::SetTimeScale(float scale)
{
	timeScale = std::clamp(scale, kMinTimeScale, kMaxTimeScale);
}

Time::PlayState Time::State() { return playState; }
bool Time::IsPlaying() { return playState == PlayState::Playing; }
bool Time::IsPaused() { return playState == PlayState::Paused; }
bool Time::IsStopped() { return playState == PlayState::Stopped; }

void Time::Play()
{
    if (playState == PlayState::Stopped)
    {
        gameTime = 0.0f;
		gameDeltaTime = 0.0f;
        gameFrameCount = 0;
    }
	stepRequested = false;
	playState = PlayState::Playing;
}

void Time::Pause()
{
	if (playState == PlayState::Playing)
		playState = PlayState::Paused;
}

void Time::Resume()
{
	if (playState == PlayState::Paused)
		playState = PlayState::Playing;
}

void Time::Stop()
{
	playState = PlayState::Stopped;
    gameDeltaTime = 0.0f;
    gameTime = 0.0f;
    gameFrameCount = 0;
    stepRequested = false;
}

void Time::Step()
{
    if (playState == PlayState::Stopped)
    {
		gameTime = 0.0f;
		gameFrameCount = 0;
    }
	playState = PlayState::Paused;
	stepRequested = true;
}

const float* Time::FpsHistory() { return fpsHistory; }
const float* Time::FrameTimeHistory() { return frameTimeHistory; }
int Time::HistoryOffset() { return historyOffset; }
