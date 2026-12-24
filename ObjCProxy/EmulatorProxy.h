// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#import "vcconfig.h"
#import "VirtualC64Types.h"
#import "Devices/DeviceTypes.h"
#import "Images/ImageTypes.h"
#import "FileSystems/CBM/FSTypes.h"
#import <Cocoa/Cocoa.h>
#import <MetalKit/MetalKit.h>

using retro::vault::ImageType;
using retro::vault::ImageFormat;
using retro::vault::ImageInfo;
using retro::vault::Diameter;
using retro::vault::Density;
using retro::vault::cbm::FSFormat;

using namespace vc64;


//
// Forward declarations
//

@class ExceptionWrapper;

/* Receives the messages of the emulator.
 *
 * Messages are delivered on the main thread (hence the main actor on the Swift
 * side), in the order they were sent. The string that a message may carry is
 * passed on as an attachment, because the pointer in the message itself is
 * only valid while the emulator thread is delivering it. A message that
 * reports a failure carries the exception, which is nil otherwise.
 */
NS_SWIFT_UI_ACTOR
@protocol MessageListener <NSObject>

- (void)processMessage:(Message)msg attachment:(NSString *)attachment exception:(ExceptionWrapper *)exception;

@end

@class AudioPortProxy;
@class EmulatorProxy;
@class C64Proxy;
@class RVMProxy;
@class CIAProxy;
@class Constants;
@class ControlPortProxy;
@class CPUProxy;
@class DatasetteProxy;
@class DefaultsProxy;
@class XRayProxy;
@class DriveProxy;
@class ExpansionPortProxy;
@class SerialPortProxy;
@class JoystickProxy;
@class KeyboardProxy;
@class LogicAnalyzerProxy;
@class MemoryProxy;
@class MouseProxy;
@class MyController;
@class RemoteManagerProxy;
@class RetroShellProxy;
@class RS232Proxy;
@class SIDProxy;
@class UserPortProxy;
@class VICIIProxy;
@class VideoPortProxy;
@class ZipArchiveProxy;


//
// Constants
//

@interface Constants : NSObject {

}

@property (class, readonly) NSInteger texWidth;
@property (class, readonly) NSInteger texHeight;

@end


//
// Helper functions
//

NSString *EventSlotName(EventSlot slot);


//
// Exception wrapper
//

@interface ExceptionWrapper : NSObject

@property (nonatomic, strong) NSNumber *fault;
@property (nonatomic, copy) NSString *key;
@property (nonatomic, copy) NSString *what;

@end
/*
@interface ExceptionWrapper : NSObject {
    
    NSInteger fault;
    NSString *key;
    NSString *what;
}

@property NSInteger fault;
@property NSString *key;
@property NSString *what;

@end
*/


//
// Base proxies
//

@interface Proxy : NSObject {
    
    // Reference to the wrapped C++ instance
    @public void *obj;
}

- (instancetype) initWith:(void *)ref;

@end

@interface CoreComponentProxy : Proxy {

    // Reference to the emulator instance
    @public void *emu;
}
@end


//
// Emulator
//

@interface EmulatorProxy : Proxy {
        
    AudioPortProxy *audioPort;
    CIAProxy *cia1;
    CIAProxy *cia2;
    ControlPortProxy *port1;
    ControlPortProxy *port2;
    CPUProxy *cpu;
    DatasetteProxy *datasette;
    XRayProxy *xray;
    LogicAnalyzerProxy *logicAnalyzer;
    DriveProxy *drive8;
    DriveProxy *drive9;
    ExpansionPortProxy *expansionport;
    UserPortProxy *userPort;
    SerialPortProxy *iec;
    KeyboardProxy *keyboard;
    MemoryProxy *mem;
    MouseProxy *mouse;
    RetroShellProxy *retroShell;
    SIDProxy *sid;
    VICIIProxy *vic;
    VideoPortProxy *videoPort;
}

@property (class, readonly, strong) DefaultsProxy *defaults;

