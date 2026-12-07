/*
 * Common.c
 *
 * Code pulled out of several widgets to reduce repetition.  These functions
 * are in the global namespace, but they are not part of the public API.  See
 * also, AnyString.
 */

/*********************************************************************
Copyright © 2026 David Flater
X11 license (as per the historical licenses that the package inherits)
*********************************************************************/

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <X11/Shell.h>
#include <X11/Xaw3dXft/CommonP.h>
#include <X11/Xaw3dXft/Encoding.h>
#include <X11/Xaw3dXft/StringDefs.h>

/*
  We need the Visual that applies to our Object and the class and depth of
  that visual.

  The application can pass a non-default visual when it creates a Shell.
  That visual gets inherited by everything below the Shell.  Thus, it is
  unsafe to use DefaultVisualOfScreen and probably unsafe to use
  DefaultDepthOfScreen.

  If our Object is realized, we can use Xlib to get the answers:
    Status XGetWindowAttributes(XtDisplayOfObject(object),
                                XtWindowOfObject(object),
                                &attributes);
    *class = attributes.visual->class;
    *depth = attributes.depth;
  But our Object is not necessarily realized.

  If our Object is a proper widget (meaning a subclass of Core), we can get
  the depth from core.depth.  But our Object is not necessarily a widget.
  AsciiSink, SmeBSB, and SmeThreeD are non-widget Objects with no Core part.

  When a Shell is created with a non-default visual, the pointer to the
  Visual is stored in the Shell's visual resource, but that is not even
  copied into Core.  So we have to climb up to the Shell to see whether its
  visual resource has a value.  If it doesn't, it's using the default visual.

  The Visual struct itself contains a field for its class but not its depth.
  We could call XGetVisualInfo using the visual ID, but we can avoid that by
  getting the depth from the first widget we come to.
*/
void Xaw3dXftGetVisualInfo (Widget object, Visual **visual,
			    int *class, Cardinal *depth) {
  // Nobody calls this function wanting only depth.  If they do, there'll be
  // some wasted work but no failure.
  Widget loopw = object;
  Visual *_visual = NULL;
  if (depth) *depth = 0;
  while (_visual == NULL && loopw != NULL) {
    if (depth == NULL || *depth > 0)
      XtVaGetValues(loopw, XtNvisual, (XtArgVal)(&_visual), NULL);
    else
      XtVaGetValues(loopw,
		    XtNvisual, (XtArgVal)(&_visual),
		    XtNdepth, (XtArgVal)depth, NULL);
    loopw = XtParent(loopw);
  }
  if (depth) assert(*depth > 0);
  if (_visual == NULL)
    _visual = DefaultVisualOfScreen(XtScreenOfObject(object));
  if (visual)
    *visual = _visual;
  if (class) {
    *class = _visual->class;
    assert(*class >= 0 && *class <= 5);
  }
}

/*
  Calling XftFontOpen* repeatedly is *amazingly* slow.  This was hidden by
  Xaw3dXft 1.x because 99.99% of calls just returned the previously opened
  _Xaw3dXft->default_font.  To achieve comparable performance with every
  Label looking up the font by name, cache all Xft fonts by their
  non-canonicalized names and never call XftFontClose.
*/
typedef struct _xftcache {
  const char *name;
  XftFont *xftFont;
  struct _xftcache *next;
} xftcache;

static xftcache *xftFontCache = NULL;

static void cacheNewFont (const char *name, XftFont *xftFont) {
  xftcache *new = malloc(sizeof(xftcache));
  assert(new);
  new->name = strdup(name);
  assert(new->name);
  new->xftFont = xftFont;
  new->next = xftFontCache;
  xftFontCache = new;
}

static XftFont *findOrGetFont (Widget object, const char *name) {
  for (xftcache *l = xftFontCache; l; l = l->next)
    if (!strcmp(name, l->name))
      return l->xftFont;
  Display *dpy = XtDisplayOfObject(object);
  int scrnum = XScreenNumberOfScreen(XtScreenOfObject(object));
  XftFont *xftFont;
  if (strncasecmp(name, "core:",5))
    xftFont = XftFontOpenName(dpy, scrnum, name);
  else
    xftFont = XftFontOpenXlfd(dpy, scrnum, name+5);
  if (!xftFont) {
    // XftFontOpen never returns null.  It just silently substitutes a
    // different font.  But if the impossible happens, this message will be
    // more helpful than a crash.
    char buf[BUFSIZ];
    (void)sprintf(buf, "Xft font not found: %s", name);
    XtError(buf);
    // That does exit(1); exit(EX_UNAVAILABLE) would be better
  }
  cacheNewFont(name, xftFont);
  return xftFont;
}

