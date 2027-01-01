/***********************************************************
Copyright 1987, 1988 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.
Copyright 1992 by Kaleb Keithley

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

/*
 * Portions Copyright (c) 2003 David J. Hawkey Jr.
 * Rights, permissions, and disclaimer per the above DEC/MIT license.
 */
// Copyright © 2026 David Flater
// X11 license (as per the historical licenses that the package inherits)

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif
#include <assert.h>
#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>
#include <X11/Xaw3dXft/CommonP.h>
#include <X11/Xaw3dXft/ThreeDP.h>
#include <X11/Xaw3dXft/Xaw3dP.h>
#include <X11/Xaw3dXft/XawInit.h>
#include <X11/Xlib.h>
#include <X11/Xmu/CharSet.h>
#include <X11/Xosdefs.h>

/* Initialization of defaults */

// That these are defined here instead of in the header is a sign that those
// resources were intended for internal use only, but it does not prevent an
// application from using them.
#define XtNtopShadowPixmap "topShadowPixmap"
#define XtCTopShadowPixmap "TopShadowPixmap"
#define XtNbottomShadowPixmap "bottomShadowPixmap"
#define XtCBottomShadowPixmap "BottomShadowPixmap"

static char defRelief[] = "Raised";

#define offset(field) XtOffsetOf(ThreeDRec, field)

static XtResource resources[] = {
    {XtNshadowWidth, XtCShadowWidth, XtRDimension, sizeof(Dimension),
	offset(threeD.shadow_width), XtRImmediate, (XtPointer) 2},
    {XtNtopShadowPixel, XtCTopShadowPixel, XtRPixel, sizeof(Pixel),
	offset(threeD.top_shadow_pixel), XtRString, XtDefaultForeground},
    {XtNbottomShadowPixel, XtCBottomShadowPixel, XtRPixel, sizeof(Pixel),
	offset(threeD.bot_shadow_pixel), XtRString, XtDefaultForeground},
    {XtNtopShadowPixmap, XtCTopShadowPixmap, XtRPixmap, sizeof(Pixmap),
	offset(threeD.top_shadow_pxmap), XtRImmediate, (XtPointer) NULL},
    {XtNbottomShadowPixmap, XtCBottomShadowPixmap, XtRPixmap, sizeof(Pixmap),
	offset(threeD.bot_shadow_pxmap), XtRImmediate, (XtPointer) NULL},
    {XtNtopShadowContrast, XtCTopShadowContrast, XtRInt, sizeof(int),
	offset(threeD.top_shadow_contrast), XtRImmediate, (XtPointer) 20},
    {XtNbottomShadowContrast, XtCBottomShadowContrast, XtRInt, sizeof(int),
	offset(threeD.bot_shadow_contrast), XtRImmediate, (XtPointer) 40},
    {XtNuserData, XtCUserData, XtRPointer, sizeof(XtPointer),
	offset(threeD.user_data), XtRPointer, (XtPointer) NULL},
    {XtNbeNiceToColormap, XtCBeNiceToColormap, XtRBoolean, sizeof(Boolean),
	offset(threeD.be_nice_to_cmap), XtRImmediate, (XtPointer) True},
    {XtNborderWidth, XtCBorderWidth, XtRDimension, sizeof(Dimension),
	XtOffsetOf(RectObjRec,rectangle.border_width), XtRImmediate,
	(XtPointer)0},
    {XtNrelief, XtCRelief, XtRRelief, sizeof(XtRelief),
	offset(threeD.relief), XtRString, (XtPointer) defRelief}
};

#undef offset

static void ClassInitialize(void);
static void ClassPartInitialize(WidgetClass);
static void Initialize(Widget, Widget, ArgList, Cardinal *);
static void Destroy(Widget);
static void Redisplay(Widget, XEvent *, Region);
static void Realize(Widget, XtValueMask *, XSetWindowAttributes *);
static void _Xaw3dDrawShadows(Widget, XEvent *, Region, XtRelief, Boolean);
static Boolean SetValues(Widget, Widget, Widget, ArgList, Cardinal *);

