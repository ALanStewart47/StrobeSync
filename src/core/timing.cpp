#include "core/timing.h"

#include <algorithm>

namespace timing {

Timeline calculate(Settings settings)
{
    settings.cameraFps = std::clamp(settings.cameraFps, minFps, maxFps);
    settings.channels = std::clamp(settings.channels, minChannels, maxChannels);
    settings.strobeTenthsMs = std::clamp(settings.strobeTenthsMs, minWidthTenths, maxWidthTenths);

    constexpr int recommendedPercent = 95;
    const int ratePercent = settings.basis == Basis::Recommended ? recommendedPercent : 100;
    const double cameraHz = settings.cameraFps * ratePercent / 100.0;
    const double interval = 1000.0 / cameraHz;
    const double period = settings.channels * interval;
    const double width = settings.strobeTenthsMs / 10.0;
    // The integer numerator keeps exact 10% and 100% boundaries stable.
    const double duty = settings.strobeTenthsMs * settings.cameraFps * ratePercent / 10000.0;
    Timeline result{settings, settings.cameraFps * recommendedPercent / 100.0, interval,
                    cameraHz / settings.channels, period, 2 * period, duty, {}};
    result.pulses.reserve(2 * (1 + 2 * settings.channels));
    for (int frame = 0; frame < 2 * settings.channels; ++frame) {
        const int channel = frame % settings.channels + 1;
        const double rise = frame * interval;
        if (channel == 1)
            result.pulses.push_back({Signal::External, 0, rise, rise + edgeWidthMs});
        result.pulses.push_back({Signal::Camera, channel, rise, rise + edgeWidthMs});
        result.pulses.push_back({Signal::Strobe, channel, rise, rise + width});
    }
    return result;
}

} // namespace timing