XftFont *Xaw3dXftGetFont (Widget object, char *name) {
  // There is no default Xft font anymore.  When a widget's xftFont resource
  // is null, it falls back to core font or font set.
  assert(name);
  return findOrGetFont(object, name);
}

void Xaw3dXftGetXftColor (Display *display, Visual *visual, Colormap cmap,
Pixel pixel, XftColor *result) {
  XRenderColor xre_color = {0U, 0U, 0U, USHRT_MAX}; // default black
  XColor xcol;
  xcol.pixel = pixel;
  xcol.flags = DoRed | DoGreen | DoBlue;
  XQueryColor(display, cmap, &xcol);
  xre_color.red = xcol.red;
  xre_color.green = xcol.green;
  xre_color.blue = xcol.blue;
  XftColorAllocValue(display, visual, cmap, &xre_color, result);
}

/* Having retired stipplePixmap, we have two stippling methods remaining:

  1. Draw everything with a stipple:
    v.font       = font->fid;
    v.fill_style = FillTiled;
    v.tile       = XmuCreateStippledPixmap(screen, fg, bg, depth);
    v.graphics_exposures = False;

  2. Draw everything normally but then fill a rectangle with fill_style =
  FillStippled.

  While method 1 uses a pixmap with specified fg and bg, method 2 uses a
  bitmap as a stencil for the bg color being sprayed by the GC.
*/
GC Xaw3dXftGetStippleGC (Widget w, Pixel bg) {
  static Boolean first = True;
  static Pixmap p;
  if (first) {
    // libx11/src/CrBFData.c XCreateBitmapFromData:
    // "D is any drawable on the same screen that the pixmap will be used in."
    first = false;
    Display *display = XtDisplayOfObject(w);
    // Avoid requiring XtIsRealized(w)
    Window window = RootWindowOfScreen(XtScreenOfObject(w));
    uint8_t data[] = {0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa};
    p = XCreateBitmapFromData(display, window, (char*)data, 8, 8);
  }
  XGCValues v;
  v.foreground = bg;
  v.stipple = p;
  v.fill_style = FillStippled;
  v.graphics_exposures = False;
  return XtGetGC(w, GCForeground|GCStipple|GCFillStyle|GCGraphicsExposures, &v);
}

GC Xaw3dXftGetTextGC (Widget w, Pixel fg, XFontStruct *font,
		      Boolean international) {
  XGCValues v;
  v.foreground = fg;
  v.graphics_exposures = False;
  if (international)
    /* Since Xmb/wcDrawString eats the font, I must use XtAllocateGC. */
    // That means:  Xmb/wcDrawString does XSetFont on the GC.
    return XtAllocateGC(w, 0, GCForeground|GCGraphicsExposures, &v, GCFont, 0);
  assert(font);
  v.font = font->fid;
  return XtGetGC(w, GCForeground|GCFont|GCGraphicsExposures, &v);
}

Status Xaw3dXftGetDrawableDimensions (Display *display, Drawable d,
Dimension *width, Dimension *height, Cardinal *depth) {
  Status status = 0;
  if (d) {
    // XGetGeometry does not check for null pointers, and the int sizes are
    // all wrong.
    Window rootWindow;
    int x, y;
    unsigned int rwidth, rheight, borderWidth, rdepth;
    status = XGetGeometry(display, d, &rootWindow, &x, &y, &rwidth, &rheight,
			  &borderWidth, &rdepth);
    if (status) {
      if (width)  *width = rwidth;
      if (height) *height = rheight;
      if (depth)  *depth = rdepth;
    }
  }
  if (!status) {
    if (width)  *width = 0;
    if (height) *height = 0;
  }
  return status;
}

