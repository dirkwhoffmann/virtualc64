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
#include "Defaults.h"
#include "C64.h"

namespace vc64 {

void
Defaults::registerFallbacks()
{
    registerFallback(Opt::HOST_REFRESH_RATE,         60);
    registerFallback(Opt::HOST_SAMPLE_RATE,          44100);
    registerFallback(Opt::HOST_TEX_FORMAT,           (i64)TexFormat::RGBA);
    registerFallback(Opt::HOST_FRAMEBUF_WIDTH,       0);
    registerFallback(Opt::HOST_FRAMEBUF_HEIGHT,      0);

    registerFallback(Opt::C64_WARP_BOOT,             0);
    registerFallback(Opt::C64_WARP_MODE,             (i64)Warp::NEVER);
    registerFallback(Opt::C64_VSYNC,                 false);
    registerFallback(Opt::C64_SPEED_BOOST,           100);
    registerFallback(Opt::C64_RUN_AHEAD,             0);

    registerFallback(Opt::DASM_NUMBERS,              (i64)DasmNumbers::HEX0);

    registerFallback(Opt::POWER_GRID,                (i64)PowerGrid::STABLE_50HZ);

    registerFallback(Opt::GLUE_LOGIC,                (i64)GlueLogic::DISCRETE);

    registerFallback(Opt::CIA_REVISION,              (i64)CIARev::MOS_6526);
    registerFallback(Opt::CIA_TIMER_B_BUG,           true);
    registerFallback(Opt::CIA_IDLE_SLEEP,            true);

    registerFallback(Opt::VICII_REVISION,            (i64)VICIIRev::PAL_8565);
    registerFallback(Opt::VICII_POWER_SAVE,          true);
    registerFallback(Opt::VICII_GRAY_DOT_BUG,        true);
    registerFallback(Opt::VICII_HIDE_SPRITES,        false);
    registerFallback(Opt::VICII_SB_COLLISIONS,       true);
    registerFallback(Opt::VICII_SS_COLLISIONS,       true);
    registerFallback(Opt::VICII_CUT_LAYERS,          0xFF);

    registerFallback(Opt::XRAY_MODE,                 (i64)XRayMode::XRAY_NONE);
    registerFallback(Opt::XRAY_OVERLAY,              false);
    registerFallback(Opt::XRAY_OVERLAY_STYLE,        (i64)DmaDisplayMode::FG_LAYER);
    registerFallback(Opt::XRAY_OVERLAY_OPACITY,      0x80);
    registerFallback(Opt::XRAY_DMA_CHANNEL0,         true);
    registerFallback(Opt::XRAY_DMA_CHANNEL1,         true);
    registerFallback(Opt::XRAY_DMA_CHANNEL2,         true);
    registerFallback(Opt::XRAY_DMA_CHANNEL3,         true);
    registerFallback(Opt::XRAY_DMA_CHANNEL4,         true);
    registerFallback(Opt::XRAY_DMA_CHANNEL5,         true);
    registerFallback(Opt::XRAY_COLOR0,               GpuColor<TexelFormat::ABGR>(0xFF, 0x00, 0x00).rawValue);
    registerFallback(Opt::XRAY_COLOR1,               GpuColor<TexelFormat::ABGR>(0xFF, 0xC0, 0x00).rawValue);
    registerFallback(Opt::XRAY_COLOR2,               GpuColor<TexelFormat::ABGR>(0xFF, 0xFF, 0x00).rawValue);
    registerFallback(Opt::XRAY_COLOR3,               GpuColor<TexelFormat::ABGR>(0x00, 0xFF, 0xFF).rawValue);
    registerFallback(Opt::XRAY_COLOR4,               GpuColor<TexelFormat::ABGR>(0x00, 0xFF, 0x00).rawValue);
    registerFallback(Opt::XRAY_COLOR5,               GpuColor<TexelFormat::ABGR>(0x00, 0x80, 0xFF).rawValue);
    registerFallback(Opt::XRAY_COLOR6,               GpuColor<TexelFormat::ABGR>(0xFF, 0x00, 0xFF).rawValue);
    registerFallback(Opt::XRAY_COLOR7,               GpuColor<TexelFormat::ABGR>(0xFF, 0xFF, 0xFF).rawValue);
    registerFallback(Opt::XRAY_COLOR8,               GpuColor<TexelFormat::ABGR>(0x80, 0x40, 0xFF).rawValue);
    registerFallback(Opt::XRAY_COLOR9,               GpuColor<TexelFormat::ABGR>(0x00, 0x40, 0xFF).rawValue);
    registerFallback(Opt::XRAY_COLOR10,              GpuColor<TexelFormat::ABGR>(0xFF, 0x80, 0x80).rawValue);
    registerFallback(Opt::XRAY_COMPOSITOR,           (i64)XRayCompositor::GPU);

    registerFallback(Opt::EXP_REU_SPEED,             1);

    registerFallback(Opt::USR_DEVICE,                (i64)UserPortDevice::RS232);

    registerFallback(Opt::VID_WHITE_NOISE,           true);

    registerFallback(Opt::MON_PALETTE,               (i64)Palette::COLOR);
    registerFallback(Opt::MON_BRIGHTNESS,            50);
    registerFallback(Opt::MON_CONTRAST,              100);
    registerFallback(Opt::MON_SATURATION,            50);
    registerFallback(Opt::MON_HCENTER,               0);
    registerFallback(Opt::MON_VCENTER,               0);
    registerFallback(Opt::MON_HZOOM,                 0);
    registerFallback(Opt::MON_VZOOM,                 46);
    registerFallback(Opt::MON_UPSCALER,              (i64)Upscaler::NONE);
    registerFallback(Opt::MON_BLUR,                  true);
    registerFallback(Opt::MON_BLUR_RADIUS,           0);
    registerFallback(Opt::MON_BLOOM,                 false);
    registerFallback(Opt::MON_BLOOM_RADIUS,          200);
    registerFallback(Opt::MON_BLOOM_BRIGHTNESS,      200);
    registerFallback(Opt::MON_BLOOM_WEIGHT,          100);
    registerFallback(Opt::MON_DOTMASK,               (i64)Dotmask::NONE);
    registerFallback(Opt::MON_DOTMASK_BRIGHTNESS,    550);
    registerFallback(Opt::MON_SCANLINES,             (i64)Scanlines::NONE);
    registerFallback(Opt::MON_SCANLINE_BRIGHTNESS,   550);
    registerFallback(Opt::MON_SCANLINE_WEIGHT,       110);
    registerFallback(Opt::MON_DISALIGNMENT,          0);
    registerFallback(Opt::MON_DISALIGNMENT_H,        250);
    registerFallback(Opt::MON_DISALIGNMENT_V,        250);

    registerFallback(Opt::AUD_VOL0,                  100);
    registerFallback(Opt::AUD_VOL1,                  100);
    registerFallback(Opt::AUD_VOL2,                  100);
    registerFallback(Opt::AUD_VOL3,                  100);
    registerFallback(Opt::AUD_PAN0,                  0);
    registerFallback(Opt::AUD_PAN1,                  0);
    registerFallback(Opt::AUD_PAN2,                  0);
    registerFallback(Opt::AUD_PAN3,                  0);
    registerFallback(Opt::AUD_VOL_L,                 50);
    registerFallback(Opt::AUD_VOL_R,                 50);
    registerFallback(Opt::AUD_BUFFER_SIZE,           4096);
    registerFallback(Opt::AUD_ASR,                   true);

    registerFallback(Opt::SID_ENABLE,                true,                   {0});
    registerFallback(Opt::SID_ENABLE,                false,                  {1, 2, 3});
    registerFallback(Opt::SID_ADDRESS,               0xD400,                 {0});
    registerFallback(Opt::SID_ADDRESS,               0xD420,                 {1});
    registerFallback(Opt::SID_ADDRESS,               0xD440,                 {2});
    registerFallback(Opt::SID_ADDRESS,               0xD460,                 {3});
    registerFallback(Opt::SID_REV,                   (i64)SIDRevision::MOS_8580, {0, 1, 2, 3});
    registerFallback(Opt::SID_FILTER,                false,                  {0, 1, 2, 3});
    registerFallback(Opt::SID_ENGINE,                (i64)SIDEngine::RESID,  {0, 1, 2, 3});
    registerFallback(Opt::SID_SAMPLING,              (i64)SamplingMethod::INTERPOLATE, {0, 1, 2, 3});
    registerFallback(Opt::SID_POWER_SAVE,            false,                  {0, 1, 2, 3});

    registerFallback(Opt::MEM_INIT_PATTERN,          (i64)RamPattern::VICE);
    registerFallback(Opt::MEM_SAVE_ROMS,             true);

    registerFallback(Opt::DRV_AUTO_CONFIG,           true,               {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_TYPE,                  (i64)DriveType::VC1541II, {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_RAM,                   (i64)DriveRam::NONE, {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_SAVE_ROMS,             true,               {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_PARCABLE,              (i64)ParCableType::NONE,{DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_CONNECT,               true,               {DRIVE8});
    registerFallback(Opt::DRV_CONNECT,               false,              {DRIVE9});
    registerFallback(Opt::DRV_POWER_SWITCH,          true,               {DRIVE8});
    registerFallback(Opt::DRV_POWER_SWITCH,          true,               {DRIVE9});
    registerFallback(Opt::DRV_POWER_SAVE,            true,               {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_EJECT_DELAY,           30,                 {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_SWAP_DELAY,            30,                 {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_INSERT_DELAY,          30,                 {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_PAN,                   0,                  {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_POWER_VOL,             50,                 {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_STEP_VOL,              50,                 {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_INSERT_VOL,            50,                 {DRIVE8, DRIVE9});
    registerFallback(Opt::DRV_EJECT_VOL,             50,                 {DRIVE8, DRIVE9});

    registerFallback(Opt::DAT_MODEL,                 (i64)DatasetteModel::C1530);
    registerFallback(Opt::DAT_CONNECT,               true);

    registerFallback(Opt::MOUSE_MODEL,               (i64)MouseModel::C1350);
    registerFallback(Opt::MOUSE_SHAKE_DETECT,        true);
    registerFallback(Opt::MOUSE_VELOCITY,            100);

    registerFallback(Opt::AUTOFIRE,                  false);
    registerFallback(Opt::AUTOFIRE_BURSTS,           false);
    registerFallback(Opt::AUTOFIRE_BULLETS,          3);
    registerFallback(Opt::AUTOFIRE_DELAY,            5);

    registerFallback(Opt::RS232_DEVICE,              (i64)CommunicationDevice::NONE);
    registerFallback(Opt::RS232_BAUD,                600);

    registerFallback(Opt::PADDLE_ORIENTATION,        (i64)PaddleOrientation::HORIZONTAL);

    registerFallback(Opt::RS232_BAUD,                600);

    registerFallback(Opt::LA_CONNECT,                false);
    registerFallback(Opt::LA_PROBE0,                 (i64)Probe::NONE);
    registerFallback(Opt::LA_PROBE1,                 (i64)Probe::NONE);
    registerFallback(Opt::LA_PROBE2,                 (i64)Probe::NONE);
    registerFallback(Opt::LA_PROBE3,                 (i64)Probe::NONE);
    registerFallback(Opt::LA_ADDR0,                  0);
    registerFallback(Opt::LA_ADDR1,                  0);
    registerFallback(Opt::LA_ADDR2,                  0);
    registerFallback(Opt::LA_ADDR3,                  0);

    registerFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::RSH });
    registerFallback(Opt::SRV_PORT,                  8081,                   { (i64)ServerType::RSH });
    registerFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::TCP, { (i64)ServerType::RSH });
    registerFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::RSH });

    registerFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::RPC });
    registerFallback(Opt::SRV_PORT,                  8082,                   { (i64)ServerType::RPC });
    registerFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::TCP, { (i64)ServerType::RPC });
    registerFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::RPC });

    registerFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::DAP });
    registerFallback(Opt::SRV_PORT,                  8083,                   { (i64)ServerType::DAP });
    registerFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::TCP, { (i64)ServerType::DAP });
    registerFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::DAP });

    registerFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::PROM });
    registerFallback(Opt::SRV_PORT,                  8084,                   { (i64)ServerType::PROM });
    registerFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::HTTP, { (i64)ServerType::PROM });
    registerFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::PROM });

    registerFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::MCP });
    registerFallback(Opt::SRV_PORT,                  8085,                   { (i64)ServerType::MCP });
    registerFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::HTTP, { (i64)ServerType::MCP });
    registerFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::MCP });

    registerFallback(Opt::DBG_DEBUGCART,             0);
    registerFallback(Opt::DBG_WATCHDOG,              0);

    registerFallback("BASIC_CRC", "");
    registerFallback("CHAR_CRC", "");
    registerFallback("KERNAL_CRC", "");
    registerFallback("VC1541_CRC", "");
}

}