ThreeDClassRec threeDClassRec = {
    { /* core fields */
    /* superclass		*/	(WidgetClass) &simpleClassRec,
    /* class_name		*/	"ThreeD",
    /* widget_size		*/	sizeof(ThreeDRec),
    /* class_initialize		*/	ClassInitialize,
    /* class_part_initialize	*/	ClassPartInitialize,
    /* class_inited		*/	FALSE,
    /* initialize		*/	Initialize,
    /* initialize_hook		*/	NULL,
    /* realize			*/	Realize,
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
    /* expose			*/	Redisplay,
    /* set_values		*/	SetValues,
    /* set_values_hook		*/	NULL,
    /* set_values_almost	*/	XtInheritSetValuesAlmost,
    /* get_values_hook		*/	NULL,
    /* accept_focus		*/	NULL,
    /* version			*/	XtVersion,
    /* callback_private		*/	NULL,
    /* tm_table			*/	NULL,
    /* query_geometry           */	XtInheritQueryGeometry,
    /* display_accelerator      */	XtInheritDisplayAccelerator,
    /* extension                */	NULL
    },
    { /* simple fields */
    /* change_sensitive         */      XtInheritChangeSensitive
    },
    { /* threeD fields */
    /* shadow draw              */      _Xaw3dDrawShadows
    }
};

WidgetClass threeDWidgetClass = (WidgetClass) &threeDClassRec;

/****************************************************************
 *
 * Private Procedures
 *
 ****************************************************************/

#define VisualClass(tdw) (tdw->threeD.visual_class)
#define VisualDepth(tdw) (tdw->core.depth)
#define ColormapOf(tdw)  (tdw->core.colormap)
#define BgPixel(tdw)     (tdw->core.background_pixel)
#define BeNice(tdw)      (tdw->threeD.be_nice_to_cmap)

// The values of visual class are at the bottom of X.h, which comments:
// Note that the statically allocated ones are even numbered and the
// dynamically changeable ones are odd numbered.
#define ShouldStipple(tdw) ( \
  (VisualDepth(tdw) <= 8 || VisualClass(tdw) & 1) && \
  (VisualDepth(tdw) == 1 || BeNice(tdw)))

static XrmQuark	XtQReliefNone, XtQReliefRaised, XtQReliefSunken,
		XtQReliefRidge, XtQReliefGroove;

#define	done(address, type) { \
	  toVal->size = sizeof(type); \
	  toVal->addr = (XPointer) address; \
	  return; \
	}

static void
_CvtStringToRelief(XrmValuePtr args, Cardinal *num_args, XrmValuePtr fromVal, XrmValuePtr toVal)
{
    static XtRelief relief;
    XrmQuark q;
    char lowerName[1000];

    XmuCopyISOLatin1Lowered (lowerName, (char*)fromVal->addr);
    q = XrmStringToQuark(lowerName);
    if (q == XtQReliefNone) {
       relief = XtReliefNone;
       done(&relief, XtRelief);
    }
    if (q == XtQReliefRaised) {
       relief = XtReliefRaised;
       done(&relief, XtRelief);
    }
    if (q == XtQReliefSunken) {
       relief = XtReliefSunken;
       done(&relief, XtRelief);
    }
    if (q == XtQReliefRidge) {
       relief = XtReliefRidge;
       done(&relief, XtRelief);
    }
    if (q == XtQReliefGroove) {
       relief = XtReliefGroove;
       done(&relief, XtRelief);
    }
    XtStringConversionWarning(fromVal->addr, "relief");
    toVal->addr = NULL;
    toVal->size = 0;
}

static void
ClassInitialize(void)
{
    XawInitializeWidgetSet();
    XtQReliefNone   = XrmPermStringToQuark("none");
    XtQReliefRaised = XrmPermStringToQuark("raised");
    XtQReliefSunken = XrmPermStringToQuark("sunken");
    XtQReliefRidge  = XrmPermStringToQuark("ridge");
    XtQReliefGroove = XrmPermStringToQuark("groove");

    XtAddConverter( XtRString, XtRRelief, _CvtStringToRelief,
                   (XtConvertArgList)NULL, 0 );
}

