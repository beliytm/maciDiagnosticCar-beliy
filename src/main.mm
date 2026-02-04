/**
 * main.mm - macOS Application Entry Point
 * BMW OEM Diagnostic Software - maciDiagnostic
 * 
 * Features:
 * - Main content area (top)
 * - Log panel for debugging (bottom)
 */

#import <Cocoa/Cocoa.h>
#include "utils/Logger.h"

// =============================================================================
// Log Panel View - Shows application logs at the bottom
// =============================================================================

@interface LogPanelView : NSView
@property (strong, nonatomic) NSScrollView *scrollView;
@property (strong, nonatomic) NSTextView *textView;
@property (strong, nonatomic) NSView *headerView;
@property (strong, nonatomic) NSButton *clearButton;
@property (strong, nonatomic) NSPopUpButton *levelFilter;

- (void)appendLog:(NSString *)logLine withLevel:(Logging::Level)level;
- (void)clearLogs;
@end

@implementation LogPanelView

- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        [self setupView];
    }
    return self;
}

- (void)setupView {
    [self setWantsLayer:YES];
    self.layer.backgroundColor = [[NSColor colorWithRed:0.1 green:0.1 blue:0.1 alpha:1.0] CGColor];
    
    // Header with controls (height: 30)
    CGFloat headerHeight = 30;
    NSRect headerRect = NSMakeRect(0, self.frame.size.height - headerHeight,
                                   self.frame.size.width, headerHeight);
    self.headerView = [[NSView alloc] initWithFrame:headerRect];
    [self.headerView setWantsLayer:YES];
    self.headerView.layer.backgroundColor = [[NSColor colorWithRed:0.12 green:0.12 blue:0.12 alpha:1.0] CGColor];
    self.headerView.autoresizingMask = NSViewWidthSizable | NSViewMinYMargin;
    
    // Title label
    NSTextField *titleLabel = [[NSTextField alloc] initWithFrame:NSMakeRect(10, 5, 100, 20)];
    [titleLabel setStringValue:@"LOG PANEL"];
    [titleLabel setBezeled:NO];
    [titleLabel setDrawsBackground:NO];
    [titleLabel setEditable:NO];
    [titleLabel setSelectable:NO];
    [titleLabel setTextColor:[NSColor colorWithRed:0.5 green:0.5 blue:0.5 alpha:1.0]];
    [titleLabel setFont:[NSFont systemFontOfSize:10 weight:NSFontWeightMedium]];
    [self.headerView addSubview:titleLabel];
    
    // Level filter dropdown
    self.levelFilter = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(100, 4, 85, 22) pullsDown:NO];
    [self.levelFilter addItemsWithTitles:@[@"ALL", @"TRACE", @"DEBUG", @"INFO", @"WARN", @"ERROR"]];
    [self.levelFilter setTarget:self];
    [self.levelFilter setAction:@selector(levelFilterChanged:)];
    [[self.levelFilter cell] setControlSize:NSControlSizeSmall];
    [self.levelFilter setFont:[NSFont systemFontOfSize:11]];
    [self.headerView addSubview:self.levelFilter];
    
    // Clear button
    self.clearButton = [[NSButton alloc] initWithFrame:NSMakeRect(self.frame.size.width - 65, 4, 55, 22)];
    [self.clearButton setTitle:@"Clear"];
    [self.clearButton setBezelStyle:NSBezelStyleRounded];
    [self.clearButton setTarget:self];
    [self.clearButton setAction:@selector(clearLogs)];
    [[self.clearButton cell] setControlSize:NSControlSizeSmall];
    [self.clearButton setFont:[NSFont systemFontOfSize:11]];
    self.clearButton.autoresizingMask = NSViewMinXMargin;
    [self.headerView addSubview:self.clearButton];
    
    [self addSubview:self.headerView];
    
    // Scroll view for logs
    NSRect scrollRect = NSMakeRect(0, 0, self.frame.size.width, self.frame.size.height - headerHeight);
    self.scrollView = [[NSScrollView alloc] initWithFrame:scrollRect];
    [self.scrollView setHasVerticalScroller:YES];
    [self.scrollView setHasHorizontalScroller:NO];
    [self.scrollView setAutohidesScrollers:YES];
    [self.scrollView setBorderType:NSNoBorder];
    self.scrollView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [self.scrollView setDrawsBackground:YES];
    [self.scrollView setBackgroundColor:[NSColor colorWithRed:0.08 green:0.08 blue:0.08 alpha:1.0]];
    
    // Text view for log content
    NSRect textRect = NSMakeRect(0, 0, scrollRect.size.width, scrollRect.size.height);
    self.textView = [[NSTextView alloc] initWithFrame:textRect];
    [self.textView setEditable:NO];
    [self.textView setSelectable:YES];
    [self.textView setRichText:YES];
    [self.textView setBackgroundColor:[NSColor colorWithRed:0.08 green:0.08 blue:0.08 alpha:1.0]];
    [self.textView setTextContainerInset:NSMakeSize(5, 5)];
    [self.textView setFont:[NSFont fontWithName:@"Menlo" size:11]];
    [self.textView setAutoresizingMask:NSViewWidthSizable];
    [[self.textView textContainer] setWidthTracksTextView:YES];
    
    [self.scrollView setDocumentView:self.textView];
    [self addSubview:self.scrollView];
}