@property (readonly, strong) AudioPortProxy *audioPort;
@property (readonly, strong) C64Proxy *c64;
@property (readonly, strong) CIAProxy *cia1;
@property (readonly, strong) CIAProxy *cia2;
@property (readonly, strong) ControlPortProxy *port1;
@property (readonly, strong) ControlPortProxy *port2;
@property (readonly, strong) CPUProxy *cpu;
@property (readonly, strong) DatasetteProxy *datasette;
@property (readonly, strong) XRayProxy *xray;
@property (readonly, strong) LogicAnalyzerProxy *logicAnalyzer;
@property (readonly, strong) DriveProxy *drive8;
@property (readonly, strong) DriveProxy *drive9;
@property (readonly, strong) ExpansionPortProxy *expansionport;
@property (readonly, strong) UserPortProxy *userPort;
@property (readonly, strong) SerialPortProxy *iec;
@property (readonly, strong) KeyboardProxy *keyboard;
@property (readonly, strong) MemoryProxy *mem;
@property (readonly, strong) RemoteManagerProxy *remoteManager;
@property (readonly, strong) RetroShellProxy *retroShell;
@property (readonly, strong) SIDProxy *sid;
@property (readonly, strong) VICIIProxy *vic;
@property (readonly, strong) VideoPortProxy *videoPort;

- (void)dealloc;
- (void)kill;

@property (class, readonly) NSString *build;
@property (class, readonly) NSString *version;

@property (readonly) EmulatorInfo info;
@property (readonly) EmulatorInfo cachedInfo;
@property (readonly) EmulatorMetrics stats;

@property (readonly) BOOL poweredOn;
@property (readonly) BOOL poweredOff;
@property (readonly) BOOL paused;
@property (readonly) BOOL running;
@property (readonly) BOOL suspended;
@property (readonly) BOOL halted;
@property (readonly) BOOL warping;
@property (readonly) BOOL tracking;

- (void)checkReady:(ExceptionWrapper *)ex;
- (void)powerOnAsync:(ExceptionWrapper *)ex;
- (void)powerOffAsync;
- (void)runAsync:(ExceptionWrapper *)ex;
- (void)pauseAsync;
- (void)halt;
- (void)suspend;
- (void)resume;
- (void)warpOnAsync;
- (void)warpOnAsync:(NSInteger)source;
- (void)warpOffAsync;
- (void)warpOffAsync:(NSInteger)source;
- (void)trackOnAsync;
- (void)trackOnAsync:(NSInteger)source;
- (void)trackOffAsync;
- (void)trackOffAsync:(NSInteger)source;

- (void)hardResetAsync;
- (void)softResetAsync;

- (void)stepInto;
- (void)stepOver;
- (void)stepCycle;
- (void)finishLine;
- (void)finishFrame;

- (void)launch:(ExceptionWrapper *)ex;
- (void)launch:(id<MessageListener>)listener exception:(ExceptionWrapper *)ex;
- (void)wakeUp;

- (NSInteger)get:(Opt)opt;
- (NSInteger)get:(Opt)opt id:(NSInteger)id;
- (NSInteger)get:(Opt)opt drive:(NSInteger)id;
- (BOOL)setAsync:(Opt)opt value:(NSInteger)val;
- (BOOL)setAsync:(Opt)opt enable:(BOOL)val;
- (BOOL)setAsync:(Opt)opt id:(NSInteger)id value:(NSInteger)val;
- (BOOL)setAsync:(Opt)opt id:(NSInteger)id enable:(BOOL)val;
- (BOOL)setAsync:(Opt)opt drive:(NSInteger)id value:(NSInteger)val;
- (BOOL)setAsync:(Opt)opt drive:(NSInteger)id enable:(BOOL)val;
// Presets
- (void)setModel:(ModelPreset)model;
- (void)setAsyncModel:(ModelPreset)model;
- (void)setAsyncMonitor:(MonitorPreset)monitor;
- (void)setAsyncProfile:(ProfilePreset)profile;
// Preset options as [option, id, value] triples (id -1 = all components)
+ (NSArray<NSArray<NSNumber *> *> *)optionsForModel:(ModelPreset)model;
+ (NSArray<NSArray<NSNumber *> *> *)optionsForMonitor:(MonitorPreset)monitor;
+ (NSArray<NSArray<NSNumber *> *> *)optionsForProfile:(ProfilePreset)profile;
- (void)exportConfig:(NSURL *)url exception:(ExceptionWrapper *)ex;

