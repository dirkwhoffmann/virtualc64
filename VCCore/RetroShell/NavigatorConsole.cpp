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
#include "Console.h"
#include "RSError.h"
#include "Emulator.h"
#include "Codecs.h"
#include "utl/chrono.h"
#include "utl/support.h"
#include "utl/io.h"
#include <climits>
#include <format>
#include <regex>

namespace vc64 {

using retro::vault::DeviceError;
using retro::vault::FSError;
using retro::vault::cbm::FSFormat;
using retro::vault::cbm::FSPattern;
using retro::vault::cbm::PETName;
using retro::vault::TSLink;

string
Console::navPrompt()
{
    std::stringstream ss;

    if (cbmFs) {

        ss << "[" << std::to_string(cb);

        if (auto ts = cbmFs->getTraits().tsLink(cb))
            ss << " (" << std::to_string(ts->t) << ":" << std::to_string(ts->s) << ")";

        ss << "]";

        auto fsName = cbmFs->stat().name;
        if (!fsName.empty()) ss << " " << fsName << ":";
    }

    ss << "> ";

    return ss.str();
}

void
Console::navAutoComplete(Tokens &argv)
{
    // Only proceed if there is anything to complete
    if (argv.empty()) return;

    if (auto [cmd, remaining] = seekCommand(argv); remaining.size() > 0) {

        // First, try to auto-complete the last token with a command name
        if (remaining.size() != 1 || !cmd->autoComplete(argv.back())) {

            // If that didn't work, try to auto-complete with a file name
            try {

                auto prefix = navAutoCompleteFilename(argv.back(), cmd->flags);
                if (prefix.size() > argv.back().size()) argv.back() = prefix;

            } catch (...) { }
        }
    }
}

string
Console::navAutoCompleteFilename(const string &input, usize flags) const
{
    try {

        navRequireFormattedFS();

        // Find matching items
        auto matches = cbmFs->searchDir(FSPattern(input + "*"));

        if (!matches.empty()) {

            // Extract names
            std::vector<string> names;
            for (auto &it : matches) names.push_back(it.getName().str());

            // Auto-complete all common characters
            return utl::commonPrefix(names, false);
        }

    } catch (...) { }

    return input;
}

void
Console::navHelp(std::ostream &os, const string &argv, isize tabs)
{
    try {

        auto [cmd, args] = seekCommand(argv);

        // Determine the kind of help to display
        bool displayFiles = cbmFs && cbmFs->isFormatted() && cmd && cmd->callback && (cmd->flags & rs::ac);
        bool displayCmds  = true;

        if (displayCmds) {

            // Display the standard command help
            defaultHelp(os, argv, tabs);
        }

        if (displayFiles) {

            // Find matching items
            auto pattern = FSPattern(args.empty() ? "*" : args.back() + "*");
            auto matches = cbmFs->searchDir(pattern);

            // Extract names
            std::vector<string> names;
            for (auto &it : matches) names.push_back(it.getName().str());

            // Sort
            auto ciLess = [](const std::string &a, const std::string &b) {
                return std::lexicographical_compare(
                                                    a.begin(), a.end(),
                                                    b.begin(), b.end(),
                                                    [](unsigned char x, unsigned char y) {
                                                        return std::tolower(x) < std::tolower(y);
                                                    }
                                                    );
            };
            std::sort(names.begin(), names.end(), ciLess);

            if (!matches.empty()) {

                os << std::endl;
                Formatter::printTable(os, names, {
                    .columns = {
                        { .align = 'l', .width = 35 },
                        { .align = 'l', .width = 35 }
                    },
                        .layout = Formatter::Layout::RowMajor,
                        .inset  = string(7, ' ')
                });
            }
        }
    }
    catch (...) { }
}

BlockNr
Console::navParseBlock(const std::string &argv)
{
    if (auto pos = argv.find(':'); pos != std::string::npos) {

        // TS syntax (track:sector)
        auto lhs = argv.substr(0, pos);
        auto rhs = argv.substr(pos + 1);

        if (lhs.empty() || rhs.empty())
            throw CoreError(CoreError::OPT_INV_ARG, argv);

        auto t = parseNum(lhs);
        auto s = parseNum(rhs);

        if (auto nr = cbmFs->getTraits().blockNr(TSLink{t,s}))
            return *nr;

    } else {

        // Block syntax (single number)
        BlockNr nr = parseNum(argv);

        if (cbmFs->tryFetch(nr))
            return nr;
    }

    throw CoreError(CoreError::OPT_INV_ARG,
                    "0..." + std::to_string(cbmFs->blocks() - 1));
}

BlockNr
Console::navParseBlock(const Arguments &argv, const string &token, BlockNr fallback)
{
    auto nr = argv.contains(token) ? BlockNr(navParseBlock(argv.at(token))) : fallback;

    if (!cbmFs->tryFetch(nr)) {
        throw CoreError(CoreError::OPT_INV_ARG, "0..." + std::to_string(cbmFs->blocks() - 1));
    }
    return nr;
}

BlockNr
Console::navParseBlock(const Arguments &argv, const string &token)
{
    return navParseBlock(argv, token, cb);
}

BlockNr
Console::navParseFile(const string &arg)
{
    return cbmFs->seek(arg);
}

BlockNr
Console::navParseFile(const Arguments &argv, const string &token)
{
    assert(argv.contains(token));
    return navParseFile(argv.at(token));
}

BlockNr
Console::navParseFile(const Arguments &argv, const string &token, BlockNr fallback)
{
    return argv.contains(token) ? navParseFile(argv, token) : fallback;
}

BlockNr
Console::navParseFileOrBlock(const string &arg)
{
    try { return navParseFile(arg); } catch (...) { return navParseBlock(arg); }
}

BlockNr
Console::navParseFileOrBlock(const Arguments &argv, const string &token)
{
    assert(argv.contains(token));
    return navParseFileOrBlock(argv.at(token));
}

BlockNr
Console::navParseFileOrBlock(const Arguments &argv, const string &token, BlockNr fallback)
{
    return argv.contains(token) ? navParseFileOrBlock(argv, token) : fallback;
}

void
Console::navImport(Drive &drive)
{
    if (!drive.hasDisk()) throw DeviceError(DeviceError::DSK_MISSING);

    // Create the new file system first, so that a failure keeps the old one
    auto img = Codec::makeD64(drive);
    auto vol = make_unique<Volume>(*img);
    auto fs  = make_unique<FileSystem>(*vol);

    // Replace the old file system from top to bottom
    cbmFs  = nullptr;
    cbmVol = nullptr;
    d64    = std::move(img);
    cbmVol = std::move(vol);
    cbmFs  = std::move(fs);

    // Select the BAM as current working block
    cb = cbmFs->bam();
}

void
Console::navImport(const fs::path &path)
{
    navRequireFormattedFS();

    if (!fs::exists(path)) throw IOError(IOError::FILE_NOT_FOUND, path);
    cbmFs->importer.import(path);
}

void
Console::navExport(Drive &drive)
{
    navRequireFormattedFS();

    D64File img(cbmFs->getTraits().bytes);
    cbmFs->exporter.exportVolume(img);
    drive.insertDisk(make_unique<FloppyDisk>(img));
}

void
Console::navRequireFS() const
{
    if (!cbmFs) throw RSError(RSError::GENERIC, "No file system present");
}

void
Console::navRequireFormattedFS() const
{
    navRequireFS();
    cbmFs->require.isFormatted();
}

std::pair<DumpOpt,DumpFmt>
Console::navParseDumpOpts(const Arguments &argv)
{
    DumpOpt opt; DumpFmt fmt;

    auto a = argv.contains("a");
    auto o = argv.contains("o");
    auto d = argv.contains("d");
    auto w = argv.contains("w");
    auto l = argv.contains("l");
    auto size = l ? 'l' : w ? 'w' : 'b';
    auto columns = l ? 4 : w ? 8 : 16;

    if ((int)a + (int)o + (int)d > 1) {
        throw RSError(RSError::GENERIC, "Flags -a, -o, -d are mutually exclusive");
    }
    if ((int)a + (int)w + (int)l > 1) {
        throw RSError(RSError::GENERIC, "Flags -a, -w, -l are mutually exclusive");
    }
    if (o) {

        opt = { .base = 8 };
        fmt = { .size = size, .columns = columns, .offset = 0, .ascii = true };

    } else if (d) {

        opt = { .base = 10 };
        fmt = { .size = size, .columns = columns, .offset = 0, .ascii = true };

    } else if (a) {

        opt = { .base = 0 };
        fmt = { .size = 0, .columns = 64, .offset = 0, .ascii = true };

    } else {

        opt = { .base = 16 };
        fmt = { .size = size, .columns = columns, .offset = 0, .ascii = true };
    }

    return { opt, fmt };
}

void
Console::initNavigatorCommands(RSCommand &root)
{
    std::vector<string> help;

    //
    // Empty command
    //

    root.add({

        .tokens = { "return" },
        .chelp  = { "Print status information" },
        .flags  = rs::hidden,
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            if (cbmFs) {

                cbmFs->dumpStatfs(os);

            } else {

                os << "    No file system present.\n";
                os << "    Use the 'import' command to load one.";
            }
        }
    });