static void ClassPartInitialize (WidgetClass wc) {
    ThreeDClassRec *tdwc = (ThreeDClassRec*) wc;
    ThreeDClassRec *super = (ThreeDClassRec*) tdwc->core_class.superclass;

    if (tdwc->threeD_class.shadowdraw == XtInheritXaw3dShadowDraw)
	tdwc->threeD_class.shadowdraw = super->threeD_class.shadowdraw;
}

static void get_or_change_GCs (ThreeDWidget tdw) {
  if (tdw->threeD.top_shadow_GC)
    XtReleaseGC((Widget)tdw, tdw->threeD.top_shadow_GC);
  if (tdw->threeD.bot_shadow_GC)
    XtReleaseGC((Widget)tdw, tdw->threeD.bot_shadow_GC);

  XtGCMask mask;
  XGCValues v;
  v.graphics_exposures = False;

  if (ShouldStipple(tdw)) {
    mask = GCTile | GCFillStyle | GCGraphicsExposures;
    v.tile = tdw->threeD.top_shadow_pxmap;
    v.fill_style = FillTiled;
  } else {
    mask = GCForeground | GCGraphicsExposures;
    v.foreground = tdw->threeD.top_shadow_pixel;
  }
  tdw->threeD.top_shadow_GC = XtGetGC((Widget)tdw, mask, &v);
  if (ShouldStipple(tdw))
    v.tile = tdw->threeD.bot_shadow_pxmap;
  else
    v.foreground = tdw->threeD.bot_shadow_pixel;
  tdw->threeD.bot_shadow_GC = XtGetGC((Widget)tdw, mask, &v);
}

static_assert(Got_XAW_defines);
static void Initialize (Widget request, Widget new, ArgList args,
Cardinal *num_args) {
  ThreeDWidget tdw = (ThreeDWidget)new;

  Xaw3dXftGetVisualInfo(new, NULL, &VisualClass(tdw), NULL);
  Display *display = XtDisplay(new);
  Colormap cmap = new->core.colormap;
  tdw->threeD.alloced_shadow_pixels = False;
  tdw->threeD.top_shadow_pxmap = tdw->threeD.bot_shadow_pxmap = None;
  tdw->threeD.top_shadow_GC = tdw->threeD.bot_shadow_GC = NULL;

  // BlackPixelOfScreen and WhitePixelOfScreen are valid only for the default
  // colormap.
  XColor def_rtn, exact_rtn;
  if (!XAllocNamedColor(display, cmap, "black", &def_rtn, &exact_rtn))
    XtError("libXaw3dXft: XAllocNamedColor black failed");
  tdw->threeD.black = def_rtn.pixel;
  if (!XAllocNamedColor(display, cmap, "white", &def_rtn, &exact_rtn))
    XtError("libXaw3dXft: XAllocNamedColor white failed");
  tdw->threeD.white = def_rtn.pixel;
#ifdef XAW_GRAY_BLKWHT_STIPPLES
  if (!XAllocNamedColor(display, cmap, "gray", &def_rtn, &exact_rtn))
    XtError("libXaw3dXft: XAllocNamedColor gray failed");
  tdw->threeD.gray = def_rtn.pixel;
#endif

  if (ShouldStipple(tdw))
    Xaw3dAllocShadowPixmaps(new, BgPixel(tdw), tdw->threeD.black,
      tdw->threeD.white,
#ifdef XAW_GRAY_BLKWHT_STIPPLES
      tdw->threeD.gray,
#endif
      VisualDepth(tdw), &tdw->threeD.top_shadow_pxmap,
      &tdw->threeD.bot_shadow_pxmap);
  else if (tdw->threeD.top_shadow_pixel == tdw->threeD.bot_shadow_pixel)
    Xaw3dAllocShadowPixels(new, BgPixel(tdw), tdw->threeD.black,
      tdw->threeD.white, ColormapOf(tdw), tdw->threeD.top_shadow_contrast,
      tdw->threeD.bot_shadow_contrast, &tdw->threeD.alloced_shadow_pixels,
      &tdw->threeD.top_shadow_pixel, &tdw->threeD.bot_shadow_pixel);
  // Else we use the pixels that we were given.

  get_or_change_GCs(tdw);
}