- (void)putAsync:(Cmd)cmd;
- (void)putAsync:(Cmd)type value:(NSInteger)value;
- (void)putAsync:(Cmd)type value:(NSInteger)value value2:(NSInteger)value2;
- (void)putAsync:(Cmd)type key:(KeyCmd)cmd;
- (void)putAsync:(Cmd)type coord:(CoordCmd)cmd;
- (void)putAsync:(Cmd)type action:(GamePadCmd)cmd;

- (BOOL)isRom:(RomType)type url:(NSURL *)url;

- (void)installOpenRoms;
- (RomType *)romType:(NSURL *)url;
- (void)loadRom:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)loadRom:(NSURL *)url exception:(ExceptionWrapper *)ex type:(RomType)type;

- (void)saveRom:(RomType)type url:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)deleteRom:(RomType)type;

- (void)flashFile:(NSURL *)url exception:(ExceptionWrapper *)ex;


// Returns the name of a configuration option (e.g., for error messages)
+ (NSString *)keyForOption:(NSInteger)opt;

// Adds a folder to the Rom manager's search list
+ (void)addRomFolder:(NSURL *)url;
// Rescans all Rom folders and returns the number of Roms located
+ (NSInteger)scanRomFolders;

@end


//
// Defaults
//

@interface DefaultsProxy : Proxy { }

- (void)load:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)save:(NSURL *)url exception:(ExceptionWrapper *)ex;

- (void)register:(NSString *)key value:(NSString *)value;

- (NSString *)getString:(NSString *)key;
- (NSInteger)getInt:(NSString *)key;
- (NSInteger)getOpt:(Opt)option;
- (NSInteger)getOpt:(Opt)option nr:(NSInteger)nr;

- (void)setKey:(NSString *)key value:(NSString *)value;
- (void)setOpt:(Opt)option value:(NSInteger)value;
- (void)setOpt:(Opt)option nr:(NSInteger)nr value:(NSInteger)value;

- (void)removeAll;
- (void)removeKey:(NSString *)key;
- (void)remove:(Opt)option;
- (void)remove:(Opt) option nr:(NSInteger)nr;

@end


//
// C64
//

@interface C64Proxy : CoreComponentProxy { }

@property (readonly) C64Info info;
@property (readonly) C64Info cachedInfo;
- (EventSlotInfo)cachedSlotInfo:(NSInteger)slot;
@property NSInteger autoInspectionMask;
@property (readonly) NSString *stateString;

- (RomTraits)getRomTraits:(RomType)type;
@property (readonly) RomTraits basicRom;
@property (readonly) RomTraits charRom;
@property (readonly) RomTraits kernalRom;
@property (readonly) RomTraits vc1541Rom;

- (void)loadSnapshotFromUrl:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)saveSnapshotToUrl:(NSURL *)url compressor:(Compressor)c exception:(ExceptionWrapper *)ex;

- (void)loadWorkspace:(NSURL *)url exception:(ExceptionWrapper *)ex;

// The RVM the machine is stored in (a copy of its details), or nil
@property (readonly) RVMProxy *rvm;
- (BOOL)isWorkspaceOption:(NSInteger)opt;
- (void)loadVm:(NSURL *)url snapshot:(NSString *)uuid exception:(ExceptionWrapper *)ex;
- (void)saveVmAsAsync:(NSURL *)url NS_SWIFT_NAME(saveVmAsAsync(_:));
- (void)saveSnapshotAsync:(Compressor)c;
- (void)removeSnapshot:(NSString *)uuid exception:(ExceptionWrapper *)ex;
// The number of snapshots an RVM keeps (the GUI leaves the core's default)
@property (class, readonly) NSInteger maxSnapshots;
- (NSString *)saveScreenshot:(NSData *)data extension:(NSString *)ext exception:(ExceptionWrapper *)ex;
- (void)removeScreenshot:(NSString *)uuid exception:(ExceptionWrapper *)ex;

