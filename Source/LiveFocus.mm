#import <AppKit/AppKit.h>

// JUCE's macOS ComponentPeer handle is an NSView. Only operate in-process
// in Live. Never order windows, activate another app or replay key events.
void tgReturnToLive(void* peer)
{
    if (!peer || ![NSThread isMainThread] || !NSApp.isActive ||
        NSApp.modalWindow || [NSEvent pressedMouseButtons] != 0) return;
    NSString* bundle = NSBundle.mainBundle.bundleIdentifier.lowercaseString;
    if (![bundle hasPrefix:@"com.ableton.live"]) return;
    NSView* view = (__bridge NSView*) peer;
    if (![view isKindOfClass:NSView.class]) return;
    NSWindow* editor = view.window;
    if (!editor || editor != NSApp.keyWindow || editor.attachedSheet || editor.sheetParent) return;
    NSWindow* target = NSApp.mainWindow;
    if (!target || target == editor || !target.isVisible || target.isMiniaturized ||
        !target.canBecomeKeyWindow || target.attachedSheet || target.sheetParent ||
        [target isKindOfClass:NSPanel.class]) return;
    [target makeKeyWindow];
}