static void
Realize (Widget gw, XtValueMask *valueMask, XSetWindowAttributes *attrs)
{
 /*
  * This is necessary because Simple doesn't have a realize method
  * XtInheritRealize in the ThreeD class record doesn't work.  This
  * daisychains through Simple to the Core class realize method
  */
    (*threeDWidgetClass->core_class.superclass->core_class.realize)
	 (gw, valueMask, attrs);
}

static void Destroy (Widget w) {
  ThreeDWidget tdw = (ThreeDWidget)w;
  Display *display = XtDisplay(w);
  Colormap cmap = ColormapOf(tdw);
  if (tdw->threeD.top_shadow_GC)
    XtReleaseGC(w, tdw->threeD.top_shadow_GC);
  if (tdw->threeD.bot_shadow_GC)
    XtReleaseGC(w, tdw->threeD.bot_shadow_GC);
  if (tdw->threeD.top_shadow_pxmap)
    (void)XFreePixmap(display, tdw->threeD.top_shadow_pxmap);
  if (tdw->threeD.bot_shadow_pxmap)
    (void)XFreePixmap(display, tdw->threeD.bot_shadow_pxmap);

  Pixel pixels[5];
  uint8_t numPixels = 0;
  pixels[numPixels++] = tdw->threeD.black;
  pixels[numPixels++] = tdw->threeD.white;
#ifdef XAW_GRAY_BLKWHT_STIPPLES
  pixels[numPixels++] = tdw->threeD.gray;
#endif
  if (tdw->threeD.alloced_shadow_pixels) {
    pixels[numPixels++] = tdw->threeD.top_shadow_pixel;
    pixels[numPixels++] = tdw->threeD.bot_shadow_pixel;
  }
  (void)XFreeColors(display, cmap, pixels, numPixels, 0);
}

static void Redisplay (Widget w, XEvent *event, Region region) {
    ThreeDWidget tdw = (ThreeDWidget) w;
    _Xaw3dDrawShadows (w, event, region, tdw->threeD.relief, True);
}