- (BOOL) getMessage:(Message *)msg exception:(ExceptionWrapper *)ex;

@end


//
// CPU
//

@interface CPUProxy : CoreComponentProxy { }

@property (readonly) CPUInfo info;
@property (readonly) CPUInfo cachedInfo;

- (NSInteger)loggedInstructions;
- (void)clearLog;

- (void)setHex;
- (void)setDec;

- (NSString *)disassemble:(NSInteger)addr format:(NSString *)fmt length:(NSInteger *)len;
- (NSString *)disassembleRecorded:(NSInteger)i format:(NSString *)fmt length:(NSInteger *)len;

- (BOOL) hasBreakpointWithNr:(NSInteger)nr;
- (GuardInfo) breakpointWithNr:(NSInteger)nr;
- (BOOL) hasBreakpointAtAddr:(NSInteger)addr;
- (GuardInfo) breakpointAtAddr:(NSInteger)addr;

- (BOOL) hasWatchpointWithNr:(NSInteger)nr;
- (GuardInfo) watchpointWithNr:(NSInteger)nr;
- (BOOL) hasWatchpointAtAddr:(NSInteger)addr;
- (GuardInfo) watchpointAtAddr:(NSInteger)addr;

- (void) addBreakpointAtAddr:(NSInteger)addr;
- (void) moveBreakpointWithNr:(NSInteger)nr toAddr:(NSInteger)addr;
- (void) removeBreakpointWithNr:(NSInteger)nr;
- (void) removeBreakpointAtAddr:(NSInteger)addr;
- (void) toggleBreakpointWithNr:(NSInteger)nr;
- (void) enableBreakpointAtAddr:(NSInteger)addr;
- (void) disableBreakpointAtAddr:(NSInteger)addr;

- (void) addWatchpointAtAddr:(NSInteger)addr;
- (void) moveWatchpointWithNr:(NSInteger)nr toAddr:(NSInteger)addr;
- (void) removeWatchpointWithNr:(NSInteger)nr;
- (void) toggleWatchpointWithNr:(NSInteger)nr;

@end


//
// CIA
//

@interface CIAProxy : CoreComponentProxy { }

@property (readonly) CIAConfig config;
@property (readonly) CIAInfo info;
@property (readonly) CIAInfo cachedInfo;
@property (readonly) CIAMetrics stats;

@end


//
// Memory
//

@interface MemoryProxy : CoreComponentProxy { }

@property (readonly) MemConfig config;
@property (readonly) MemInfo info;
@property (readonly) MemInfo cachedInfo;

- (NSString *)hexDump:(NSInteger)addr bytes:(NSInteger)bytes src:(MemType)src;
- (NSString *)decDump:(NSInteger)addr bytes:(NSInteger)bytes src:(MemType)src;
- (NSString *)ascDump:(NSInteger)addr bytes:(NSInteger)bytes src:(MemType)src;

@end


//
// VICII
//

@interface VICIIProxy : CoreComponentProxy { }

@property (readonly) VICIITraits traits;
@property (readonly) VICIIConfig config;
@property (readonly) VICIIInfo info;
@property (readonly) VICIIInfo cachedInfo;
- (SpriteInfo)getSpriteInfo:(NSInteger)sprite;

- (NSColor *)color:(NSInteger)nr;
- (UInt32)rgbaColor:(NSInteger)nr palette:(Palette)palette;

@end


//
// SID
//

@interface SIDProxy : CoreComponentProxy { }

- (SIDInfo)getInfo:(NSInteger)nr;

- (float)drawWaveform:(u32 *)buffer w:(NSInteger)w h:(NSInteger)h scale:(float)s color:(u32)c source:(NSInteger)source;
- (float)drawWaveform:(u32 *)buffer size:(NSSize)size scale:(float)s color:(u32)c source:(NSInteger)source;

@end


//
// Audio port
//

