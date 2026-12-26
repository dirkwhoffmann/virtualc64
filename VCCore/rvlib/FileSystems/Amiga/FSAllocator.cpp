// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "rvconfig.h"
#include "FileSystems/Amiga/FileSystem.h"
#include "utl/support.h"
#include <bit>
#include <algorithm>

namespace retro::vault::amiga {

isize
FSAllocator::requiredDataBlocks(isize fileSize) const noexcept
{
    // Compute the capacity of a single data block
    isize numBytes = traits.bsize - (traits.ofs() ? 24 : 0);

    // Compute the required number of data blocks
    return (fileSize + numBytes - 1) / numBytes;
}

isize
FSAllocator::requiredFileListBlocks(isize fileSize) const noexcept
{
    // Compute the required number of data blocks
    isize numBlocks = requiredDataBlocks(fileSize);

    // Compute the number of data block references in a single block
    isize numRefs = (traits.bsize / 4) - 56;

    // Small files do not require any file list block
    if (numBlocks <= numRefs) return 0;

    // Compute the required number of additional file list blocks
    return (numBlocks - 1) / numRefs;
}

isize
FSAllocator::requiredBlocks(isize fileSize) const noexcept
{
    isize numDataBlocks = requiredDataBlocks(fileSize);
    isize numFileListBlocks = requiredFileListBlocks(fileSize);

    logmsg(LOG_FS, "Required file header blocks : %d\n",  1);
    logmsg(LOG_FS, "       Required data blocks : %td\n", numDataBlocks);
    logmsg(LOG_FS, "  Required file list blocks : %td\n", numFileListBlocks);

    return 1 + numDataBlocks + numFileListBlocks;
}

bool
FSAllocator::allocatable(isize count) const noexcept
{
    BlockNr i = ap;
    isize capacity = fs.blocks();

    while (count > 0) {

        if (isAvailable(i)) {
            if (--count == 0) break;
        }

        i = (i + 1) % capacity;
        if (i == ap) return false;
    }

    return true;
}

bool
FSAllocator::allocatable(isize bytes,
                         const std::vector<BlockNr> &listBlocks,
                         const std::vector<BlockNr> &dataBlocks) const noexcept
{
    auto missingList = requiredFileListBlocks(bytes) - isize(listBlocks.size());
    auto missingData = requiredDataBlocks(bytes) - isize(dataBlocks.size());

    return allocatable(std::max(isize(0), missingList) + std::max(isize(0), missingData));
}

BlockNr
FSAllocator::allocate()
{
    auto numBlocks = fs.blocks();
    BlockNr i = ap;

    while (!isAvailable(i)) {

        if ((i = (i + 1) % numBlocks) == ap) {

            logmsg(LOG_FS, "No more free blocks\n");
            throw FSError(FSError::FS_OUT_OF_SPACE);
        }
    }

    fs.fetch(i).mutate().init(FSBlockType::UNKNOWN);
    markAsAllocated(i);
    updateChecksum(i);
    ap = (i + 1) % numBlocks;
    return i;
}

void
FSAllocator::allocate(isize count, std::vector<BlockNr> &result, std::vector<BlockNr> prealloc)
{
    /* Allocate multiple blocks and return them in `result`.
     *
     * Parameters:
     *
     * count    – number of blocks to allocate
     * result   – vector to store the allocated blocks
     * prealloc – optional list of pre-allocated blocks. If not empty, these
     *            blocks are used first: the allocator moves blocks from
     *            `prealloc` into `result` until `prealloc` is empty.
     *            Remaining blocks (if any) are allocated normally.
     *
     * Notes:
     *
     * - The function does not modify `prealloc` outside of moving blocks.
     * - Guarantees that `result` contains exactly `count` blocks upon return.
     */

    // Blocks that are already part of 'result' have been marked before
    auto first = isize(result.size());

    // Step 1: Use pre-allocated blocks first
    while (!prealloc.empty() && count > 0) {

        result.push_back(prealloc.back());
        prealloc.pop_back();
        count--;
    }

    // Step 2: Allocate remaining blocks from free space
    BlockNr i = ap;
    while (count > 0) {

        if (isAvailable(i)) {

            fs.fetch(i).mutate().type = FSBlockType::UNKNOWN;
            result.push_back(i);
            count--;
        }

        // Move to the next block
        i = (i + 1) % fs.blocks();

        // Fail if we looped all the way and still need blocks
        if (i == ap && count > 0) {

            logmsg(LOG_FS, "No more free blocks\n");
            throw FSError(FSError::FS_OUT_OF_SPACE);
        }
    }

    // Step 3: Mark the new blocks as allocated
    for (isize j = first; j < isize(result.size()); j++) markAsAllocated(result[j]);

    // Step 4: Advance allocation pointer
    ap = i;
}

void
FSAllocator::deallocateBlock(BlockNr nr)
{
    fs.fetch(nr).mutate().init(FSBlockType::EMPTY);
    markAsFree(nr);
    updateChecksum(nr);
}

void
FSAllocator::deallocateBlocks(const std::vector<BlockNr> &nrs)
{
    for (BlockNr nr : nrs) { deallocateBlock(nr); }
}

void
FSAllocator::allocateFileBlocks(isize bytes,
                                std::vector<BlockNr> &listBlocks,
                                std::vector<BlockNr> &dataBlocks)
{
    /* This function takes a file size and two lists:

            listBlocks  – pre-allocated list blocks (extension blocks)
            dataBlocks  – pre-allocated data blocks

        It first determines how many blocks of each type are required to store
        a file of the given size. If the caller provided more blocks than needed,
        the surplus blocks are freed. If fewer blocks are provided, new blocks
        are allocated and appended to the respective lists.
    */

    auto freeSurplus = [&](std::vector<BlockNr> &blocks, usize count) {

        if (blocks.size() > count) {

            for (auto i = count; i < blocks.size(); i++) {
                deallocateBlock(blocks[i]);
            }
            blocks.resize(count);

        } else {

            blocks.reserve(count);
        }
    };

    usize dataBlocksNeeded = 0;
    auto ensureDataBlocks = [&](isize n) {

        dataBlocksNeeded += n;
        while (dataBlocks.size() < dataBlocksNeeded) allocate(1, dataBlocks);
    };

    usize listBlocksNeeded = 0;
    auto ensureListBlocks = [&](isize n) {

        listBlocksNeeded += n;
        while (listBlocks.size() < listBlocksNeeded) allocate(1, listBlocks);
    };

    isize numDataBlocks         = requiredDataBlocks(bytes);
    isize numListBlocks         = requiredFileListBlocks(bytes);
    isize refsPerBlock          = (traits.bsize / 4) - 56;
    isize refsInHeaderBlock     = std::min(numDataBlocks, refsPerBlock);
    isize refsInListBlocks      = numDataBlocks - refsInHeaderBlock;
    isize refsInLastListBlock   = refsInListBlocks - std::max(isize(0), numListBlocks - 1) * refsPerBlock;

    logmsg(LOG_FS, "                   Data bytes : %td\n", bytes);
    logmsg(LOG_FS, "         Required data blocks : %td\n", numDataBlocks);
    logmsg(LOG_FS, "         Required list blocks : %td\n", numListBlocks);
    logmsg(LOG_FS, "         References per block : %td\n", refsPerBlock);
    logmsg(LOG_FS, "   References in header block : %td\n", refsInHeaderBlock);
    logmsg(LOG_FS, "    References in list blocks : %td\n", refsInListBlocks);
    logmsg(LOG_FS, "References in last list block : %td\n", refsInLastListBlock);

    // Free the surplus list blocks
    freeSurplus(listBlocks, numListBlocks);
    freeSurplus(dataBlocks, numDataBlocks);

    // Make sure that the remaining blocks are not handed out again
    for (auto &it : listBlocks) markAsAllocated(it);
    for (auto &it : dataBlocks) markAsAllocated(it);

    if (traits.ofs()) {

        // Header block -> Data blocks -> List block -> Data blocks ... List block -> Data blocks
        ensureDataBlocks(refsInHeaderBlock);

        for (isize i = 0; i < numListBlocks; i++) {

            ensureListBlocks(1);
            ensureDataBlocks(i < numListBlocks - 1 ? refsPerBlock : refsInLastListBlock);
        }
    }

    if (traits.ffs()) {

        // Header block -> Data blocks -> All list block -> All remaining data blocks
        ensureDataBlocks(refsInHeaderBlock);
        ensureListBlocks(numListBlocks);
        ensureDataBlocks(refsInListBlocks);
    }

    // Rectify checksums
    for (auto &it : fs.getBmBlocks()) fs[it].mutate().updateChecksum();
    for (auto &it : fs.getBmExtBlocks()) fs[it].mutate().updateChecksum();
}

bool
FSAllocator::isUnallocated(BlockNr nr) const noexcept
{
    assert(isize(nr) < traits.blocks);

    // The first two blocks are always allocated and not part of the bitmap
    if (nr < 2) return false;

    // Locate the allocation bit in the bitmap block
    isize byte, bit;
    auto *bm = locateAllocationBit(nr, &byte, &bit);

    // Read the bit
    return bm ? GET_BIT(bm->data()[byte], bit) : false;
}

bool
FSAllocator::isAvailable(BlockNr nr) const noexcept
{
    return isUnallocated(nr) && (fs.isEmpty(nr) || isTrusted(nr));
}

bool
FSAllocator::isTrusted(BlockNr nr) const noexcept
{
    if (nr < 2 || isize(nr) >= traits.blocks) return false;

    // Check the validity flag
    auto *block = fs.tryFetch(fs.root(), FSBlockType::ROOT);
    if (!block || !block->hasValidBitmap()) return false;

    // Determine which bitmap block manages the allocation bit
    auto &bmBlocks = fs.getBmBlocks();
    isize bmNr = (nr - 2) / ((traits.bsize - 4) * 8);
    if (bmNr >= isize(bmBlocks.size())) return false;

    // Find the reference in the root block or in one of the extension blocks
    isize index = bmNr;
    while (index >= block->numBmBlockRefs()) {

        index -= block->numBmBlockRefs();
        block = fs.tryFetch(block->getNextBmExtBlockRef(), FSBlockType::BITMAP_EXT);
        if (!block) return false;
    }

    return block->getBmBlockRef(index) == bmBlocks[bmNr];
}

void
FSAllocator::updateChecksum(BlockNr nr)
{
    isize byte, bit;

    if (auto *bm = locateAllocationBit(nr, &byte, &bit)) bm->mutate().updateChecksum();
}

const FSBlock *
FSAllocator::locateAllocationBit(BlockNr nr, isize *byte, isize *bit) const noexcept
{
    assert(isize(nr) < traits.blocks);

    auto &bmBlocks = fs.getBmBlocks();

    // The first two blocks are always allocated and not part of the map
    if (nr < 2) return nullptr;
    nr -= 2;

    // Locate the bitmap block which stores the allocation bit
    isize bitsPerBlock = (traits.bsize - 4) * 8;
    isize bmNr = nr / bitsPerBlock;

    // Get the bitmap block
    if (bmNr >= (isize)bmBlocks.size()) {
        logmsg(LOG_FS, "Bitmap block index %td for block %td is out of range \n", bmNr, nr);
        return nullptr;
    }

    auto &bm = fs.fetch(bmBlocks[bmNr]);

    if (!bm.is(FSBlockType::BITMAP)) {
        logmsg(LOG_FS, "Failed to lookup allocation bit for block %td (%td)\n", nr, bmNr);
        return nullptr;
    }

    // Locate the byte position
    nr = nr % bitsPerBlock;
    isize rByte = allocationByte(nr / 8);
    assert(rByte >= 4 && rByte < traits.bsize);

    *byte = rByte;
    *bit = nr % 8;

    return &bm;
}

isize
FSAllocator::allocationByte(isize nr) noexcept
{
    // Rectify the ordering (the bits are stored as big endian long words)
    switch (nr % 4) {
        case 0: nr += 3; break;
        case 1: nr += 1; break;
        case 2: nr -= 1; break;
        case 3: nr -= 3; break;
    }

    // Skip the checksum, which occupies the first four bytes
    return nr + 4;
}

isize
FSAllocator::numUnallocated() const noexcept
{
    isize result = 0;
    for (auto &it : readBitmap()) result += std::popcount(it);

    if CONSTEXPR (FS_VERIFY) {

        isize count = 0;
        for (isize i = 0; i < fs.blocks(); i++) { if (isUnallocated(BlockNr(i))) count++; }
        logmsg(LOG_FS, "Unallocated blocks: Fast code: %td Slow code: %td\n", result, count);
        assert(count == result);
    }

    return result;
}

isize
FSAllocator::numAllocated() const noexcept
{
    return fs.blocks() - numUnallocated();
}

std::vector<u32>
FSAllocator::readBitmap() const
{
    if (!fs.isFormatted()) return {};

    auto longwords = ((fs.blocks() - 2) + 31) / 32;
    std::vector<u32> result;
    result.reserve(longwords);

    // Iterate through all bitmap blocks
    isize j = 0;
    for (auto &it : fs.getBmBlocks()) {

        if (auto *bm = fs.tryFetch(it, FSBlockType::BITMAP)) {

            auto *data = bm->data();
            for (isize i = 4; i < traits.bsize; i += 4) {

                if (j == longwords) break;
                result.push_back(HI_HI_LO_LO(data[i], data[i+1], data[i+2], data[i+3]));
                j++;
            }
        }
    }

    // Zero out the superfluous bits in the last word
    if (auto bits = (fs.blocks() - 2) % 32; bits && !result.empty()) {
        result.back() &= (1 << bits) - 1;
    }

    return result;
}

void
FSAllocator::setAllocBit(BlockNr nr, bool value)
{
    isize byte, bit;
    
    if (auto *bm = locateAllocationBit(nr, &byte, &bit)) {

        auto *data = bm->mutate().data();
        REPLACE_BIT(data[byte], bit, value);
    }
}

void
FSAllocator::setAllocBits(BlockNr from, BlockNr to, bool value)
{
    auto &bmBlocks = fs.getBmBlocks();
    const isize bitsPerBlock = (traits.bsize - 4) * 8;

    /* The first two blocks are always allocated and not part of the map, so
     * the range is shifted down by two, exactly as a single lookup shifts a
     * block number (see locateAllocationBit).
     */
    const isize first = std::max(isize(from), isize(2)) - 2;
    const isize last = std::min(isize(to), traits.blocks - 1) - 2;

    if (last < first) return;

    for (isize i = first / bitsPerBlock; i <= last / bitsPerBlock; i++) {

        if (i >= isize(bmBlocks.size())) {

            logmsg(LOG_FS, "Bitmap block index %td is out of range\n", i);
            return;
        }

        auto &bm = fs.fetch(bmBlocks[i]);

        if (!bm.is(FSBlockType::BITMAP)) {

            logmsg(LOG_FS, "Failed to lookup allocation bits in block %td\n", i);
            continue;
        }

        // The part of the range this bitmap block holds, in its own numbering
        const isize base = i * bitsPerBlock;
        const isize lo = std::max(first, base) - base;
        const isize hi = std::min(last, base + bitsPerBlock - 1) - base;

        auto *data = bm.mutate().data();

        for (isize byte = lo / 8; byte <= hi / 8; byte++) {

            // Which bits of this byte the range covers. All of them, save at
            // the two ends, which is what makes this worth doing.
            const isize lsb = std::max(lo - byte * 8, isize(0));
            const isize msb = std::min(hi - byte * 8, isize(7));
            const u8 mask = u8(((1 << (msb - lsb + 1)) - 1) << lsb);

            auto &b = data[allocationByte(byte)];
            b = value ? u8(b | mask) : u8(b & ~mask);
        }
    }
}

}