static Boolean SetValues (Widget gcurrent, Widget grequest, Widget gnew,
ArgList args, Cardinal *num_args) {
  ThreeDWidget current = (ThreeDWidget)gcurrent;
  ThreeDWidget new = (ThreeDWidget)gnew;
  Boolean redisplay = False;

  // This makes no sense.  Xt calls the set_values procedures for the object
  // in superclass-to-subclass order.  We should not be looping back to a
  // superclass recursively.  Similar code in Realize was explained as a
  // workaround for XtInheritRealize not working.  Provisionally disabled to
  // see if anything breaks.
  #if 0
  (*threeDWidgetClass->core_class.superclass->core_class.set_values)
    (gcurrent, grequest, gnew, NULL, 0);
  #endif

  assert(VisualClass(new) == VisualClass(current));
  assert(VisualDepth(new) == VisualDepth(current));
  Display *display = XtDisplay(gnew);
  Colormap cmap = ColormapOf(new);
  const Boolean ShouldStippleNew = ShouldStipple(new),
            ShouldStippleCurrent = ShouldStipple(current);

  // Every reason to redisplay other than shadow pixmaps and pixels
  if (new->threeD.relief != current->threeD.relief)
    redisplay = True;
  if (new->threeD.shadow_width != current->threeD.shadow_width)
    redisplay = True;

  // Ridiculously long decision tree for the shadow pixmaps and pixels.
  Boolean allocPixmaps = False, allocPixels = False, changeGCs = False;
  if (ShouldStippleNew) {
    if (ShouldStippleCurrent) {
      if (BgPixel(new) != BgPixel(current)) {
	// Both old and new are stippling, but the background color changed.
	if (current->threeD.top_shadow_pxmap)
	  (void)XFreePixmap(display, current->threeD.top_shadow_pxmap);
	if (current->threeD.bot_shadow_pxmap)
	  (void)XFreePixmap(display, current->threeD.bot_shadow_pxmap);
	allocPixmaps = True;
      }
    } else { // !ShouldStippleCurrent && ShouldStippleNew
      // Changing from pixels to pixmaps
      if (current->threeD.alloced_shadow_pixels) {
        Pixel pixels[2] = {current->threeD.top_shadow_pixel,
			   current->threeD.bot_shadow_pixel};
        (void)XFreeColors(display, cmap, pixels, 2, 0);
	new->threeD.alloced_shadow_pixels = False;
	// We need to get rid of the freed pixels, but we don't have an
	// official XtDefaultForeground pixel, and they might have set the
	// values of the pixels too.
	if (new->threeD.top_shadow_pixel == current->threeD.top_shadow_pixel)
	  new->threeD.top_shadow_pixel = new->threeD.black;
	if (new->threeD.bot_shadow_pixel == current->threeD.bot_shadow_pixel)
	  new->threeD.bot_shadow_pixel = new->threeD.black;
      }
      allocPixmaps = True;
    }
  } else { // !ShouldStippleNew
    if (ShouldStippleCurrent) { // ShouldStippleCurrent && !ShouldStippleNew
      // Changing from pixmaps to pixels
      if (current->threeD.top_shadow_pxmap)
	(void)XFreePixmap(display, current->threeD.top_shadow_pxmap);
      if (current->threeD.bot_shadow_pxmap)
	(void)XFreePixmap(display, current->threeD.bot_shadow_pxmap);
      new->threeD.top_shadow_pxmap = new->threeD.bot_shadow_pxmap = None;
      if (new->threeD.top_shadow_pixel == new->threeD.bot_shadow_pixel)
	allocPixels = True;
      changeGCs = True;
    } else { // !ShouldStippleCurrent && !ShouldStippleNew
      if (new->threeD.top_shadow_pixel != current->threeD.top_shadow_pixel ||
	  new->threeD.bot_shadow_pixel != current->threeD.bot_shadow_pixel) {
	if (current->threeD.alloced_shadow_pixels) {
	  // If they only changed one of them, we're stuck with leaking the
	  // other colormap entry.
	  if (new->threeD.top_shadow_pixel != current->threeD.top_shadow_pixel)
	    (void)XFreeColors(display, cmap, &current->threeD.top_shadow_pixel,
	      1, 0);
	  if (new->threeD.bot_shadow_pixel != current->threeD.bot_shadow_pixel)
	    (void)XFreeColors(display, cmap, &current->threeD.bot_shadow_pixel,
	      1, 0);
	  new->threeD.alloced_shadow_pixels = False;
	}
	if (new->threeD.top_shadow_pixel == new->threeD.bot_shadow_pixel)
	  allocPixels = True;
	changeGCs = True;
      } else if (current->threeD.alloced_shadow_pixels && (
                   BgPixel(new) != BgPixel(current) ||
	           new->threeD.top_shadow_contrast !=
		     current->threeD.top_shadow_contrast ||
	           new->threeD.bot_shadow_contrast !=
		     current->threeD.bot_shadow_contrast)) {
	// Both old and new are using calculated shadow pixels, but the
	// colors need to change.
	allocPixels = True;
      }
    }
  }

  assert(!(allocPixmaps && allocPixels));
  if (allocPixmaps)
    Xaw3dAllocShadowPixmaps(gnew, BgPixel(new), new->threeD.black,
      new->threeD.white,
#ifdef XAW_GRAY_BLKWHT_STIPPLES
      new->threeD.gray,
#endif
      VisualDepth(new), &new->threeD.top_shadow_pxmap,
      &new->threeD.bot_shadow_pxmap);
  else if (allocPixels)
    Xaw3dAllocShadowPixels(gnew, BgPixel(new), new->threeD.black,
      new->threeD.white, cmap, new->threeD.top_shadow_contrast,
      new->threeD.bot_shadow_contrast, &new->threeD.alloced_shadow_pixels,
      &new->threeD.top_shadow_pixel, &new->threeD.bot_shadow_pixel);
  if (allocPixmaps || allocPixels || changeGCs) {
    get_or_change_GCs(new);
    redisplay = True;
  }

  return redisplay;
}