void Xaw3dXftCopy (Widget w, Drawable src, Drawable dest, GC gc,
Dimension width, Dimension height, Cardinal depth, Position dest_x,
Position dest_y) {
  Display *display = XtDisplayOfObject(w);
  if (depth == 1) {
    // XCopyPlane requires both foreground and background colors.
    // XCopyPlane(display, src, dest, gc, 0, 0, width, height, dest_x, dest_y, 1);
    // Make the background transparent.
    XGCValues v;
    if (!XGetGCValues(display, gc, GCForeground, &v))
      XtError("libXaw3dXft: failed to get foreground from gc in Xaw3dXftCopy");
    v.graphics_exposures = False;
    v.clip_x_origin = dest_x;
    v.clip_y_origin = dest_y;
    v.clip_mask = src;
    GC tempGC = XtGetGC(w, GCForeground|GCClipXOrigin|GCClipYOrigin|GCClipMask|
      GCGraphicsExposures, &v);
    XFillRectangle(display, dest, tempGC, dest_x, dest_y, width, height);
    XtReleaseGC(w, tempGC);
  } else
    XCopyArea(display, src, dest, gc, 0, 0, width, height, dest_x, dest_y);
}

static Boolean SpecifiedEncoding (ArgList args, Cardinal num_args) {
  for (Cardinal c=0; c<num_args; ++c)
    if (!strcmp(args[c].name, XtNencoding))
      return True;
  return False;
}

void Xaw3dXftFixDefaultEncoding (ArgList args, Cardinal num_args,
Boolean international, XtEnum *encoding) {
  if (international && *encoding == XawTextEncoding8bit &&
  !SpecifiedEncoding(args, num_args))
    *encoding = XawTextEncodingMb;
}

#define Max(a,b) ((a) > (b) ? (a) : (b))
#define Min(a,b) ((a) < (b) ? (a) : (b))
void Xaw3dXftCombineClips (const XRectangle *a, const XRectangle *b,
XRectangle *out) {
  assert(a && b && out);
  const Position ax2 = a->x + a->width,
		 ay2 = a->y + a->height,
                 bx2 = b->x + b->width,
		 by2 = b->y + b->height;
  if (a->x < bx2 && b->x < ax2 && a->y < by2 && b->y < ay2 &&
      a->width && a->height && b->width && b->height) {
    const Position ox = Max(a->x, b->x),
                   oy = Max(a->y, b->y),
                  ox2 = Min(ax2, bx2),
                  oy2 = Min(ay2, by2);
    *out = (XRectangle){ox, oy, ox2-ox, oy2-oy};
  } else
    *out = (XRectangle){0, 0, 0, 0};
}

int8_t Xaw3dXftCompareRectangles (const XRectangle *a, const XRectangle *b) {
  assert(a && b);
  const Position ax2 = a->x + a->width,
                 ay2 = a->y + a->height,
                 bx2 = b->x + b->width,
                 by2 = b->y + b->height;
  return a->x < bx2 && b->x < ax2 && a->y < by2 && b->y < ay2 &&
         a->width && a->height && b->width && b->height ?
      (a->x >= b->x && ax2 <= bx2 && a->y >= b->y && ay2 <= by2) |
      (b->x >= a->x && bx2 <= ax2 && b->y >= a->y && by2 <= ay2) << 1
    : -1;
}

Boolean Xaw3dXftCvtStringToEnum (Display *display, XrmValue *from,
XrmValue *to, char const * const *enumStrings, char const *to_type) {
  assert(from && to);
  char const * const s = from->addr;
  if (to->addr == NULL) {
    static XtEnum static_result;
    to->addr = &static_result;
  } else {
    if (to->size < sizeof(XtEnum)) {
      to->size = sizeof(XtEnum);
      return False;
    }
  }
  to->size = sizeof(XtEnum);
  XtEnum *result = (XtEnum *)to->addr;

  uint8_t i;
  for (i=0; enumStrings[i]; ++i)
    if (!strcasecmp(s, enumStrings[i])) {
      *result = i;
      return True;
    }
  unsigned num;
  if (sscanf(s, "%u", &num) == 1 && num < i) {
    *result = num;
    return True;
  }
  XtDisplayStringConversionWarning(display, s, to_type);
  return False;
}

Boolean Xaw3dXftCvtStringToEncoding (Display *display,
[[maybe_unused]] XrmValue *args, [[maybe_unused]] Cardinal *num_args,
XrmValue *from, XrmValue *to, [[maybe_unused]] XtPointer *converter_data) {
  // This array MUST match the ordering in Encoding.h.
  // Hyphenated variants should be accepted too, but
  char const * const enumStrings[] = {
    "8bit", "Char2b", "UTF8", "UCS2", "UTF32", "Mb", "Wc", NULL
  };
  return Xaw3dXftCvtStringToEnum(display, from, to, enumStrings, XtREncoding);
}
