/*
 * Xaw3dP.h
 *
 * Global definitions and declarations. Not for public consumption.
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
*********************************************************************/
// Copyright © 2026 David Flater
// X11 license (as per the historical licenses that the package inherits)

#ifndef _Xaw3dP_h
#define _Xaw3dP_h

#include <assert.h>
#include <X11/Xaw3dXft/Xaw3d.h>
#include <X11/IntrinsicP.h>

#ifndef XtX
#define XtX(w)		    (((RectObj)w)->rectangle.x)
#endif
#ifndef XtY
#define XtY(w)		    (((RectObj)w)->rectangle.y)
#endif
#ifndef XtWidth
#define XtWidth(w)	    (((RectObj)w)->rectangle.width)
#endif
#ifndef XtHeight
#define XtHeight(w)	    (((RectObj)w)->rectangle.height)
#endif
#ifndef XtBorderWidth
#define XtBorderWidth(w)    (((RectObj)w)->rectangle.border_width)
#endif

// Shared by ThreeD and SmeThreeD:  create pixmaps for stippled shadows.
// This should be called only if the ShouldStipple condition is true.
static_assert(Got_XAW_defines);
extern void Xaw3dAllocShadowPixmaps (Widget w, Pixel bg, Pixel black,
  Pixel white,
#ifdef XAW_GRAY_BLKWHT_STIPPLES
  Pixel gray,
#endif
  Cardinal depth, Pixmap *topPixmap, Pixmap *bottomPixmap);

// Shared by ThreeD and SmeThreeD:  allocate colors for shadows.  If
// alloced_shadow_pixels is True incoming, the two colors incoming will be
// freed before the new ones are allocated.
// This should be called only if the ShouldStipple condition is false.
extern void Xaw3dAllocShadowPixels (Widget w, Pixel bg, Pixel black,
  Pixel white, Colormap cmap, int top_shadow_contrast, int bot_shadow_contrast,
  Boolean *alloced_shadow_pixels, Pixel *top_shadow_pixel,
  Pixel *bot_shadow_pixel);

#endif	/* _Xaw3dP_h */