- (NSColor *)colorForLevel:(Logging::Level)level {
    switch (level) {
        case Logging::Level::TRACE:
            return [NSColor colorWithRed:0.5 green:0.5 blue:0.5 alpha:1.0]; // Gray
        case Logging::Level::DEBUG:
            return [NSColor colorWithRed:0.4 green:0.7 blue:1.0 alpha:1.0]; // Light blue
        case Logging::Level::INFO:
            return [NSColor colorWithRed:0.3 green:0.85 blue:0.4 alpha:1.0]; // Green
        case Logging::Level::WARN:
            return [NSColor colorWithRed:1.0 green:0.8 blue:0.2 alpha:1.0]; // Yellow
        case Logging::Level::ERROR:
            return [NSColor colorWithRed:1.0 green:0.4 blue:0.4 alpha:1.0]; // Red
        case Logging::Level::FATAL:
            return [NSColor colorWithRed:1.0 green:0.2 blue:0.6 alpha:1.0]; // Magenta
        default:
            return [NSColor whiteColor];
    }
}

- (void)appendLog:(NSString *)logLine withLevel:(Logging::Level)level {
    dispatch_async(dispatch_get_main_queue(), ^{
        NSColor *textColor = [self colorForLevel:level];
        NSDictionary *attributes = @{
            NSForegroundColorAttributeName: textColor,
            NSFontAttributeName: [NSFont fontWithName:@"Menlo" size:11]
        };
        
        NSAttributedString *attrString = [[NSAttributedString alloc]
                                          initWithString:[logLine stringByAppendingString:@"\n"]
                                          attributes:attributes];
        
        [[self.textView textStorage] appendAttributedString:attrString];
        
        // Auto-scroll to bottom
        [self.textView scrollRangeToVisible:NSMakeRange([[self.textView string] length], 0)];
    });
}

- (void)clearLogs {
    dispatch_async(dispatch_get_main_queue(), ^{
        [self.textView setString:@""];
    });
}

- (void)levelFilterChanged:(id)sender {
    NSInteger selectedIndex = [self.levelFilter indexOfSelectedItem];
    Logging::Level level;
    
    switch (selectedIndex) {
        case 0: level = Logging::Level::TRACE; break; // ALL = show from TRACE
        case 1: level = Logging::Level::TRACE; break;
        case 2: level = Logging::Level::DEBUG; break;
        case 3: level = Logging::Level::INFO; break;
        case 4: level = Logging::Level::WARN; break;
        case 5: level = Logging::Level::ERROR; break;
        default: level = Logging::Level::DEBUG; break;
    }
    
    Logging::Logger::instance().setLevel(level);
    LOG_INFO("UI", "Log level changed to " + std::string(Logging::levelToString(level)));
}

@end

// =============================================================================
// Main Content View - Placeholder for main application content
// =============================================================================

@interface MainContentView : NSView
@end

@implementation MainContentView

- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        [self setWantsLayer:YES];
        self.layer.backgroundColor = [[NSColor blackColor] CGColor];
        
        // Placeholder label
        NSTextField *placeholder = [[NSTextField alloc] initWithFrame:NSMakeRect(0, 0, 300, 30)];
        [placeholder setStringValue:@"Main Content Area"];
        [placeholder setBezeled:NO];
        [placeholder setDrawsBackground:NO];
        [placeholder setEditable:NO];
        [placeholder setSelectable:NO];
        [placeholder setTextColor:[NSColor colorWithRed:0.3 green:0.3 blue:0.3 alpha:1.0]];
        [placeholder setFont:[NSFont systemFontOfSize:18 weight:NSFontWeightLight]];
        [placeholder setAlignment:NSTextAlignmentCenter];
        placeholder.frame = NSMakeRect((frame.size.width - 300) / 2,
                                       (frame.size.height - 30) / 2,
                                       300, 30);
        placeholder.autoresizingMask = NSViewMinXMargin | NSViewMaxXMargin |
                                       NSViewMinYMargin | NSViewMaxYMargin;
        [self addSubview:placeholder];
    }
    return self;
}

@end

// =============================================================================
// Application Delegate
// =============================================================================

@interface AppDelegate : NSObject <NSApplicationDelegate, NSSplitViewDelegate>
@property (strong, nonatomic) NSWindow *window;
@property (strong, nonatomic) NSSplitView *splitView;
@property (strong, nonatomic) MainContentView *mainContentView;
@property (strong, nonatomic) LogPanelView *logPanelView;
@end

@implementation AppDelegate