@interface AudioPortProxy : CoreComponentProxy { }

@property (readonly) AudioPortMetrics stats;

- (NSInteger)copyMono:(float *)target size:(NSInteger)n;
- (NSInteger)copyStereo:(float *)target1 buffer2:(float *)target2 size:(NSInteger)n;
- (NSInteger)copyInterleaved:(float *)target size:(NSInteger)n;

@end


//
// Video port
//

@interface VideoPortProxy : CoreComponentProxy { }

- (void)lockTexture;
- (void)unlockTexture;

- (void)texture:(const u32 **)ptr nr:(NSInteger *)nr;
- (void)dmaTexture:(const u32 **)ptr nr:(NSInteger *)nr;

- (void)innerArea:(NSInteger *)x1 x2:(NSInteger *)x2 y1:(NSInteger *)y1 y2:(NSInteger *)y2;
- (void)innerAreaNormalized:(double *)x1 x2:(double *)x2 y1:(double *)y1 y2:(double *)y2;

@end


//
// Control port
//

@interface ControlPortProxy : CoreComponentProxy {

    JoystickProxy *joystick;
    MouseProxy *mouse;
}

@property (readonly) JoystickProxy *joystick;
@property (readonly) MouseProxy *mouse;

@end


//
// Expansion port
//

@interface ExpansionPortProxy : CoreComponentProxy { }

@property (readonly) CartridgeTraits traits;
@property (readonly) CartridgeInfo info;
@property (readonly) CartridgeInfo cachedInfo;
- (CartridgeRomInfo)getRomInfo:(NSInteger)nr;

- (BOOL)cartridgeAttached;
- (void)attachCartridge:(NSURL *)url reset:(BOOL)reset exception:(ExceptionWrapper *)ex;
- (void)attachReuCartridge:(NSInteger)capacity;
- (void)attachGeoRamCartridge:(NSInteger)capacity;
- (void)attachIsepicCartridge;
- (void)detachCartridge;
- (void)writeToFile:(NSURL *)path exception:(ExceptionWrapper *)ex;

@end


//
// User port
//

@interface UserPortProxy : CoreComponentProxy {

    RS232Proxy *rs232;
}

@property (readonly) RS232Proxy *rs232;

@end


//
// Serial port
//

@interface SerialPortProxy : CoreComponentProxy { }

@end


//
// RS232
//

@interface RS232Proxy : CoreComponentProxy { }

// @property (readonly) RS232Info info;
// @property (readonly) RS232Info cachedInfo;

- (NSInteger)readIncomingPrintableByte;
- (NSInteger)readOutgoingPrintableByte;

@end


//
// Keyboard
//

@interface KeyboardProxy : CoreComponentProxy { }

- (BOOL)isPressed:(NSInteger)nr;
- (void)pressKey:(NSInteger)nr;
- (void)releaseKey:(NSInteger)nr;
- (void)releaseKey:(NSInteger)nr delay:(double)delay;
- (void)releaseAll;
- (void)releaseAllWithDelay:(double)delay;
- (void)toggleKey:(NSInteger)nr;
- (void)toggleKeyAtRow:(NSInteger)row col:(NSInteger)col;

- (void)autoType:(NSString *)text;
- (void)abortTyping;

@end


//
// Mouse
//

@interface MouseProxy : CoreComponentProxy { }

- (void)setXY:(NSPoint)pos;
- (void)setDxDy:(NSPoint)pos;
- (void)trigger:(GamePadAction)event;
- (BOOL)detectShakeAbs:(NSPoint)pos;
- (BOOL)detectShakeRel:(NSPoint)pos;

@end


//
// Joystick
//

@interface JoystickProxy : CoreComponentProxy { }

@property (readonly) JoystickInfo info;
@property (readonly) JoystickInfo cachedInfo;

- (void)trigger:(GamePadAction)event;

@end


//
// Drive
//

@interface DriveProxy : CoreComponentProxy {

}

@property (readonly) DriveConfig config;
@property (readonly) DriveInfo info;
@property (readonly) DriveInfo cachedInfo;

