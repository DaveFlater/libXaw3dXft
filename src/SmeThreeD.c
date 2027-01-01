/***********************************************************
Copyright 1987, 1988 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.
Copyright 1992, 1993 by Kaleb Keithley

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and its
documentation for any purpose and without fee is hereby granted,
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in
supporting documentation, and that the names of Digital, MIT, or Kaleb
Keithley not be used in advertising or publicity pertaining to distribution
of the software without specific, written prior permission.

DIGITAL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
DIGITAL BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.

******************************************************************/
// Copyright © 2026 David Flater
// X11 license (as per the historical licenses that the package inherits)

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif
#include <assert.h>
#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>
#include <X11/Xaw3dXft/CommonP.h>
#include <X11/Xaw3dXft/SimpleMenP.h>
#include <X11/Xaw3dXft/SmeThreeDP.h>
#include <X11/Xaw3dXft/ThreeDP.h>
#include <X11/Xaw3dXft/Xaw3dP.h>
#include <X11/Xaw3dXft/XawInit.h>
#include <X11/Xlib.h>
#include <X11/Xosdefs.h>

/* Initialization of defaults */

// That these are defined here instead of in the header is a sign that those
// resources were intended for internal use only, but it does not prevent an
// application from using them.
#define XtNtopShadowPixmap "topShadowPixmap"
#define XtCTopShadowPixmap "TopShadowPixmap"
#define XtNbottomShadowPixmap "bottomShadowPixmap"
#define XtCBottomShadowPixmap "BottomShadowPixmap"
#define XtNshadowed "shadowed"
#define XtCShadowed "Shadowed"

#define offset(field) XtOffsetOf(SmeThreeDRec, field)

static XtResource resources[] = {
    {XtNshadowWidth, XtCShadowWidth, XtRDimension, sizeof(Dimension),
	offset(sme_threeD.shadow_width), XtRImmediate, (XtPointer) 2},
    {XtNtopShadowPixel, XtCTopShadowPixel, XtRPixel, sizeof(Pixel),
	offset(sme_threeD.top_shadow_pixel), XtRString, XtDefaultForeground},
    {XtNbottomShadowPixel, XtCBottomShadowPixel, XtRPixel, sizeof(Pixel),
	offset(sme_threeD.bot_shadow_pixel), XtRString, XtDefaultForeground},
    {XtNtopShadowPixmap, XtCTopShadowPixmap, XtRPixmap, sizeof(Pixmap),
	offset(sme_threeD.top_shadow_pxmap), XtRImmediate, (XtPointer) NULL},
    {XtNbottomShadowPixmap, XtCBottomShadowPixmap, XtRPixmap, sizeof(Pixmap),
	offset(sme_threeD.bot_shadow_pxmap), XtRImmediate, (XtPointer) NULL},
    {XtNtopShadowContrast, XtCTopShadowContrast, XtRInt, sizeof(int),
	offset(sme_threeD.top_shadow_contrast), XtRImmediate, (XtPointer) 20},
    {XtNbottomShadowContrast, XtCBottomShadowContrast, XtRInt, sizeof(int),
	offset(sme_threeD.bot_shadow_contrast), XtRImmediate, (XtPointer) 40},
    {XtNuserData, XtCUserData, XtRPointer, sizeof(XtPointer),
	offset(sme_threeD.user_data), XtRPointer, (XtPointer) NULL},
    {XtNbeNiceToColormap, XtCBeNiceToColormap, XtRBoolean, sizeof(Boolean),
	offset(sme_threeD.be_nice_to_cmap), XtRImmediate, (XtPointer) True},
    {XtNshadowed, XtCShadowed, XtRBoolean, sizeof(Boolean),
	offset(sme_threeD.shadowed), XtRImmediate, (XtPointer) False},
    {XtNborderWidth, XtCBorderWidth, XtRDimension, sizeof(Dimension),
	XtOffsetOf(RectObjRec,rectangle.border_width), XtRImmediate,
	(XtPointer)0}
};

#undef offset

static void Initialize(Widget, Widget, ArgList, Cardinal *);
static void Destroy(Widget);
static void ClassPartInitialize(WidgetClass);
static void _XawSme3dDrawShadows(Widget);
static Boolean SetValues(Widget, Widget, Widget, ArgList, Cardinal *);

