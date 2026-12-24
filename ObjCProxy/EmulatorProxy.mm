// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#import "EmulatorProxy.h"
#import "VirtualC64.h"
#import "DiskAnalyzer.h"
#import "Drive.h"
// #import "Images/DiskImage.h"
#import "Media/RomFile.h"
#import "Roms/RomManager.h"
#import "Images/FloppyDiskImage.h"
#import "Images/RVM/RVMFile.h"
#import "FileSystems/CBM/FileSystem.h"
#import "Texture.h"
#import "MediaError.h"
#import "utl/storage/ZipArchive.h"

using namespace vc64;

using retro::vault::DiskImage;
using retro::vault::FloppyDiskImage;
using retro::vault::cbm::FileSystem;


//
// Message passing
//

// Declared here because the message queue callback below needs it (implemented further down)
@interface ExceptionWrapper ()

- (void)save:(const std::exception &)exception;

@end

/* Sits between the emulator thread and the GUI. It copies what the message
 * queue only lends out, and hands the message over to the main thread.
 */
@interface MessageBridge : NSObject

@property (nonatomic, weak) id<MessageListener> listener;

@end

@implementation MessageBridge

@synthesize listener = _listener;

@end

// Called by the message queue, on the emulator thread
static void forwardMessage(const void *context, Message msg, std::exception_ptr exception)
{
    // The bridge is owned by the emulator proxy, which outlives the emulator
    MessageBridge *bridge = (__bridge MessageBridge *)context;

    /* The string lives in the queue's ring buffer and is recycled after this
     * call, so it is copied here. Swift never sees the pointer.
     */
    NSString *attachment = @"";
    if (msg.str) {
        NSString *text = [NSString stringWithUTF8String:msg.str];
        if (text) attachment = text;
    }
    msg.str = nullptr;

    // The exception is handed over as a wrapper, which stays valid for as long as it is needed
    ExceptionWrapper *wrapper = nil;
    if (exception) {
        wrapper = [ExceptionWrapper new];
        try { std::rethrow_exception(exception); }
        catch (const std::exception &e) { [wrapper save:e]; }
        catch (...) { wrapper.what = @"Unknown error"; }
    }

    // A main queue is first-in, first-out, so messages keep their order
    dispatch_async(dispatch_get_main_queue(), ^{
        [bridge.listener processMessage:msg attachment:attachment exception:wrapper];
    });
}

@interface EmulatorProxy ()
{
    MessageBridge *messageBridge;
}
@end


//
// Constants
//

@implementation Constants

+ (NSInteger)texWidth { return Texture::width; }
+ (NSInteger)texHeight { return Texture::height; }

@end


//
// Helper functions
//

NSString *EventSlotName(EventSlot slot)
{
    return @(EventSlotEnum::help(slot));
}


//
// Exception wrapper
//

@implementation ExceptionWrapper

@synthesize fault;
@synthesize key;
@synthesize what;

- (instancetype)init {

    if (self = [super init]) {
        
        self.fault = NULL;
        self.key   = @"";
        self.what  = @"";
    }
    return self;
}

- (void)save:(const std::exception &)exception
{
    if (const auto *error = dynamic_cast<const Error *>(&exception)) {

        self.fault = @(error->payload);
        self.key   = @(error->errstr());
        self.what  = @(error->what());
        
    } else {

        self.fault = @(0);
        self.key   = @("");
        self.what  = @(exception.what());
    }
}

/*
- (void)save:(const std::exception &)exception
{
    if (const auto *error = dynamic_cast<const Error *>(&exception)) {
        
        fault = Fault(error->payload);
        key = @(error->errstr());
        what = @(error->what());
        
    } else if (const auto *error = dynamic_cast<const AppError *>(&exception)) {
        
        // DEPRECATED
        fault = Fault(error->data);
        key = @("");
        what = @(error->what());
        
    } else {

        fault = Fault(0);
        key = @("");
        what = @(exception.what());
    }
}
*/

@end


//
// Base proxies
//

@implementation Proxy

- (instancetype) initWith:(void *)ref
{
    if (ref == nil) {
        return nil;
    }
    if (self = [super init]) {
        obj = ref;
    }
    return self;
}

@end

@implementation CoreComponentProxy

- (instancetype) initWith:(void *)ref emu:(VirtualC64 *)emuref
{
    if (ref == nil || emuref == nil) {
        return nil;
    }
    if (self = [super init]) {
        obj = ref;
        emu = emuref;
    }
    return self;
}

@end


//
// Emulator
//

@implementation EmulatorProxy

+ (NSString *)keyForOption:(NSInteger)opt
{
    return @(OptEnum::key(Opt(opt)));
}

+ (void)addRomFolder:(NSURL *)url
{
    retro::vault::RomManager::shared().addFolder([url fileSystemRepresentation]);
}

+ (NSInteger)scanRomFolders
{
    return retro::vault::RomManager::shared().scanFolders();
}

@synthesize audioPort;
@synthesize c64;
@synthesize cia1;
@synthesize cia2;
@synthesize cpu;
@synthesize datasette;
@synthesize xray;
@synthesize logicAnalyzer;
@synthesize drive8;
@synthesize drive9;
@synthesize expansionport;
@synthesize userPort;
@synthesize iec;
@synthesize keyboard;
@synthesize mem;
@synthesize port1;
@synthesize port2;
@synthesize remoteManager;
@synthesize retroShell;
@synthesize sid;
@synthesize vic;
@synthesize videoPort;

- (instancetype) init
{
    if (!(self = [super init])) return self;
    
    // Create the emulator instance
    VirtualC64 *emu = new VirtualC64();
    obj = emu;

    // Create sub proxys
    audioPort = [[AudioPortProxy alloc] initWith:&emu->audioPort emu:emu];
    c64 = [[C64Proxy alloc] initWith:&emu->c64 emu:emu];
    cia1 = [[CIAProxy alloc] initWith:&emu->cia1 emu:emu];
    cia2 = [[CIAProxy alloc] initWith:&emu->cia2 emu:emu];
    cpu = [[CPUProxy alloc] initWith:&emu->cpu emu:emu];
    datasette = [[DatasetteProxy alloc] initWith:&emu->datasette emu:emu];
    xray = [[XRayProxy alloc] initWith:&emu->xray];
    logicAnalyzer = [[LogicAnalyzerProxy alloc] initWith:&emu->logicAnalyzer];
    drive8 = [[DriveProxy alloc] initWith:&emu->drive8 emu:emu];
    drive9 = [[DriveProxy alloc] initWith:&emu->drive9 emu:emu];
    expansionport = [[ExpansionPortProxy alloc] initWith:&emu->expansionPort emu:emu];
    userPort = [[UserPortProxy alloc] initWith:&emu->userPort emu:emu];
    iec = [[SerialPortProxy alloc] initWith:&emu->serialPort emu:emu];
    keyboard = [[KeyboardProxy alloc] initWith:&emu->keyboard emu:emu];
    mem = [[MemoryProxy alloc] initWith:&emu->mem emu:emu];
    port1 = [[ControlPortProxy alloc] initWith:&emu->controlPort1 emu:emu];
    port2 = [[ControlPortProxy alloc] initWith:&emu->controlPort2 emu:emu];
    remoteManager = [[RemoteManagerProxy alloc] initWith:&emu->remoteManager];
    retroShell = [[RetroShellProxy alloc] initWith:&emu->retroShell];
    sid = [[SIDProxy alloc] initWith:&emu->sid emu:emu];
    vic = [[VICIIProxy alloc] initWith:&emu->vicii emu:emu];
    videoPort = [[VideoPortProxy alloc] initWith:&emu->videoPort emu:emu];

    return self;
}