- (void)insertBlankDisk:(FSFormat)fstype name:(NSString *)name url:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)insert:(NSURL *)url protected:(BOOL)wp exception:(ExceptionWrapper *)ex;
- (void)ejectDisk;
- (void)writeToFile:(NSURL *)path exception:(ExceptionWrapper *)ex;
- (void)saveFiles:(NSURL *)path exception:(ExceptionWrapper *)ex;

@end


//
// Disk analyzer
//

@interface DiskAnalyzerProxy : Proxy { }

- (instancetype) initWithDrive:(DriveProxy *)drive;
- (void)dealloc;

- (NSInteger)lengthOfTrack:(Track)t;
- (NSInteger)lengthOfHalftrack:(Halftrack)ht;

- (SectorLayout)sectorInfo:(Halftrack)ht sector:(Sector)s;
- (const char *)diskNameAsString;
- (const char *)trackBitsAsString:(Halftrack)ht;
- (const char *)sectorHeaderBytesAsString:(Halftrack)ht sector:(Sector)s hex:(BOOL)hex;
- (const char *)sectorDataBytesAsString:(Halftrack)ht sector:(Sector)s hex:(BOOL)hex;

- (NSString *)getLogbook:(Halftrack)ht;

@end


//
// Datasette
//

@interface DatasetteProxy : CoreComponentProxy { }

@property (readonly) DatasetteInfo info;
@property (readonly) DatasetteInfo cachedInfo;

- (void)pressPlay;
- (void)pressStop;
- (void)rewind;
- (void)ejectTape;
- (void)insertTape:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)exportTape:(NSURL *)url exception:(ExceptionWrapper *)ex;

@end


//
// XRay
//

@interface XRayProxy : Proxy { }

- (XRayConfig)getConfig;

@end


//
// Logic analyzer
//

@interface LogicAnalyzerProxy : Proxy { }

- (LogicAnalyzerConfig)getConfig;

// Takes a snapshot of the recorded cycles
- (void)cacheTrace;

// Accesses the snapshot (sample 0 is the most recent one)
@property (readonly) NSInteger traceCount;
- (LogicAnalyzerSample)traceSample:(NSInteger)nr;

/* Beam traps. A position is encoded as (line << 16 | cycle). The inspector
 * works with the first trap in the list.
 */
@property (readonly) BOOL hasBeamtrap;
@property (readonly) BOOL beamtrapEnabled;
@property (readonly) NSInteger beamtrapAddr;
- (void)setBeamtrapAt:(NSInteger)addr exception:(ExceptionWrapper *)ex;
- (void)moveBeamtrapTo:(NSInteger)addr exception:(ExceptionWrapper *)ex;
- (void)enableBeamtrap:(BOOL)value;

// Returns the name of the register or the memory an access has reached
+ (NSString *)symbolize:(NSInteger)addr type:(MemType)type;

@end


//
// Remote manager
//

@interface RemoteManagerProxy : Proxy { }

@property (readonly) RemoteManagerInfo info;

@end


//
// RetroShell
//

@interface RetroShellProxy : Proxy { }

@property (readonly) RetroShellInfo info;

- (NSString *)getText;
- (void)pressKey:(char)c;
- (void)pressSpecialKey:(RSKey)key;
- (void)pressSpecialKey:(RSKey)key shift:(BOOL)shift;
- (void)executeScript:(NSURL *)url exception:(ExceptionWrapper *)ex;
- (void)executeString:(NSString *)string;

@end


//
// File type protocols
//

@protocol MakeWithFile <NSObject>
+ (instancetype)makeWithFile:(NSString *)path exception:(ExceptionWrapper *)ex;
@end

@protocol MakeWithBuffer <NSObject>
+ (instancetype)makeWithBuffer:(const void *)buf length:(NSInteger)len exception:(ExceptionWrapper *)ex;
@end

@protocol MakeWithDrive <NSObject>

+ (instancetype)makeWithDrive:(DriveProxy *)proxy
                       format:(ImageFormat)fmt
                    exception:(ExceptionWrapper *)ex;
@end


