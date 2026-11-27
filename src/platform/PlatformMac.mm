#import <Cocoa/Cocoa.h>

static void (*g_onScroll)(int button) = 0;
static void (*g_onClose)() = 0;

void Platform_InstallWindowHooks(void (*onScroll)(int button), void (*onClose)())
{
	g_onScroll = onScroll;
	g_onClose = onClose;

	static CGFloat pending = 0;
	[NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskScrollWheel
	                                      handler:^NSEvent*(NSEvent* event) {
		                                    if (!g_onScroll) return event;
		                                    CGFloat step = event.hasPreciseScrollingDeltas ? 10.0 : 1.0;
		                                    pending += event.scrollingDeltaY;
		                                    while (pending >= step)
		                                    {
			                                    pending -= step;
			                                    g_onScroll(3);
		                                    }
		                                    while (pending <= -step)
		                                    {
			                                    pending += step;
			                                    g_onScroll(4);
		                                    }
		                                    if (event.phase == NSEventPhaseEnded || event.momentumPhase == NSEventPhaseEnded) pending = 0;
		                                    return event;
	                                      }];

	for (NSWindow* window in [NSApp windows])
	{
		window.styleMask |= NSWindowStyleMaskClosable;
		[[NSNotificationCenter defaultCenter] addObserverForName:NSWindowWillCloseNotification
		                                                  object:window
		                                                   queue:nil
		                                              usingBlock:^(NSNotification*) { if (g_onClose) g_onClose(); }];
	}
}