- (VirtualC64 *)emu
{
    return (VirtualC64 *)obj;
}

+ (DefaultsProxy *) defaults
{
    return [[DefaultsProxy alloc] initWith:(void *)&VirtualC64::defaults];
}

- (void)dealloc
{

}

- (void)kill
{
    assert([self emu] != NULL);
    delete [self emu];
    obj = NULL;
}

+ (NSString *)build
{
    return @(VirtualC64::build().c_str());
}

+ (NSString *)version
{
    return @(VirtualC64::version().c_str());
}

- (BOOL)releaseBuild
{
    return releaseBuild;
}

- (BOOL)trackMode
{
    return [self emu]->isTracking();
}

- (void)launch:(ExceptionWrapper *)ex
{
    try { [self emu]->launch(); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)launch:(id<MessageListener>)listener exception:(ExceptionWrapper *)ex
{
    messageBridge = [MessageBridge new];
    messageBridge.listener = listener;

    try { [self emu]->launch((__bridge const void *)messageBridge, forwardMessage); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)hardResetAsync
{
    [self emu]->hardResetAsync();
}

- (void)softResetAsync
{
    [self emu]->softResetAsync();
}

- (void)checkReady:(ExceptionWrapper *)ex
{
    try { [self emu]->checkReady(); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)powerOnAsync:(ExceptionWrapper *)ex
{
    try { [self emu]->powerOnAsync(); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)powerOffAsync
{
    [self emu]->powerOffAsync();
}

- (EmulatorInfo)info
{
    return [self emu]->getInfo();
}

- (EmulatorInfo)cachedInfo
{
    return [self emu]->getCachedInfo();
}

- (EmulatorMetrics)stats
{
    return [self emu]->getMetrics();
}

- (BOOL)poweredOn
{
    return [self emu]->isPoweredOn();
}

- (BOOL)poweredOff
{
    return [self emu]->isPoweredOff();
}

- (BOOL)paused
{
    return [self emu]->isPaused();
}

- (BOOL)running
{
    return [self emu]->isRunning();
}

- (BOOL)suspended
{
    return [self emu]->isSuspended();
}

- (BOOL)halted
{
    return [self emu]->isHalted();
}

- (BOOL)warping
{
    return [self emu]->isWarping();
}

- (BOOL)tracking
{
    return [self emu]->isTracking();
}

- (void)runAsync:(ExceptionWrapper *)ex
{
    try { [self emu]->runAsync(); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)pauseAsync
{
    [self emu]->pauseAsync();
}

- (void)halt
{
    [self emu]->halt();
}

- (void)suspend
{
    [self emu]->suspend();
}

- (void)resume
{
    [self emu]->resume();
}

- (void)warpOnAsync
{
    [self emu]->warpOnAsync(0);
}

- (void)warpOnAsync:(NSInteger)source
{
    [self emu]->warpOnAsync(source);
}

- (void)warpOffAsync
{
    [self emu]->warpOffAsync(0);
}

- (void)warpOffAsync:(NSInteger)source
{
    [self emu]->warpOffAsync(source);
}

- (void)trackOnAsync
{
    [self emu]->trackOnAsync(0);
}

- (void)trackOnAsync:(NSInteger)source
{
    [self emu]->trackOnAsync(source);
}

- (void)trackOffAsync
{
    [self emu]->trackOffAsync(0);
}

- (void)trackOffAsync:(NSInteger)source
{
    [self emu]->trackOffAsync(source);
}

- (NSInteger)get:(Opt)opt
{
    return [self emu]->get(opt);
}

- (NSInteger)get:(Opt)opt id:(NSInteger)id
{
    return [self emu]->get(opt, id);
}

- (NSInteger)get:(Opt)opt drive:(NSInteger)id
{
    return [self emu]->get(opt, (long)id);
}

- (BOOL)setAsync:(Opt)opt value:(NSInteger)val
{
    try {
        [self emu]->setAsync(opt, val);
        return true;
    } catch (std::exception &stdex) {
        return false;
    }
}

- (BOOL)setAsync:(Opt)opt enable:(BOOL)val
{
    try {
        [self emu]->setAsync(opt, val ? 1 : 0);
        return true;
    } catch (std::exception &stdex) {
        return false;
    }
}

- (BOOL)setAsync:(Opt)opt id:(NSInteger)id value:(NSInteger)val
{
    try {
        [self emu]->setAsync(opt, val, id);
        return true;
    } catch (std::exception &stdex) {
        return false;
    }
}

- (BOOL)setAsync:(Opt)opt id:(NSInteger)id enable:(BOOL)val
{
    try {
        [self emu]->setAsync(opt, val ? 1 : 0, id);
        return true;
    } catch (std::exception &stdex) {
        return false;
    }
}

- (BOOL)setAsync:(Opt)opt drive:(NSInteger)id value:(NSInteger)val
{
    try {
        [self emu]->setAsync(opt, val, (long)id);
        return true;
    } catch (std::exception &stdex) {
        return false;
    }
}

- (BOOL)setAsync:(Opt)opt drive:(NSInteger)id enable:(BOOL)val
{
    try {
        [self emu]->setAsync(opt, val ? 1 : 0, (long)id);
        return true;
    } catch (std::exception &stdex) {
        return false;
    }
}

- (void)setModel:(ModelPreset)model
{
    [self emu]->set(model);
}

- (void)setAsyncModel:(ModelPreset)model
{
    [self emu]->setAsync(model);
}

- (void)setAsyncMonitor:(MonitorPreset)monitor
{
    [self emu]->setAsync(monitor);
}

- (void)setAsyncProfile:(ProfilePreset)profile
{
    [self emu]->setAsync(profile);
}

static NSArray<NSArray<NSNumber *> *> *
toArray(const OptionList &options)
{
    NSMutableArray<NSArray<NSNumber *> *> *result = [NSMutableArray array];
    for (auto &o : options) {
        [result addObject:@[ @((NSInteger)o.option), @(o.id), @(o.value) ]];
    }
    return result;
}

+ (NSArray<NSArray<NSNumber *> *> *)optionsForModel:(ModelPreset)model
{
    return toArray(VirtualC64::presetOptions(model));
}

+ (NSArray<NSArray<NSNumber *> *> *)optionsForMonitor:(MonitorPreset)monitor
{
    return toArray(VirtualC64::presetOptions(monitor));
}

+ (NSArray<NSArray<NSNumber *> *> *)optionsForProfile:(ProfilePreset)profile
{
    return toArray(VirtualC64::presetOptions(profile));
}

- (void)exportConfig:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { [self emu]->exportConfig([url fileSystemRepresentation]); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)wakeUp
{
    [self emu]->wakeUp();
}

- (void)stepInto
{
    // Stepping is only possible if the emulator is not running. The GUI
    // validates this, so a rejected request is ignored here
    try { [self emu]->stepInto(); } catch (Error &) { }
}

- (void)stepOver
{
    // Stepping is only possible if the emulator is not running. The GUI
    // validates this, so a rejected request is ignored here
    try { [self emu]->stepOver(); } catch (Error &) { }
}

- (void)stepCycle
{
    // Stepping is only possible if the emulator is not running. The GUI
    // validates this, so a rejected request is ignored here
    try { [self emu]->stepCycle(); } catch (Error &) { }
}

- (void)finishLine
{
    // Stepping is only possible if the emulator is not running. The GUI
    // validates this, so a rejected request is ignored here
    try { [self emu]->finishLine(); } catch (Error &) { }
}

- (void)finishFrame
{
    // Stepping is only possible if the emulator is not running. The GUI
    // validates this, so a rejected request is ignored here
    try { [self emu]->finishFrame(); } catch (Error &) { }
}

- (BOOL) isRom:(RomType)type url:(NSURL *)url
{
    if (auto t = [self romType:url])
        return *t == type;

    return false;
}
    
- (void)installOpenRoms
{
    [self emu]->c64.installOpenRoms();
}

- (RomType *)romType:(NSURL *)url
{
    if (url) {
        if (auto type = RomFile::romType(fs::path(url.fileSystemRepresentation)))
            return new RomType(*type);
    }
    return nil;
}

- (void) loadRom:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { [self emu]->c64.loadRom(string([url fileSystemRepresentation])); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)loadRom:(NSURL *)url exception:(ExceptionWrapper *)ex type:(RomType)type
{
    try { [self emu]->c64.loadRom(string([url fileSystemRepresentation]), type); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void) saveRom:(RomType)type url:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { [self emu]->c64.saveRom(string([url fileSystemRepresentation]), type); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void) deleteRom:(RomType)type
{
    [self emu]->c64.deleteRom(type);
}

- (void)flashFile:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { [self emu]->c64.flash(fs::path(url.fileSystemRepresentation)); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)putAsync:(Cmd)type
{
    [self emu]->putAsync(type, 0);
}

- (void)putAsync:(Cmd)type value:(NSInteger)value
{
    [self emu]->putAsync(type, value);
}

- (void)putAsync:(Cmd)type value:(NSInteger)value value2:(NSInteger)value2
{
    [self emu]->putAsync(type, value, value2);
}

- (void)putAsync:(Cmd)type key:(KeyCmd)cmd
{
    [self emu]->putAsync(type, cmd);
}

- (void)putAsync:(Cmd)type coord:(CoordCmd)cmd
{
    [self emu]->putAsync(type, cmd);
}

- (void)putAsync:(Cmd)type action:(GamePadCmd)cmd
{
    [self emu]->putAsync(type, cmd);
}

@end


//
// Defaults
//

@implementation DefaultsProxy

- (DefaultsAPI *)props
{
    return (DefaultsAPI *)obj;
}

- (void)load:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { return [self props]->load([url fileSystemRepresentation]); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)save:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { return [self props]->save([url fileSystemRepresentation]); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)register:(NSString *)key value:(NSString *)value
{
    [self props]->setFallback(string([key UTF8String]), string([value UTF8String]));
}

- (NSString *)getString:(NSString *)key
{
    auto result = [self props]->getRaw([key UTF8String]);
    return @(result.c_str());
}

- (NSInteger)getInt:(NSString *)key
{
    return [self props]->get([key UTF8String]);
}

- (NSInteger)getOpt:(Opt)option
{
    return [self props]->get(option);
}

- (NSInteger)getOpt:(Opt)option nr:(NSInteger)nr
{
    return [self props]->get(option, nr);
}

- (void)setKey:(NSString *)key value:(NSString *)value
{
    [self props]->set(string([key UTF8String]), string([value UTF8String]));
}

- (void)setOpt:(Opt)option value:(NSInteger)value
{
    [self props]->set(option, value);
}

- (void)setOpt:(Opt)option nr:(NSInteger)nr value:(NSInteger)value
{
    [self props]->set(option, value, {nr});
}

- (void)removeAll
{
    [self props]->remove();
}

- (void)removeKey:(NSString *)key
{
    [self props]->remove(string([key UTF8String]));
}

- (void)remove:(Opt)option
{
    [self props]->remove(option);
}

- (void)remove:(Opt) option nr:(NSInteger)nr
{
    [self props]->remove(option, {nr});
}

@end


//
// C64
//

@implementation C64Proxy

- (C64API *)c64
{
    return (C64API *)obj;
}

- (C64Info)info
{
    return [self c64]->getInfo();
}

- (C64Info)cachedInfo
{
    return [self c64]->getCachedInfo();
}

- (NSInteger)autoInspectionMask
{
    return (NSInteger)[self c64]->getAutoInspectionMask();
}

- (void)setAutoInspectionMask:(NSInteger)mask
{
    return [self c64]->setAutoInspectionMask(u64(mask));
}

- (NSString *)stateString
{
    std::stringstream ss;
    [self c64]->dump(Category::Trace, ss);
    return @(ss.str().c_str());
}

- (EventSlotInfo)cachedSlotInfo:(NSInteger)slot
{
    // return [self c64]->getSlotInfo(slot);
    return [self c64]->getCachedInfo().slotInfo[slot];
}

- (RomTraits)getRomTraits:(RomType)type
{
    return [self c64]->getRomTraits(type);
}

- (RomTraits)basicRom
{
    return [self getRomTraits:RomType::C64_BASIC];
}

- (RomTraits)charRom
{
    return [self getRomTraits:RomType::C64_CHAR];
}

- (RomTraits)kernalRom
{
    return [self getRomTraits:RomType::C64_KERNAL];
}

- (RomTraits)vc1541Rom
{
    return [self getRomTraits:RomType::C64_VC1541];
}

- (void)loadSnapshotFromUrl:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { [self c64]->loadSnapshot([url fileSystemRepresentation]); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)saveSnapshotToUrl:(NSURL *)url compressor:(Compressor)c exception:(ExceptionWrapper *)ex
{
    try { [self c64]->saveSnapshot([url fileSystemRepresentation], c); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)loadWorkspace:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { [self c64]->loadWorkspace([url fileSystemRepresentation]); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (RVMProxy *)rvm
{
    auto info = [self c64]->getRVMInfo();
    return info ? [[RVMProxy alloc] initWith:new RVMInfo(*info)] : nil;
}

- (BOOL)isWorkspaceOption:(NSInteger)opt
{
    return [self c64]->isWorkspaceOption(Opt(opt));
}

- (void)loadVm:(NSURL *)url snapshot:(NSString *)uuid exception:(ExceptionWrapper *)ex
{
    try {
        auto snapshot = uuid ? utl::UUID::fromString([uuid UTF8String]) : utl::UUID();
        [self c64]->loadVm([url fileSystemRepresentation], snapshot);
    }
    catch (const std::exception &error) { [ex save:error]; }
}

- (void)saveVmAsAsync:(NSURL *)url
{
    [self c64]->saveVmAsAsync([url fileSystemRepresentation]);
}

- (void)saveSnapshotAsync:(Compressor)c
{
    [self c64]->saveSnapshotAsync(c);
}

- (void)removeSnapshot:(NSString *)uuid exception:(ExceptionWrapper *)ex
{
    try { [self c64]->removeSnapshot(utl::UUID::fromString([uuid UTF8String])); }
    catch (const std::exception &error) { [ex save:error]; }
}

+ (NSInteger)maxSnapshots
{
    return C64API::defaultSnapshotLimit();
}

- (NSString *)saveScreenshot:(NSData *)data extension:(NSString *)ext exception:(ExceptionWrapper *)ex
{
    try {

        auto uuid = [self c64]->saveScreenshot((const u8 *)data.bytes, isize(data.length),
                                               [ext UTF8String]);
        return @(uuid.toString().c_str());

    } catch (const std::exception &error) { [ex save:error]; }
    return nil;
}

- (void)removeScreenshot:(NSString *)uuid exception:(ExceptionWrapper *)ex
{
    try { [self c64]->removeScreenshot(utl::UUID::fromString([uuid UTF8String])); }
    catch (const std::exception &error) { [ex save:error]; }
}

- (BOOL)getMessage:(Message *)msg exception:(ExceptionWrapper *)ex
{
    std::exception_ptr exception;

    if (![self c64]->getMsg(*msg, exception)) return NO;

    if (exception) {
        try { std::rethrow_exception(exception); }
        catch (const std::exception &e) { [ex save:e]; }
        catch (...) { ex.what = @"Unknown error"; }
    }
    return YES;
}

@end


//
// CPU
//

@implementation CPUProxy

- (CPUAPI *)cpu
{
    return (CPUAPI *)obj;
}

- (CPUInfo)info
{
    return [self cpu]->getInfo();
}

- (CPUInfo)cachedInfo
{
    return [self cpu]->getCachedInfo();
}

- (NSInteger)loggedInstructions
{
    return [self cpu]->debugger.loggedInstructions();
}

- (void)clearLog
{
    [self cpu]->debugger.clearLog();
}

// DEPPRECATED
- (void)setHex
{
    DasmNumberFormat instrFormat = {

        .prefix = "",
        .radix = 16,
        .upperCase = true,
        .fill = '0',
        .plainZero = false
    };

    DasmNumberFormat dataFormat = {

        .prefix = "",
        .radix = 16,
        .upperCase = true,
        .fill = '0',
        .plainZero = false
    };

    [self cpu]->debugger.setNumberFormat(instrFormat, dataFormat);
}

- (void)setDec
{
    DasmNumberFormat instrFormat = {

        .prefix = "",
        .radix = 10,
        .upperCase = true,
        .fill = '\0',
        .plainZero = false
    };

    DasmNumberFormat dataFormat = {

        .prefix = "",
        .radix = 10,
        .upperCase = true,
        .fill = '0',
        .plainZero = false
    };

    [self cpu]->debugger.setNumberFormat(instrFormat, dataFormat);
}

- (NSString *)disassemble:(NSInteger)addr format:(NSString *)fmt length:(NSInteger *)len
{
    isize length = 0;

    auto result = [self cpu]->debugger.disassemble(u16(addr), [fmt UTF8String], &length);
    *len = (NSInteger)length;
    return @(result.c_str());
}

- (NSString *)disassembleRecorded:(NSInteger)addr format:(NSString *)fmt length:(NSInteger *)len
{
    isize length = 0;

    auto result = [self cpu]->debugger.disassembleRecorded(addr, [fmt UTF8String], &length);
    *len = (NSInteger)length;
    return @(result.c_str());
}

- (BOOL) hasBreakpointWithNr:(NSInteger)nr
{
    return [self cpu]->breakpoints.guardNr(nr).has_value();
}

- (GuardInfo) breakpointWithNr:(NSInteger)nr
{
    return [self cpu]->breakpoints.guardNr(nr).value_or(GuardInfo { });
}

- (BOOL) hasBreakpointAtAddr:(NSInteger)addr
{
    return [self cpu]->breakpoints.guardAt(u32(addr)).has_value();
}

- (GuardInfo) breakpointAtAddr:(NSInteger)addr
{
    return [self cpu]->breakpoints.guardAt(u32(addr)).value_or(GuardInfo { });
}

- (BOOL) hasWatchpointWithNr:(NSInteger)nr
{
    return [self cpu]->watchpoints.guardNr(nr).has_value();
}

- (GuardInfo) watchpointWithNr:(NSInteger)nr
{
    return [self cpu]->watchpoints.guardNr(nr).value_or(GuardInfo { });
}

- (BOOL) hasWatchpointAtAddr:(NSInteger)addr
{
    return [self cpu]->watchpoints.guardAt(u32(addr)).has_value();
}
- (GuardInfo) watchpointAtAddr:(NSInteger)addr
{
    return [self cpu]->watchpoints.guardAt(u32(addr)).value_or(GuardInfo { });
}

- (void) addBreakpointAtAddr:(NSInteger)addr
{
    [self cpu]->breakpoints.setAtAsync(u32(addr));
}

- (void) moveBreakpointWithNr:(NSInteger)nr toAddr:(NSInteger)addr
{
    [self cpu]->breakpoints.moveToAsync(nr, u32(addr));
}

- (void) removeBreakpointWithNr:(NSInteger)nr
{
    [self cpu]->breakpoints.removeAsync(nr);
}

- (void) removeBreakpointAtAddr:(NSInteger)addr
{
    [self cpu]->breakpoints.removeAtAsync(u32(addr));
}

- (void) toggleBreakpointWithNr:(NSInteger)nr
{
    [self cpu]->breakpoints.toggleAsync(nr);
}

- (void) enableBreakpointAtAddr:(NSInteger)addr
{
    [self cpu]->breakpoints.enableAtAsync(u32(addr));
}

- (void) disableBreakpointAtAddr:(NSInteger)addr
{
    [self cpu]->breakpoints.disableAtAsync(u32(addr));
}

- (void) addWatchpointAtAddr:(NSInteger)addr
{
    [self cpu]->watchpoints.setAtAsync(u32(addr));
}

- (void) moveWatchpointWithNr:(NSInteger)nr toAddr:(NSInteger)addr
{
    [self cpu]->watchpoints.moveToAsync(nr, u32(addr));
}

- (void) removeWatchpointWithNr:(NSInteger)nr
{
    [self cpu]->watchpoints.removeAsync(nr);
}

- (void) toggleWatchpointWithNr:(NSInteger)nr
{
    [self cpu]->watchpoints.toggleAsync(nr);
}

@end


//
// CIA
//

@implementation CIAProxy

- (CIAAPI *)cia
{
    return (CIAAPI *)obj;
}

- (CIAConfig)config
{
    return [self cia]->getConfig();
}

- (CIAInfo)info
{
    return [self cia]->getInfo();
}

- (CIAInfo)cachedInfo
{
    return [self cia]->getCachedInfo();
}

- (CIAMetrics)stats
{
    return [self cia]->getMetrics();
}

@end


//
// Memory
//

@implementation MemoryProxy

- (MemoryAPI *)mem
{
    return (MemoryAPI *)obj;
}

- (MemConfig)config
{
    return [self mem]->getConfig();
}

- (MemInfo)info
{
    return [self mem]->getInfo();
}

- (MemInfo)cachedInfo
{
    return [self mem]->getCachedInfo();
}

// Joins the numbers of a dump with 'pads' spaces in front of each number
static NSString *padded(const string &dump, NSInteger pads)
{
    NSString *space = [@"" stringByPaddingToLength:pads withString:@" " startingAtIndex:0];
    NSString *trimmed = [@(dump.c_str()) stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
    NSArray *numbers = [trimmed componentsSeparatedByString:@" "];
    return [space stringByAppendingString:[numbers componentsJoinedByString:space]];
}

- (NSString *)hexDump:(NSInteger)addr bytes:(NSInteger)bytes src:(MemType)src
{
    return padded([self mem]->debugger.hexDump(src, (u16)addr, bytes), 2);
}

- (NSString *)decDump:(NSInteger)addr bytes:(NSInteger)bytes src:(MemType)src
{
    return padded([self mem]->debugger.decDump(src, (u16)addr, bytes), 1);
}

- (NSString *)ascDump:(NSInteger)addr bytes:(NSInteger)bytes src:(MemType)src
{
    return @([self mem]->debugger.ascDump(src, (u16)addr, bytes).c_str());
}

@end


//
// VICII
//

@implementation VICIIProxy

- (VICIIAPI *)vicii
{
    return (VICIIAPI *)obj;
}

- (VICIITraits)traits
{
    return [self vicii]->getTraits();
}

- (VICIIConfig)config
{
    return [self vicii]->getConfig();
}

- (VICIIInfo)info 
{
    return [self vicii]->getInfo();
}

- (VICIIInfo)cachedInfo
{
    return [self vicii]->getCachedInfo();
}

- (SpriteInfo)getSpriteInfo:(NSInteger)sprite
{
    return [self vicii]->getSpriteInfo((unsigned)sprite);
}

- (NSColor *)color:(NSInteger)nr
{
    assert (0 <= nr && nr < 16);
    
    u32 color = [self vicii]->getColor((unsigned)nr);
    u8 r = color & 0xFF;
    u8 g = (color >> 8) & 0xFF;
    u8 b = (color >> 16) & 0xFF;
    
	return [NSColor colorWithCalibratedRed:(float)r/255.0
                                     green:(float)g/255.0
                                      blue:(float)b/255.0
                                     alpha:1.0];
}

- (UInt32)rgbaColor:(NSInteger)nr palette:(Palette)palette
{
    assert (0 <= nr && nr < 16);
    return [self vicii]->getColor((unsigned)nr, palette);
}

@end


//
// SID
//

@implementation SIDProxy

- (SIDAPI *)bridge
{
    return (SIDAPI *)obj;
}

- (SIDInfo)getInfo:(NSInteger)nr
{
    return [self bridge]->getInfo((unsigned)nr);
}

- (float)drawWaveform:(u32 *)buffer
                    w:(NSInteger)w
                    h:(NSInteger)h
                scale:(float)s
                color:(u32)c
               source:(NSInteger)source
{
    return [self bridge]->draw(buffer, w, h, s, c, source);
}

- (float)drawWaveform:(u32 *)buffer
                 size:(NSSize)size
                scale:(float)s
                color:(u32)c
               source:(NSInteger)source
{
    return [self drawWaveform:buffer
                            w:(NSInteger)size.width
                            h:(NSInteger)size.height
                        scale:s
                        color:c
                       source:source];
}

@end


//
// Audio port
//

@implementation AudioPortProxy

- (AudioPortAPI *)port
{
    return (AudioPortAPI *)obj;
}

- (AudioPortMetrics)stats
{
    return [self port]->getMetrics();
}

- (NSInteger)copyMono:(float *)target size:(NSInteger)n
{
    return [self port]->copyMono(target, n);
}

- (NSInteger)copyStereo:(float *)target1 buffer2:(float *)target2 size:(NSInteger)n
{
    return [self port]->copyStereo(target1, target2, n);
}

- (NSInteger)copyInterleaved:(float *)target size:(NSInteger)n
{
    return [self port]->copyInterleaved(target, n);
}

@end


//
// Video port
//

@implementation VideoPortProxy

- (VideoPortAPI *)port
{
    return (VideoPortAPI *)obj;
}

- (void)lockTexture
{
    [self port]->lockTexture();
}

- (void)unlockTexture
{
    [self port]->unlockTexture();
}

/*
- (u32 *)oldTexture
{
    return [self port]->oldGetTexture();
}

- (u32 *)oldDmaTexture
{
    return [self port]->oldGetXrayTexture();
}
*/

- (void)texture:(const u32 **)ptr nr:(NSInteger *)nr
{
    isize frame;

    *ptr = [self port]->getTexture(&frame);
    *nr = frame;
}

- (void)dmaTexture:(const u32 **)ptr nr:(NSInteger *)nr
{
    isize frame;

    *ptr = [self port]->getXrayTexture(&frame);
    *nr = frame;
}

- (void)innerArea:(NSInteger *)x1 x2:(NSInteger *)x2 y1:(NSInteger *)y1 y2:(NSInteger *)y2
{
    isize xx1, xx2, yy1, yy2;
    [self port]->findInnerArea(xx1, xx2, yy1, yy2);

    *x1 = (NSInteger)xx1;
    *x2 = (NSInteger)xx2;
    *y1 = (NSInteger)yy1;
    *y2 = (NSInteger)yy2;
}

- (void)innerAreaNormalized:(double *)x1 x2:(double *)x2 y1:(double *)y1 y2:(double *)y2
{
    double xx1, xx2, yy1, yy2;
    [self port]->findInnerAreaNormalized(xx1, xx2, yy1, yy2);

    *x1 = (double)xx1;
    *x2 = (double)xx2;
    *y1 = (double)yy1;
    *y2 = (double)yy2;
}

@end


//
// Control port
//

@implementation ControlPortProxy

@synthesize mouse;
@synthesize joystick;

- (instancetype) initWith:(void *)ref emu:(VirtualC64 *)emuref
{
    if (self = [super initWith:ref emu:emuref]) {

        ControlPortAPI *port = (ControlPortAPI *)obj;
        joystick = [[JoystickProxy alloc] initWith:&port->joystick];
        mouse = [[MouseProxy alloc] initWith:&port->mouse];
    }
    return self;
}

- (ControlPortAPI *)port
{
    return (ControlPortAPI *)obj;
}

@end


//
// Expansion port
//

@implementation ExpansionPortProxy

- (ExpansionPortAPI *)eport
{
    return (ExpansionPortAPI *)obj;
}

- (VirtualC64 *)emu
{
    return (VirtualC64 *)emu;
}

- (CartridgeTraits)traits
{
    return [self eport]->getCartridgeTraits();
}

- (CartridgeInfo)info
{
    return [self eport]->getInfo();
}

- (CartridgeInfo)cachedInfo
{
    return [self eport]->getCachedInfo();
}

- (CartridgeRomInfo)getRomInfo:(NSInteger)nr
{
    return [self eport]->getRomInfo(nr);
}

- (BOOL)cartridgeAttached
{
    return [self eport]->getCartridgeTraits().type != CartridgeType::NONE;
}
 
- (void)attachCartridge:(NSURL *)url reset:(BOOL)reset exception:(ExceptionWrapper *)ex
{
    try { [self eport]->attachCartridge(fs::path(url.fileSystemRepresentation), reset); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)attachReuCartridge:(NSInteger)capacity
{
    [self eport]->attachReu(capacity);
}

- (void)attachGeoRamCartridge:(NSInteger)capacity
{
    [self eport]->attachGeoRam(capacity);
}

- (void)attachIsepicCartridge
{
    [self eport]->attachIsepicCartridge();
}

- (void)detachCartridge
{
    [self eport]->detachCartridge();
}

- (void)writeToFile:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { [self eport]->exportCRT(fs::path(url.fileSystemRepresentation)); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

@end


//
// User port
//

@implementation UserPortProxy

@synthesize rs232;

- (instancetype) initWith:(void *)ref emu:(VirtualC64 *)emuref
{
    if (self = [super initWith:ref emu:emuref]) {

        UserPortAPI *port = (UserPortAPI *)obj;
        rs232 = [[RS232Proxy alloc] initWith:&port->rs232];
    }
    return self;
}

- (RS232API *)port
{
    return (RS232API *)obj;
}

@end


//
// Serial port
//

@implementation SerialPortProxy

- (SerialPortAPI *)iec
{
    return (SerialPortAPI *)obj;
}

@end


//
// RS232
//

@implementation RS232Proxy

- (RS232API *)rs232
{
    return (RS232API *)obj;
}

- (NSInteger)readIncomingPrintableByte
{
    return [self rs232]->readIncomingPrintableByte();
}

- (NSInteger)readOutgoingPrintableByte
{
    return [self rs232]->readOutgoingPrintableByte();
}

@end


//
// Keyboard
//

@implementation KeyboardProxy

- (KeyboardAPI *)kb
{
    return (KeyboardAPI *)obj;
}

- (VirtualC64 *)emu
{
    return (VirtualC64 *)emu;
}

- (BOOL)isPressed:(NSInteger)nr
{
    return [self kb]->isPressed(nr);
}

- (void)pressKey:(NSInteger)nr
{
    [self kb]->press(C64Key(nr));
}

- (void)releaseKey:(NSInteger)nr
{
    [self kb]->release(C64Key(nr));
}

- (void)releaseKey:(NSInteger)nr delay:(double)delay
{
    [self kb]->release(C64Key(nr), delay);
}

- (void)releaseAll
{
    [self kb]->releaseAll();
}

- (void)releaseAllWithDelay:(double)delay
{
    [self kb]->releaseAll(delay);
}

- (void)toggleKey:(NSInteger)nr
{
    [self kb]->toggle(C64Key(nr));
}

- (void)toggleKeyAtRow:(NSInteger)row col:(NSInteger)col
{
    [self kb]->toggle(C64Key(row, col).nr);
}

- (void)autoType:(NSString *)text
{
    [self kb]->autoType(string([text UTF8String]));
}

- (void)abortTyping
{
    [self kb]->abortTyping();
}

@end


//
// Mouse
//

@implementation MouseProxy

- (MouseAPI *)mouse
{
    return (MouseAPI *)obj;
}

- (void)setXY:(NSPoint)pos
{
    [self mouse]->setXY(pos.x, pos.y);
}

- (void)setDxDy:(NSPoint)pos
{
    [self mouse]->setDxDy((double)pos.x, (double)pos.y);
}

- (void)trigger:(GamePadAction)event
{
    [self mouse]->trigger(event);
}

- (BOOL)detectShakeAbs:(NSPoint)pos
{
    return [self mouse]->detectShakeXY(pos.x, pos.y);
}

- (BOOL)detectShakeRel:(NSPoint)pos
{
    return [self mouse]->detectShakeDxDy(pos.x, pos.y);
}

@end


//
// Joystick
//

@implementation JoystickProxy

- (JoystickAPI *)joystick
{
    return (JoystickAPI *)obj;
}

- (JoystickInfo)info
{
    return [self joystick]->getInfo();
}

- (JoystickInfo)cachedInfo
{
    return [self joystick]->getCachedInfo();
}

- (void)trigger:(GamePadAction)event
{
    [self joystick]->trigger(event);
}

@end


//
// Drive
//

@implementation DriveProxy

- (DriveAPI *)drive
{
    return (DriveAPI *)obj;
}

- (VirtualC64 *)emu
{
    return (VirtualC64 *)emu;
}

- (DriveConfig)config
{
    return [self drive]->getConfig();
}

- (DriveInfo)info
{
    return [self drive]->getInfo();
}

- (DriveInfo)cachedInfo
{
    return [self drive]->getCachedInfo();
}

- (void)insert:(NSURL *)url protected:(BOOL)wp exception:(ExceptionWrapper *)ex
{
    try { [self drive]->insert(fs::path(url.fileSystemRepresentation), wp); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)insertBlankDisk:(FSFormat)fsType name:(NSString *)name url:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { [self drive]->insertBlankDisk(fsType, [name UTF8String], url ? fs::path(url.fileSystemRepresentation) : fs::path()); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)ejectDisk
{
    [self drive]->ejectDisk();
}

- (void)writeToFile:(NSURL *)path exception:(ExceptionWrapper *)ex
{
    try { [self drive]->save(fs::path(path.fileSystemRepresentation)); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)saveFiles:(NSURL *)path exception:(ExceptionWrapper *)ex
{
    try { [self drive]->saveFiles(fs::path(path.fileSystemRepresentation)); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

@end


//
// Disk analyzer
//

@implementation DiskAnalyzerProxy

- (DiskAnalyzer *)analyzer
{
    return (DiskAnalyzer *)obj;
}

- (instancetype) initWithDrive:(DriveProxy *)drive
{
    NSLog(@"DiskAnalyzerProxy::initWithDrive");

    if (!(self = [super init])) return self;
    obj = new DiskAnalyzer(((VirtualC64 *)drive->emu)->getDrive([drive info].id));

    return self;
}

- (void)dealloc
{
    NSLog(@"DiskAnalyzerProxy::dealloc");
    
    if (obj) delete (DiskAnalyzer *)obj;
}

- (NSInteger)lengthOfTrack:(Track)t
{
    return [self analyzer]->lengthOfTrack(t);
}

- (NSInteger)lengthOfHalftrack:(Halftrack)ht
{
    return [self analyzer]->lengthOfHalftrack(ht);
}

- (NSString *)getLogbook:(Halftrack)ht
{
    string s = [self analyzer]->getLogbook(ht);
    return [NSString stringWithUTF8String:s.c_str()];
}

- (SectorLayout)sectorInfo:(Halftrack)ht sector:(Sector)s
{
    return [self analyzer]->sectorLayout(ht, s);
}

- (const char *)trackBitsAsString:(Halftrack)ht
{
    return [self analyzer]->trackBitsAsString(ht);
}

- (const char *)diskNameAsString
{
    return [self analyzer]->diskNameAsString();
}

- (const char *)sectorHeaderBytesAsString:(Halftrack)ht sector:(Sector)nr hex:(BOOL)hex
{
    return [self analyzer]->sectorHeaderBytesAsString(ht, nr, hex);
}

- (const char *)sectorDataBytesAsString:(Halftrack)ht sector:(Sector)nr hex:(BOOL)hex
{
    return [self analyzer]->sectorDataBytesAsString(ht, nr, hex);
}

@end


//
// Datasette
//

@implementation DatasetteProxy

- (DatasetteAPI *)datasette
{
    return (DatasetteAPI *)obj;
}

- (VirtualC64 *)emu
{
    return (VirtualC64 *)emu;
}

- (DatasetteInfo)info
{
    return [self datasette]->getInfo();
}

- (DatasetteInfo)cachedInfo
{
    return [self datasette]->getCachedInfo();
}

- (void)pressPlay
{
    [self emu]->putAsync(Cmd::DATASETTE_PLAY);
}

- (void)pressStop
{
    [self emu]->putAsync(Cmd::DATASETTE_STOP);
}

- (void)rewind
{
    [self emu]->putAsync(Cmd::DATASETTE_REWIND);
}

- (void)ejectTape
{
    [self emu]->datasette.ejectTape();
}

- (void)insertTape:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { [self emu]->datasette.insertTape(fs::path(url.fileSystemRepresentation)); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)exportTape:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { [self emu]->datasette.exportTape(fs::path(url.fileSystemRepresentation)); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

@end


//
// XRay
//

@implementation XRayProxy

- (XRayAPI *)debugger
{
    return (XRayAPI *)obj;
}

- (XRayConfig)getConfig
{
    return [self debugger]->getConfig();
}

@end


//
// Logic analyzer
//

@implementation LogicAnalyzerProxy {

    std::vector<LogicAnalyzerSample> trace;
}

- (LogicAnalyzerAPI *)la
{
    return (LogicAnalyzerAPI *)obj;
}

- (LogicAnalyzerConfig)getConfig
{
    return [self la]->getConfig();
}

- (void)cacheTrace
{
    trace = [self la]->getTrace();
}

- (NSInteger)traceCount
{
    return (NSInteger)trace.size();
}

- (LogicAnalyzerSample)traceSample:(NSInteger)nr
{
    // The core delivers the oldest sample first
    return trace[trace.size() - 1 - nr];
}

- (BOOL)hasBeamtrap
{
    return [self la]->beamtraps.guardNr(0).has_value();
}

- (BOOL)beamtrapEnabled
{
    return [self la]->beamtraps.guardNr(0).value_or(GuardInfo { }).enabled;
}

- (NSInteger)beamtrapAddr
{
    return [self la]->beamtraps.guardNr(0).value_or(GuardInfo { }).addr;
}

- (void)setBeamtrapAt:(NSInteger)addr exception:(ExceptionWrapper *)ex
{
    try { [self la]->beamtraps.setAt(u32(addr)); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)moveBeamtrapTo:(NSInteger)addr exception:(ExceptionWrapper *)ex
{
    try { [self la]->beamtraps.moveTo(0, u32(addr)); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)enableBeamtrap:(BOOL)value
{
    // Fails if the trap has been deleted in the meantime, which is fine
    try {
        value ? [self la]->beamtraps.enable(0) : [self la]->beamtraps.disable(0);
    } catch (std::exception &) { }
}

+ (NSString *)symbolize:(NSInteger)addr type:(MemType)type
{
    return @(LogicAnalyzerAPI::symbolize(u16(addr), type).c_str());
}

@end


//
// Remote manager
//

@implementation RemoteManagerProxy

- (RemoteManagerAPI *)manager
{
    return (RemoteManagerAPI *)obj;
}

+ (instancetype)make:(RemoteManagerAPI *)manager
{
    if (manager == nullptr) { return nil; }

    RemoteManagerProxy *proxy = [[self alloc] initWith: manager];
    return proxy;
}

- (RemoteManagerInfo)info
{
    return [self manager]->getInfo();
}

@end


//
// RetroShell
//

@implementation RetroShellProxy

- (RetroShellAPI *)shell
{
    return (RetroShellAPI *)obj;
}

+ (instancetype)make:(RetroShellAPI *)shell
{
    if (shell == nullptr) { return nil; }
    
    RetroShellProxy *proxy = [[self alloc] initWith: shell];
    return proxy;
}

-(RetroShellInfo)info
{
    return [self shell]->getInfo();
}

-(NSString *)getText
{
	return @([self shell]->text().c_str());
}

- (void)pressKey:(char)c
{
	[self shell]->press(c);
}

- (void)pressSpecialKey:(RSKey)key
{
    [self shell]->press(key);
}

- (void)pressSpecialKey:(RSKey)key shift:(BOOL)shift
{
    [self shell]->press(key, shift);
}

- (void)executeScript:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try { [self shell]->execScriptAsync(fs::path(url.fileSystemRepresentation)); }
    catch (std::exception &stdex) { [ex save:stdex]; }
}

- (void)executeString:(NSString *)str
{
    [self shell]->execScriptAsync(std::string([str UTF8String]));
}

@end


//
// AnyFile
//

@implementation AnyFileProxy

- (AnyFile *)file
{
    return (AnyFile *)obj;
}

+ (instancetype)make:(AnyFile *)file
{
    return file ? [[self alloc] initWith:file] : nil;
}

- (NSURL *)path
{
    auto nsPath = @([self file]->path.c_str());
    return [NSURL fileURLWithPath:nsPath];
}

- (NSInteger)size
{
    return [self file]->getSize();
}

- (u64)fnv
{
    return [self file]->fnv64();
}

- (void)setPath:(NSURL *)path
{
    [self file]->path = [path fileSystemRepresentation];
}

- (NSInteger)writeToFile:(NSURL *)path exception:(ExceptionWrapper *)ex
{
    try { return [self file]->writeToFile([path fileSystemRepresentation]); }
    catch(Error &error) { [ex save:error]; return 0; }
}

- (void)dealloc
{
    delete (AnyFile *)obj;
}

@end


//
// RVM
//

@implementation ZipArchiveProxy

- (utl::ZipArchive *)zip
{
    return (utl::ZipArchive *)obj;
}

+ (instancetype)openWithUrl:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try {
        return [[self alloc] initWith:new utl::ZipArchive([url fileSystemRepresentation])];
    } catch (const std::exception &error) { [ex save:error]; }
    return nil;
}

- (void)dealloc
{
    delete [self zip];
}

- (NSArray<NSString *> *)files
{
    NSMutableArray<NSString *> *result = [NSMutableArray new];

    for (const auto &name : [self zip]->listFiles()) {

        // Most archives store the names in UTF-8. Old ones use the code page of the author's computer.
        NSString *str = [NSString stringWithUTF8String:name.c_str()];
        if (!str) str = [NSString stringWithCString:name.c_str() encoding:NSISOLatin1StringEncoding];

        // Archives created on Windows may contain backslashes
        [result addObject:[str stringByReplacingOccurrencesOfString:@"\\" withString:@"/"]];
    }
    return result;
}

- (NSData *)uncompress:(NSInteger)nr limit:(NSInteger)limit exception:(ExceptionWrapper *)ex
{
    try {

        [self zip]->sizeLimit = limit;
        const auto data = [self zip]->uncompress([self zip]->listFiles().at(nr));
        return [NSData dataWithBytes:data.data() length:data.size()];

    } catch (const std::exception &error) { [ex save:error]; }
    return nil;
}

- (BOOL)unpack:(NSInteger)nr to:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    try {

        const auto name = [self zip]->listFiles().at(nr);
        const auto target = fs::path([url fileSystemRepresentation]);

        // The archive decides about the location inside the folder. Move the file up afterwards.
        const auto folder = target.parent_path() / ".unpacked";
        fs::create_directories(folder);

        [self zip]->sizeLimit = 1024 * 1024 * 1024;
        [self zip]->uncompress(name, folder);
        fs::rename(folder / name, target);
        fs::remove_all(folder);
        return YES;

    } catch (const std::exception &error) { [ex save:error]; }
    return NO;
}

@end

@implementation RVMProxy

- (RVMInfo *)info
{
    return (RVMInfo *)obj;
}

+ (instancetype)openWithUrl:(NSURL *)url exception:(ExceptionWrapper *)ex
{
    using namespace retro::vault;

    try {

        RVMFile rvm(RVMFile::Open, [url fileSystemRepresentation]);
        return [[self alloc] initWith:new RVMInfo { rvm.root(), rvm.getManifest() }];

    } catch (const std::exception &error) { [ex save:error]; }
    return nil;
}

- (void)dealloc
{
    delete [self info];
}

- (NSURL *)url
{
    return [NSURL fileURLWithPath:@([self info]->path.c_str())];
}

- (NSURL *)workspaceUrl
{
    auto path = [self info]->path / retro::vault::RVMFile::workspaceDir;
    return [NSURL fileURLWithPath:@(path.c_str())];
}

- (NSURL *)mediaUrl
{
    auto path = [self info]->path / retro::vault::RVMFile::mediaDir;
    return [NSURL fileURLWithPath:@(path.c_str())];
}

- (NSURL *)screenshotUrl
{
    auto path = [self info]->path / retro::vault::RVMFile::screenshotDir;
    return [NSURL fileURLWithPath:@(path.c_str())];
}

- (NSString *)name
{
    return @([self info]->manifest.name.c_str());
}

- (BOOL)isC64
{
    return [self info]->manifest.isC64();
}

- (BOOL)isReadOnly
{
    return [self info]->manifest.isReadOnly();
}

- (NSInteger)snapshotCount
{
    return [self info]->manifest.numSnapshots();
}

- (const retro::vault::SnapshotInfo *)snapshotInfo:(NSInteger)nr
{
    return [self info]->manifest.lookupSnapshot(isize(nr));
}

- (NSString *)snapshotUuid:(NSInteger)nr
{
    auto *info = [self snapshotInfo:nr];
    return info ? @(info->uuid.toString().c_str()) : nil;
}

- (NSDate *)snapshotDate:(NSInteger)nr
{
    auto *info = [self snapshotInfo:nr];
    return info ? [NSDate dateWithTimeIntervalSince1970:NSTimeInterval(info->created)] : nil;
}

- (NSURL *)snapshotUrl:(NSInteger)nr
{
    auto *info = [self snapshotInfo:nr];
    if (!info) return nil;
    auto path = [self info]->path / retro::vault::RVMFile::snapshotDir / info->binary;
    return [NSURL fileURLWithPath:@(path.c_str())];
}

- (NSURL *)snapshotPreviewUrl:(NSInteger)nr
{
    auto *info = [self snapshotInfo:nr];
    if (!info || info->screenshot.empty()) return nil;
    auto path = [self info]->path / retro::vault::RVMFile::snapshotDir / info->screenshot;
    return [NSURL fileURLWithPath:@(path.c_str())];
}

- (NSInteger)screenshotCount
{
    return [self info]->manifest.numScreenshots();
}

- (const retro::vault::ScreenshotInfo *)screenshotInfo:(NSInteger)nr
{
    auto &list = [self info]->manifest.screenshots;
    return nr >= 0 && nr < NSInteger(list.size()) ? &list[nr] : nullptr;
}

- (NSString *)screenshotUuid:(NSInteger)nr
{
    auto *info = [self screenshotInfo:nr];
    return info ? @(info->uuid.toString().c_str()) : nil;
}

- (NSDate *)screenshotDate:(NSInteger)nr
{
    auto *info = [self screenshotInfo:nr];
    return info ? [NSDate dateWithTimeIntervalSince1970:NSTimeInterval(info->created)] : nil;
}

- (NSURL *)screenshotFileUrl:(NSInteger)nr
{
    auto *info = [self screenshotInfo:nr];
    if (!info) return nil;
    auto path = [self info]->path / retro::vault::RVMFile::screenshotDir / info->file;
    return [NSURL fileURLWithPath:@(path.c_str())];
}

@end


//
// DiskImage
//

@implementation DiskImageProxy

+ (ImageInfo)about:(NSURL *)url
{
    if (auto about = DiskImage::about([url fileSystemRepresentation])) {
        return *about;
    } else {
        return { ImageType::UNKNOWN, ImageFormat::UNKNOWN };
    }
}

- (DiskImage *)file
{
    return (DiskImage *)obj;
}

- (NSArray<NSString *> *)describe
{
    const auto vec = [self file]->describeImage();

    NSMutableArray<NSString *> *result =
        [NSMutableArray arrayWithCapacity:vec.size()];

    for (const auto &s : vec) {
        [result addObject:[NSString stringWithUTF8String:s.c_str()]];
    }

    return result;
}

- (NSURL *)path
{
    auto nsPath = @([self file]->path.c_str());
    return [NSURL fileURLWithPath:nsPath];
}

- (NSInteger)size
{
    return [self file]->getSize();
}

- (u64)fnv
{
    return [self file]->fnv64();
}

- (NSInteger)writeToFile:(NSURL *)path exception:(ExceptionWrapper *)ex
{
    try { return [self file]->copy([path fileSystemRepresentation]); }
    catch(Error &error) { [ex save:error]; return 0; }
}

- (ImageType)type
{
    return [self file]->type();
}

- (ImageFormat)format
{
    return [self file]->format();
}

-(ImageInfo)info
{
    return [self file]->info();
}

- (NSInteger)bsize
{
    return [self file]->bsize();
}

- (NSInteger)numCyls
{
    return [self file]->numCyls();
}

- (NSInteger)numHeads
{
    return [self file]->numHeads();
}

- (NSInteger)numTracks
{
    return [self file]->numTracks();
}

- (NSInteger)numSectors
{
    return [self file]->numSectors(0);
}

- (NSInteger)numBlocks
{
    return [self file]->numBlocks();
}

- (NSInteger)numBytes
{
    return [self file]->numBytes();
}

- (NSInteger)readByte:(NSInteger)b offset:(NSInteger)offset
{
    return [self file]->readByte(b * [self bsize] + offset);
}

- (NSString *)asciidump:(NSInteger)b offset:(NSInteger)offset len:(NSInteger)len
{
    string result;
    auto p = [self file]->byteView(b * [self bsize] + offset, len).data();

    for (isize i = 0; i < len; i++) {
        result += isprint(int(p[i])) ? char(p[i]) : '.';
    }

    return @(result.c_str());
}

@end


//
// FloppyDiskImage
//

@implementation FloppyDiskImageProxy

+ (ImageInfo)about:(NSURL *)url
{
    if (auto about = FloppyDiskImage::about([url fileSystemRepresentation])) {
        return *about;
    } else {
        return { ImageType::UNKNOWN, ImageFormat::UNKNOWN };
    }
}

- (FloppyDiskImage *)image
{
    return (FloppyDiskImage *)obj;
}

+ (instancetype)make:(void *)file
{
    return file ? [[self alloc] initWith:file] : nil;
}

+ (instancetype)makeWithDrive:(DriveProxy *)proxy
                       format:(ImageFormat)fmt
                    exception:(ExceptionWrapper *)ex
{
    /*
    auto drive = (DriveAPI *)proxy->obj;
    try { return [self make: drive->drive->exportDisk(fmt).release()]; }
    catch(Error &error) { [ex save:error]; return nil; }
    */
    return nil;
}

- (Diameter)diameter
{
    return [self image]->getDiameter();
}

- (Density)density
{
    return [self image]->getDensity();
}

- (BOOL)isSD
{
    return [self image]->isSD();
}

- (BOOL)isDD
{
    return [self image]->isDD();
}

- (BOOL)isHD
{
    return [self image]->isHD();
}

@end