SmeThreeDClassRec smeThreeDClassRec = {
    { /* core fields */
    /* superclass		*/	(WidgetClass) &smeClassRec,
    /* class_name		*/	"SmeThreeD",
    /* widget_size		*/	sizeof(SmeThreeDRec),
    /* class_initialize		*/	NULL,
    /* class_part_initialize	*/	ClassPartInitialize,
    /* class_inited		*/	FALSE,
    /* initialize		*/	Initialize,
    /* initialize_hook		*/	NULL,
    /* realize			*/	NULL,
    /* actions			*/	NULL,
    /* num_actions		*/	0,
    /* resources		*/	resources,
    /* resource_count		*/	XtNumber(resources),
    /* xrm_class		*/	NULLQUARK,
    /* compress_motion		*/	TRUE,
    /* compress_exposure	*/	TRUE,
    /* compress_enterleave	*/	TRUE,
    /* visible_interest		*/	FALSE,
    /* destroy			*/	Destroy,
    /* resize			*/	XtInheritResize,
    /* expose			*/	NULL,
    /* set_values		*/	SetValues,
    /* set_values_hook		*/	NULL,
    /* set_values_almost	*/	XtInheritSetValuesAlmost,
    /* get_values_hook		*/	NULL,
    /* accept_focus		*/	NULL,
    /* version			*/	XtVersion,
    /* callback_private		*/	NULL,
    /* tm_table			*/	NULL,
    /* query_geometry           */	XtInheritQueryGeometry,
    /* display_accelerator      */	NULL,
    /* extension                */	NULL
    },
    { /* Menu Entry fields */
    /* highlight                */      XtInheritHighlight,
    /* unhighlight              */      XtInheritUnhighlight,
    /* notify                   */      XtInheritNotify,
    /* extension                */      NULL
    },
    { /* threeD fields */
    /* shadow draw              */      _XawSme3dDrawShadows
    }
};

WidgetClass smeThreeDObjectClass = (WidgetClass) &smeThreeDClassRec;

/****************************************************************
 *
 * Private Procedures
 *
 ****************************************************************/

#define VisualClass(tdo) (tdo->sme_threeD.visual_class)
#define VisualDepth(tdo) (tdo->sme_threeD.depth)
#define ColormapOf(tdo)  (tdo->object.parent->core.colormap)
#define BgPixel(tdo)     (tdo->object.parent->core.background_pixel)
#define BeNice(tdo)      (tdo->sme_threeD.be_nice_to_cmap)

// The values of visual class are at the bottom of X.h, which comments:
// Note that the statically allocated ones are even numbered and the
// dynamically changeable ones are odd numbered.
#define ShouldStipple(tdo) ( \
  (VisualDepth(tdo) <= 8 || VisualClass(tdo) & 1) && \
  (VisualDepth(tdo) == 1 || BeNice(tdo)))

static void
ClassPartInitialize (WidgetClass wc)
{
    SmeThreeDClassRec *tdwc = (SmeThreeDClassRec *) wc;
    SmeThreeDClassRec *super =
	(SmeThreeDClassRec *) tdwc->rect_class.superclass;

    if (tdwc->sme_threeD_class.shadowdraw == XtInheritXawSme3dShadowDraw)
	tdwc->sme_threeD_class.shadowdraw = super->sme_threeD_class.shadowdraw;
}

static void get_or_change_GCs (SmeThreeDObject tdo) {
  if (tdo->sme_threeD.top_shadow_GC)
    XtReleaseGC((Widget)tdo, tdo->sme_threeD.top_shadow_GC);
  if (tdo->sme_threeD.bot_shadow_GC)
    XtReleaseGC((Widget)tdo, tdo->sme_threeD.bot_shadow_GC);

  XtGCMask mask;
  XGCValues v;
  v.graphics_exposures = False;

  if (ShouldStipple(tdo)) {
    mask = GCTile | GCFillStyle | GCGraphicsExposures;
    v.tile = tdo->sme_threeD.top_shadow_pxmap;
    v.fill_style = FillTiled;
  } else {
    mask = GCForeground | GCGraphicsExposures;
    v.foreground = tdo->sme_threeD.top_shadow_pixel;
  }
  tdo->sme_threeD.top_shadow_GC = XtGetGC((Widget)tdo, mask, &v);
  if (ShouldStipple(tdo))
    v.tile = tdo->sme_threeD.bot_shadow_pxmap;
  else
    v.foreground = tdo->sme_threeD.bot_shadow_pixel;
  tdo->sme_threeD.bot_shadow_GC = XtGetGC((Widget)tdo, mask, &v);
}

