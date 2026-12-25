/*
 * Xaw3d.c
 *
 * Global functions that don't really belong anywhere else.
 */

/*********************************************************************
Copyright (C) 1992 Kaleb Keithley
Copyright (C) 2000, 2003 David J. Hawkey Jr.

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and
its documentation for any purpose and without fee is hereby granted,
provided that the above copyright notice appear in all copies and
that both that copyright notice and this permission notice appear in
supporting documentation, and that the names of the copyright holders
not be used in advertising or publicity pertaining to distribution
of the software without specific, written prior permission.

THE COPYRIGHT HOLDERS DISCLAIM ALL WARRANTIES WITH REGARD TO THIS
SOFTWARE, INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND
FITNESS. IN NO EVENT SHALL THE COPYRIGHT HOLDERS BE LIABLE FOR ANY
SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER
RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF
CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.


Copyright © 2026 David Flater
X11 license (as per the historical licenses that the package inherits)
*********************************************************************/

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif
#include <assert.h>
#include <X11/Xlib.h>
#include <X11/Intrinsic.h>
#include <X11/Xaw3dXft/Xaw3d.h>
static_assert(Got_XAW_defines);

// Bitmaps moved from ThreeD.  The 8×8 versions that were in SmeThreeD
// produced incorrect tiling for the 3×3 patterns.
#define mbshadowpm_size 3
static char mbshadowpm_bits[mbshadowpm_size] = {0x05, 0x03, 0x06};
#define mtshadowpm_size 3
static char mtshadowpm_bits[mtshadowpm_size] = {0x02, 0x04, 0x01};
#define shadowpm_size 2
static char shadowpm_bits[shadowpm_size] = {0x02, 0x01};

// Gray switch moved from Xaw3dP.h
#ifdef XAW_GRAY_BLKWHT_STIPPLES
#define grayPixel(p) (gray)
#else
#define grayPixel(p) (p)
#endif

void Xaw3dAllocShadowPixmaps (Widget w, Pixel bg, Pixel black, Pixel white,
#ifdef XAW_GRAY_BLKWHT_STIPPLES
Pixel gray,
#endif
Cardinal depth, Pixmap *topPixmap, Pixmap *bottomPixmap) {
  assert(topPixmap && bottomPixmap);
  Pixel    top_fg_pixel, top_bg_pixel, bot_fg_pixel, bot_bg_pixel;
  char     *top_pm_data = nullptr, *bot_pm_data = nullptr;
  unsigned top_pm_size = 0, bot_pm_size = 0;

  if (depth == 1) {
    top_fg_pixel = bot_fg_pixel = black;
    top_bg_pixel = bot_bg_pixel = white;
    top_pm_data = mtshadowpm_bits;
    top_pm_size = mtshadowpm_size;
    bot_pm_data = mbshadowpm_bits;
    bot_pm_size = mbshadowpm_size;
  } else {
    if (bg == white) {
      top_fg_pixel = white;
      top_bg_pixel = grayPixel(black);
      bot_fg_pixel = grayPixel(white);
      bot_bg_pixel = black;
    } else if (bg == black) {
      top_fg_pixel = grayPixel(black);
      top_bg_pixel = white;
      bot_fg_pixel = black;
      bot_bg_pixel = grayPixel(white);
    } else {
      top_fg_pixel = bot_fg_pixel = bg;
      top_bg_pixel = white;
      bot_bg_pixel = black;
    }
#ifndef XAW_GRAY_BLKWHT_STIPPLES
    if (bg == white || bg == black) {
      top_pm_data = mtshadowpm_bits;
      top_pm_size = mtshadowpm_size;
      bot_pm_data = mbshadowpm_bits;
      bot_pm_size = mbshadowpm_size;
    } else
#endif
    {
      top_pm_data = bot_pm_data = shadowpm_bits;
      top_pm_size = bot_pm_size = shadowpm_size;
    }
  }

  Display *display = XtDisplayOfObject(w);
  Window rootWindow = RootWindowOfScreen(XtScreenOfObject(w));
  *topPixmap = XCreatePixmapFromBitmapData(display, rootWindow, top_pm_data,
    top_pm_size, top_pm_size, top_fg_pixel, top_bg_pixel, depth);
  *bottomPixmap = XCreatePixmapFromBitmapData(display, rootWindow, bot_pm_data,
    bot_pm_size, bot_pm_size, bot_fg_pixel, bot_bg_pixel, depth);
}
