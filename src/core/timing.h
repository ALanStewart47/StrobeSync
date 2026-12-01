#pragma once

#include <vector>

namespace timing {

enum class Basis { Theoretical, Recommended };
enum class Signal { External, Camera, Strobe };

struct Settings {
    int cameraFps = 60;
    int channels = 2;
    int strobeTenthsMs = 10;
    Basis basis = Basis::Theoretical;
};

inline constexpr int minFps = 10, maxFps = 500;
inline constexpr int minChannels = 1, maxChannels = 4;
inline constexpr int minWidthTenths = 1, maxWidthTenths = 50;
inline constexpr double edgeWidthMs = 0.050;

struct Pulse {
    Signal signal;
    int channel; // 1-based for a camera/strobe pair; external input is common (0).
    double riseMs;
    double fallMs;
};

struct Timeline {
    Settings settings;
    double safeCameraHz;
    double intervalMs;
    double externalHz;
    double externalPeriodMs;
    double durationMs;
    double dutyPercent;
    std::vector<Pulse> pulses;

    bool dutyWarning() const { return dutyPercent > 10.0; }
    bool noLowGap() const { return dutyPercent >= 100.0; }
};

Timeline calculate(Settings settings);

} // namespace timing