static void
_Xaw3dDrawShadows (Widget gw, XEvent *event, Region region, XtRelief relief, Boolean out)
{
    XPoint	pt[6];
    ThreeDWidget tdw = (ThreeDWidget) gw;
    Dimension	s = tdw->threeD.shadow_width;

    /*
     * Draw the shadows using the core part width and height,
     * and the threeD part relief and shadow_width.
     * No point to do anything if the shadow_width is 0 or the
     * widget has not been realized.
     */
    if ((s > 0) && XtIsRealized (gw)) {
	Dimension	h = tdw->core.height;
	Dimension	w = tdw->core.width;
	Dimension	hms = h - s;
	Dimension	wms = w - s;
	Display		*dpy = XtDisplay (gw);
	Window		win = XtWindow (gw);
	GC		realtop = tdw->threeD.top_shadow_GC;
	GC		realbot = tdw->threeD.bot_shadow_GC;
	GC		top, bot;

	if (out) {
	    top = tdw->threeD.top_shadow_GC;
	    bot = tdw->threeD.bot_shadow_GC;
	} else {
	    top = tdw->threeD.bot_shadow_GC;
	    bot = tdw->threeD.top_shadow_GC;
	}

	if (relief == XtReliefRaised || relief == XtReliefSunken) {
	    /* top-left shadow */
	    if ((region == NULL) ||
		    (XRectInRegion (region, 0, 0, w, s) != RectangleOut) ||
		    (XRectInRegion (region, 0, 0, s, h) != RectangleOut)) {
		pt[0].x = 0;	pt[0].y = h;
		pt[1].x =	pt[1].y = 0;
		pt[2].x = w;	pt[2].y = 0;
		pt[3].x = wms;	pt[3].y = s;
		pt[4].x =	pt[4].y = s;
		pt[5].x = s;	pt[5].y = hms;
		XFillPolygon (dpy, win,
			(relief == XtReliefRaised) ? top : bot,
			pt, 6, Complex, CoordModeOrigin);
	    }

	    /* bottom-right shadow */
	    if ((region == NULL) ||
		    (XRectInRegion (region, 0, hms, w, s) != RectangleOut) ||
		    (XRectInRegion (region, wms, 0, s, h) != RectangleOut)) {
		pt[0].x = 0;	pt[0].y = h;
		pt[1].x = w;	pt[1].y = h;
		pt[2].x = w;	pt[2].y = 0;
		pt[3].x = wms;	pt[3].y = s;
		pt[4].x = wms;	pt[4].y = hms;
		pt[5].x = s;	pt[5].y = hms;
		XFillPolygon (dpy, win,
			(relief == XtReliefRaised) ? bot : top,
			pt, 6, Complex, CoordModeOrigin);
	    }
	} else if (relief == XtReliefRidge || relief == XtReliefGroove) {
	    /* split the shadow width */
	    s /= 2;	hms = h - s;	wms = w - s;

	    /* outer top-left shadow */
	    if ((region == NULL) ||
		    (XRectInRegion (region, 0, 0, w, s) != RectangleOut) ||
		    (XRectInRegion (region, 0, 0, s, h) != RectangleOut)) {
		pt[0].x = 0;	pt[0].y = h;
		pt[1].x =	pt[1].y = 0;
		pt[2].x = w;	pt[2].y = 0;
		pt[3].x = wms;	pt[3].y = s;
		pt[4].x =	pt[4].y = s;
		pt[5].x = s;	pt[5].y = hms;
		XFillPolygon (dpy, win,
			(relief == XtReliefRidge) ? realtop : realbot,
			pt, 6, Complex, CoordModeOrigin);
	    }

	    /* outer bottom-right shadow */
	    if ((region == NULL) ||
		    (XRectInRegion (region, 0, hms, w, s) != RectangleOut) ||
		    (XRectInRegion (region, wms, 0, s, h) != RectangleOut)) {
		pt[0].x = 0;	pt[0].y = h;
		pt[1].x = w;	pt[1].y = h;
		pt[2].x = w;	pt[2].y = 0;
		pt[3].x = wms;	pt[3].y = s;
		pt[4].x = wms;	pt[4].y = hms;
		pt[5].x = s;	pt[5].y = hms;
		XFillPolygon (dpy, win,
			(relief == XtReliefRidge) ? realbot : realtop,
			pt, 6, Complex, CoordModeOrigin);
	    }

	    /* inner top-left shadow */
	    if ((region == NULL) ||
		    (XRectInRegion (region, 0, 0, w, s) != RectangleOut) ||
		    (XRectInRegion (region, 0, 0, s, h) != RectangleOut)) {
		pt[0].x = s;		pt[0].y = hms;
		pt[1].x =		pt[1].y = s;
		pt[2].x = wms;		pt[2].y = s;
		pt[3].x = wms - s;	pt[3].y = s * 2;
		pt[4].x =		pt[4].y = s * 2;
		pt[5].x = s * 2;	pt[5].y = hms - s;
		XFillPolygon (dpy, win,
			(relief == XtReliefRidge) ? bot: top,
			pt, 6, Complex, CoordModeOrigin);
	    }

	    /* inner bottom-right shadow */
	    if ((region == NULL) ||
		    (XRectInRegion (region, 0, hms, w, s) != RectangleOut) ||
		    (XRectInRegion (region, wms, 0, s, h) != RectangleOut)) {
		pt[0].x = s;		pt[0].y = hms;
		pt[1].x = wms;		pt[1].y = hms;
		pt[2].x = wms;		pt[2].y = s;
		pt[3].x = wms - s;	pt[3].y = s * 2;
		pt[4].x = wms - s;	pt[4].y = hms - s;
		pt[5].x = s * 2;	pt[5].y = hms - s;
		XFillPolygon (dpy, win,
			(relief == XtReliefRidge) ? top : bot,
			pt, 6, Complex, CoordModeOrigin);
	    }
	}
    }
}

