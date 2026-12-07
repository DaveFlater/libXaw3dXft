/*
 * CommonP.h
 *
 * Code pulled out of several widgets to reduce repetition.  These functions
 * are in the global namespace, but they are not part of the public API.  See
 * also, AnyString.
 */

/*********************************************************************
Copyright © 2026 David Flater
X11 license (as per the historical licenses that the package inherits)
*********************************************************************/

#pragma once

#include <X11/Intrinsic.h>
#include <X11/Xft/Xft.h>

// Given a Widget or non-widget Object, get its visual and the class and
// depth of its visual.  The visual, class, and depth arguments can be NULL
// if their values are unwanted.
extern void Xaw3dXftGetVisualInfo (Widget object, Visual **visual,
				   int *class, Cardinal *depth);

// Get an XftFont.
// This function caches fonts.  Never call XftFontClose on the returned font!
extern XftFont *Xaw3dXftGetFont (Widget object, char *name);

// Give a Pixel, get a XftColor
extern void Xaw3dXftGetXftColor (Display *display, Visual *visual,
  Colormap cmap, Pixel pixel, XftColor *result);

// GC getters need a widget or non-widget Object to take advantage of the GC
// caching that is done by Xt.

// Give a Pixel, get a GC where
//   foreground = bg
//   stipple = a 50% bitmap
//   fill_style = FillStippled
// It sprays bg color with a stencil that leaves half the pixels intact.
extern GC Xaw3dXftGetStippleGC (Widget w, Pixel bg);

// Get a GC where foreground color and font are prepared for DrawString.  If
// international is true, the GC is allocated with modifiable font because
// Xmb/wcDrawString does XSetFont on the GC.  Pass international(widget) or
// menuIntl(widget) for international.
extern GC Xaw3dXftGetTextGC (Widget w, Pixel fg, XFontStruct *font,
			     Boolean international);

// Get width, height, and depth of a drawable (most likely a pixmap).
// Returns Status from XGetGeometry (nonzero = good).  In case of failure,
// with and height are set to zero, depth is unmodified.  Unwanted returns
// can be passed as NULL.
extern Status Xaw3dXftGetDrawableDimensions (Display *display, Drawable d,
  Dimension *width, Dimension *height, Cardinal *depth);

// If depth is 1, draw the foreground color where src contains a bit set to 1.
// If depth is not 1, do XCopyArea.
extern void Xaw3dXftCopy (Widget w, Drawable src, Drawable dest, GC gc,
  Dimension width, Dimension height, Cardinal depth, Position dest_x,
  Position dest_y);

// Maintain Xaw compatibility by changing the default encoding when a font
// set is going to be used, but allow a specified encoding to override it.
extern void Xaw3dXftFixDefaultEncoding (ArgList args, Cardinal num_args,
  Boolean international, XtEnum *encoding);

// Find the intersection of two clipping rectangles.  If they don't intersect
// or the intersection has zero area, the fields of the result will all be
// zeroed out.  The result struct can be the same struct as one or both of
// the inputs.
extern void Xaw3dXftCombineClips (const XRectangle *a, const XRectangle *b,
  XRectangle *out);

// Determine the relation of two rectangles.
// -1  Non-overlapping or the intersection has zero area
//  0  Overlapping, but neither is contained in the other
//  1  a is fully contained in b
//  2  b is fully contained in a
//  3  a == b
extern int8_t Xaw3dXftCompareRectangles (const XRectangle *a,
  const XRectangle *b);

// Generic type converter for enums
extern Boolean Xaw3dXftCvtStringToEnum (Display *display, XrmValue *from,
  XrmValue *to, char const * const *enumStrings, char const *to_type);

// Type converter for XawTextEncoding
extern Boolean Xaw3dXftCvtStringToEncoding (Display *display, XrmValue *args,
  Cardinal *num_args, XrmValue *from, XrmValue *to, XtPointer *converter_data);