static_assert(Got_XAW_defines);
static void Initialize (Widget request, Widget new, ArgList args,
Cardinal *num_args) {
  SmeThreeDObject w = (SmeThreeDObject)new;

  Xaw3dXftGetVisualInfo(new, NULL, &VisualClass(w), &VisualDepth(w));
  Display *display = XtDisplayOfObject(new);
  Colormap cmap = ColormapOf(w);
  w->sme_threeD.alloced_shadow_pixels = False;
  w->sme_threeD.top_shadow_pxmap = w->sme_threeD.bot_shadow_pxmap = None;
  w->sme_threeD.top_shadow_GC = w->sme_threeD.bot_shadow_GC = NULL;

  // BlackPixelOfScreen and WhitePixelOfScreen are valid only for the default
  // colormap.
  XColor def_rtn, exact_rtn;
  if (!XAllocNamedColor(display, cmap, "black", &def_rtn, &exact_rtn))
    XtError("libXaw3dXft: XAllocNamedColor black failed");
  w->sme_threeD.black = def_rtn.pixel;
  if (!XAllocNamedColor(display, cmap, "white", &def_rtn, &exact_rtn))
    XtError("libXaw3dXft: XAllocNamedColor white failed");
  w->sme_threeD.white = def_rtn.pixel;
#ifdef XAW_GRAY_BLKWHT_STIPPLES
  if (!XAllocNamedColor(display, cmap, "gray", &def_rtn, &exact_rtn))
    XtError("libXaw3dXft: XAllocNamedColor gray failed");
  w->sme_threeD.gray = def_rtn.pixel;
#endif

  if (ShouldStipple(w))
    Xaw3dAllocShadowPixmaps(new, BgPixel(w), w->sme_threeD.black,
      w->sme_threeD.white,
#ifdef XAW_GRAY_BLKWHT_STIPPLES
      w->sme_threeD.gray,
#endif
      VisualDepth(w), &w->sme_threeD.top_shadow_pxmap,
      &w->sme_threeD.bot_shadow_pxmap);
  else if (w->sme_threeD.top_shadow_pixel == w->sme_threeD.bot_shadow_pixel)
    Xaw3dAllocShadowPixels(new, BgPixel(w), w->sme_threeD.black,
      w->sme_threeD.white, ColormapOf(w), w->sme_threeD.top_shadow_contrast,
      w->sme_threeD.bot_shadow_contrast, &w->sme_threeD.alloced_shadow_pixels,
      &w->sme_threeD.top_shadow_pixel, &w->sme_threeD.bot_shadow_pixel);
  // Else we use the pixels that we were given.

  get_or_change_GCs(w);
}

static void Destroy (Widget gw) {
  SmeThreeDObject w = (SmeThreeDObject)gw;
  Display *display = XtDisplayOfObject(gw);
  Colormap cmap = ColormapOf(w);
  if (w->sme_threeD.top_shadow_GC)
    XtReleaseGC(gw, w->sme_threeD.top_shadow_GC);
  if (w->sme_threeD.bot_shadow_GC)
    XtReleaseGC(gw, w->sme_threeD.bot_shadow_GC);
  if (w->sme_threeD.top_shadow_pxmap)
    (void)XFreePixmap(display, w->sme_threeD.top_shadow_pxmap);
  if (w->sme_threeD.bot_shadow_pxmap)
    (void)XFreePixmap(display, w->sme_threeD.bot_shadow_pxmap);

  Pixel pixels[5];
  uint8_t numPixels = 0;
  pixels[numPixels++] = w->sme_threeD.black;
  pixels[numPixels++] = w->sme_threeD.white;
#ifdef XAW_GRAY_BLKWHT_STIPPLES
  pixels[numPixels++] = w->sme_threeD.gray;
#endif
  if (w->sme_threeD.alloced_shadow_pixels) {
    pixels[numPixels++] = w->sme_threeD.top_shadow_pixel;
    pixels[numPixels++] = w->sme_threeD.bot_shadow_pixel;
  }
  (void)XFreeColors(display, cmap, pixels, numPixels, 0);
}

