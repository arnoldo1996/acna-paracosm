#pragma once

namespace acna
{
inline constexpr int kMaxVoices = 8;
inline constexpr int kMaxEventsPerBlock = 512;
inline constexpr int kScopeSize = 512;
inline constexpr double kDefaultSampleRate = 48000.0;
inline constexpr double kMaxCaptureSeconds = 8.0;
inline constexpr int kFactoryTableFrames = 16;
inline constexpr int kFactoryTableSize = 2048;

enum class CaptureSource
{
    Engine = 0,
    Bus,
    Master
};
} // namespace acna