    //
    // Creating
    //

    RSCommand::currentGroup = "Create";

    root.add({

        .tokens = { "format" },
        .chelp  = { "Format the file system" },
        .args   = {
            { .name = { "dos", "File system type" }, .key = "{ CBM }" },
            { .name = { "name", "File system name" }, .flags = rs::opt },
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFS();

                // Determine the DOS type
                auto type = FSFormat::NODOS;
                auto dos = utl::uppercased(args.at("dos"));
                if (dos == "CBM") type = FSFormat::CBM;

                if (type == FSFormat::NODOS)
                    throw RSError(RSError::GENERIC, "Expected values: CBM");

                // Format the device
                auto name = args.contains("name") ? args.at("name") : "New Disk";
                cbmFs->format(type);
                cbmFs->setName(PETName<16>(name));
                cbmFs->dumpStatfs(os);
            }
    });

    root.add({

        .tokens = { "flush" },
        .chelp  = { "Flush the file system cache" },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            navRequireFS();
            cbmFs->flush();
        }
    });

    root.add({

        .tokens = { "import" },
        .ghelp  = { "Import files" },
        .chelp  = { "Import a file or a folder from the host file system" },
        .args   = {
            { .name = { "path", "Host file system directory" } },
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navImport(host.makeAbsolute(args.at("path")));
            }
    });

    root.add({

        .tokens = { "import", "drive[n]" },
        .ghelp  = { "Import file system from floppy drive n" },
        .chelp  = { "import { drive8 | drive9 }" }
    });

    for (isize i = 8; i <= 9; i++) {

        root.add({

            .tokens = { "import", "drive" + std::to_string(i) },
            .chelp  = { "Import file system from floppy drive " + std::to_string(i) },
            .flags  = rs::shadowed,
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navImport(values[0] == 9 ? drive9 : drive8);
                cbmFs->dumpStatfs(os);

            }, .payload = {i}
        });
    }

    root.add({

        .tokens = { "import", "block" },
        .chelp  = { "Import a block from a file" },
        .args   = {
            { .name = { "path", "File path" } },
            { .name = { "nr", "Block number" }, .flags = rs::opt }
        },
            .func   = [&] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFS();

                auto path = host.makeAbsolute(args.at("path"));
                auto nr = navParseBlock(args, "nr", cb);

                cbmFs->importer.importBlock(nr, path);
            }
    });

    root.add({

        .tokens = { "export" },
        .ghelp  = { "Export files or blocks" },
        .chelp  = { "Export a file or directory to the host file system" },
        .flags  = rs::ac,
        .args   = {
            { .name = { "pattern", "File name pattern" } },
            { .name = { "path", "Host file system location" } }
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();

                auto path = host.makeAbsolute(args.at("path"));
                auto pattern = FSPattern(args.at("pattern"));
                cbmFs->exporter.exportFiles(pattern, path);
            }
    });

    root.add({

        .tokens = { "export", "drive[n]" },
        .ghelp  = { "Export the file system to floppy drive n" },
        .chelp  = { "export { drive8 | drive9 }" }
    });

    for (isize i = 8; i <= 9; i++) {

        root.add({

            .tokens = { "export", "drive" + std::to_string(i) },
            .chelp  = { "Export the file system to floppy drive " + std::to_string(i) },
            .flags  = rs::shadowed,
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();

                navExport(values[0] == 9 ? drive9 : drive8);

            }, .payload = {i}
        });
    }

    root.add({

        .tokens = { "export", "block" },
        .chelp  = { "Export a block to a file" },
        .args   = {
            { .name = { "path", "File path" } },
            { .name = { "nr", "Block number" }, .flags = rs::opt }
        },
            .func   = [&] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();

                auto nr = navParseBlock(args, "nr", cb);

                auto path = host.makeAbsolute(args.at("path"));
                cbmFs->exporter.exportBlock(nr, path);
            }
    });

    //
    // Inspecting
    //

    RSCommand::currentGroup = "Inspect";

    root.add({

        .tokens = { "dir" },
        .chelp  = { "Display a sorted list of the files in a directory" },
        .args   = { },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            navRequireFormattedFS();

            // Read directory
            auto dir = cbmFs->readDir();

            // Print items
            std::stringstream ss;

            for (auto &it : dir) {

                auto name = "\"" + it.getName().str() + "\"";
                auto size = it.getFileSize();
                auto type = it.typeString();

                if (!it.empty())
                    ss << std::format("{:<5} {:<16} {}\n", size, name, type);
            }

            os << ss.str();
        }
    });

    root.add({

        .tokens = { "statfs" },
        .chelp  = { "Print a file system summary" },
        .args   = {
            { .name = { "b", "Inspect the block storage" }, .flags = rs::flag },
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFS();

                if (args.contains("b")) {
                    cbmFs->dumpBlocks(os);
                } else {
                    cbmFs->dumpStatfs(os);
                }

            }
    });

    root.add({

        .tokens = { "stat" },
        .chelp  = { "Inform about a file or block" },
        .args   = {
            { .name = { "file", "File name or block number" }, .flags = rs::opt }
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();

                auto block = navParseFileOrBlock(args, "file", cb);
                cbmFs->doctor.dump(block, os);
            }
    });

    root.add({

        .tokens = { "block" },
        .chelp  = { "Dump the contents of a block" },
        .args   = {
            { .name = { "nr", "Block number" }, .flags = rs::opt },
            { .name = { "a", "Output in ASCII, only" }, .flags = rs::flag },
            { .name = { "o", "Output numbers in octal" }, .flags = rs::flag },
            { .name = { "d", "Output numbers in decimal" }, .flags = rs::flag },
            { .name = { "w", "Print in word format" }, .flags = rs::flag },
            { .name = { "l", "Print in long word format" }, .flags = rs::flag },
            { .name = { "t", "Display the last part" }, .flags = rs::flag },
            { .name = { "lines", "Number of displayed rows" }, .flags = rs::keyval|rs::opt },
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();

                auto nr    = navParseBlock(args, "nr", cb);
                auto opt   = navParseDumpOpts(args);
                auto lines = args.contains("lines") ? parseNum(args.at("lines")) : LONG_MAX;
                auto t     = args.contains("t");

                std::stringstream ss;
                cbmFs->fetch(nr).dump(ss, opt.first, opt.second);

                t ? tail(ss, os, lines) : head(ss, os, lines);
            }
    });

    root.add({

        .tokens = { "type" },
        .chelp  = { "Print the contents of a file" },
        .flags  = rs::ac,
        .args   = {
            { .name = { "file", "File name" } }
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();
                auto file = navParseFile(args, "file");

                Buffer<u8> buffer;
                cbmFs->extractData(file, buffer);
                buffer.txtDump(os);
            }
    });

    root.add({

        .tokens = { "dump" },
        .chelp  = { "Dump the contents of a file" },
        .flags  = rs::ac,
        .args   = {
            { .name = { "file", "File name" } },
            { .name = { "a", "Output in ASCII, only" }, .flags = rs::flag },
            { .name = { "o", "Output numbers in octal" }, .flags = rs::flag },
            { .name = { "d", "Output numbers in decimal" }, .flags = rs::flag },
            { .name = { "w", "Print in word format" }, .flags = rs::flag },
            { .name = { "l", "Print in long word format" }, .flags = rs::flag },
            { .name = { "t", "Display the last part" }, .flags = rs::flag },
            { .name = { "lines", "Number of displayed rows" }, .flags = rs::keyval|rs::opt },
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();
                auto file  = navParseFile(args, "file");
                auto opt   = navParseDumpOpts(args);
                auto lines = args.contains("lines") ? parseNum(args.at("lines")) : LONG_MAX;
                auto t     = args.contains("t");

                Buffer<u8> buffer;
                cbmFs->extractData(file, buffer);
                std::stringstream ss;
                buffer.dump(ss, opt.first, opt.second);
                t ? tail(ss, os, lines) : head(ss, os, lines);
            }
    });

    root.add({

        .tokens = { "xray" },
        .ghelp  = { "Examines the file system integrity" },
        .chelp  = { "Inspects the entire file system or a single block" },
        .flags  = rs::ac,
        .args   = {
            { .name = { "s", "Strict checking" }, .flags = rs::flag },
            { .name = { "v", "Verbose output" }, .flags = rs::flag },
            { .name = { "r", "Rectify errors" }, .flags = rs::flag },
            { .name = { "nr", "Block number" }, .flags = rs::opt }
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();

                bool strict = args.contains("s");

                if (args.contains("nr")) {

                    auto nr = navParseBlock(args, "nr");

                    if (args.contains("r")) cbmFs->doctor.rectify(nr, strict);
                    if (auto errors = cbmFs->doctor.xray(nr, strict, os); !errors) {
                        os << "No findings." << std::endl;
                    }

                } else {

                    if (args.contains("r")) cbmFs->doctor.rectify(strict);
                    if (auto errors = cbmFs->doctor.xray(strict, os, args.contains("v")); !errors) {
                        os << "No findings." << std::endl;
                    }
                }
            }
    });

    root.add({

        .tokens = { "xray", "bitmap" },
        .chelp  = { "Inspects the block allocation map" },
        .args   = {
            { .name = { "r", "Rectify errors" }, .flags = rs::flag }
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();

                if (args.contains("r")) cbmFs->doctor.rectifyBitmap();
                if (auto errors = cbmFs->doctor.xrayBitmap(os); !errors) {
                    os << "No findings." << std::endl;
                }
            }
    });


    //
    // Navigating
    //

    RSCommand::currentGroup = "Navigate";

    root.add({

        .tokens = { "select" },
        .chelp  = { "Selects the current working block" },
        .flags  = rs::ac,
        .args   = {
            { .name = { "file", "File name or block number" } }
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();

                cb = navParseFileOrBlock(args, "file");
            }
    });

    root.add({

        .tokens = { "next" },
        .chelp  = { "Take the TS link to the next block" },
        .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

            navRequireFormattedFS();

            auto ts = cbmFs->fetch(cb).tsLink();
            if (auto b = cbmFs->getTraits().blockNr(ts)) {
                cb = *b;
            }
        }
    });


    //
    // Modifying
    //

    RSCommand::currentGroup = "Modify";

    root.add({

        .tokens = { "rename" },
        .chelp  = { "Renames a file" },
        .flags  = rs::ac,
        .args   = {
            { .name = { "source", "Old file name" } },
            { .name = { "target", "New file name" } },
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();

                auto oldName = PETName<16>(args.at("source"));
                auto newName = PETName<16>(args.at("target"));

                // Make sure the source file exists
                if (!cbmFs->trySeek(oldName))
                    throw FSError(FSError::FS_NOT_FOUND, oldName.str());

                // Make sure the target file does not exist
                if (cbmFs->trySeek(newName))
                    throw FSError(FSError::FS_EXISTS, newName.str());

                cbmFs->rename(oldName, newName);
            }
    });

    root.add({

        .tokens = { "delete" },
        .chelp  = { "Deletes a file" },
        .flags  = rs::ac,
        .args   = {
            { .name = { "path", "File to delete" } },
        },
            .func   = [this] (std::ostream &os, const Arguments &args, const std::vector<isize> &values) {

                navRequireFormattedFS();

                auto &path = cbmFs->fetch(navParseFile(args, "path"));
                cbmFs->rm(path.nr);
            }
    });
}

}