static Boolean SetValues (Widget gcurrent, Widget grequest, Widget gnew,
ArgList args, Cardinal *num_args) {
  SmeThreeDObject current = (SmeThreeDObject)gcurrent;
  SmeThreeDObject new = (SmeThreeDObject)gnew;
  Boolean redisplay = False;

  // The superclass set_values call appearing in ThreeD.c was already
  // commented out here.

  assert(VisualClass(new) == VisualClass(current));
  assert(VisualDepth(new) == VisualDepth(current));
  Display *display = XtDisplayOfObject(gnew);
  Colormap cmap = ColormapOf(new);
  const Boolean ShouldStippleNew = ShouldStipple(new),
            ShouldStippleCurrent = ShouldStipple(current);

  // Every reason to redisplay other than shadow pixmaps and pixels
  // ThreeD has relief; SmeThreeD does not.
  if (new->sme_threeD.shadow_width != current->sme_threeD.shadow_width)
    redisplay = True;

  // Ridiculously long decision tree for the shadow pixmaps and pixels cloned
  // and hacked from ThreeD.c.
  Boolean allocPixmaps = False, allocPixels = False, changeGCs = False;
  if (ShouldStippleNew) {
    if (ShouldStippleCurrent) {
      if (BgPixel(new) != BgPixel(current)) {
	// Both old and new are stippling, but the background color changed.
	if (current->sme_threeD.top_shadow_pxmap)
	  (void)XFreePixmap(display, current->sme_threeD.top_shadow_pxmap);
	if (current->sme_threeD.bot_shadow_pxmap)
	  (void)XFreePixmap(display, current->sme_threeD.bot_shadow_pxmap);
	allocPixmaps = True;
      }
    } else { // !ShouldStippleCurrent && ShouldStippleNew
      // Changing from pixels to pixmaps
      if (current->sme_threeD.alloced_shadow_pixels) {
        Pixel pixels[2] = {current->sme_threeD.top_shadow_pixel,
			   current->sme_threeD.bot_shadow_pixel};
        (void)XFreeColors(display, cmap, pixels, 2, 0);
	new->sme_threeD.alloced_shadow_pixels = False;
	// We need to get rid of the freed pixels, but we don't have an
	// official XtDefaultForeground pixel, and they might have set the
	// values of the pixels too.
	if (new->sme_threeD.top_shadow_pixel == current->sme_threeD.top_shadow_pixel)
	  new->sme_threeD.top_shadow_pixel = new->sme_threeD.black;
	if (new->sme_threeD.bot_shadow_pixel == current->sme_threeD.bot_shadow_pixel)
	  new->sme_threeD.bot_shadow_pixel = new->sme_threeD.black;
      }
      allocPixmaps = True;
    }
  } else { // !ShouldStippleNew
    if (ShouldStippleCurrent) { // ShouldStippleCurrent && !ShouldStippleNew
      // Changing from pixmaps to pixels
      if (current->sme_threeD.top_shadow_pxmap)
	(void)XFreePixmap(display, current->sme_threeD.top_shadow_pxmap);
      if (current->sme_threeD.bot_shadow_pxmap)
	(void)XFreePixmap(display, current->sme_threeD.bot_shadow_pxmap);
      new->sme_threeD.top_shadow_pxmap = new->sme_threeD.bot_shadow_pxmap = None;
      if (new->sme_threeD.top_shadow_pixel == new->sme_threeD.bot_shadow_pixel)
	allocPixels = True;
      changeGCs = True;
    } else { // !ShouldStippleCurrent && !ShouldStippleNew
      if (new->sme_threeD.top_shadow_pixel != current->sme_threeD.top_shadow_pixel ||
	  new->sme_threeD.bot_shadow_pixel != current->sme_threeD.bot_shadow_pixel) {
	if (current->sme_threeD.alloced_shadow_pixels) {
	  // If they only changed one of them, we're stuck with leaking the
	  // other colormap entry.
	  if (new->sme_threeD.top_shadow_pixel != current->sme_threeD.top_shadow_pixel)
	    (void)XFreeColors(display, cmap, &current->sme_threeD.top_shadow_pixel,
	      1, 0);
	  if (new->sme_threeD.bot_shadow_pixel != current->sme_threeD.bot_shadow_pixel)
	    (void)XFreeColors(display, cmap, &current->sme_threeD.bot_shadow_pixel,
	      1, 0);
	  new->sme_threeD.alloced_shadow_pixels = False;
	}
	if (new->sme_threeD.top_shadow_pixel == new->sme_threeD.bot_shadow_pixel)
	  allocPixels = True;
	changeGCs = True;
      } else if (current->sme_threeD.alloced_shadow_pixels && (
                   BgPixel(new) != BgPixel(current) ||
	           new->sme_threeD.top_shadow_contrast !=
		     current->sme_threeD.top_shadow_contrast ||
	           new->sme_threeD.bot_shadow_contrast !=
		     current->sme_threeD.bot_shadow_contrast)) {
	// Both old and new are using calculated shadow pixels, but the
	// colors need to change.
	allocPixels = True;
      }
    }
  }

  assert(!(allocPixmaps && allocPixels));
  if (allocPixmaps)
    Xaw3dAllocShadowPixmaps(gnew, BgPixel(new), new->sme_threeD.black,
      new->sme_threeD.white,
#ifdef XAW_GRAY_BLKWHT_STIPPLES
      new->sme_threeD.gray,
#endif
      VisualDepth(new), &new->sme_threeD.top_shadow_pxmap,
      &new->sme_threeD.bot_shadow_pxmap);
  else if (allocPixels)
    Xaw3dAllocShadowPixels(gnew, BgPixel(new), new->sme_threeD.black,
      new->sme_threeD.white, cmap, new->sme_threeD.top_shadow_contrast,
      new->sme_threeD.bot_shadow_contrast, &new->sme_threeD.alloced_shadow_pixels,
      &new->sme_threeD.top_shadow_pixel, &new->sme_threeD.bot_shadow_pixel);
  if (allocPixmaps || allocPixels || changeGCs) {
    get_or_change_GCs(new);
    redisplay = True;
  }

  return redisplay;
}

