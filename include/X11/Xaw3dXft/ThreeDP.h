/***********************************************************
Copyright 1987, 1988 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.
Copyright 1992 by Kaleb Keithley
© 2026 David Flater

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

#ifndef _ThreeDP_h
#define _ThreeDP_h

#include <assert.h>
#include <X11/Xaw3dXft/ThreeD.h>
#include <X11/Xaw3dXft/SimpleP.h>
static_assert(Got_XAW_defines);

typedef struct {
    /* resources */
    Dimension	shadow_width;
    Pixel	top_shadow_pixel;
    Pixel	bot_shadow_pixel;
    int		top_shadow_contrast;
    int		bot_shadow_contrast;
    XtPointer	user_data;
    Boolean	be_nice_to_cmap;
    XtRelief	relief;

    /* private */
    Pixmap	top_shadow_pxmap;
    Pixmap	bot_shadow_pxmap;
    GC		top_shadow_GC;
    GC		bot_shadow_GC;
    int         visual_class;
    Pixel       black, white;
#ifdef XAW_GRAY_BLKWHT_STIPPLES
    Pixel       gray;
#endif
    Boolean     alloced_shadow_pixels;
  } ThreeDPart;

/* Full instance record declaration */
typedef struct _ThreeDRec {
    CorePart	core;
    SimplePart	simple;
    ThreeDPart	threeD;
  } ThreeDRec;

typedef struct {
    void (*shadowdraw)(Widget, XEvent *, Region, XtRelief, Boolean);
  } ThreeDClassPart;

#define XtInheritXaw3dShadowDraw \
((void (*)(Widget, XEvent *, Region, XtRelief, Boolean))_XtInherit)

/* Full class record declaration. */
typedef struct _ThreeDClassRec {
    CoreClassPart	core_class;
    SimpleClassPart	simple_class;
    ThreeDClassPart	threeD_class;
  } ThreeDClassRec;

/* Class pointer. */
extern ThreeDClassRec threeDClassRec;

#endif /* _ThreeDP_h */
