/* MSHV macOS port -- the normal (light) MSHV style on a Mac in Dark appearance
 *
 * MSHV has two looks, chosen in Palette > "MSHV Dark Style" and kept as
 * def_style in settings/ms_start:
 *   - Dark Style: HvStylePlastique::polish(QPalette&) sets every colour itself.
 *   - normal style: the palette is left as the platform gives it.
 * On a Mac whose system appearance is Dark, the platform palette is the dark
 * one (white text), while the normal style draws its own light backgrounds.
 * Result: decode-list text that cannot be read, empty Speed/Start/BW boxes,
 * dark labels on a dark window.  A fresh install starts in the normal style,
 * so a Dark-mode Mac showed this on first launch.  (Found 2026-11-17; the same
 * on Qt 5.15 and Qt 6.10, and on LZ2HV's own tree.)
 *
 * Fix: when the normal style is selected, give this application the light
 * (Aqua) appearance.  Then the platform palette is the light one and the
 * title bar, menus and file dialogs match the window.  The system setting is
 * not touched, and nothing is stored.  With Dark Style nothing is done: that
 * style already looks right in both system appearances.
 *
 * Call once, after QApplication exists and before any widget is created.
 * A style change needs a restart of MSHV anyway (Main_Ms::StyleChanged).
 *
 * Plain C++ through the Objective-C runtime, so no .mm file and no change to
 * the .pro.  Include this header LAST: <objc/objc.h> defines YES, NO and nil
 * as macros.
 */
#ifndef MSHV_MAC_APPEARANCE_H
#define MSHV_MAC_APPEARANCE_H

#if defined _MACOS_

#include <objc/runtime.h>
#include <objc/message.h>
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>

static inline void mshv_mac_use_light_appearance()
{
    Class app_cls = objc_getClass("NSApplication");
    Class apr_cls = objc_getClass("NSAppearance");
    if (!app_cls || !apr_cls) return;

    SEL sel_set = sel_registerName("setAppearance:");
    if (!class_respondsToSelector(app_cls, sel_set)) return; // before macOS 10.14: no Dark appearance

    // NSAppearanceNameAqua is an NSString constant exported by AppKit.
    CFStringRef aqua = CFSTR("NSAppearanceNameAqua");
    void *sym = dlsym(RTLD_DEFAULT, "NSAppearanceNameAqua");
    if (sym && *(CFStringRef *)sym) aqua = *(CFStringRef *)sym;

    id app = ((id (*)(Class, SEL))objc_msgSend)(app_cls, sel_registerName("sharedApplication"));
    if (!app) return;
    id light = ((id (*)(Class, SEL, CFStringRef))objc_msgSend)(apr_cls, sel_registerName("appearanceNamed:"), aqua);
    if (!light) return;
    ((void (*)(id, SEL, id))objc_msgSend)(app, sel_set, light);
}

#endif // _MACOS_
#endif // MSHV_MAC_APPEARANCE_H
