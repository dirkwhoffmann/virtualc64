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

/* Records the audio output of the core, to verify that a change to the audio
 * code does not alter it:
 *
 *     VC64AudioCompare <folder> <basic> <kernal> <chargen> <cartridge> ... (before the change, into "before")
 *     VC64AudioCompare <folder> <basic> <kernal> <chargen> <cartridge> ... (after the change, into "after")
 *     diff before/hashes.txt after/hashes.txt
 *
 * The ROMs and cartridges are not part of the repository.
 *
 * Both runs must use the same build type and the same compiler.
 */

#include "vcconfig.h"
#include "VirtualC64.h"
#include "Emulator.h"
#include "AudioRecorder.h"

using namespace vc64;

int main(int argc, char **argv)
{
    if (argc < 6) { printf("Skipped. Usage: %s <folder> <basic> <kernal> <chargen> <cartridge> ...\n", argv[0]); return 0; }

    AudioRecorder rec(argv[1]);

    for (int sids = 1; sids <= 4; sids += 3) for (int media = 5; media < argc; media++) {

        Emulator emu; emu.initialize();
        emu.set(Opt::HOST_SAMPLE_RATE, 48000);
        emu.set(Opt::AUD_ASR, 0);
        for (int i = 1; i < sids; i++) emu.set(Opt::SID_ENABLE, 1, { i });
        emu.set(Opt::AUD_PAN0, 50);
        emu.set(Opt::AUD_PAN1, 350);
        emu.set(Opt::AUD_PAN2, 100);
        emu.set(Opt::AUD_VOL3, 60);
        for (int i = 2; i < 5; i++) emu.main.loadRom(std::filesystem::path(argv[i]));
        emu.main.expansionport.attachCartridge(std::filesystem::path(argv[media]), false);
        emu.main.powerOn(); emu.state = ExecState::RUNNING; emu.main.run();

        rec.frames(emu, 400);
        emu.set(Opt::AUD_VOL_L, 90); rec.frames(emu, 60);
        emu.main.unfocus(); rec.frames(emu, 90);
        emu.main.focus(); rec.frames(emu, 90);
        emu.main.warpOn(); rec.frames(emu, 30);
        emu.main.warpOff(); rec.frames(emu, 90);
        rec.save("c64-" + std::to_string(media - 5) + "-sid" + std::to_string(sids));
    }
    return 0;
}