static void _XawSme3dDrawShadows(Widget gw) {
  // 2026-06-29
  // This is the *third* shadow-drawing function after _Xaw3dDrawShadows
  // and _ShadowSurroundedBox in ThreeD.c.  This one was broken.  Complete
  // replacement based on _ShadowSurroundedBox.

  SmeThreeDObject tdo = (SmeThreeDObject)gw;
  Dimension s = tdo->sme_threeD.shadow_width;

  if (s > 0 && XtIsRealized(gw)) {
    Display *dpy = XtDisplayOfObject(gw);
    Window   win = XtWindowOfObject(gw);
    Dimension  w = tdo->rectangle.width,
	       h = tdo->rectangle.height,
	     wms = w - s,
             hms = h - s;
    Position  x0 = tdo->rectangle.x,
              y0 = tdo->rectangle.y;

    if (!tdo->sme_threeD.shadowed) {
      // Painting with bg color doesn't restore the background pixmap.
      // This does.
      (void)XClearArea(dpy, win, x0, y0,     w, s, False); // top
      (void)XClearArea(dpy, win, x0, y0+hms, w, s, False); // bottom
      (void)XClearArea(dpy, win, x0,     y0+s, s, h-2*s, False); // left
      (void)XClearArea(dpy, win, x0+wms, y0+s, s, h-2*s, False); // right
    } else {
      Dimension sm = (s > 1 ? s / 2 : 1),
	      wmsm = w - sm,
	      hmsm = h - sm;
      GC top = tdo->sme_threeD.top_shadow_GC;
      GC bot = tdo->sme_threeD.bot_shadow_GC;
      XPoint pt[6];

      // The rest is identical to _ShadowSurroundedBox.

      /* top-left shadow */
      pt[0].x = x0;		pt[0].y = y0 + h;
      pt[1].x = x0;		pt[1].y = y0;
      pt[2].x = x0 + w;	pt[2].y = y0;
      pt[3].x = x0 + wmsm;	pt[3].y = y0 + sm - 1;
      pt[4].x = x0 + sm;	pt[4].y = y0 + sm;
      pt[5].x = x0 + sm - 1;	pt[5].y = y0 + hmsm;
      XFillPolygon(dpy, win, top, pt, 6, Complex, CoordModeOrigin);
      if (s > 1)
      {
	  pt[0].x = x0 + s - 1;	pt[0].y = y0 + hms;
	  pt[1].x = x0 + s;		pt[1].y = y0 + s;
	  pt[2].x = x0 + wms;		pt[2].y = y0 + s - 1;
	  XFillPolygon(dpy, win, top, pt, 6, Complex, CoordModeOrigin);
      }

      /* bottom-right shadow */
      pt[0].x = x0;		pt[0].y = y0 + h;
      pt[1].x = x0 + w;	pt[1].y = y0 + h;
      pt[2].x = x0 + w;	pt[2].y = y0;
      pt[3].x = x0 + wmsm;	pt[3].y = y0 + sm - 1;
      pt[4].x = x0 + wmsm;	pt[4].y = y0 + hmsm;
      pt[5].x = x0 + sm - 1;	pt[5].y = y0 + hmsm;
      XFillPolygon(dpy, win, bot, pt, 6, Complex, CoordModeOrigin);
      if (s > 1)
      {
	  pt[0].x = x0 + s - 1;	pt[0].y = y0 + hms;
	  pt[1].x = x0 + wms;		pt[1].y = y0 + hms;
	  pt[2].x = x0 + wms;		pt[2].y = y0 + s - 1;
	  XFillPolygon(dpy, win, bot, pt, 6, Complex, CoordModeOrigin);
      }
    }
  }
}