/*
 * _ShadowSurroundedBox() is somewhat redundant with _Xaw3dDrawShadows(),
 * but has a more explicit interface, and ignores threeD part relief.
 */

void
_ShadowSurroundedBox(Widget gw, ThreeDWidget tdw, Position x0, Position y0,
                     Position x1, Position y1, XtRelief relief, Boolean out)
{
    XPoint pt[6];
    Dimension s = tdw->threeD.shadow_width;

    /*
     * Draw the shadows using the core part width and height,
     * and the threeD part shadow_width.
     * No point to do anything if the shadow_width is 0 or the
     * widget has not been realized.
     */
    if ((s > 0) && XtIsRealized(gw))
    {
	Dimension h = y1 - y0;
	Dimension w = x1 - x0;
	Dimension wms = w - s;
	Dimension hms = h - s;
	Dimension sm = (s > 1 ? s / 2 : 1);
	Dimension wmsm = w - sm;
	Dimension hmsm = h - sm;
	Display *dpy = XtDisplay(gw);
	Window win = XtWindow(gw);
	GC top, bot;

	if (out)
	{
	    top = tdw->threeD.top_shadow_GC;
	    bot = tdw->threeD.bot_shadow_GC;
	}
	else
	{
	    top = tdw->threeD.bot_shadow_GC;
	    bot = tdw->threeD.top_shadow_GC;
	}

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
