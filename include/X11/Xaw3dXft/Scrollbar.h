/***********************************************************

Copyright (c) 1987, 1988  X Consortium

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE
X CONSORTIUM BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN
AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

Except as contained in this notice, the name of the X Consortium shall not be
used in advertising or otherwise to promote the sale, use or other dealings
in this Software without prior written authorization from the X Consortium.


Copyright 1987, 1988 by Digital Equipment Corporation, Maynard, Massachusetts.

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and its
documentation for any purpose and without fee is hereby granted,
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in
supporting documentation, and that the name of Digital not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.

DIGITAL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
DIGITAL BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.

******************************************************************/

#ifndef _Scrollbar_h
#define _Scrollbar_h

/****************************************************************
 *
 * Scrollbar Widget
 *
 ****************************************************************/

#include <assert.h>
#include <X11/Xmu/Converters.h>
#include <X11/Xfuncproto.h>
#include <X11/Xaw3dXft/StringDefs.h>
#include <X11/Xaw3dXft/Xaw3d.h>

/* Scrollbar resources:

 Name		     Class		RepType		Default Value
 ----		     -----		-------		-------------
 accelerators	     Accelerators	AcceleratorTable NULL
 ancestorSensitive   AncestorSensitive	Boolean		True
 background	     Background		Pixel		XtDefaultBackground
 backgroundPixmap    Pixmap		Pixmap		XtUnspecifiedPixmap
 borderColor	     BorderColor	Pixel		XtDefaultForeground
 borderPixmap	     Pixmap		Pixmap		XtUnspecifiedPixmap
 borderWidth	     BorderWidth	Dimension	1
 colormap	     Colormap		Colormap	parent's colormap
 cursor		     Cursor		Cursor		None
 cursorName	     Cursor		String		NULL
 depth		     Depth		int		parent's depth
 destroyCallback     Callback		XtCallbackList	NULL
 foreground	     Foreground		Pixel		XtDefaultForeground
 height		     Height		Dimension	length or thickness
 insensitiveBorder   Insensitive	Pixmap		GreyPixmap
 jumpProc	     Callback		XtCallbackList	NULL
 length		     Length		Dimension	1
 mappedWhenManaged   MappedWhenManaged	Boolean		True
 minimumThumb	     MinimumThumb	Dimension	7
 mouseWheel          MouseWheel         int             0
 orientation	     Orientation	XtOrientation	XtorientVertical
 pickTop 	     PickTop 	        Boolean 	False
 pointerColor	     Foreground		Pixel		XtDefaultForeground
 pointerColorBackground Background	Pixel		XtDefaultBackground
 screen		     Screen		Screen		parent's screen
 scrollDCursor	     Cursor		Cursor		XC_sb_down_arrow
 scrollHCursor	     Cursor		Cursor		XC_sb_h_double_arrow
 scrollLCursor	     Cursor		Cursor		XC_sb_left_arrow
 scrollProc	     Callback		XtCallbackList	NULL
 scrollRCursor	     Cursor		Cursor		XC_sb_right_arrow
 scrollUCursor	     Cursor		Cursor		XC_sb_up_arrow
 scrollVCursor	     Cursor		Cursor		XC_sb_v_double_arrow
 scrollIncrement     ScrollIncrement    Dimension       0
 sensitive	     Sensitive		Boolean		True
 shown		     Shown		Float		0.0
 thickness	     Thickness		Dimension	14
 thumb		     Thumb		Bitmap		GreyPixmap
 thumbProc	     Callback		XtCallbackList	NULL
 topOfThumb	     TopOfThumb		Float		0.0
 translations	     Translations	TranslationTable see source or doc
 width		     Width		Dimension	thickness or length
 x		     Position		Position	0
 y		     Position		Position	0

 shadowWidth	      ShadowWidth          Dimension    2
 topShadowPixel       TopShadowPixel       Pixel        dynamic
 bottomShadowPixel    BottomShadowPixel    Pixel        dynamic
 topShadowContrast    TopShadowContrast    Int          20
 bottomShadowContrast BottomShadowContrast Int          40
 userData             UserData             XtPointer    NULL
 beNiceToColormap     BeNiceToColormap     Boolean      True
 relief               Relief               XtRelief     XtReliefRaised

*/

typedef struct _ScrollbarRec	  *ScrollbarWidget;
typedef struct _ScrollbarClassRec *ScrollbarWidgetClass;

extern WidgetClass scrollbarWidgetClass;

/*
  About the increment:

  The scrollbar arrows and mouse wheel operate in units of "increments."
  Clicking on the scrollbar arrows scrolls by one increment; the mouse wheel
  scrolls by the number of increments specified by the mouseWheel resource.
  Mouse wheel scrolling is off by default to avoid conflict with Xaw apps
  that bring their own mouse wheel handlers.

  The default increment is max(5 px, scrollbar length / 20).  If the
  scrollIncrement resource is set to a nonzero value, the increment will
  instead be that number of pixels.

  The Text and Viewport widgets forward the values of their own mouseWheel
  resources to the scrollbars that they own.  Text furthermore overrides
  scrollIncrement on its vertical scrollbar so that it agrees with the font
  height.
*/

/*
  The documentation for the ScrollProc interface goeth thusly:

    The position argument is a signed quantity and should be cast to an int
    when used.  Using the default button bindings, button 1 returns a
    positive value, and button 3 returns a negative value.  In both cases,
    the magnitude of the value is the distance of the pointer in pixels from
    the top (or left) of the Scrollbar.  The value will never be greater than
    the length of the Scrollbar.

  "Distance of the pointer in pixels" from the start is wrong as is the
  naming of the position parameter.  What we are actually getting is a length
  where negative means up/left and positive means down/right.  The magnitude
  ranges from 0 to the length in pixels of the scrollbar, but it is an
  absolute length.  It's not calibrated to the content of the parent widget,
  and it doesn't account for shadows, margins, or arrows.
*/

_XFUNCPROTOBEGIN

extern void XawScrollbarSetThumb(
    Widget		/* scrollbar */,
    float		/* top */,
    float		/* shown */
);

// Forward a mouse wheel event to the scrollbar
extern void XawScrollbarMouseWheel (Widget w, XEvent *event, String *params,
  Cardinal *num_params);

_XFUNCPROTOEND

#endif /* _Scrollbar_h */
