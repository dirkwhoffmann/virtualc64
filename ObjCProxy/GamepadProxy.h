// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

// A connected game pad (snapshot of rilib's GamepadInfo)
@interface GamepadInfoProxy : NSObject

@property (readonly) NSInteger padId;
@property (readonly) NSString *name;
@property (readonly) NSString *guid;
@property (readonly) NSString *type;
@property (readonly) NSString *connection;
@property (readonly) NSInteger vendorId;
@property (readonly) NSInteger productId;
@property (readonly) NSInteger productVersion;
@property (readonly) NSString *mapping;
@property (readonly) NSString *defaultMapping;
@property (readonly) NSString *mappingLogic;
@property (readonly) BOOL known;

@end

// Receives the events of the game pad manager (called from inside poll)
NS_SWIFT_UI_ACTOR
@protocol GamepadManagerDelegate

- (void)gamepadAdded:(NSInteger)padId;
- (void)gamepadRemoved:(NSInteger)padId;
- (void)gamepadAxis:(NSInteger)padId axis:(NSInteger)axis value:(NSInteger)value;
- (void)gamepadButton:(NSInteger)padId button:(NSInteger)button down:(BOOL)down;

@end

// Wraps rilib's game pad manager (retro::input::GamepadManager)
NS_SWIFT_UI_ACTOR
@interface GamepadManagerProxy : NSObject

@property (weak, nullable) id<GamepadManagerDelegate> delegate;

// Supplies the user's mapping for a GUID (empty string = no override)
@property (copy, nullable) NSString * (^mappingProvider)(NSString *guid);

- (BOOL)start;
- (void)stop;
@property (readonly) BOOL isRunning;

- (void)poll;

- (NSInteger)addMappings:(NSString *)database;
- (BOOL)addMapping:(NSString *)mapping;
- (void)applyStoredMappings;

@property (readonly) NSArray<GamepadInfoProxy *> *gamepads;
- (nullable GamepadInfoProxy *)gamepad:(NSInteger)padId;

// SDL's names of buttons and axes as used in mapping strings ("a", "leftx", ...)
+ (NSString *)buttonName:(NSInteger)button;
+ (NSString *)axisName:(NSInteger)axis;

@end

NS_ASSUME_NONNULL_END
