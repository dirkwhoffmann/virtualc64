// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#pragma once

#include "LogicAnalyzerTypes.h"
#include "SubComponent.h"
#include "utl/storage/RingBuffer.h"
#include <vector>

namespace vc64 {

/* The logic analyzer keeps the most recent CPU cycles. Besides the buses of
 * both clock phases, it shows four signals of the user's choice.
 *
 * It only observes the machine. The settings are not part of a snapshot, so
 * the analyzer stays connected when another state is loaded.
 *
 * Recording costs nothing while the analyzer is disconnected. While it is
 * connected, it keeps the run loop flag RL::LOGIC_ANALYZER set, which makes
 * the run loop call C64::processFlags() at the end of each cycle. The values
 * of both clock phases are still available there, as VICII and the CPU latch
 * their latest bus accesses.
 */
class LogicAnalyzer final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::LogicAnalyzer,
        .name           = "LogicAnalyzer",
        .description    = "Logic Analyzer",
        .shell          = "logicanalyzer"
    }};

    Options options = {

        Opt::LA_CONNECT,
        Opt::LA_PROBE0,
        Opt::LA_PROBE1,
        Opt::LA_PROBE2,
        Opt::LA_PROBE3,
        Opt::LA_ADDR0,
        Opt::LA_ADDR1,
        Opt::LA_ADDR2,
        Opt::LA_ADDR3
    };

    // Current configuration
    LogicAnalyzerConfig config = { };

    /* The recorded samples. The working buffer belongs to the emulator thread.
     * The other one is what the GUI sees. It is updated at the end of a frame,
     * when the emulator pauses, and when the configuration changes. This keeps
     * the lock out of the emulation loop.
     *
     * In the working buffer, only the memory probes have values. All others
     * follow from the recorded signals (see publish()).
     */
    utl::RingBuffer<LogicAnalyzerSample, 512> trace;
    std::vector<LogicAnalyzerSample> stable;


    //
    // Methods
    //

public:

    using SubComponent::SubComponent;

    LogicAnalyzer& operator= (const LogicAnalyzer& other) { return *this; }


    //
    // Methods from Serializable
    //

public:

    template <class T> void serialize(T& worker) { } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _didReset(bool hard) override;
    void _didLoad() override;
    void _pause() override;


    //
    // Methods from Configurable
    //

public:

    const LogicAnalyzerConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;


    //
    // Recording
    //

public:

    // Indicates whether signals are recorded (never in the run-ahead instance)
    bool isRecording() const { return config.connect && !isRunAheadInstance(); }

    // Returns the run loop flags the analyzer needs
    u32 runLoopFlags() const;

    // Records the current cycle. Called at the end of the cycle.
    void record();

    // Finishes the current frame
    void endFrame();

    // Returns the recorded samples (oldest first). Can be called by any thread.
    std::vector<LogicAnalyzerSample> getTrace() const;

    // Returns the name of the register or the memory an access has reached
    static string symbolize(u16 addr, MemType type);

private:

    // Deletes all samples
    void clear();

    // Hands the recorded samples over to the GUI
    void publish();

    // Computes the value of a probe from the recorded signals
    static i16 extract(Probe probe, const LogicAnalyzerSample &sample);
};

}
