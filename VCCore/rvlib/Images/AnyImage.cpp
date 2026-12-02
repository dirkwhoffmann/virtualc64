// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "rvconfig.h"
#include "Images/AnyImage.h"
#include "Images/DiskImage.h"
#include "Images/Capsule/CapsuleFile.h"
#include "utl/io.h"

namespace retro::vault {

/* Capsules are probed first.
 *
 * Not for precedence -- no disk format claims a '.capsule', since every one of
 * them tests its own suffix before anything else -- but because a capsule is the
 * only image that IS a *directory*, and the disk probes go on to size and read
 * the path as a regular file. Asking the cheapest and most specific question
 * first keeps a folder from ever reaching them.
 */
optional<ImageInfo>
AnyImage::about(const fs::path& url)
{
    if (auto info = CapsuleFile::about(url)) return info;
    if (auto info = DiskImage::about(url)) return info;
    return {};
}

/* Note that this can throw rather than answer nullptr, and deliberately so.
 * CapsuleFile::about accepts a '.capsule' on its suffix alone (reading the
 * manifest to answer "what is this" is what about() exists to avoid), so a
 * corrupt machine is only diagnosed when the constructor reads its manifest.
 * Letting VM_NO_MANIFEST out beats reporting a broken machine as an unknown
 * file type.
 * DiskImage::tryMake behaves the same way -- HDFFile::about throws on a .hdf
 * of the wrong size.
 */
utl::Compressor
AnyImage::compressorFor(const fs::path& path) noexcept
{
    auto suffix = utl::lowercased(path.extension().string());

    return suffix == ".adz" || suffix == ".hdz" ? utl::Compressor::GZIP : utl::Compressor::NONE;
}

std::unique_ptr<AnyImage>
AnyImage::tryMake(const fs::path& path)
{
    if (CapsuleFile::about(path).has_value()) return std::make_unique<CapsuleFile>(path);
    if (auto img = DiskImage::tryMake(path)) return img;
    return nullptr;
}

std::unique_ptr<AnyImage>
AnyImage::make(const fs::path& path)
{
    if (auto img = tryMake(path)) return img;
    throw utl::IOError(utl::IOError::FILE_TYPE_UNSUPPORTED);
}

}
