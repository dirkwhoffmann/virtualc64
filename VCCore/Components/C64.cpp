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

#include "vcconfig.h"
#include "Roms/RomManager.h"
#include "C64.h"
#include "Emulator.h"
#include "Option.h"
#include "Script.h"
#include "OpenRoms.h"
#include "utl/abilities/Hashable.h"
#include "utl/chrono.h"
#include "RVMFile.h"
#include "ImageError.h"
#include <algorithm>
#include <format>
#include <queue>

namespace vc64 {

string
C64::version()
{
    string result;

    result = std::to_string(VER_MAJOR) + "." + std::to_string(VER_MINOR);
    if constexpr (VER_SUBMINOR > 0) result += "." + std::to_string(VER_SUBMINOR);
    if constexpr (VER_BETA > 0) result += 'b' + std::to_string(VER_BETA);

    return result;
}

string
C64::snapshotVersion()
{
    string result;

    result = std::to_string(SNP_MAJOR) + "." + std::to_string(SNP_MINOR);
    if constexpr (SNP_SUBMINOR > 0) result += "." + std::to_string(SNP_SUBMINOR);
    if constexpr (SNP_BETA > 0) result += 'b' + std::to_string(SNP_BETA);

    return result;
}

string
C64::build()
{
    string db = debugBuild ? " [DEBUG BUILD]" : "";

    return version() + db + " (" + __DATE__ + " " + __TIME__ + ")";
}

const char *
C64::eventName(EventSlot slot, EventID id)
{
    assert(EventSlotEnum::isValid(slot));

    switch (slot) {

        case SLOT_CIA1:
        case SLOT_CIA2:

            switch (id) {
                case EVENT_NONE:    return "none";
                case CIA_EXECUTE:   return "CIA_EXECUTE";
                case CIA_WAKEUP:    return "CIA_WAKEUP";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_SEC:

            switch (id) {

                case EVENT_NONE:    return "none";
                case SEC_TRIGGER:   return "SEC_TRIGGER";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_SER:

            switch (id) {

                case EVENT_NONE:    return "none";
                case SER_UPDATE:    return "SER_UPDATE";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_DAT:

            switch (id) {

                case EVENT_NONE:    return "none";
                case DAT_EXECUTE:   return "DAT_EXECUTE";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_TER:

            switch (id) {

                case EVENT_NONE:    return "none";
                case TER_TRIGGER:   return "TER_TRIGGER";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_EXP:

            switch (id) {

                case EVENT_NONE:        return "none";
                case EXP_REU_INITIATE:  return "EXP_REU_INITIATE";
                case EXP_REU_PREPARE:   return "EXP_REU_PREPARE";
                case EXP_REU_STASH:     return "EXP_REU_STASH";
                case EXP_REU_FETCH:     return "EXP_REU_FETCH";
                case EXP_REU_SWAP:      return "EXP_REU_SWAP";
                case EXP_REU_VERIFY:    return "EXP_REU_VERIFY";
                case EXP_REU_AUTOLOAD:  return "EXP_REU_AUTOLOAD";
                case EXP_REU_FINALIZE:  return "EXP_REU_FINALIZE";
                default:                return "*** INVALID ***";
            }
            break;

        case SLOT_TXD:

            switch (id) {

                case EVENT_NONE:    return "none";
                case TXD_BIT:       return "TXD_BIT";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_RXD:

            switch (id) {

                case EVENT_NONE:    return "none";
                case RXD_BIT:       return "RXD_BIT";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_MOT:

            switch (id) {

                case EVENT_NONE:    return "none";
                case MOT_START:     return "MOT_START";
                case MOT_STOP:      return "MOT_STOP";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_DC8:
        case SLOT_DC9:

            switch (id) {

                case EVENT_NONE:    return "none";
                case DCH_INSERT:    return "DCH_INSERT";
                case DCH_EJECT:     return "DCH_EJECT";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_SNP:

            switch (id) {

                case EVENT_NONE:        return "none";
                case SNP_TAKE:          return "SNP_TAKE";
                default:                return "*** INVALID ***";
            }
            break;

        case SLOT_KEY:

            switch (id) {

                case EVENT_NONE:    return "none";
                case KEY_AUTO_TYPE: return "AUTO_TYPE";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_DBG:

            switch (id) {

                case EVENT_NONE:    return "none";
                case DBG_WATCHDOG:  return "DBG_WATCHDOG";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_ALA:

            switch (id) {

                case EVENT_NONE:    return "none";
                case ALA_TRIGGER:   return "ALA_TRIGGER";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_INS:

            switch (id) {

                case EVENT_NONE:    return "none";
                case INS_INSPECT:   return "INSPECT";
                default:            return "*** INVALID ***";
            }
            break;

        case SLOT_BTR:

            switch (id) {

                case EVENT_NONE:    return "none";
                case BTR_TRIGGER:   return "BTR_TRIGGER";
                default:            return "*** INVALID ***";
            }
            break;

        default:
            fatalError;
    }
}

string
C64::prefix(long level, const std::source_location &loc) const
{
    constexpr isize verbosity = 5;
    
    std::string result;
    result.reserve(256);
    
    if (level == LOG_DEBUG && verbosity) {
        
        // Run-ahead prefix
        if (isRunAheadInstance()) {
            result += "[Run-ahead] ";
        }

        // verbosity >= 3: frame & position
        if constexpr (verbosity >= 3) {
            char buffer[64];
            std::snprintf(buffer, sizeof(buffer),
                          "[%llu] (%3d,%3d) ",
                          frame, scanline, rasterCycle);
            result += buffer;
        }

        // verbosity >= 4: CPU PC
        if constexpr (verbosity >= 4) {
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer),
                          "%06X ",
                          cpu.getPC0());
            result += buffer;
        }

        // verbosity >= 5: Interrupt lines
        if constexpr (verbosity >= 5) {
            result += (cpu.irqLine ? 'I' : 'i');
            result += (cpu.nmiLine ? 'N' : 'n');
            result += ' ';
        }
        
        /*
        // verbosity >= 3: frame & position
        if constexpr (verbosity >= 3) {
            std::format_to(std::back_inserter(result),
                           "[{}] ({:3},{:3}) ",
                           frame, scanline, rasterCycle);
        }

        // verbosity >= 4: CPU PC
        if constexpr (verbosity >= 4) {
            std::format_to(std::back_inserter(result),
                           "{:06X} ",
                           cpu.getPC0());
        }

        // verbosity >= 5: Interrupt lines
        if constexpr (verbosity >= 5) {
            
            // DMACON bitfield characters
            std::format_to(std::back_inserter(result),
                           "{}{} ",
                           cpu.irqLine ? "I" : "i", cpu.nmiLine ? "N" : "n");
        }
        */
        
        return result;

    } else {
    
        return CoreObject::prefix(level, loc);
    }
}

void
C64::_willReset(bool hard)
{
    /* A hard reset clears all event slots. If a disk change is in progress,
     * finish it. Otherwise, the drive would wait for the next step forever.
     */
    if (hard) {

        drive8.finishDiskChange();
        drive9.finishDiskChange();
    }
}

void 
C64::_didReset(bool hard)
{
    /* At this point, all components have executed their reset procedure. In
     * the final step, we update the bank map, which could not be done before,
     * since it depends on the expansion port lines. The program counter needs
     * no attention, because the CPU runs the reset sequence, which reads the
     * reset vector by itself.
     */
    expansionport.resetCartConfig();

    // The reset has cleared all event slots
    beamTraps.update();

    // Inform the GUI
    msgQueue.put(Msg::RESET);
}

void
C64::_didLoad()
{
    beamTraps.update();
}

void
C64::initialize()
{
    // Installs the Roms the user defaults name by checksum (see loadRomCRC32)
    for (auto key : { "BASIC_CRC", "CHAR_CRC", "KERNAL_CRC", "VC1541_CRC" }) {

        auto crc = Emulator::defaults.getRaw(key);
        if (crc == "") continue;

        logmsg(LOG_RUN, "Trying to load Rom with CRC32 %s...\n", crc.c_str());

        try { loadRomCRC32(u32(std::stoul(crc, nullptr, 16))); } catch (std::exception& e) {
            logmsg(LOG_WARN, "Error: %s\n", e.what());
        }
    }

    CoreComponent::initialize();
}

void
C64::operator << (SerResetter &worker)
{
    // Remember some events
    auto insEventId = eventid[SLOT_INS];
    auto insMask = data[SLOT_INS];

    if (isSoftResetter(worker)) return;

    // Reset all items
    serialize(worker);

    // Initialize all event slots
    for (isize i = 0; i < SLOT_COUNT; i++) {

        trigger[i] = NEVER;
        eventid[i] = (EventID)0;
        data[i] = 0;
    }

    // Schedule initial events
    scheduleAbs<SLOT_CIA1>(cpu.clock, CIA_EXECUTE);
    scheduleAbs<SLOT_CIA2>(cpu.clock, CIA_EXECUTE);
    scheduleNextSNPEvent();

    // Restore persistent events
    if (insEventId) { data[SLOT_INS] = insMask; scheduleRel<SLOT_INS>(0, insEventId); }

    // Clear pending runloop flags (the logic analyzer keeps recording)
    flags = logicAnalyzer.runLoopFlags();
    rasterCycle = 1;
}

double
C64::nativeRefreshRate() const
{
    return vic.getFps();
}

i64
C64::nativeClockFrequency() const
{
    return vic.getFrequency();
}

double
C64::refreshRate() const
{
    if (config.vsync) {

        return double(host.getOption(Opt::HOST_REFRESH_RATE));

    } else {

        auto boost = config.speedBoost ? config.speedBoost : 100;
        return nativeRefreshRate() * boost / 100.0;
    }
}

i64
C64::clockFrequency() const
{
    auto boost = config.speedBoost ? config.speedBoost : 100;
    return nativeClockFrequency() * boost / 100;
}

void
C64::updateClockFrequency()
{
    durationOfOneCycle = 10000000000 / nativeClockFrequency();

    auto frequency = clockFrequency();
    sidBridge.sid[0].setClockFrequency((u32)frequency);
    sidBridge.sid[1].setClockFrequency((u32)frequency);
    sidBridge.sid[2].setClockFrequency((u32)frequency);
    sidBridge.sid[3].setClockFrequency((u32)frequency);
}

/*
void
C64::exportConfig(const fs::path &path) const
{
    auto fs = std::ofstream(path, std::ofstream::binary);

    if (!fs.is_open()) {
        throw CoreError(CoreError::FILE_CANT_WRITE);
    }

    exportConfig(fs);
}

void
C64::exportConfig(std::ostream &stream) const
{
    stream << "# VirtualC64 " << C64::build() << "\n";
    stream << "\n";
    stream << "c64 power off\n";
    stream << "\n";
    CoreComponent::exportConfig(stream);
    stream << "c64 power on\n";
}
*/

void
C64::resetConfigItems(const Defaults &defaults, isize objid)
{
    ConfigurableComponent::resetConfigItems(defaults, objid);
    shaderSettings.reset();
}

void
C64::exportConfig(std::ostream &ss, bool diff, std::vector<Class> exclude) const
{
    ConfigurableComponent::exportConfig(ss, diff, exclude);
    shaderSettings.exportConfig(ss);
}

i64
C64::get(Opt opt, isize objid) const
{
    logmsg(LOG_CNF, "get(%s, %ld)\n", OptEnum::key(opt), objid);

    auto target = routeOption(opt, objid);
    if (target == nullptr) throw CoreError(CoreError::OPT_INV_ID);
    return target->getOption(opt);
}

void
C64::check(Opt opt, i64 value, const std::vector<isize> objids)
{
    value = overrideOption(opt, value);

    if (objids.empty()) {

        for (isize objid = 0;; objid++) {

            auto target = routeOption(opt, objid);
            if (target == nullptr) break;

            logmsg(LOG_CNF, "check(%s, %lld, %ld)\n", OptEnum::key(opt), value, objid);
            target->checkOption(opt, value);
        }
    }
    for (auto &objid : objids) {

        logmsg(LOG_CNF, "check(%s, %lld, %ld)\n", OptEnum::key(opt), value, objid);

        auto target = routeOption(opt, objid);
        if (target == nullptr) throw CoreError(CoreError::OPT_INV_ID);

        target->checkOption(opt, value);
    }
}

void
C64::set(Opt opt, i64 value, const std::vector<isize> objids)
{
    if (!isInitialized()) initialize();

    /* Validate first: either all targets accept the value or none of them is
     * changed. A rejected value is reported by throwing; for a queued command,
     * the exception is caught in update() and sent to the GUI (Msg::CONFIG with the exception attached).
     */
    check(opt, value, objids);

    value = overrideOption(opt, value);

    if (objids.empty()) {

        for (isize objid = 0;; objid++) {

            auto target = routeOption(opt, objid);
            if (target == nullptr) break;

            logmsg(LOG_CNF, "set(%s, %lld, %ld)\n", OptEnum::key(opt), value, objid);
            target->setOption(opt, value);
        }
    }
    for (auto &objid : objids) {

        logmsg(LOG_CNF, "set(%s, %lld, %ld)\n", OptEnum::key(opt), value, objid);

        auto target = routeOption(opt, objid);
        if (target == nullptr) throw CoreError(CoreError::OPT_INV_ID);

        target->setOption(opt, value);
    }
}

void
C64::set(Opt opt, const string &value, const std::vector<isize> objids)
{
    set(opt, OptionParser::parse(opt, value), objids);
}

void
C64::set(const string &opt, const string &value, const std::vector<isize> objids)
{
    set(Opt(utl::parseEnum<OptEnum>(opt)), value, objids);
}

OptionList
C64::presetOptions(ModelPreset model)
{
    ModelPresetEnum::validate(model);

    /* A model preset sets all options of the Hardware and the Peripherals
     * panel, except autofire, which belongs to the profile, and the drive
     * connections and drive types, which depend on the installed drive Roms.
     * It leaves all other options untouched, especially the ones owned by the
     * monitor and the profile presets.
     */
    struct Chips {

        VICIIRev vicii;
        bool grayDotBug;
        CIARev cia;
        bool timerBBug;
        SIDRevision sid;
        PowerGrid grid;
        GlueLogic glue;
    };

    auto chips = [&]() -> Chips {

        switch (model) {

            case ModelPreset::PAL:

                return { VICIIRev::PAL_6569_R3, false, CIARev::MOS_6526, true,
                         SIDRevision::MOS_6581, PowerGrid::STABLE_50HZ, GlueLogic::DISCRETE };

            case ModelPreset::PAL_II:

                return { VICIIRev::PAL_8565, true, CIARev::MOS_8521, false,
                         SIDRevision::MOS_8580, PowerGrid::STABLE_50HZ, GlueLogic::IC };

            case ModelPreset::PAL_OLD:

                return { VICIIRev::PAL_6569_R1, false, CIARev::MOS_6526, true,
                         SIDRevision::MOS_6581, PowerGrid::STABLE_50HZ, GlueLogic::DISCRETE };

            case ModelPreset::NTSC:

                return { VICIIRev::NTSC_6567, false, CIARev::MOS_6526, true,
                         SIDRevision::MOS_6581, PowerGrid::STABLE_60HZ, GlueLogic::DISCRETE };

            case ModelPreset::NTSC_II:

                return { VICIIRev::NTSC_8562, true, CIARev::MOS_8521, false,
                         SIDRevision::MOS_8580, PowerGrid::STABLE_60HZ, GlueLogic::IC };

            case ModelPreset::NTSC_OLD:

                return { VICIIRev::NTSC_6567_R56A, false, CIARev::MOS_6526, true,
                         SIDRevision::MOS_6581, PowerGrid::STABLE_60HZ, GlueLogic::DISCRETE };
        }
        fatalError;
    }();

    OptionList result = {

        // Hardware
        { Opt::VICII_REVISION,      (i64)chips.vicii },
        { Opt::VICII_GRAY_DOT_BUG,  chips.grayDotBug },
        { Opt::CIA_REVISION,        (i64)chips.cia },
        { Opt::CIA_TIMER_B_BUG,     chips.timerBBug },
        { Opt::POWER_GRID,          (i64)chips.grid },
        { Opt::GLUE_LOGIC,          (i64)chips.glue },
        { Opt::MEM_INIT_PATTERN,    (i64)RamPattern::VICE },

        // Peripherals
        { Opt::DAT_CONNECT,         true },
        { Opt::DAT_MODEL,           (i64)DatasetteModel::C1530 }
    };

    // A C64 has a single SID
    for (isize i = 0; i < 4; i++) {

        result.insert(result.end(), {

            { Opt::SID_REV,         (i64)chips.sid,             i },
            { Opt::SID_FILTER,      true,                       i },
            { Opt::SID_ENABLE,      i == 0,                     i },
            { Opt::SID_ADDRESS,     0xD400 + 0x20 * i,          i }
        });
    }

    /* Drives. Auto-configuration derives the drive type, the RAM expansion,
     * and the parallel cable from the installed drive Rom.
     */
    for (isize i = 0; i < 2; i++) {

        result.push_back({ Opt::DRV_AUTO_CONFIG, true, i });
    }

    return result;
}

OptionList
C64::presetOptions(MonitorPreset monitor)
{
    MonitorPresetEnum::validate(monitor);

    /* A monitor preset changes the color and the shader options. It leaves the
     * geometry (centering, zoom) untouched, because it reflects the user's
     * personal preference rather than the monitor type.
     */
    auto crt = monitor == MonitorPreset::CRT;

    return {

        { Opt::MON_PALETTE,             (i64)Palette::COLOR },
        { Opt::MON_BRIGHTNESS,          50 },
        { Opt::MON_CONTRAST,            100 },
        { Opt::MON_SATURATION,          50 },
        { Opt::MON_UPSCALER,            (i64)Upscaler::NONE },
        { Opt::MON_BLUR,                true },
        { Opt::MON_BLUR_RADIUS,         0 },
        { Opt::MON_BLOOM,               false },
        { Opt::MON_BLOOM_RADIUS,        200 },
        { Opt::MON_BLOOM_BRIGHTNESS,    200 },
        { Opt::MON_BLOOM_WEIGHT,        100 },
        { Opt::MON_DOTMASK,             (i64)(crt ? Dotmask::BISECTED : Dotmask::NONE) },
        { Opt::MON_DOTMASK_BRIGHTNESS,  550 },
        { Opt::MON_SCANLINES,           (i64)(crt ? Scanlines::SUPERIMPOSE : Scanlines::NONE) },
        { Opt::MON_SCANLINE_BRIGHTNESS, 550 },
        { Opt::MON_SCANLINE_WEIGHT,     110 },
        { Opt::MON_DISALIGNMENT,        0 },
        { Opt::MON_DISALIGNMENT_H,      250 },
        { Opt::MON_DISALIGNMENT_V,      250 }
    };
}

OptionList
C64::presetOptions(ProfilePreset profile)
{
    ProfilePresetEnum::validate(profile);

    /* A profile preset changes how the emulator behaves. It sets all options
     * of the Performance panel and the autofire settings, using the accurate
     * settings for gaming, the standard settings by default, and the
     * accelerated settings for speed. It leaves the hardware untouched.
     */
    auto gaming = profile == ProfilePreset::GAMING;
    auto fast = profile == ProfilePreset::ACCELERATED;

    OptionList result = {

        // Performance
        { Opt::C64_WARP_BOOT,           0 },
        { Opt::C64_WARP_MODE,           (i64)(fast ? Warp::AUTO : Warp::NEVER) },
        { Opt::C64_VSYNC,               false },
        { Opt::C64_SPEED_BOOST,         100 },
        { Opt::C64_RUN_AHEAD,           gaming ? 3 : 0 },

        // Accuracy
        { Opt::VICII_POWER_SAVE,        !gaming },
        { Opt::VICII_SS_COLLISIONS,     !fast },
        { Opt::VICII_SB_COLLISIONS,     !fast },

        // Joystick
        { Opt::AUTOFIRE,                false },
        { Opt::AUTOFIRE_BURSTS,         false },
        { Opt::AUTOFIRE_BULLETS,        3 },
        { Opt::AUTOFIRE_DELAY,          5 }
    };

    for (isize i = 0; i < 2; i++) {
        result.push_back({ Opt::DRV_POWER_SAVE, !gaming, i });
    }
    for (isize i = 0; i < 4; i++) {
        result.push_back({ Opt::SID_POWER_SAVE, fast, i });
    }

    return result;
}

void
C64::set(const OptionList &options)
{
    for (auto &o : options) {

        if (o.id < 0) {
            set(o.option, o.value);
        } else {
            set(o.option, o.value, { o.id });
        }
    }
}

void
C64::set(ModelPreset model)
{
    auto options = presetOptions(model);

    // Hardware options can only be changed in power-off state
    emulator.powerOff();
    set(options);
    emulator.hardReset();
}

void
C64::set(MonitorPreset monitor)
{
    set(presetOptions(monitor));
}

void
C64::set(ProfilePreset profile)
{
    set(presetOptions(profile));
}

Configurable *
C64::routeOption(Opt opt, isize objid)
{
    return ConfigurableComponent::routeOption(opt, objid);
}

const Configurable *
C64::routeOption(Opt opt, isize objid) const
{
    auto result = const_cast<C64 *>(this)->routeOption(opt, objid);
    return const_cast<const Configurable *>(result);
}

i64
C64::overrideOption(Opt opt, i64 value) const
{
    static std::map<Opt,i64> overrides = OVERRIDES;

    if (overrides.find(opt) != overrides.end()) {

        logmsg(LOG_INFO, "Overriding option: %s = %lld\n", OptEnum::key(opt), value);
        return overrides[opt];
    }

    return value;
}

void
C64::update(CmdQueue &queue)
{
    Command cmd;
    CmdQueue::Completion completion;

    auto drive = [&]() -> Drive& { return cmd.value == 0 ? drive8 : drive9; };

    while (queue.poll(cmd, completion)) {

        std::exception_ptr error;

        // Every command may change the state, so the run-ahead instance is outdated
        emulator.markAsDirty();

        logmsg(LOG_CMD, "Command: %s\n", CmdEnum::key(cmd.type));

        try {

            switch (cmd.type) {

                case Cmd::CONFIG:

                    set(cmd.config.option, cmd.config.value, {cmd.config.id});
                    break;

                case Cmd::CONFIG_ALL:

                    set(cmd.config.option, cmd.config.value, {});
                    break;

                case Cmd::CONFIG_MODEL:

                    set(ModelPreset(cmd.value));
                    break;

                case Cmd::CONFIG_MONITOR:

                    set(MonitorPreset(cmd.value));
                    break;

                case Cmd::CONFIG_PROFILE:

                    set(ProfilePreset(cmd.value));
                    break;

                case Cmd::NONE:

                    // Does nothing (used as a barrier, see VAmiga::sync())
                    break;

                case Cmd::HARD_RESET:
                case Cmd::SOFT_RESET:
                case Cmd::POWER_ON:
                case Cmd::POWER_OFF:
                case Cmd::RUN:
                case Cmd::PAUSE:
                case Cmd::WARP_ON:
                case Cmd::WARP_OFF:
                case Cmd::TRACK_ON:
                case Cmd::TRACK_OFF:
                case Cmd::STEP_INTO:
                case Cmd::STEP_OVER:
                case Cmd::STEP_CYCLE:
                case Cmd::FINISH_LINE:
                case Cmd::FINISH_FRAME:
                case Cmd::HALT:
                case Cmd::ALARM_ABS:
                case Cmd::ALARM_REL:
                case Cmd::INSPECTION_TARGET:

                    processCommand(cmd);
                    break;

                case Cmd::CPU_BRK:
                case Cmd::CPU_NMI:
                case Cmd::GUARD_SET_AT:
                case Cmd::GUARD_MOVE_NR:
                case Cmd::GUARD_REMOVE_NR:
                case Cmd::GUARD_REMOVE_AT:
                case Cmd::GUARD_REMOVE_ALL:
                case Cmd::GUARD_ENABLE_NR:
                case Cmd::GUARD_ENABLE_AT:
                case Cmd::GUARD_ENABLE_ALL:
                case Cmd::GUARD_DISABLE_NR:
                case Cmd::GUARD_DISABLE_AT:
                case Cmd::GUARD_DISABLE_ALL:
                case Cmd::GUARD_TOGGLE_NR:

                    if (cmd.type != Cmd::CPU_BRK && cmd.type != Cmd::CPU_NMI &&
                        cmd.guard.list == GuardType::BEAMTRAP) {

                        beamTraps.processCommand(cmd);

                    } else {

                        cpu.processCommand(cmd);
                    }
                    break;

                case Cmd::KEY_PRESS:
                case Cmd::KEY_RELEASE:
                case Cmd::KEY_RELEASE_ALL:
                case Cmd::KEY_TOGGLE:
                case Cmd::KEY_LOCK:
                case Cmd::KEY_UNLOCK:
                case Cmd::KEY_UNLOCK_ALL:

                    keyboard.processCommand(cmd);
                    break;

                case Cmd::DSK_TOGGLE_WP:
                case Cmd::DSK_MODIFIED:
                case Cmd::DSK_UNMODIFIED:

                    drive().processCommand(cmd);
                    break;

                case Cmd::DSK_INSERT:

                    drive().insertDisk(cmd.str, cmd.value2);
                    break;

                case Cmd::DATASETTE_INSERT:

                    datasette.insertTape(cmd.str);
                    break;

                case Cmd::CRT_ATTACH:

                    expansionport.attachCartridge(cmd.str, cmd.value);
                    break;

                case Cmd::FLASH:

                    flash(cmd.str, cmd.value);
                    break;

                case Cmd::MOUSE_MOVE_ABS:
                case Cmd::MOUSE_MOVE_REL:

                    switch (cmd.coord.port) {

                        case PORT_1:
                            port1.processCommand(cmd);
                            break;
                        case PORT_2:
                            port2.processCommand(cmd);
                            break;
                        default:
                        fatalError;
                    }
                    break;

                case Cmd::MOUSE_BUTTON:
                case Cmd::JOY_EVENT:

                    switch (cmd.action.port) {

                        case PORT_1:
                            port1.processCommand(cmd);
                            break;
                        case PORT_2:
                            port2.processCommand(cmd);
                            break;
                        default:
                        fatalError;
                    }
                    break;

                case Cmd::JOY_STATE:

                    switch (cmd.joyState.port) {

                        case PORT_1:
                            port1.processCommand(cmd);
                            break;
                        case PORT_2:
                            port2.processCommand(cmd);
                            break;
                        default:
                        fatalError;
                    }
                    break;

                case Cmd::DATASETTE_PLAY:
                case Cmd::DATASETTE_STOP:
                case Cmd::DATASETTE_REWIND:

                    datasette.processCommand(cmd);
                    break;

                case Cmd::CRT_BUTTON_PRESS:
                case Cmd::CRT_BUTTON_RELEASE:
                case Cmd::CRT_SWITCH_LEFT:
                case Cmd::CRT_SWITCH_NEUTRAL:
                case Cmd::CRT_SWITCH_RIGHT:

                    expansionport.processCommand(cmd);
                    break;

                case Cmd::KEY_ABORT_TYPING:

                    keyboard.abortTyping();
                    break;

                case Cmd::KEY_AUTOTYPE:

                    keyboard.autoType(cmd.str);
                    break;

                case Cmd::RSH_PRESS_KEY:

                    retroShell.press(RSKey(cmd.value), cmd.value2);
                    break;

                case Cmd::RSH_PRESS_CHAR:

                    retroShell.press(char(cmd.value));
                    break;

                case Cmd::RSH_PRESS_TEXT:

                    retroShell.press(cmd.str);
                    break;

                case Cmd::CALL:

                    // The sender waits for the function (see Emulator::call)
                    (*reinterpret_cast<const std::function<void()> *>(cmd.value2))();
                    break;

                case Cmd::RSH_EXECUTE:

                    retroShell.exec();
                    rshShell.exec();
                    rpcShell.exec();
                    break;

                case Cmd::FOCUS:

                    cmd.value ? focus() : unfocus();
                    break;

                default:
                logmsg(LOG_FATAL, "Unhandled command: %s\n", CmdEnum::key(cmd.type));
                fatalError;
            }

        } catch (std::exception &e) {

            logmsg(LOG_WARN, "Command: %s Exception: %s\n", CmdEnum::key(cmd.type), e.what());
            error = std::current_exception();

        }

        // Tell the GUI about a configuration request (a sender that waits for
        // the outcome gets the exception from its completion handler instead)
        auto isPreset = cmd.type == Cmd::CONFIG_MODEL ||
                        cmd.type == Cmd::CONFIG_MONITOR ||
                        cmd.type == Cmd::CONFIG_PROFILE;

        if (cmd.type == Cmd::CONFIG || cmd.type == Cmd::CONFIG_ALL || isPreset) {

            ConfigMsg cfg = isPreset ?
                ConfigMsg { .option = -1, .id = -1, .value = cmd.value } :
                ConfigMsg { .option = i32(cmd.config.option),
                            .id = cmd.type == Cmd::CONFIG ? i32(cmd.config.id) : -1,
                            .value = cmd.config.value };

            msgQueue.put(Msg::CONFIG, cfg, "", completion ? nullptr : error);
        }

        // Tell the sender that the command has been carried out
        if (completion) { try { completion(error); } catch (...) { } completion = nullptr; }
    }

    // Inform the GUI about new RetroShell content
    if (retroShell.isDirty) { retroShell.isDirty = false; msgQueue.put(Msg::RSH_UPDATE, 0); }
    if (rshShell.isDirty)   { rshShell.isDirty = false;   msgQueue.put(Msg::RSH_UPDATE, 1); }
    if (rpcShell.isDirty)   { rpcShell.isDirty = false;   msgQueue.put(Msg::RSH_UPDATE, 2); }

    // Update subcomponents
    remoteManager.update();
}

void
C64::computeFrame()
{
    if (emulator.get(Opt::VICII_POWER_SAVE)) {
        computeFrame(emulator.isWarping() && (frame & 7) != 0);
    } else {
        computeFrame(false);
    }
}

void 
C64::computeFrame(bool headless)
{
    setHeadless(headless);

    cpu.watchpointPC = -1;
    cpu.breakpointPC = -1;

    // Dispatch
    switch ((drive8.isPoweredOn() && drive8.mem.hasRom() ? 4 : 0) |
            (drive9.isPoweredOn() && drive9.mem.hasRom() ? 2 : 0) |
            (expansionport.needsAccurateEmulation()      ? 1 : 0) ) {

        case 0b000: execute <false, false, false> (); break;
        case 0b001: execute <false, false, true>  (); break;
        case 0b010: execute <false, true,  false> (); break;
        case 0b011: execute <false, true,  true>  (); break;
        case 0b100: execute <true,  false, false> (); break;
        case 0b101: execute <true,  false, true>  (); break;
        case 0b110: execute <true,  true,  false> (); break;
        case 0b111: execute <true,  true,  true>  (); break;

        default:
            fatalError;
    }
}

template <bool enable8, bool enable9, bool execExp> void
C64::execute()
{
    auto lastCycle = vic.getCyclesPerLine();

    try {

        do {

            // Run the emulator for the (rest of the) current scanline
            for (; rasterCycle <= lastCycle; rasterCycle++) {

                // Execute one cycle
                executeCycle<enable8, enable9, execExp>();

                // Process all pending flags
                if (flags) processFlags();
            }

            // Finish the scanline
            endScanline();

        } while (scanline != 0);

    } catch (StateChangeException &) {

        // Finish the scanline if needed
        if (++rasterCycle > lastCycle) endScanline();

        // Rethrow the exception
        throw;
    }
}

template <bool enable8, bool enable9, bool execExp>
alwaysinline void C64::executeCycle()
{
    //
    // Run the emulator for one cycle
    //

    //  <---------- o2 low phase ----------->|<- o2 high phase ->|
    //                                       |                   |
    // ,-- C64 ------------------------------|-------------------|--,
    // |   ,-----,     ,-----,     ,-----,   |    ,-----,        |  |
    // |   |     |     |     |     |     |   |    |     |        |  |
    // '-->| CIA | --> | CIA | --> | VIC | --|--> | CPU | -------|--'
    //     |  1  |     |  2  |     |     |   |    |     |        |
    //     '-----'     '-----'     '-----'   |    '-----'        |
    //                                       |                   |
    //                                       |    ,--------,     |
    //                                       |    |        |     |
    // ,-- Drive ----------------------------|--> | VC1541 | ----|--,
    // |                                     |    |        |     |  |
    // |                                     |    '--------'     |  |
    // '-------------------------------------|-------------------|--'

    Cycle cycle = ++cpu.clock;

    //
    // First clock phase (o2 low)
    //

    if (nextTrigger <= cycle) processEvents(cycle);
    (vic.*vic.vicfunc[rasterCycle])();


    //
    // Second clock phase (o2 high)
    //

    cpu.phi2<CPUModel::MOS_6510>();
    if constexpr (enable8) { if (drive8.needsEmulation) drive8.execute(durationOfOneCycle); }
    if constexpr (enable9) { if (drive9.needsEmulation) drive9.execute(durationOfOneCycle); }
    if constexpr (execExp) { expansionport.execute(); }
}

void
C64::processFlags()
{
    bool interrupt = false;

    // Record the cycle before anything can interrupt the run loop
    if (flags & RL::LOGIC_ANALYZER) logicAnalyzer.record();

    if (flags & RL::BREAKPOINT) {

        clearFlag(RL::BREAKPOINT);
        msgQueue.put(Msg::BREAKPOINT_REACHED, CpuMsg {u16(cpu.breakpointPC)});
        interrupt = true;
    }

    if (flags & RL::WATCHPOINT) {

        clearFlag(RL::WATCHPOINT);
        msgQueue.put(Msg::WATCHPOINT_REACHED, CpuMsg {u16(cpu.watchpointPC)});
        interrupt = true;
    }

    if (flags & RL::BEAMTRAP) {

        clearFlag(RL::BEAMTRAP);
        msgQueue.put(Msg::BEAMTRAP_REACHED);
        interrupt = true;
    }

    if (flags & RL::STOP) {

        clearFlag(RL::STOP);
        interrupt = true;
    }

    if (flags & RL::CPU_JAM) {

        clearFlag(RL::CPU_JAM);
        msgQueue.put(Msg::CPU_JAMMED);
        interrupt = true;
    }

    if (flags & RL::SINGLE_STEP) {

        if ((!stepTo.has_value() && cpu.inFetchPhase()) || stepTo == cpu.getPC0()) {

            clearFlag(RL::SINGLE_STEP);
            msgQueue.put(Msg::STEP);
            interrupt = true;
        }
    }

    if (flags & RL::SINGLE_CYCLE) {
        
        clearFlag(RL::SINGLE_CYCLE);
        msgQueue.put(Msg::STEP);
        interrupt = true;
    }
    
    if (flags & RL::FINISH_LINE) {
        
        if (rasterCycle == vic.getCyclesPerLine()) {

            clearFlag(RL::FINISH_LINE);
            msgQueue.put(Msg::EOL_REACHED);
            interrupt = true;
        }
    }
    
    if (flags & RL::FINISH_FRAME) {
        
        if (scanline + 1 == vic.getLinesPerFrame() && rasterCycle == vic.getCyclesPerLine()) {
            
            clearFlag(RL::FINISH_FRAME);
            msgQueue.put(Msg::EOF_REACHED);
            interrupt = true;
        }
    }

    if (interrupt) throw StateChangeException((long)ExecState::PAUSED);
}

void 
C64::fastForward(isize frames)
{
    auto target = frame + frames;

    // Execute until the target frame has been reached
    while (frame < target) computeFrame();
}

void
C64::_checkReady() const
{
    bool mega = hasMega65Rom(RomType::C64_BASIC) && hasMega65Rom(RomType::C64_KERNAL);
    
    if (!hasRom(RomType::C64_BASIC)) {
        throw CoreError(CoreError::ROM_BASIC_MISSING);
    }
    if (!hasRom(RomType::C64_CHAR)) {
        throw CoreError(CoreError::ROM_CHAR_MISSING);
    }
    if (!hasRom(RomType::C64_KERNAL) || ROM_MISSING) {
        throw CoreError(CoreError::ROM_KERNAL_MISSING);
    }
    if (MEGA64_MISMATCH || (mega && string(mega65BasicRev()) != string(mega65KernalRev()))) {
        throw CoreError(CoreError::ROM_MEGA65_MISMATCH);
    }
}

void
C64::_powerOn()
{
    logmsg(LOG_RUN, "_powerOn\n");
    
    hardReset();
    msgQueue.put(Msg::POWER, 1);
    remoteManager.rpcServer.reportState();
}

void
C64::_powerOff()
{
    logmsg(LOG_RUN, "_powerOff\n");

    msgQueue.put(Msg::POWER, 0);
    remoteManager.rpcServer.reportState();
}

void
C64::_run()
{
    logmsg(LOG_RUN, "_run\n");
    // assert(cpu.inFetchPhase());

    msgQueue.put(Msg::RUN);
    remoteManager.rpcServer.reportState();
}

void
C64::_pause()
{
    logmsg(LOG_RUN, "_pause\n");
    // assert(cpu.inFetchPhase());

    // Clear pending runloop flags (the logic analyzer keeps recording)
    flags = logicAnalyzer.runLoopFlags();

    msgQueue.put(Msg::PAUSE);
    remoteManager.rpcServer.reportState();
}

void
C64::_halt()
{
    logmsg(LOG_RUN, "_halt\n");

    msgQueue.put(Msg::SHUTDOWN);
    remoteManager.rpcServer.reportState();
}

void
C64::_warpOn()
{
    logmsg(LOG_RUN, "_warpOn\n");

    msgQueue.put(Msg::WARP, 1);
}

void
C64::_warpOff()
{
    logmsg(LOG_RUN, "_warpOff\n");

    msgQueue.put(Msg::WARP, 0);
}

void
C64::_trackOn()
{
    logmsg(LOG_RUN, "_trackOn\n");

    msgQueue.put(Msg::TRACK, 1);
}

void
C64::_trackOff()
{
    logmsg(LOG_RUN, "_trackOff\n");

    msgQueue.put(Msg::TRACK, 0);
}

C64Info
C64::cacheInfo() const
{
    C64Info result = { };

    {   SYNCHRONIZED

        result.cpuProgress = cpu.clock;
        result.cia1Progress = cia1.sleeping ? cia1.sleepCycle : cpu.clock;
        result.cia2Progress = cia2.sleeping ? cia2.sleepCycle : cpu.clock;
        result.frame = frame;
        result.vpos = scanline;
        result.hpos = rasterCycle;

        for (isize i = 0; i < SLOT_COUNT; i++) {

            auto cycle = trigger[i];

            result.slotInfo[i].slot = EventSlot(i);
            result.slotInfo[i].eventId = eventid[i];
            result.slotInfo[i].trigger = cycle;
            result.slotInfo[i].triggerRel = cycle - cpu.clock;

            // Compute clock at pos (0,0)
            auto clock00 = cpu.clock - vic.getCyclesPerLine() * scanline - rasterCycle;

            // Compute the number of elapsed cycles since then
            auto diff = cycle - clock00;

            // Split into frame / line / cycle
            result.slotInfo[i].frameRel = long(diff / vic.getCyclesPerFrame());
            diff = diff % vic.getCyclesPerFrame();
            result.slotInfo[i].vpos = long(diff / vic.getCyclesPerLine());
            result.slotInfo[i].hpos = long(diff % vic.getCyclesPerLine());

            result.slotInfo[i].eventName = eventName(EventSlot(i), eventid[i]);
        }
    }

    return result;
}

u64
C64::getAutoInspectionMask() const
{
    return data[SLOT_INS];
}

void
C64::setAutoInspectionMask(u64 mask)
{
    if (mask) {

        data[SLOT_INS] = mask;
        processINSEvent();

    } else {

        data[SLOT_INS] = 0;
        cancel<SLOT_INS>();
    }
}

void
C64::endScanline()
{
    cia1.tod.increment();
    cia2.tod.increment();

    vic.endScanline();
    rasterCycle = 1;
    scanline++;
    
    if (scanline >= vic.getLinesPerFrame()) {
        
        scanline = 0;
        endFrame();
    }
}

void
C64::endFrame()
{
    frame++;
    
    vic.endFrame();
    sidBridge.endFrame();
    iec.execute();
    expansionport.endOfFrame();
    port1.execute();
    port2.execute();
    drive8.vsyncHandler();
    drive9.vsyncHandler();
    beamTraps.update();
    retroShell.endFrame();
    rshShell.endFrame();
    rpcShell.endFrame();
    logicAnalyzer.endFrame();
}

void
C64::processCommand(const Command &cmd)
{
    switch (cmd.type) {

        case Cmd::ALARM_ABS:

            setAlarmAbs(cmd.alarm.cycle, cmd.alarm.value);
            break;

        case Cmd::ALARM_REL:

            setAlarmRel(cmd.alarm.cycle, cmd.alarm.value);
            break;
            
        case Cmd::INSPECTION_TARGET:

            setAutoInspectionMask(cmd.value);
            break;

        case Cmd::HARD_RESET:
            
            emulator.hardReset();
            break;
            
        case Cmd::SOFT_RESET:
            
            emulator.softReset();
            break;
            
        case Cmd::POWER_ON:
            
            emulator.powerOn();
            break;
            
        case Cmd::POWER_OFF:
            
            emulator.powerOff();
            break;
            
        case Cmd::RUN:
            
            emulator.run();
            break;
            
        case Cmd::PAUSE:
            
            emulator.pause();
            break;
            
        case Cmd::WARP_ON:
            
            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.warpOn(isize(cmd.value));
            break;
            
        case Cmd::WARP_OFF:

            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.warpOff(isize(cmd.value));
            break;

        case Cmd::TRACK_ON:

            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.trackOn(isize(cmd.value));
            break;

        case Cmd::TRACK_OFF:

            if (cmd.value < 0 || cmd.value > 6) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...6");
            }
            emulator.trackOff(isize(cmd.value));
            break;

        case Cmd::STEP_INTO:

            emulator.stepInto();
            break;

        case Cmd::STEP_OVER:

            emulator.stepOver();
            break;

        case Cmd::STEP_CYCLE:

            emulator.stepCycle();
            break;

        case Cmd::FINISH_LINE:

            emulator.finishLine();
            break;

        case Cmd::FINISH_FRAME:

            emulator.finishFrame();
            break;

        case Cmd::HALT:

            emulator.halt();
            break;
            
        default:
            fatalError;
    }
}

void
C64::processEvents(Cycle cycle)
{
    //
    // Check primary slots
    //

    if (isDue<SLOT_CIA1>(cycle)) {
        cia1.serviceEvent(eventid[SLOT_CIA1]);
    }
    if (isDue<SLOT_CIA2>(cycle)) {
        cia2.serviceEvent(eventid[SLOT_CIA2]);
    }

    if (isDue<SLOT_SEC>(cycle)) {

        //
        // Check secondary slots
        //

        if (isDue<SLOT_SER>(cycle)) {
            iec.update();
        }

        if (isDue<SLOT_DAT>(cycle)) {
            datasette.processDatEvent(eventid[SLOT_DAT], data[SLOT_DAT]);
        }

        if (isDue<SLOT_TER>(cycle)) {

            //
            // Check tertiary slots
            //
            if (isDue<SLOT_EXP>(cycle)) {
                expansionport.processEvent(eventid[SLOT_EXP]);
            }
            if (isDue<SLOT_TXD>(cycle)) {
                userPort.rs232.processTxdEvent();
            }
            if (isDue<SLOT_RXD>(cycle)) {
                userPort.rs232.processRxdEvent();
            }
            if (isDue<SLOT_MOT>(cycle)) {
                datasette.processMotEvent(eventid[SLOT_MOT]);
            }
            if (isDue<SLOT_DC8>(cycle)) {
                drive8.processDiskChangeEvent(eventid[SLOT_DC8]);
            }
            if (isDue<SLOT_DC9>(cycle)) {
                drive9.processDiskChangeEvent(eventid[SLOT_DC9]);
            }
            if (isDue<SLOT_SNP>(cycle)) {
                processSNPEvent(eventid[SLOT_SNP]);
            }
            if (isDue<SLOT_KEY>(cycle)) {
                keyboard.processKeyEvent(eventid[SLOT_KEY]);
            }
            if (isDue<SLOT_DBG>(cycle)) {
                regressionTester.processEvent(eventid[SLOT_DBG]);
            }
            if (isDue<SLOT_ALA>(cycle)) {
                processAlarmEvent();
            }
            if (isDue<SLOT_INS>(cycle)) {
                processINSEvent();
            }
            if (isDue<SLOT_BTR>(cycle)) {
                beamTraps.processEvent();
            }

            // Determine the next trigger cycle for all tertiary slots
            Cycle next = trigger[SLOT_TER + 1];
            for (isize i = SLOT_TER + 2; i < SLOT_COUNT; i++) {
                if (trigger[i] < next) next = trigger[i];
            }
            rescheduleAbs<SLOT_TER>(next);
        }

        // Determine the next trigger cycle for all secondary slots
        Cycle next = trigger[SLOT_SEC + 1];
        for (isize i = SLOT_SEC + 2; i <= SLOT_TER; i++) {
            if (trigger[i] < next) next = trigger[i];
        }
        rescheduleAbs<SLOT_SEC>(next);
    }

    // Determine the next trigger cycle for all primary slots
    Cycle next = trigger[0];
    for (isize i = 1; i <= SLOT_SEC; i++) {
        if (trigger[i] < next) next = trigger[i];
    }
    nextTrigger = next;
}

void
C64::processINSEvent()
{
    u64 mask = data[SLOT_INS];

    // Analyze bit mask
    if (mask & 1LL << long(Class::C64))             { info.record(); }
    if (mask & 1LL << long(Class::CPU))             { cpu.info.record(); }
    if (mask & 1LL << long(Class::Memory))          { mem.info.record(); }
    if (mask & 1LL << long(Class::CIA))             { cia1.info.record(); cia1.metrics.record(); cia2.info.record(); cia2.metrics.record(); }
    if (mask & 1LL << long(Class::VICII))           { vic.info.record(); }
    
    if (mask & 1LL << long(Class::SID)) {
        for (isize i = 0; i < 4; i++) sidBridge.sid[i].info.record();
    }
    if (mask & 1LL << long(Class::AudioPort))       { audioPort.info.record(); audioPort.metrics.record(); }
    if (mask & 1LL << long(Class::VideoPort))       { videoPort.info.record(); }
    if (mask & 1LL << long(Class::Drive))           { drive8.info.record(); drive9.info.record(); }
    if (mask & 1LL << long(Class::Datasette))       { datasette.info.record(); }
    if (mask & 1LL << long(Class::Joystick))        { port1.joystick.info.record(); port2.joystick.info.record(); }
    if (mask & 1LL << long(Class::Paddle))          { port1.paddle.info.record(); port2.paddle.info.record(); }
    if (mask & 1LL << long(Class::ExpansionPort))   { expansionport.recordInfo(); }
    if (mask & 1LL << long(Class::Emulator))        { emulator.info.record(); emulator.metrics.record(); }
    if (mask & 1LL << long(Class::RemoteManager))   { remoteManager.info.record(); }
    if (mask & 1LL << long(Class::RetroShell))      { retroShell.info.record(); rshShell.info.record(); rpcShell.info.record(); }

    // Reschedule the event
    scheduleRel<SLOT_INS>(Cycle(inspectionInterval * PAL::CYCLES_PER_SECOND), INS_INSPECT, mask);
}

void
C64::setFlag(u32 flag)
{
    SYNCHRONIZED

    flags |= flag;
}

void
C64::clearFlag(u32 flag)
{
    SYNCHRONIZED

    flags &= ~flag;
}

void
C64::loadVm(const fs::path &path, const utl::UUID &snapshot)
{
    using namespace retro::vault;

    // Check everything first, so nothing changes if this fails
    auto newRVM = std::make_unique<RVMFile>(RVMFile::Open, path);
    auto workspace = newRVM->root() / RVMFile::workspaceDir;
    auto &manifest = newRVM->getManifest();

    if (!manifest.isC64()) {
        throw utl::Error(0, path.filename().string() + " does not contain a C64.");
    }
    if (snapshot && !manifest.lookupSnapshot(snapshot)) {
        throw utl::Error(0, "The requested snapshot could not be found.");
    }

    // Restore the snapshot after the workspace has been loaded
    string epilogue;
    if (snapshot) epilogue = "vm restore " + snapshot.toString() + "\n";

    adoptRVM(std::move(newRVM), "load");
    loadWorkspace(workspace, epilogue);
}

void
C64::saveVm()
{
    hibernate(true, false);
}

void
C64::hibernate(bool workspace, bool snapshot)
{
    auto &rvm = requireRVM();

    if (workspace) hibernateWorkspace(rvm);
    if (snapshot) storeSnapshot(rvm, Compressor::LZ4);

    // Inform the GUI
    msgQueue.put(Msg::HIBERNATED);
}

void
C64::saveVmAs(const fs::path &path)
{
    using namespace retro::vault;

    auto target = utl::ensureExtension(path, RVMFile::suffix);

    // Saving into the current RVM is a plain save
    std::error_code ec;
    if (rvm && fs::exists(target) && fs::equivalent(target, rvm->root(), ec)) {
        saveVm();
        return;
    }

    // Creating an RVM replaces what is stored under its name
    if (fs::exists(target)) throw ImageError(ImageError::VM_EXISTS, target);

    auto newRVM = std::make_unique<RVMFile>(RVMFile::Create, target);

    try {

        auto &manifest = newRVM->getManifest();
        manifest.name = target.stem().string();
        manifest.platform = Platform::C64;

        // Take the media, snapshots and screenshots along
        if (rvm) {
            newRVM->copyMedia(*rvm);
            newRVM->copySnapshots(*rvm);
            newRVM->copyScreenshots(*rvm);
        }
        hibernateWorkspace(*newRVM);

    } catch (...) {

        // Don't leave a half-written RVM behind
        fs::remove_all(newRVM->root(), ec);
        throw;
    }

    // The new RVM is complete and becomes the machine's RVM
    adoptRVM(std::move(newRVM), "saveAs");

    // Inform the GUI
    msgQueue.put(Msg::HIBERNATED);
}

void
C64::adoptRVM(std::unique_ptr<retro::vault::RVMFile> newRVM, const string &reason)
{
    rvm = std::move(newRVM);

    // Inform the Hub
    remoteManager.rpcServer.reportRVMSwitch(rvm->root(), rvm->getManifest().uuid.toString(), reason);

    // Inform the GUI
    msgQueue.put(Msg::RVM_CHANGED);
}

retro::vault::RVMFile &
C64::requireRVM()
{
    if (!rvm) throw utl::Error(0, "The machine has not been saved to a virtual machine file.");
    return *rvm;
}

void
C64::loadWorkspace(const fs::path &path, const string &epilogue)
{
    std::stringstream ss;

    // Set the search path to the workspace directoy
    host.setSearchPath(path);

    // Assemble the setup script
    try {

        // Power off the C64 to make it configurable
        ss << "\n";
        ss << "try { workspace init }";
        ss << "\n";

        // Read the config script
        if (fs::exists(path / "config.retrosh")) {

            Script script(path / "config.retrosh");
            script.writeToStream(ss);
        }

        // Power on the C64 with the new configuration
        ss << "\n";
        ss << "try { workspace activate }";

        // Run the epilogue on the loaded machine
        if (!epilogue.empty()) ss << "\n" << epilogue;

    } catch (std::exception &exc) {

        printf("Error: %s\n", exc.what());
        throw;
    }

    /* Execute the setup script. If a shell command has loaded the workspace
     * (e.g., in a script), it runs next, before the remaining commands. These
     * then run on the loaded machine. Prepending reverses the order.
     */
    if (retroShell.isExecuting()) {

        retroShell.asyncExecScript(ss, false);
        retroShell.asyncExec("commander", false);

    } else {

        retroShell.asyncExec("commander");
        retroShell.asyncExecScript(ss);
    }
}

void
C64::saveSnapshot(Compressor compressor)
{
    storeSnapshot(requireRVM(), compressor);
}

void
C64::setSnapshotLimit(isize limit)
{
    if (limit < 1) throw utl::Error(0, "The snapshot limit must be at least 1.");
    snapshotLimit = limit;
}

void
C64::removeSnapshot(const utl::UUID &uuid)
{
    auto &rvm = requireRVM();

    // Refuse before the manifest is touched
    rvm.requireWritable();

    // persist() deletes the files that are no longer referenced
    rvm.getManifest().removeSnapshot(uuid);
    rvm.persist();
    reportRVMChange(rvm, "snapshots");
}

void
C64::hibernateWorkspace(retro::vault::RVMFile &rvm)
{
    updateWorkspace(rvm);
    rvm.persist();
    reportRVMChange(rvm, "workspace");
}

utl::UUID
C64::storeSnapshot(retro::vault::RVMFile &rvm, Compressor compressor)
{
    auto uuid = updateSnapshot(rvm, compressor);
    rvm.persist();
    reportRVMChange(rvm, "snapshot", uuid);
    msgQueue.put(Msg::SNAPSHOT_SAVED);

    return uuid;
}

utl::UUID
C64::saveScreenshot(const u8 *data, isize size, const string &extension)
{
    auto &rvm = requireRVM();

    auto info = rvm.addScreenshot(data, size, extension);
    reportRVMChange(rvm, "screenshot", info.uuid);

    return info.uuid;
}

void
C64::removeScreenshot(const utl::UUID &uuid)
{
    auto &rvm = requireRVM();

    rvm.removeScreenshot(uuid);
    reportRVMChange(rvm, "screenshot", uuid);
}

void
C64::writeWorkspace(const fs::path &path)
{
    std::stringstream ss, tap;

    auto exportG64 = [&](Drive& drive) {

        auto name = string(drive.shellName());
        auto file = name + ".g64";

        if (drive.hasDisk()) {

            try {

                G64File(*drive.disk).writeToFile(path / file);
                drive.markDiskAsUnmodified();

                ss << "try { " << name << " insert " << file << " }\n";
                ss << "try { " << name << (drive.hasProtectedDisk() ? " protect }\n" : " unprotect }\n");

            } catch (...) { }

        } else {

            ss << "try { " << name << " eject }\n";
        }
    };

    auto exportTAP = [&](Datasette& datasette) {

        auto name = string(datasette.shellName());
        auto file = name + ".tap";

        if (datasette.hasTape()) {

            try {
                datasette.exportTAP(path / file);
                ss << "try { " << name << " insert " << file << " }\n";

            } catch (...) { }

        } else {

            ss << "try { " << name << " eject }\n";
        }
    };

    auto exportCRT = [&](ExpansionPort& eport) {

        auto name = string(eport.shellName());
        auto file = name + ".crt";

        if (eport.getCartridgeType() != CartridgeType::NONE) {

            try {

                expansionport.exportCRT(path / file);
                ss << "try { " << name << " attach " << file << " }\n";

            } catch (...) { }

        } else {

            ss << "try { " << name << " detach }\n";
        }
    };

    /* Roms are stored under their checksum and installed by checksum, which
     * lets the config script name the Rom it needs.
     */
    auto exportRom = [&](RomType type) {

        if (hasRom(type)) {

            auto crc = romCRC32(type);
            auto file = romFileName(crc);
            fs::create_directories(path / file.parent_path());
            saveRom(type, path / file);
            ss << "try { mem load rom crc=" << std::format("{:08X}", crc) << " }\n";
        }
    };

    // If a file with the specified name exists, delete it
    if (fs::exists(path) && !fs::is_directory(path)) fs::remove(path);

    // Create the directory if necessary
    if (!fs::exists(path)) fs::create_directories(path);

    // Remove old files
    // for (const auto& entry : fs::directory_iterator(path)) fs::remove_all(entry.path());

    // Prepare the config script
    auto now = std::time(nullptr);
    auto local = utl::Time::local(now);
    ss << "# Workspace setup (" << std::put_time(&local, "%c") << ")\n";
    ss << "# Generated with VirtualC64 " << C64::build() << "\n";
    ss << "\n";

    // Dump the current config
    exportConfig(ss, false, workspaceExclusions);

    // Export ROMs
    ss << "\n# ROMs\n\n";
    exportRom(RomType::C64_BASIC);
    exportRom(RomType::C64_KERNAL);
    exportRom(RomType::C64_CHAR);
    exportRom(RomType::C64_VC1541);

    // Export media
    ss << "\n# Floppy disks\n\n";
    exportG64(drive8);
    exportG64(drive9);
    ss << "\n# Tape\n\n";
    exportTAP(datasette);
    ss << "\n# Cartridge\n\n";
    exportCRT(expansionport);

    /* Add a preview image to the workspace bundle: The most recent frame,
     * cropped to the largest visible area (no HBLANK, no VBLANK).
     */
    try {
        videoPort.saveTexture(path / "preview.png", 104, 487, 16, vic.pal() ? 299 : 249);
    } catch (...) { }

    // Write the script into the workspace bundle
    std::ofstream file(path / "config.retrosh");
    file << ss.str();
}

void
C64::updateWorkspace(retro::vault::RVMFile &rvm)
{
    using namespace retro::vault;

    // Refuse before the old workspace is removed
    rvm.requireWritable();

    auto folder = rvm.root() / RVMFile::workspaceDir;
    fs::remove_all(folder);
    writeWorkspace(folder);

    rvm.getManifest().screenshot = "preview.png";
}

utl::UUID
C64::updateSnapshot(retro::vault::RVMFile &rvm, Compressor compressor)
{
    using namespace retro::vault;

    // Refuse before files are written
    rvm.requireWritable();

    /* Bring the snapshot folder into being. Nothing else creates it, and the
     * first snapshot of an RVM is exactly the case where it is not there yet.
     */
    auto folder = rvm.root() / RVMFile::snapshotDir;
    fs::create_directories(folder);

    SnapshotInfo info {};
    info.version    = snapshotVersion();
    info.platform   = Platform::C64;
    info.created    = time(nullptr);
    info.modified   = info.created;

    // Give the files a unique name
    const auto name = utl::UUID::v4().toString();
    info.screenshot = fs::path(name + ".png");
    info.binary     = fs::path(name + ".vcsnap");
    info.uuid       = rvm.snapshotUUID(info.binary);

    // Take the screenshot and the snapshot, both of the same moment
    videoPort.saveTexture(folder / info.screenshot, 104, 487, 16, vic.pal() ? 299 : 249);
    Snapshot(*this, compressor).writeToFile(folder / info.binary);

    // Make room by deleting the oldest snapshots (persist() removes their files)
    auto &manifest = rvm.getManifest();
    manifest.appendSnapshot(info);
    manifest.snapshots.shrink(snapshotLimit);

    return info.uuid;
}

void
C64::reloadManifest()
{
    if (!rvm) return;

    rvm->readManifest();

    // Inform the GUI (but not the Hub, which has asked for this)
    msgQueue.put(Msg::RVM_UPDATED);
}

void
C64::reportRVMChange(const retro::vault::RVMFile &changed,
                         const string &kind, const utl::UUID &uuid)
{
    if (&changed == rvm.get()) {
        remoteManager.rpcServer.reportRVMChange(kind, uuid ? uuid.toString() : "");
        msgQueue.put(Msg::RVM_UPDATED);
    }
}

bool
C64::isWorkspaceOption(Opt opt)
{
    bool result = false;

    configurableWalk([&](ConfigurableComponent *c) {
        for (auto &o : c->getOptions()) {
            if (o == opt && c->exportsConfig(workspaceExclusions)) result = true;
        }
    });
    return result;
}

void
C64::initWorkspace()
{
    /* This function is called at the beginning of a workspace script */

    /* Start from the factory configuration. A workspace script sets all
     * options, except those that did not exist when it was written. These
     * take the values that reproduce the machine of that time. The user's
     * defaults, or what the previous machine used, would not.
     */
    emulator.revertToFactoryConfig(workspaceExclusions);
}

void
C64::activateWorkspace()
{
    /* This function is called at the end of a workspace script */

    emulator.run();
    msgQueue.put(Msg::WORKSPACE_LOADED);
}

std::unique_ptr<Snapshot>
C64::takeSnapshot(Compressor compressor)
{
    // Take the snapshot
    auto result = make_unique<Snapshot>(*this);

    // Compress the snapshot if requested
    result->compress(compressor);

    return result;
}

void
C64::scheduleSnapshot(Compressor compressor, isize delay, bool repeat)
{
    // The payload has 16 bits for the delay
    delay = std::clamp(delay, isize(1), isize(0xFFFF));

    i64 payload = (i64)compressor << 24 | repeat << 16 | delay;
    scheduleRel<SLOT_SNP>(C64::sec(double(delay)), SNP_TAKE, payload);
}

void
C64::cancelScheduledSnapshots()
{
    cancel<SLOT_SNP>();
}

void
C64::loadSnapshot(const fs::path &path)
{
    try {

        loadSnapshot(Snapshot(path));

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Msg::SNAPSHOT_RESTORED, std::current_exception());
        throw;
    }
}

void
C64::loadSnapshot(const utl::UUID &uuid)
{
    fs::path path;

    try {

        auto &rvm = requireRVM();

        auto *info = rvm.getManifest().lookupSnapshot(uuid);
        if (!info) throw utl::Error(0, "The requested snapshot could not be found.");

        path = rvm.root() / retro::vault::RVMFile::snapshotDir / info->binary;

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Msg::SNAPSHOT_RESTORED, std::current_exception());
        throw;
    }

    loadSnapshot(path);
}

void
C64::loadSnapshot(const Snapshot &snapshot)
{
    // Make a copy so we can modify the snapshot
    Snapshot snap(snapshot);

    // Uncompress the snapshot
    snap.uncompress();

    try {

        // Restore the saved state
        loadState(snap.getSnapshotData());

    } catch (...) {

        /* If we reach this point, the emulator has been put into an
         * inconsistent state due to corrupted snapshot data. We cannot
         * continue emulation, because it would likely crash the
         * application. Because we cannot revert to the old state either,
         * we perform a hard reset to eliminate the inconsistency.
         */
        emulator.put(Command(Cmd::HARD_RESET));
        throw;
    }

    // Inform the GUI
    msgQueue.put(Msg::VIDEO_FORMAT, vic.pal() ? 0 : 1);
    msgQueue.put(Msg::SNAPSHOT_RESTORED);
}

void
C64::saveSnapshot(const fs::path &path, Compressor compressor)
{
    Snapshot(*this, compressor).writeToFile(path);
}

void
C64::processSNPEvent(EventID eventId)
{
    // Ignore the run-ahead instance
    if (objid != 0) { cancel<SLOT_SNP>(); return; }

    // Snapshots are saved into the machine's RVM. Without one, this one is skipped.
    if (rvm) {

        try {

            storeSnapshot(*rvm, Compressor(data[SLOT_SNP] >> 24));

        } catch (...) {

            // Stop here instead of failing again and again
            msgQueue.put(Msg::SNAPSHOT_SAVED, std::current_exception());
            cancelScheduledSnapshots();
            return;
        }
    }

    // Schedule the next event
    scheduleNextSNPEvent();
}

void 
C64::scheduleNextSNPEvent()
{
    auto repeat = bool(data[SLOT_SNP] >> 16 & 0xFF);
    auto delay = double(data[SLOT_SNP] & 0xFFFF);

    if (repeat) {
        scheduleRel<SLOT_SNP>(C64::sec(delay), SNP_TAKE, data[SLOT_SNP]);
    } else {
        cancel<SLOT_SNP>();
    }
}

RomTraits
C64::getRomTraits(u64 fnv)
{
    // Crawl through the Rom database
    if (auto traits = retro::vault::RomManager::shared().resolveFNV64(fnv)) return *traits;

    return RomTraits {
        .title = "Unknown ROM",
        .revision = "",
        .vendor = RomVendor::UNKNOWN,
        .type = RomType::UNKNOWN
    };
}

RomTraits
C64::getRomTraits(RomType type) const
{
    RomTraits result = getRomTraits(romFNV64(type));

    if (!result.fnv) result.fnv = romFNV64(type);
    if (!result.crc) result.crc = romCRC32(type);

    if (hasMega65Rom(type)) {

        result.title = "M.E.G.A. C64 OpenROM";
        result.vendor = RomVendor::MEGA65;
        result.flags = 0;
        result.platform = RomPlatform::C64;

        switch (type) {

            case RomType::C64_BASIC:

                result.revision = mega65BasicRev();
                break;

            case RomType::C64_CHAR:

                break;

            case RomType::C64_KERNAL:

                result.revision = mega65KernalRev();
                break;

            default:
                fatalError;
        }
    }

    return result;
}

u32
C64::romCRC32(RomType type) const
{
    if (!hasRom(type)) return 0;
    
    switch (type) {
            
        case RomType::C64_BASIC:  return utl::Hashable::crc32(mem.rom + 0xA000, 0x2000);
        case RomType::C64_CHAR:   return utl::Hashable::crc32(mem.rom + 0xD000, 0x1000);
        case RomType::C64_KERNAL: return utl::Hashable::crc32(mem.rom + 0xE000, 0x2000);
        case RomType::C64_VC1541: return drive8.mem.romCRC32();

        default:
            fatalError;
    }
}

u64
C64::romFNV64(RomType type) const
{
    if (!hasRom(type)) return 0;
    
    switch (type) {
            
        case RomType::C64_BASIC:  return utl::Hashable::fnv64(mem.rom + 0xA000, 0x2000);
        case RomType::C64_CHAR:   return utl::Hashable::fnv64(mem.rom + 0xD000, 0x1000);
        case RomType::C64_KERNAL: return utl::Hashable::fnv64(mem.rom + 0xE000, 0x2000);
        case RomType::C64_VC1541: return drive8.mem.romFNV64();

        default:
            fatalError;
    }
}

bool
C64::hasRom(RomType type) const
{
    switch (type) {
            
        case RomType::C64_BASIC:

            return (mem.rom[0xA000] | mem.rom[0xA001]) != 0x00;

        case RomType::C64_CHAR:

            return (mem.rom[0xD000] | mem.rom[0xD001]) != 0x00;

        case RomType::C64_KERNAL:

            return (mem.rom[0xE000] | mem.rom[0xE001]) != 0x00;

        case RomType::C64_VC1541:

            assert(drive8.mem.hasRom() == drive9.mem.hasRom());
            return drive8.mem.hasRom();

        default:
            fatalError;
    }
}

bool
C64::hasMega65Rom(RomType type) const
{
    switch (type) {
            
        case RomType::C64_BASIC:

            return mem.rom[0xBF52] == 'O' && mem.rom[0xBF53] == 'R';

        case RomType::C64_CHAR:

            return getRomTraits(romFNV64(RomType::C64_CHAR)).vendor == RomVendor::MEGA65;

        case RomType::C64_KERNAL:

            return mem.rom[0xE4B9] == 'O' && mem.rom[0xE4BA] == 'R';

        case RomType::C64_VC1541:

            return false;

        default:
            fatalError;
    }
}

const char *
C64::mega65BasicRev() const
{
    static char rev[17];
    rev[0] = 0;
    
    if (hasMega65Rom(RomType::C64_BASIC)) std::memcpy(rev, &mem.rom[0xBF55], 16);
    rev[16] = 0;
    
    return rev;
}

const char *
C64::mega65KernalRev() const
{
    static char rev[17];
    rev[0] = 0;
    
    if (hasMega65Rom(RomType::C64_KERNAL)) std::memcpy(rev, &mem.rom[0xE4BC], 16);
    rev[16] = 0;
    
    return rev;
}

optional<RomType>
C64::romType(const fs::path &path)
{
    return RomFile::romType(path);
}

void
C64::loadRom(const fs::path &path)
{
    try {

        RomFile file(path);
        loadRom(file);

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Message { .type = Msg::ROM_LOADED, .value = -1 }, "", std::current_exception());
        throw;
    }
}

void
C64::loadRom(const fs::path &path, RomType type)
{
    try {

        RomFile file(path);

        if ((file.type() == FileType::BASIC_ROM  && type == RomType::C64_BASIC)  ||
            (file.type() == FileType::CHAR_ROM   && type == RomType::C64_CHAR)   ||
            (file.type() == FileType::KERNAL_ROM && type == RomType::C64_KERNAL) ||
            (file.type() == FileType::VC1541_ROM && type == RomType::C64_VC1541)) {

            loadRom(file);
            return;
        }

        throw IOError(IOError::FILE_TYPE_MISMATCH, path);

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Message { .type = Msg::ROM_LOADED, .value = i64(type) }, "", std::current_exception());
        throw;
    }
}

void
C64::loadRom(const RomFile &file)
{
    RomType type;

    switch (file.type()) {
            
        case FileType::BASIC_ROM:
            
            type = RomType::C64_BASIC;
            file.flash(mem.rom, 0xA000);
            logmsg(LOG_MEM, "Basic Rom flashed\n");
            logmsg(LOG_MEM, "hasMega65Rom() = %d\n", hasMega65Rom(RomType::C64_BASIC));
            logmsg(LOG_MEM, "mega65BasicRev() = %s\n", mega65BasicRev());
            break;
            
        case FileType::CHAR_ROM:
            
            type = RomType::C64_CHAR;
            file.flash(mem.rom, 0xD000);
            logmsg(LOG_MEM, "Character Rom flashed\n");
            break;
            
        case FileType::KERNAL_ROM:
            
            type = RomType::C64_KERNAL;
            file.flash(mem.rom, 0xE000);
            logmsg(LOG_MEM, "Kernal Rom flashed\n");
            logmsg(LOG_MEM, "hasMega65Rom() = %d\n", hasMega65Rom(RomType::C64_KERNAL));
            logmsg(LOG_MEM, "mega65KernalRev() = %s\n", mega65KernalRev());
            break;
            
        case FileType::VC1541_ROM:
            
            type = RomType::C64_VC1541;
            drive8.mem.loadRom(file.getData(), file.getSize());
            drive9.mem.loadRom(file.getData(), file.getSize());
            logmsg(LOG_MEM, "VC1541 Rom flashed\n");
            break;
            
        default:
            
            throw IOError(IOError::FILE_TYPE_MISMATCH);
    }

    // Inform the GUI
    msgQueue.put(Msg::ROM_LOADED, i64(type));
}

void
C64::deleteRom(RomType type)
{
    switch (type) {
            
        case RomType::C64_BASIC:
            
            memset(mem.rom + 0xA000, 0, 0x2000);
            break;
            
        case RomType::C64_CHAR:
            
            memset(mem.rom + 0xD000, 0, 0x1000);
            break;
            
        case RomType::C64_KERNAL:
            
            memset(mem.rom + 0xE000, 0, 0x2000);
            break;
            
        case RomType::C64_VC1541:
            
            drive8.mem.deleteRom();
            drive9.mem.deleteRom();
            break;
            
        default:
            fatalError;
    }
}

void 
C64::deleteRoms()
{
    deleteRom(RomType::C64_BASIC);
    deleteRom(RomType::C64_KERNAL);
    deleteRom(RomType::C64_CHAR);
    deleteRom(RomType::C64_VC1541);
}

void
C64::saveRom(RomType type, const fs::path &path)
{
    switch (type) {
            
        case RomType::C64_BASIC:

            if (hasRom(RomType::C64_BASIC)) {
                RomFile file(mem.rom + 0xA000, 0x2000);
                file.writeToFile(path);
            }
            break;

        case RomType::C64_CHAR:

            if (hasRom(RomType::C64_CHAR)) {
                RomFile file(mem.rom + 0xD000, 0x1000);
                file.writeToFile(path);
            }
            break;

        case RomType::C64_KERNAL:

            if (hasRom(RomType::C64_KERNAL)) {
                RomFile file(mem.rom + 0xE000, 0x2000);
                file.writeToFile(path);
            }
            break;

        case RomType::C64_VC1541:

            if (hasRom(RomType::C64_VC1541)) {
                drive8.mem.saveRom(path);
            }
            break;
            
        default:
            fatalError;
    }
}

fs::path
C64::romFileName(u32 crc)
{
    return fs::path("roms") / std::format("{:08x}.rom", crc);
}

fs::path
C64::locateRom(u32 crc) const
{
    // Look in the roms folder of the current search path
    auto path = host.makeAbsolute(romFileName(crc));
    if (fs::exists(path)) return path;

    // Look among the Roms located by the Rom manager
    auto &manager = retro::vault::RomManager::shared();
    if (auto found = manager.getRomCRC32(crc)) return *found;

    // Name the missing Rom as precisely as possible
    auto traits = manager.resolveCRC32(crc);
    auto name = std::format("CRC32 {:08X}", crc);
    throw CoreError(CoreError::ROM_NOT_FOUND, traits ? string(traits->title) + " (" + name + ")" : name);
}

void
C64::loadRomCRC32(u32 crc)
{
    loadRom(locateRom(crc));
}

void 
C64::installOpenRoms()
{
    installOpenRom(RomType::C64_BASIC);
    installOpenRom(RomType::C64_KERNAL);
    installOpenRom(RomType::C64_CHAR);
}

void
C64::installOpenRom(RomType type)
{
    switch (type) {
            
        case RomType::C64_BASIC:
            
            assert(sizeof(basic_generic) == 0x2000);
            memcpy(mem.rom + 0xA000, basic_generic, 0x2000);
            break;
            
        case RomType::C64_CHAR:
            
            assert(sizeof(chargen_openroms) == 0x1000);
            memcpy(mem.rom + 0xD000, chargen_openroms, 0x1000);
            break;
            
        case RomType::C64_KERNAL:
            
            assert(sizeof(kernel_generic) == 0x2000);
            memcpy(mem.rom + 0xE000, kernel_generic, 0x2000);
            break;
            
        default:
            fatalError;
    }

    // Inform the GUI
    msgQueue.put(Msg::ROM_LOADED, i64(type));
}

void
C64::flash(const fs::path &path, isize item)
{
    try {

        if (const auto *file = (AnyFile *)AnyFile::make(path)) {

            switch (file->type()) {

                case FileType::BASIC_ROM:
                case FileType::CHAR_ROM:
                case FileType::KERNAL_ROM:
                case FileType::VC1541_ROM:
                case FileType::SNAPSHOT:

                    flashNew(*file);
                    break;

                case FileType::T64:
                case FileType::P00:
                case FileType::PRG:

                    flashNew(*file, item);
                    break;

                default:
                    fatalError;
            }
        }

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Msg::FILE_FLASHED, std::current_exception());
        throw;
    }
}

void
C64::flashNew(const AnyFile &file)
{
    switch (file.type()) {
            
        case FileType::BASIC_ROM:
            file.flash(mem.rom, 0xA000);
            break;
            
        case FileType::CHAR_ROM:
            file.flash(mem.rom, 0xD000);
            break;
            
        case FileType::KERNAL_ROM:
            file.flash(mem.rom, 0xE000);
            break;
            
        case FileType::VC1541_ROM:
            drive8.mem.loadRom(dynamic_cast<const RomFile &>(file));
            drive9.mem.loadRom(dynamic_cast<const RomFile &>(file));
            break;
            
        case FileType::SNAPSHOT:
            loadSnapshot(dynamic_cast<const Snapshot &>(file));
            break;
            
        case FileType::T64:
        case FileType::P00:
        case FileType::PRG:
            
            flashNew(file, 0);
            break;
            
        default:
            fatalError;
    }
}

void
C64::flashNew(const AnyFile &file, isize nr)
{
    try {
        
        const AnyCollection &collection = dynamic_cast<const AnyCollection &>(file);
        auto addr = (u16)collection.itemLoadAddr(nr);
        auto size = collection.itemSize(nr);
        if (size <= 2) return;
        
        switch (collection.type()) {
                
            case FileType::T64:
            case FileType::P00:
            case FileType::PRG:
                
                // Flash data into memory
                size = std::min(size - 2, isize(0x10000 - addr));
                collection.copyItem(nr, mem.ram + addr, size, 2);
                
                // Rectify zero page
                mem.ram[0x2D] = LO_BYTE(addr + size);   // VARTAB (lo byte)
                mem.ram[0x2E] = HI_BYTE(addr + size);   // VARTAB (high byte)
                break;
                
            default:
                fatalError;
        }

        msgQueue.put(Msg::FILE_FLASHED);

    } catch (...) {

        throw IOError(IOError::FILE_TYPE_MISMATCH);
    }
}

void
C64::flash(const FileSystem &fs, isize nr)
{
    // Read directory
    auto dir = fs.readDir();
    
    // Only proceed if the requested file exists
    if (isize(dir.size()) < nr) throw retro::vault::FSError(retro::vault::FSError::FS_NOT_FOUND, "Directory is empty.");
    
    // Get the requested item
    Buffer<u8> buf; fs.extractData(dir[nr], buf);
    
    // Only proceed if the requested file contains data
    if (buf.size < 2) return;

    u16 addr = LO_HI(buf.ptr[0], buf.ptr[1]);
    u64 size = buf.size;
        
    // Flash data into memory
    size = std::min(size - 2, (u64)(0x10000 - addr));
    memcpy(mem.ram + addr, buf.ptr + 2, size);
    
    // Rectify zero page
    mem.ram[0x2D] = LO_BYTE(addr + size);   // VARTAB (lo byte)
    mem.ram[0x2E] = HI_BYTE(addr + size);   // VARTAB (high byte)
    
    msgQueue.put(Msg::FILE_FLASHED);
}

void
C64::setAlarmAbs(Cycle trigger, i64 payload)
{
    alarms.push_back(Alarm { trigger, payload });
    scheduleNextAlarm();
}

void
C64::setAlarmRel(Cycle trigger, i64 payload)
{
    alarms.push_back(Alarm { cpu.clock + trigger, payload });
    scheduleNextAlarm();
}

void
C64::processAlarmEvent()
{
    for (auto it = alarms.begin(); it != alarms.end(); ) {

        if (it->trigger <= cpu.clock) {
            msgQueue.put(Msg::ALARM, it->payload);
            it = alarms.erase(it);
        } else {
            it++;
        }
    }
    scheduleNextAlarm();
}

void
C64::scheduleNextAlarm()
{
    Cycle trigger = INT64_MAX;

    cancel<SLOT_ALA>();

    for(Alarm alarm : alarms) {

        if (alarm.trigger < trigger) {
            scheduleAbs<SLOT_ALA>(alarm.trigger, ALA_TRIGGER);
            trigger = alarm.trigger;
        }
    }
}

u32
C64::random()
{
    return random(u32(cpu.clock));
}

u32
C64::random(u32 seed)
{
    // Parameters for the Linear Congruential Generator (LCG)
    u64 a = 1664525;
    u64 c = 1013904223;
    u64 m = 1LL << 32;

    // Apply the LCG formula
    return u32((a * seed + c) % m);
}

}
