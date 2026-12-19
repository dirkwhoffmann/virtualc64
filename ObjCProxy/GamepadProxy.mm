// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#import "GamepadProxy.h"
#import "GamepadManager.h"
#import <SDL3/SDL_gamepad.h>

using retro::input::GamepadManager;
using retro::input::GamepadInfo;

static NSString *str(const std::string &s)
{
    NSString *result = [NSString stringWithUTF8String:s.c_str()];
    return result ? result : @"";
}

//
// GamepadInfoProxy
//

@implementation GamepadInfoProxy

@synthesize padId = _padId;
@synthesize name = _name;
@synthesize guid = _guid;
@synthesize type = _type;
@synthesize connection = _connection;
@synthesize vendorId = _vendorId;
@synthesize productId = _productId;
@synthesize productVersion = _productVersion;
@synthesize mapping = _mapping;
@synthesize defaultMapping = _defaultMapping;
@synthesize mappingLogic = _mappingLogic;
@synthesize known = _known;

- (instancetype)initWithInfo:(const GamepadInfo &)info
{
    if (self = [super init]) {

        _padId = info.id;
        _name = str(info.name);
        _guid = str(info.guid);
        _type = str(info.type);
        _connection = str(info.connection);
        _vendorId = info.vendorId;
        _productId = info.productId;
        _productVersion = info.productVersion;
        _mapping = str(info.mapping);
        _defaultMapping = str(info.defaultMapping);
        _mappingLogic = str(info.mappingLogic());
        _known = info.known;
    }
    return self;
}

@end

//
// Delegate adapter (forwards C++ callbacks to the Objective-C delegate)
//

class GamepadDelegateAdapter : public retro::input::GamepadDelegate {

public:

    __weak GamepadManagerProxy *proxy = nil;

    void gamepadAdded(const GamepadInfo &pad) override {
        [proxy.delegate gamepadAdded:pad.id];
    }
    void gamepadRemoved(int padId) override {
        [proxy.delegate gamepadRemoved:padId];
    }
    void gamepadAxis(int padId, uint64_t timestamp, int axis, int value, float normalized) override {
        [proxy.delegate gamepadAxis:padId axis:axis value:value];
    }
    void gamepadButton(int padId, uint64_t timestamp, int button, bool down) override {
        [proxy.delegate gamepadButton:padId button:button down:down];
    }
};

//
// GamepadManagerProxy
//

@implementation GamepadManagerProxy {

    GamepadManager *manager;
    GamepadDelegateAdapter *adapter;
}

@synthesize delegate = _delegate;
@synthesize mappingProvider = _mappingProvider;

- (instancetype)init
{
    if (self = [super init]) {

        manager = new GamepadManager();
        adapter = new GamepadDelegateAdapter();
        adapter->proxy = self;
        manager->setDelegate(adapter);

        manager->setLogger([](GamepadManager::LogLevel level, const std::string &msg) {
            if (level != GamepadManager::LogLevel::Debug) NSLog(@"%s", msg.c_str());
        });

        __weak GamepadManagerProxy *weakSelf = self;
        manager->setMappingProvider([weakSelf](const std::string &guid) -> std::string {
            auto provider = weakSelf.mappingProvider;
            if (!provider) return "";
            NSString *mapping = provider(str(guid));
            return mapping ? std::string(mapping.UTF8String) : "";
        });
    }
    return self;
}

- (void)dealloc
{
    delete manager;
    delete adapter;
}

- (BOOL)start { return manager->start(); }
- (void)stop { manager->stop(); }
- (BOOL)isRunning { return manager->isRunning(); }
- (void)poll { manager->poll(); }

- (NSInteger)addMappings:(NSString *)database
{
    return manager->addMappings(database.UTF8String);
}

- (BOOL)addMapping:(NSString *)mapping
{
    return manager->addMapping(mapping.UTF8String);
}

- (void)applyStoredMappings
{
    manager->applyStoredMappings();
}

- (NSArray<GamepadInfoProxy *> *)gamepads
{
    NSMutableArray *result = [NSMutableArray array];
    for (auto &it : manager->getGamepads()) {
        [result addObject:[[GamepadInfoProxy alloc] initWithInfo:it.second]];
    }
    return result;
}

- (nullable GamepadInfoProxy *)gamepad:(NSInteger)padId
{
    auto *info = manager->getGamepad(int(padId));
    return info ? [[GamepadInfoProxy alloc] initWithInfo:*info] : nil;
}

+ (NSString *)buttonName:(NSInteger)button
{
    const char *name = SDL_GetGamepadStringForButton(SDL_GamepadButton(button));
    return name ? @(name) : [NSString stringWithFormat:@"button%ld", (long)button];
}

+ (NSString *)axisName:(NSInteger)axis
{
    const char *name = SDL_GetGamepadStringForAxis(SDL_GamepadAxis(axis));
    return name ? @(name) : [NSString stringWithFormat:@"axis%ld", (long)axis];
}

@end