//
// AnyFile
//

@interface AnyFileProxy : Proxy { }

@property (readonly) NSURL *path;
@property (readonly) NSInteger size;
@property (readonly) u64 fnv;

- (void)setPath:(NSURL *)path;
- (NSInteger)writeToFile:(NSURL *)path exception:(ExceptionWrapper *)ex;

@end


//
// RVM
//

/* Gives access to the files in a zip archive (see class MediaArchive in swiftlib).
 * The files are addressed by their position in 'files'.
 */
@interface ZipArchiveProxy : Proxy { }

+ (instancetype)openWithUrl:(NSURL *)url exception:(ExceptionWrapper *)ex;

// The names, including the folders inside the archive
@property (readonly) NSArray<NSString *> *files;

// Reads a file into memory. Returns nil on error or if the file exceeds the limit (in bytes).
- (NSData *)uncompress:(NSInteger)nr limit:(NSInteger)limit exception:(ExceptionWrapper *)ex;

// Writes a file to disk without loading it into memory. Returns NO on error.
- (BOOL)unpack:(NSInteger)nr to:(NSURL *)url exception:(ExceptionWrapper *)ex;

@end

/* The details of an RVM: its path and a copy of its manifest. The object does
 * not change when the RVM is written later. The machine's RVM is described by
 * C64Proxy.rvm, any other RVM by openWithUrl.
 */
@interface RVMProxy : Proxy { }

+ (instancetype)openWithUrl:(NSURL *)url exception:(ExceptionWrapper *)ex;

@property (readonly) NSURL *url;
@property (readonly) NSURL *workspaceUrl;
@property (readonly) NSURL *mediaUrl;
@property (readonly) NSURL *screenshotUrl;
@property (readonly) NSString *name;
@property (readonly) BOOL isC64;
@property (readonly) BOOL isReadOnly;

// Snapshots, newest first
@property (readonly) NSInteger snapshotCount;
- (NSString *)snapshotUuid:(NSInteger)nr;
- (NSDate *)snapshotDate:(NSInteger)nr;
- (NSURL *)snapshotUrl:(NSInteger)nr;
- (NSURL *)snapshotPreviewUrl:(NSInteger)nr;

// Screenshots, newest first
@property (readonly) NSInteger screenshotCount;
- (NSString *)screenshotUuid:(NSInteger)nr;
- (NSDate *)screenshotDate:(NSInteger)nr;
- (NSURL *)screenshotFileUrl:(NSInteger)nr;

@end


//
// DiskImage
//

@interface DiskImageProxy : Proxy { }

+ (ImageInfo)about:(NSURL *)url;

- (NSArray<NSString *> *)describe;

@property (readonly) NSURL *path;
@property (readonly) NSInteger size;
@property (readonly) u64 fnv;

- (NSInteger)writeToFile:(NSURL *)path exception:(ExceptionWrapper *)ex;

@property (readonly) ImageType type;
@property (readonly) ImageFormat format;
@property (readonly) ImageInfo info;

@property (readonly) NSInteger bsize;
@property (readonly) NSInteger numCyls;
@property (readonly) NSInteger numHeads;
@property (readonly) NSInteger numTracks;
@property (readonly) NSInteger numSectors;
@property (readonly) NSInteger numBlocks;
@property (readonly) NSInteger numBytes;

- (NSInteger)readByte:(NSInteger)b offset:(NSInteger)offset;
- (NSString *)asciidump:(NSInteger)b offset:(NSInteger)offset len:(NSInteger)len;

@end


//
// FloppyDiskImage
//

@interface FloppyDiskImageProxy : DiskImageProxy <MakeWithDrive> { }

+ (ImageInfo)about:(NSURL *)url;

+ (instancetype)makeWithDrive:(DriveProxy *)proxy
                       format:(ImageFormat)fmt
                    exception:(ExceptionWrapper *)ex;

@property (readonly) Diameter diameter;
@property (readonly) Density density;
@property (readonly) BOOL isSD;
@property (readonly) BOOL isDD;
@property (readonly) BOOL isHD;

@end