- (void)applicationDidFinishLaunching:(NSNotification *)notification {
    // Create window
    NSRect frame = NSMakeRect(0, 0, 1280, 800);
    NSWindowStyleMask style = NSWindowStyleMaskTitled |
                              NSWindowStyleMaskClosable |
                              NSWindowStyleMaskMiniaturizable |
                              NSWindowStyleMaskResizable;
    
    self.window = [[NSWindow alloc] initWithContentRect:frame
                                              styleMask:style
                                                backing:NSBackingStoreBuffered
                                                  defer:NO];
    
    // Window settings
    [self.window setTitle:@"maciDiagnostic - BMW OEM Diagnostic"];
    [self.window setMinSize:NSMakeSize(800, 600)];
    [self.window setBackgroundColor:[NSColor blackColor]];
    
    // Force dark appearance for all controls
    [self.window setAppearance:[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua]];
    
    // Create split view (vertical split: main content top, logs bottom)
    self.splitView = [[NSSplitView alloc] initWithFrame:frame];
    [self.splitView setVertical:NO]; // Horizontal divider
    [self.splitView setDividerStyle:NSSplitViewDividerStyleThin];
    [self.splitView setDelegate:self];
    
    // Main content view (top) - takes most of the space
    CGFloat logPanelHeight = 200;
    NSRect mainRect = NSMakeRect(0, logPanelHeight, frame.size.width, frame.size.height - logPanelHeight);
    self.mainContentView = [[MainContentView alloc] initWithFrame:mainRect];
    
    // Log panel view (bottom)
    NSRect logRect = NSMakeRect(0, 0, frame.size.width, logPanelHeight);
    self.logPanelView = [[LogPanelView alloc] initWithFrame:logRect];
    
    [self.splitView addSubview:self.mainContentView];
    [self.splitView addSubview:self.logPanelView];
    
    [self.window setContentView:self.splitView];
    
    // Setup logger callback to send logs to UI panel
    [self setupLoggerCallback];
    
    // Center and show
    [self.window center];
    [self.window makeKeyAndOrderFront:nil];
    
    // Set initial split position after window is shown
    dispatch_async(dispatch_get_main_queue(), ^{
        [self.splitView setPosition:frame.size.height - logPanelHeight ofDividerAtIndex:0];
    });
    
    // Activate app
    [NSApp activateIgnoringOtherApps:YES];
    
    // Log startup message
    LOG_INFO("App", "maciDiagnostic started");
    LOG_DEBUG("App", "Window size: 1280x800");
    LOG_TRACE("App", "Log panel initialized");
}

- (void)setupLoggerCallback {
    // Capture weak reference to avoid retain cycle
    __weak LogPanelView *weakLogPanel = self.logPanelView;
    
    Logging::Logger::instance().setLevel(Logging::Level::TRACE);
    Logging::Logger::instance().setUICallback([weakLogPanel](Logging::Level level, const std::string& logLine) {
        LogPanelView *strongLogPanel = weakLogPanel;
        if (strongLogPanel) {
            NSString *nsLogLine = [NSString stringWithUTF8String:logLine.c_str()];
            [strongLogPanel appendLog:nsLogLine withLevel:level];
        }
    });
}

- (void)applicationWillTerminate:(NSNotification *)notification {
    LOG_INFO("App", "maciDiagnostic shutting down");
    Logging::Logger::instance().removeUICallback();
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender {
    return YES;
}

// NSSplitViewDelegate - Set minimum sizes
- (CGFloat)splitView:(NSSplitView *)splitView constrainMinCoordinate:(CGFloat)proposedMinimumPosition ofSubviewAt:(NSInteger)dividerIndex {
    // Minimum height for main content view: 200
    return 200;
}

- (CGFloat)splitView:(NSSplitView *)splitView constrainMaxCoordinate:(CGFloat)proposedMaximumPosition ofSubviewAt:(NSInteger)dividerIndex {
    // Log panel should have minimum height of 100
    return splitView.frame.size.height - 100;
}

@end

// =============================================================================
// Main
// =============================================================================

int main(int argc, const char *argv[]) {
    @autoreleasepool {
        NSApplication *app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        
        // Create menu bar
        NSMenu *menuBar = [[NSMenu alloc] init];
        NSMenuItem *appMenuItem = [[NSMenuItem alloc] init];
        [menuBar addItem:appMenuItem];
        
        NSMenu *appMenu = [[NSMenu alloc] init];
        NSMenuItem *quitItem = [[NSMenuItem alloc] initWithTitle:@"Quit maciDiagnostic"
                                                          action:@selector(terminate:)
                                                   keyEquivalent:@"q"];
        [appMenu addItem:quitItem];
        [appMenuItem setSubmenu:appMenu];
        
        [app setMainMenu:menuBar];
        
        // Set delegate and run
        AppDelegate *delegate = [[AppDelegate alloc] init];
        [app setDelegate:delegate];
        [app run];
    }
    
    return 0;
}
