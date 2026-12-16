/*
Copyright (c) 1989, 1994  X Consortium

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
*/

/*
 * List.c - List widget
 *
 * This is a List widget.  It allows the user to select an item in a list and
 * notifies the application through a callback function.
 *
 *	Created: 	8/13/88
 *	By:		Chris D. Peterson
 *                      MIT X Consortium
 */

/*********************************************************************
Copyright © 2026 David Flater
X11 license (as per the historical licenses that the package inherits)
*********************************************************************/

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>
#include <X11/Xaw3dXft/AnyStringP.h>
#include <X11/Xaw3dXft/CommonP.h>
#include <X11/Xaw3dXft/ListP.h>
#include <X11/Xaw3dXft/Xaw3dP.h>
#include <X11/Xaw3dXft/Xaw3dXftP.h>
#include <X11/Xaw3dXft/XawInit.h>
#include <X11/Xmu/Drawing.h>

/* These added so widget knows whether its height, width are user selected.
I also added the freedoms member of the list widget part. */

#define HeightLock  1
#define WidthLock   2
#define LongestLock 4

#define HeightFree( w )  !(((ListWidget)(w))->list.freedoms & HeightLock )
#define WidthFree( w )   !(((ListWidget)(w))->list.freedoms & WidthLock )
#define LongestFree( w ) !(((ListWidget)(w))->list.freedoms & LongestLock )

/*
 * Default Translation table.
 */

static char defaultTranslations[] =
  "<Btn1Down>:   Set()\n\
   <Btn1Up>:     Notify()";

/****************************************************************
 *
 * Full class record constant
 *
 ****************************************************************/

/* Private Data */

#define offset(field) XtOffsetOf(ListRec, field)

static XtResource resources[] = {
    {XtNforeground, XtCForeground, XtRPixel, sizeof(Pixel),
	offset(list.foreground), XtRString, XtDefaultForeground},
    {XtNcursor, XtCCursor, XtRCursor, sizeof(Cursor),
       offset(simple.cursor), XtRString, "left_ptr"},
    {XtNfont,  XtCFont, XtRFontStruct, sizeof(XFontStruct *),
	offset(list.font),XtRString, XtDefaultFont},
    {XtNxftFont,  XtCXftFont, XtRString, sizeof(String),
	offset(list.xftfontname),XtRString, NULL},
    {XtNfontSet,  XtCFontSet, XtRFontSet, sizeof(XFontSet ),
	offset(list.fontset),XtRString, XtDefaultFontSet},
    {XtNlist, XtCList, XtRPointer, sizeof(char **),
       offset(list.list), XtRString, NULL},
    {XtNdefaultColumns, XtCColumns, XtRInt,  sizeof(int),
	offset(list.default_cols), XtRImmediate, (XtPointer)2},
    {XtNlongest, XtCLongest, XtRInt,  sizeof(int),
	offset(list.longest), XtRImmediate, (XtPointer)0},
    {XtNnumberStrings, XtCNumberStrings, XtRInt,  sizeof(int),
	offset(list.nitems), XtRImmediate, (XtPointer)0},
    {XtNpasteBuffer, XtCBoolean, XtRBoolean,  sizeof(Boolean),
	offset(list.paste), XtRImmediate, (XtPointer) False},
    {XtNforceColumns, XtCColumns, XtRBoolean,  sizeof(Boolean),
	offset(list.force_cols), XtRImmediate, (XtPointer) False},
    {XtNverticalList, XtCBoolean, XtRBoolean,  sizeof(Boolean),
	offset(list.vertical_cols), XtRImmediate, (XtPointer) False},
    {XtNinternalWidth, XtCWidth, XtRDimension,  sizeof(Dimension),
	offset(list.internal_width), XtRImmediate, (XtPointer)2},
    {XtNinternalHeight, XtCHeight, XtRDimension, sizeof(Dimension),
	offset(list.internal_height), XtRImmediate, (XtPointer)2},
    {XtNcolumnSpacing, XtCSpacing, XtRDimension,  sizeof(Dimension),
	offset(list.column_space), XtRImmediate, (XtPointer)6},
    {XtNrowSpacing, XtCSpacing, XtRDimension,  sizeof(Dimension),
	offset(list.row_space), XtRImmediate, (XtPointer)2},
    {XtNcallback, XtCCallback, XtRCallback, sizeof(XtPointer),
        offset(list.callback), XtRCallback, NULL},
    {XtNhighlight, XtCBackground, XtRPixel, sizeof(Pixel),
        offset(list.highlight), XtRString, (XtPointer)XtDefaultBackground},
    {XtNhighlightStyle, XtCListHighlightStyle, XtRListHighlightStyle,
        sizeof(XtEnum), offset(list.highlightStyle), XtRImmediate,
        (XtPointer)ListHighlightReverse},
    {XtNencoding, XtCEncoding, XtREncoding, sizeof(XtEnum),
        offset(list.encoding), XtRImmediate, (XtPointer)XawTextEncoding8bit}
};

static void ClassInitialize();
static void Initialize(Widget, Widget, ArgList, Cardinal *);
static void ChangeSize(Widget, Dimension, Dimension);
static void Resize(Widget);
static void Redisplay(Widget, XEvent *, Region);
static void Destroy(Widget);
static Boolean Layout(Widget, Boolean, Boolean, Dimension *, Dimension *);
static XtGeometryResult PreferredGeom(Widget, XtWidgetGeometry *, XtWidgetGeometry *);
static Boolean SetValues(Widget, Widget, Widget, ArgList, Cardinal *);
static void Notify(Widget, XEvent *, String *, Cardinal *);
static void Set(Widget, XEvent *, String *, Cardinal *);
static void Unset(Widget, XEvent *, String *, Cardinal *);

static XtActionsRec actions[] = {
      {"Notify",         Notify},
      {"Set",            Set},
      {"Unset",          Unset},
};

// Stub of GCSelectProc that subclasses may override
static void defaultListGCSelectProc (Widget w, int item, GC *item_normal_GC,
GC *item_xor_fgbg_GC, XftColor **item_xftfg) {}

ListClassRec listClassRec = {
  {
/* core_class fields */
    /* superclass	  	*/	(WidgetClass) &simpleClassRec,
    /* class_name	  	*/	"List",
    /* widget_size	  	*/	sizeof(ListRec),
    /* class_initialize   	*/	ClassInitialize,
    /* class_part_initialize	*/	NULL,
    /* class_inited       	*/	FALSE,
    /* initialize	  	*/	Initialize,
    /* initialize_hook		*/	NULL,
    /* realize		  	*/	XtInheritRealize,
    /* actions		  	*/	actions,
    /* num_actions	  	*/	XtNumber(actions),
    /* resources	  	*/	resources,
    /* num_resources	  	*/	XtNumber(resources),
    /* xrm_class	  	*/	NULLQUARK,
    /* compress_motion	  	*/	TRUE,
    /* compress_exposure  	*/	FALSE,
    /* compress_enterleave	*/	TRUE,
    /* visible_interest	  	*/	FALSE,
    /* destroy		  	*/	Destroy,
    /* resize		  	*/	Resize,
    /* expose		  	*/	Redisplay,
    /* set_values	  	*/	SetValues,
    /* set_values_hook		*/	NULL,
    /* set_values_almost	*/	XtInheritSetValuesAlmost,
    /* get_values_hook		*/	NULL,
    /* accept_focus	 	*/	NULL,
    /* version			*/	XtVersion,
    /* callback_private   	*/	NULL,
    /* tm_table		   	*/	defaultTranslations,
    /* query_geometry		*/      PreferredGeom,
    /* display_accelerator	*/	XtInheritDisplayAccelerator,
    /* extension		*/	NULL
  },
/* Simple class fields initialization */
  {
    /* change_sensitive		*/	XtInheritChangeSensitive
  },
/* List class fields initialization */
  {
    /* GCSelectProc */                  defaultListGCSelectProc
  },
};

WidgetClass listWidgetClass = (WidgetClass)&listClassRec;

/****************************************************************
 *
 * Private Procedures
 *
 ****************************************************************/

#define VisualOf(w) (w->list.visual)


static void get_or_change_GCs (ListWidget lw) {
  const Pixel fg = lw->list.foreground,
              bg = lw->core.background_pixel,
              hl = lw->list.highlight;

  // normal_GC
  if (lw->list.normal_GC)
    XtReleaseGC((Widget)lw, lw->list.normal_GC);
  lw->list.normal_GC = Xaw3dXftGetTextGC((Widget)lw, fg, lw->list.font,
					 lw->simple.international);

  // rev_GC
  if (lw->list.rev_GC)
    XtReleaseGC((Widget)lw, lw->list.rev_GC);
  lw->list.rev_GC = Xaw3dXftGetTextGC((Widget)lw, bg, lw->list.font,
				      lw->simple.international);

  // stipple_GC
  if (lw->list.stipple_GC)
    XtReleaseGC((Widget)lw, lw->list.stipple_GC);
  lw->list.stipple_GC = Xaw3dXftGetStippleGC((Widget)lw, bg);

  XGCValues values;
  values.graphics_exposures = False;

  // xor_fgbg_GC
  values.foreground = fg ^ bg;
  values.function = GXxor;
  if (lw->list.xor_fgbg_GC)
    XtReleaseGC((Widget)lw, lw->list.xor_fgbg_GC);
  lw->list.xor_fgbg_GC = XtGetGC((Widget)lw,
    GCForeground|GCFunction|GCGraphicsExposures, &values);

  // xor_bghl_GC
  values.foreground = bg ^ hl;
  if (lw->list.xor_bghl_GC)
    XtReleaseGC((Widget)lw, lw->list.xor_bghl_GC);
  lw->list.xor_bghl_GC = XtGetGC((Widget)lw,
    GCForeground|GCFunction|GCGraphicsExposures, &values);

  // XftColors
  Display *display = XtDisplay(lw);
  Visual *visual = VisualOf(lw);
  Colormap cmap = lw->core.colormap;
  Xaw3dXftGetXftColor(display, visual, cmap, fg, &lw->list.xftfg);
  Xaw3dXftGetXftColor(display, visual, cmap, bg, &lw->list.xftbg);
}


/* Refigure metrics after data change. */
static void CalculateValues (Widget w) {
  ListWidget lw = (ListWidget)w;

  /* If list is NULL then the list will just be the name of the widget. */
  if (lw->list.list == NULL) {
    lw->list.list = &(lw->core.name);
    lw->list.nitems = 1;
  }

  /* Get number of items. */
  if (lw->list.nitems == 0)
    for ( ; lw->list.list[lw->list.nitems] != NULL ; lw->list.nitems++);

  /* Get row height and column width (expensive). */
  Dimension max_width = 0, max_height = 0;
  Display *display = XtDisplay(lw);
  for (Cardinal i=0; i < lw->list.nitems; ++i) {
    Dimension width, height;
    String s = lw->list.list[i];
    if (s) {
      Xaw3dXftSizeAnyString(display, lw->list.font, lw->list.fontset,
	lw->list.xftfont, lw->simple.international, lw->list.encoding, s, &width,
	&height);
      if (width  > max_width)  max_width  = width;
      if (height > max_height) max_height = height;
    }
  }
  lw->list.row_height = max_height + lw->list.row_space;
  if (LongestFree(lw))
    lw->list.longest = max_width;
  lw->list.col_width = lw->list.longest + lw->list.column_space;
}


void _XawProtectedListChange (Widget w, Boolean isSetValues) {
  ListWidget lw = (ListWidget)w;
  CalculateValues(w);
  if (isSetValues) {
    // In SetValues, we are not supposed to actually change size.  We modify
    // the width and height fields and Xt then turns it into a geometry
    // change request.
    Layout(w, WidthFree(lw), HeightFree(lw), &lw->core.width, &lw->core.height);
  } else {
    // Otherwise, if Layout decides to resize, we have to deal with the
    // geometry request protocol ourselves.
    Dimension width = w->core.width,
             height = w->core.height;
    if (Layout(w, WidthFree(lw), HeightFree(lw), &width, &height))
      ChangeSize(w, width, height);
  }
}


/*	Function Name: ChangeSize.
 *	Description: Laysout the widget.
 *	Arguments: w - the widget to try change the size of.
 *	Returns: none.
 */

static void
ChangeSize(Widget w, Dimension width, Dimension height)
{
    XtWidgetGeometry request, reply;

    request.request_mode = CWWidth | CWHeight;
    request.width = width;
    request.height = height;

    switch ( XtMakeGeometryRequest(w, &request, &reply) ) {
    case XtGeometryYes:
        break;
    case XtGeometryNo:
        break;
    case XtGeometryAlmost:
	Layout(w, (request.height != reply.height),
	          (request.width != reply.width),
	       &(reply.width), &(reply.height));
	request = reply;
	switch (XtMakeGeometryRequest(w, &request, &reply) ) {
	case XtGeometryYes:
	case XtGeometryNo:
	    break;
	case XtGeometryAlmost:
	    request = reply;
	    Layout(w, FALSE, FALSE, &(request.width), &(request.height));
	    request.request_mode = CWWidth | CWHeight;
	    XtMakeGeometryRequest(w, &request, &reply);
	    break;
	default:
	  XtAppWarning(XtWidgetToApplicationContext(w),
		       "List Widget: Unknown geometry return.");
	  break;
	}
	break;
    default:
	XtAppWarning(XtWidgetToApplicationContext(w),
		     "List Widget: Unknown geometry return.");
	break;
    }
}


static Boolean CvtStringToHighlightStyle (Display *display,
[[maybe_unused]] XrmValue *args, [[maybe_unused]] Cardinal *num_args,
XrmValue *from, XrmValue *to, [[maybe_unused]] XtPointer *converter_data) {
  // This array MUST match the ordering in List.h.
  char const * const enumStrings[] = {
    "Reverse", "Background", NULL
  };
  return Xaw3dXftCvtStringToEnum(display, from, to, enumStrings,
				 XtRListHighlightStyle);
}


static void ClassInitialize () {
  XawInitializeWidgetSet();
  XtSetTypeConverter(XtRString, XtRListHighlightStyle,
    CvtStringToHighlightStyle, NULL, 0, XtCacheAll, NULL);
}


/*	Function Name: Initialize
 *	Description: Function that initializes the widget instance.
 *	Arguments: junk - NOT USED.
 *                 new  - the new widget.
 *	Returns: none
 */

static void Initialize (Widget junk, Widget new, ArgList args, Cardinal *num_args)
{
    ListWidget lw = (ListWidget)new;

    /*
     * Initialize all private resources.
     */
    Xaw3dXftGetVisualInfo(new, &VisualOf(lw), NULL, NULL);
    lw->list.normal_GC =
      lw->list.rev_GC =
      lw->list.stipple_GC =
      lw->list.xor_fgbg_GC =
      lw->list.xor_bghl_GC =
      NULL;

    Xaw3dXftFixDefaultEncoding(args, *num_args, lw->simple.international,
      &lw->list.encoding);
    if (lw->list.xftfontname)
      lw->list.xftfont = Xaw3dXftGetFont(new, lw->list.xftfontname);
    else
      lw->list.xftfont = NULL;
    if (lw->simple.international && !lw->list.fontset)
      XtError("List initialized with international true but no fontset");
    if (!lw->list.font) XtError("List initialized with no font");

    /* record for posterity if we are free */
    lw->list.freedoms = (lw->core.width != 0) * WidthLock +
                        (lw->core.height != 0) * HeightLock +
                        (lw->list.longest != 0) * LongestLock;

    get_or_change_GCs(lw);
    _XawProtectedListChange(new, False);
    lw->list.want_highlighted = lw->list.is_highlighted = NO_HIGHLIGHT;
}


/*	Function Name: CvtToItem
 *	Description: Converts Xcoord to item number of item containing that
 *                   point.
 *	Arguments: w - the list widget.
 *                 xloc, yloc - x location, and y location.
 *	Returns: the item number.
 */

static int
CvtToItem(Widget w, int xloc, int yloc, int *item)
{
    int one, another;
    ListWidget lw = (ListWidget) w;
    int ret_val = OKAY;

    if (lw->list.vertical_cols) {
        one = lw->list.nrows * ((xloc - (int) lw->list.internal_width)
	    / lw->list.col_width);
        another = (yloc - (int) lw->list.internal_height)
	        / lw->list.row_height;
	 /* If out of range, return minimum possible value. */
	if (another >= lw->list.nrows) {
	    another = lw->list.nrows - 1;
	    ret_val = OUT_OF_RANGE;
	}
    }
    else {
        one = (lw->list.ncols * ((yloc - (int) lw->list.internal_height)
              / lw->list.row_height)) ;
	/* If in right margin handle things right. */
        another = (xloc - (int) lw->list.internal_width) / lw->list.col_width;
	if (another >= lw->list.ncols) {
	    another = lw->list.ncols - 1;
	    ret_val = OUT_OF_RANGE;
	}
    }
    if ((xloc < 0) || (yloc < 0))
        ret_val = OUT_OF_RANGE;
    if (one < 0) one = 0;
    if (another < 0) another = 0;
    *item = one + another;
    if (*item >= lw->list.nitems) return OUT_OF_RANGE;
    return ret_val;
}


/*	Function Name: FindCornerItems.
 *	Description: Find the corners of the rectangle in item space.
 *	Arguments: w - the list widget.
 *                 event - the event structure that has the rectangle it it.
 *                 ul_ret, lr_ret - the corners ** RETURNED **.
 *	Returns: none.
 */

static void
FindCornerItems(Widget w, XEvent *event, int *ul_ret, int *lr_ret)
{
    int xloc, yloc;

    xloc = event->xexpose.x;
    yloc = event->xexpose.y;
    CvtToItem(w, xloc, yloc, ul_ret);
    xloc += event->xexpose.width;
    yloc += event->xexpose.height;
    CvtToItem(w, xloc, yloc, lr_ret);
}


/*	Function Name: ItemInRectangle
 *	Description: returns TRUE if the item passed is in the given rectangle.
 *	Arguments: w - the list widget.
 *                 ul, lr - corners of the rectangle in item space.
 *                 item - item to check.
 *	Returns: TRUE if the item passed is in the given rectangle.
 */

static Boolean
ItemInRectangle(Widget w, int ul, int lr, int item)
{
    ListWidget lw = (ListWidget) w;
    int mod_item;
    int things;

    if (item < ul || item > lr)
        return(FALSE);
    if (lw->list.vertical_cols)
        things = lw->list.nrows;
    else
        things = lw->list.ncols;

    mod_item = item % things;
    if ( (mod_item >= ul % things) && (mod_item <= lr % things ) )
        return(TRUE);
    return(FALSE);
}


/*  PaintItemName()
 *
 *  Paints the text of the item in the appropriate location.
 *  w - the list widget.
 *  item - index of the item to draw.
 *
 *  NOTE: no action taken on an unrealized widget. */

// Set, Unset, XawListHighlight, and XawListUnhighlight all ultimately come
// here to do the drawing.
static void PaintItemName (Widget w, int item) {
  ListWidget lw = (ListWidget)w;

  if (!XtIsRealized(w)) return;

  // From ListP.h:
  // is_highlighted:  index of the item currently highlighted or -1
  // want_highlighted:  index of the item that should be highlighted or -1
  const Boolean sensitive = XtIsSensitive(w),
                shouldHighlight = (sensitive &&
				   item == lw->list.want_highlighted);

  // If the List is insensitive, nothing should be highlighted.  It's not our
  // job to unhighlight something when a List becomes insensitive in
  // SetValues.
  assert(sensitive || lw->list.is_highlighted == NO_HIGHLIGHT);

  // It's not our job to clear any conflicting highlight first.
  assert(!shouldHighlight ||
	 lw->list.is_highlighted == item ||
	 lw->list.is_highlighted == NO_HIGHLIGHT);

  // We're going to make the -is- agree with the -ought-.
  if (shouldHighlight)
    lw->list.is_highlighted = item;
  else if (lw->list.is_highlighted == item)
    lw->list.is_highlighted = NO_HIGHLIGHT;

  // Bottom right corner of the drawable area
  const Position max_x = lw->core.width - lw->list.internal_width - 1,
                 max_y = lw->core.height - lw->list.internal_height - 1;

  // Outer upper left corner of cell that includes the cell margin
  Position x, y;
  if (lw->list.vertical_cols) {
    x = lw->list.col_width * (item / lw->list.nrows)
      + lw->list.internal_width;
    y = lw->list.row_height * (item % lw->list.nrows)
      + lw->list.internal_height;
  } else {
    x = lw->list.col_width * (item % lw->list.ncols)
      + lw->list.internal_width;
    y = lw->list.row_height * (item / lw->list.ncols)
      + lw->list.internal_height;
  }
  if (x > max_x || y > max_y) return;

  // Cell width and height include column_space and row_space.  The rectangle
  // being painted includes half of those margins on all sides.
  Dimension cell_width = lw->list.col_width,
            cell_height = lw->list.row_height;
  if (x + cell_width - 1  > max_x) cell_width  = max_x - x + 1;
  if (y + cell_height - 1 > max_y) cell_height = max_y - y + 1;

  Display *display = XtDisplay(w);
  Window window = XtWindow(w);

  // Hook for item-dependent foreground colors
  GC item_normal_GC = lw->list.normal_GC,
     item_xor_fgbg_GC = lw->list.xor_fgbg_GC;
  XftColor *item_xftfg = &lw->list.xftfg;
  ListWidgetClass class = (ListWidgetClass)w->core.widget_class;
  (*class->list_class.GCSelectProc)(w, item, &item_normal_GC,
    &item_xor_fgbg_GC, &item_xftfg);

  // Possibly restore a background pixmap before mangling it.
  XClearArea(display, window, x, y, cell_width, cell_height, False);
  if (shouldHighlight) {
    GC gc = (lw->list.highlightStyle == ListHighlightReverse ?
	     item_xor_fgbg_GC : lw->list.xor_bghl_GC);
    XFillRectangle(display, window, gc, x, y, cell_width, cell_height);
  }

  // Inner upper left corner of cell that excludes the cell margin
  const Position text_x = x + lw->list.column_space / 2,
                 text_y = y + lw->list.row_space    / 2;
  if (text_x > max_x || text_y > max_y ||
      lw->list.column_space >= cell_width ||
      lw->list.row_space >= cell_height) return;

  // Draw the string
  String s = lw->list.list[item];
  if (s) {
    GC gc;
    XftColor *xfg;
    if (shouldHighlight && lw->list.highlightStyle == ListHighlightReverse) {
      gc = lw->list.rev_GC;
      xfg = &lw->list.xftbg;
    } else {
      gc = item_normal_GC;
      xfg = item_xftfg;
    }
    Dimension text_width = cell_width - lw->list.column_space,
              text_height = cell_height - lw->list.row_space;
    XRectangle clip = (XRectangle){text_x, text_y, text_width, text_height};
    Xaw3dXftDrawAnyString(display, VisualOf(lw), lw->core.colormap, window,
      lw->list.font, lw->list.fontset, lw->list.xftfont,
      lw->simple.international, gc, xfg, text_x, text_y, &clip,
      lw->list.encoding, s);
  }

  // Apply insensitive stipple
  // It would make more sense to do the whole list at once rather than every
  // cell separately, but Redisplay makes that difficult.  This has the weird
  // effect that the background pixmap won't be stippled for any extra space
  // within the List that is not assigned to a cell.  Might also get
  // visible anomalies at cell boundaries if the size is an odd number.
  if (!sensitive)
    XFillRectangle(display, window, lw->list.stipple_GC, x, y, cell_width,
		   cell_height);
}


/* Redisplay()
 *
 * Repaints the widget window on expose events.
 * w - the list widget.
 * event - the expose event for this repaint.
 * junk - not used, unless three-d patch enabled. */

static void
Redisplay(Widget w, XEvent *event, Region junk)
{
    int item;			/* an item to work with. */
    int ul_item, lr_item;       /* corners of items we need to paint. */
    ListWidget lw = (ListWidget) w;

    if (event == NULL) {	/* repaint all. */
        ul_item = 0;
	lr_item = lw->list.nrows * lw->list.ncols - 1;
	XClearWindow(XtDisplay(w), XtWindow(w));
    }
    else
        FindCornerItems(w, event, &ul_item, &lr_item);

    for (item = ul_item; (item <= lr_item && item < lw->list.nitems) ; item++)
      if (ItemInRectangle(w, ul_item, lr_item, item))
	PaintItemName(w, item);
}


/* PreferredGeom()
 *
 * This tells the parent what size we would like to be
 * given certain constraints.
 * w - the widget.
 * intended - what the parent intends to do with us.
 * requested - what we want to happen. */

static XtGeometryResult
PreferredGeom(Widget w, XtWidgetGeometry *intended, XtWidgetGeometry *requested)
{
    Dimension new_width, new_height;
    Boolean change, width_req, height_req;

    width_req = intended->request_mode & CWWidth;
    height_req = intended->request_mode & CWHeight;

    if (width_req)
      new_width = intended->width;
    else
      new_width = w->core.width;

    if (height_req)
      new_height = intended->height;
    else
      new_height = w->core.height;

    requested->request_mode = 0;

    /*
     * We only care about our height and width.
     */

    if ( !width_req && !height_req)
      return(XtGeometryYes);

    change = Layout(w, !width_req, !height_req, &new_width, &new_height);

    requested->request_mode |= CWWidth;
    requested->width = new_width;
    requested->request_mode |= CWHeight;
    requested->height = new_height;

    if (change)
        return(XtGeometryAlmost);
    return(XtGeometryYes);
}


/* Resize()
 *
 * resizes the widget, by changing the number of rows and columns. */

static void
Resize(Widget w)
{
    Dimension width, height;

    width = w->core.width;
    height = w->core.height;

    if (Layout(w, FALSE, FALSE, &width, &height))
	XtAppWarning(XtWidgetToApplicationContext(w),
	   "List Widget: Size changed when it shouldn't have when resizing.");
}


/* Layout()
 *
 * lays out the item in the list.
 * w - the widget.
 * xfree, yfree - TRUE if we are free to resize the widget in
 *                this direction.
 * width, height- the is the current width and height that
 *                we are going to layout the list widget to,
 *                depending on xfree and yfree of course.
 *
 * RETURNS: TRUE if width or height have been changed. */

static Boolean Layout (Widget w, Boolean xfree, Boolean yfree, Dimension *width,
Dimension *height) {
    ListWidget lw = (ListWidget) w;
    Boolean change = FALSE;

    /*
     * If force columns is set then always use number of columns specified
     * by default_cols.
     */

    if (lw->list.force_cols) {
        lw->list.ncols = lw->list.default_cols;
	if (lw->list.ncols <= 0) lw->list.ncols = 1;
	/* 12/3 = 4 and 10/3 = 4, but 9/3 = 3 */
	lw->list.nrows = ( ( lw->list.nitems - 1) / lw->list.ncols) + 1 ;
	if (xfree) {		/* If allowed resize width. */

            /* this counts the same number
            of inter-column column_space 's as columns.  There should thus be a
            half column_space margin on each side of each column...*/

	    *width = lw->list.ncols * lw->list.col_width
	           + 2 * lw->list.internal_width;
	    change = TRUE;
	}
	if (yfree) {		/* If allowed resize height. */
	    *height = (lw->list.nrows * lw->list.row_height)
                    + 2 * lw->list.internal_height;
	    change = TRUE;
	}
	return(change);
    }

    /*
     * If both width and height are free to change the use default_cols
     * to determine the number columns and set new width and height to
     * just fit the window.
     */

    if (xfree && yfree) {
        lw->list.ncols = lw->list.default_cols;
	if (lw->list.ncols <= 0) lw->list.ncols = 1;
	lw->list.nrows = ( ( lw->list.nitems - 1) / lw->list.ncols) + 1 ;
        *width = lw->list.ncols * lw->list.col_width
	       + 2 * lw->list.internal_width;
	*height = (lw->list.nrows * lw->list.row_height)
                + 2 * lw->list.internal_height;
	change = TRUE;
    }
    /*
     * If the width is fixed then use it to determine the number of columns.
     * If the height is free to move (width still fixed) then resize the height
     * of the widget to fit the current list exactly.
     */
    else if (!xfree) {
        lw->list.ncols = ( (int)(*width - 2 * lw->list.internal_width)
	                    / (int)lw->list.col_width);
	if (lw->list.ncols <= 0) lw->list.ncols = 1;
	lw->list.nrows = ( ( lw->list.nitems - 1) / lw->list.ncols) + 1 ;
	if ( yfree ) {
  	    *height = (lw->list.nrows * lw->list.row_height)
		    + 2 * lw->list.internal_height;
	    change = TRUE;
	}
    }
    /*
     * The last case is xfree and !yfree we use the height to determine
     * the number of rows and then set the width to just fit the resulting
     * number of columns.
     */
    else if (!yfree) {		/* xfree must be TRUE. */
        lw->list.nrows = (int)(*height - 2 * lw->list.internal_height)
	                 / (int)lw->list.row_height;
	if (lw->list.nrows <= 0) lw->list.nrows = 1;
	lw->list.ncols = (( lw->list.nitems - 1 ) / lw->list.nrows) + 1;
	*width = lw->list.ncols * lw->list.col_width
	       + 2 * lw->list.internal_width;
	change = TRUE;
    }
    return change;
}


/* Notify() - ACTION
 *
 * Notifies the user that a button has been pressed, and
 * calls the callback; if the XtNpasteBuffer resource is true
 * then the name of the item is also put in CUT_BUFFER0.	*/

static void Notify (Widget w, XEvent *event, String *params,
Cardinal *num_params) {
  ListWidget lw = ( ListWidget ) w;
  int item;
  XawListReturnStruct ret_value;

  /*
   * Find item and if out of range then unhighlight and return.
   *
   * If the current item is unhighlighted then the user has aborted the
   * notify, so unhighlight and return.
   */
  if ( ((CvtToItem(w, event->xbutton.x, event->xbutton.y, &item))
	== OUT_OF_RANGE) || (lw->list.want_highlighted != item) ) {
    XawListUnhighlight(w);
    return;
  }

  /* If XtNpasteBuffer is set then put item in cut buffer */
  if (lw->list.paste) {
    /*
      "The buffers can only contain text, in the STRING encoding."
      https://xorg.freedesktop.org/releases/current/doc/libX11/libX11/libX11.html#Using_Cut_Buffers
    */
    const XawTextEncoding srcEncoding = lw->list.encoding;
    const void *srcText = lw->list.list[item];
    Cardinal num_bytes = Xaw3dXftAnyStrlen(srcEncoding, srcText);
    char *strtext = Xaw3dXftAnyToSTRINGN(srcEncoding, srcText, &num_bytes);
    XStoreBytes(XtDisplay(w), strtext, num_bytes);
    free(strtext);
  }

  /*
   * Call Callback function.
   */
  ret_value.string = lw->list.list[item];
  ret_value.list_index = item;
  XtCallCallbacks( w, XtNcallback, (XtPointer) &ret_value);
}


/* Unset() - ACTION
 *
 * unhighlights the current element. */

static void
Unset(Widget w, XEvent *event, String *params, Cardinal *num_params)
{
  XawListUnhighlight(w);
}


/* Set() - ACTION
 *
 * Highlights the current element. */

static void
Set(Widget w, XEvent *event, String *params, Cardinal *num_params)
{
  int item;
  ListWidget lw = (ListWidget) w;

  if ( (CvtToItem(w, event->xbutton.x, event->xbutton.y, &item))
      == OUT_OF_RANGE)
    XawListUnhighlight(w);		        /* Unhighlight current item. */
  else if ( lw->list.is_highlighted != item )   /* If this item is not */
    XawListHighlight(w, item);	                /* highlighted then do it. */
}


/*
 * Set specified arguments into widget
 */

static Boolean
SetValues(Widget current, Widget request, Widget new, ArgList args, Cardinal *num_args)
{
    ListWidget cl = (ListWidget) current;
    // ListWidget rl = (ListWidget) request;
    ListWidget nl = (ListWidget) new;
    Boolean redraw = False;

    /* If the request height/width is different, lock it.  Unless its 0. If */
    /* neither new nor 0, leave it as it was.  Not in R5. */
    if ( nl->core.width != cl->core.width )
        nl->list.freedoms |= WidthLock;
    if ( nl->core.width == 0 )
        nl->list.freedoms &= ~WidthLock;

    if ( nl->core.height != cl->core.height )
        nl->list.freedoms |= HeightLock;
    if ( nl->core.height == 0 )
        nl->list.freedoms &= ~HeightLock;

    if ( nl->list.longest != cl->list.longest )
        nl->list.freedoms |= LongestLock;
    if ( nl->list.longest == 0 )
        nl->list.freedoms &= ~LongestLock;

    // Notice if the colors or plain old font changed.  We need
    // get_or_change_GCs when international changes because the GCs need to
    // be writable if true and they need to have their font set if false.
    // Xaw does not allow international to change.
    if (cl->list.foreground       != nl->list.foreground       ||
	cl->list.highlight        != nl->list.highlight        ||
	cl->core.background_pixel != nl->core.background_pixel ||
	cl->list.font->fid        != nl->list.font->fid        ||
	cl->simple.international  != nl->simple.international) {
      get_or_change_GCs(nl);
      redraw = True;
    }

    // Notice if the Xft font changed (redraw/relayout is below)
    if (cl->list.xftfontname != nl->list.xftfontname) {
      if (nl->list.xftfontname)
	nl->list.xftfont = Xaw3dXftGetFont(new, nl->list.xftfontname);
      else
	nl->list.xftfont = NULL;
    }

    // Catchall for reasons to relayout
    if ((cl->core.width           != nl->core.width)           ||
	(cl->core.height          != nl->core.height)          ||
	(cl->list.internal_width  != nl->list.internal_width)  ||
	(cl->list.internal_height != nl->list.internal_height) ||
	(cl->list.column_space    != nl->list.column_space)    ||
	(cl->list.row_space       != nl->list.row_space)       ||
	(cl->list.default_cols    != nl->list.default_cols)    ||
	(cl->list.force_cols      != nl->list.force_cols)      ||
	(cl->list.vertical_cols   != nl->list.vertical_cols)   ||
	(cl->list.longest         != nl->list.longest)         ||
	(cl->list.nitems          != nl->list.nitems)          ||
	(cl->list.font->fid       != nl->list.font->fid)       ||
	(cl->list.fontset         != nl->list.fontset)         ||
	(cl->simple.international != nl->simple.international) ||
	(cl->list.xftfont         != nl->list.xftfont)         ||
	(cl->list.list            != nl->list.list)          )   {
      _XawProtectedListChange(new, True);
      redraw = True;
    }

    if (cl->list.list != nl->list.list || !XtIsSensitive(new))
      nl->list.is_highlighted = nl->list.want_highlighted = NO_HIGHLIGHT;

    if (cl->core.sensitive != nl->core.sensitive)
      redraw = True;

    if (!XtIsRealized(current))
      return False;

    return redraw;
}


static void
Destroy(Widget w)
{
  ListWidget lw = (ListWidget) w;
  if (lw->list.normal_GC)
    XtReleaseGC(w, lw->list.normal_GC);
  if (lw->list.rev_GC)
    XtReleaseGC(w, lw->list.rev_GC);
  if (lw->list.stipple_GC)
    XtReleaseGC(w, lw->list.stipple_GC);
  if (lw->list.xor_fgbg_GC)
    XtReleaseGC(w, lw->list.xor_fgbg_GC);
  if (lw->list.xor_bghl_GC)
    XtReleaseGC(w, lw->list.xor_bghl_GC);
  // Xft fonts are cached; never call XftFontClose.
}


/* Exported Functions */

/*	Function Name: XawListChange.
 *	Description: Changes the list being used and shown.
 *	Arguments: w - the list widget.
 *                 list - the new list.
 *                 nitems - the number of items in the list.
 *                 longest - the length (in Pixels) of the longest element
 *                           in the list.
 *                 resize - if TRUE the the list widget will
 *                          try to resize itself.
 *	Returns: none.
 *      NOTE:      If nitems of longest are <= 0 then they will be calculated.
 *                 If nitems is <= 0 then the list needs to be NULL terminated.
 */

void
XawListChange(Widget w, char ** list, int nitems, int longest,
	      Boolean resize_it)
{
    ListWidget lw = (ListWidget) w;
    lw->list.list = (String *) list;

    // You should have used Cardinal
    if ( nitems <= 0 ) nitems = 0;
    lw->list.nitems = nitems;
    if ( longest <= 0 ) longest = 0;

    if ( longest != 0 )
      lw->list.freedoms |= LongestLock;  // User-specified = locked
    else
      lw->list.freedoms &= ~LongestLock; // Calculated = free

    if ( resize_it )
        lw->list.freedoms &= ~WidthLock & ~HeightLock;
    /* else - still resize if its not locked */

    lw->list.longest = longest;

    _XawProtectedListChange(w, False);
    lw->list.is_highlighted = lw->list.want_highlighted = NO_HIGHLIGHT;
    if ( XtIsRealized( w ) )
      Redisplay( w, (XEvent *)NULL, (Region)NULL );
}


/*	Function Name: XawListUnhighlight
 *	Description: unlights the current highlighted element.
 *	Arguments: w - the widget.
 *	Returns: none.
 */

void
XawListUnhighlight(Widget w)
{
    ListWidget lw = ( ListWidget ) w;

    lw->list.want_highlighted = NO_HIGHLIGHT;
    if (lw->list.is_highlighted != NO_HIGHLIGHT)
        PaintItemName(w, lw->list.is_highlighted); /* unhighlight this one. */
}


/*	Function Name: XawListHighlight
 *	Description: Highlights the given item.
 *	Arguments: w - the list widget.
 *                 item - the item to highlight.
 *	Returns: none.
 */

void
XawListHighlight(Widget w, int item)
{
    ListWidget lw = ( ListWidget ) w;

    if (XtIsSensitive(w)) {
        lw->list.want_highlighted = item;
        if (lw->list.is_highlighted != NO_HIGHLIGHT)
            PaintItemName(w, lw->list.is_highlighted);  /* Unhighlight. */
	PaintItemName(w, item); /* HIGHLIGHT this one. */
    }
}


/*	Function Name: XawListShowCurrent
 *	Description: returns the currently highlighted object.
 *	Arguments: w - the list widget.
 *	Returns: the info about the currently highlighted object.
 */

XawListReturnStruct *XawListShowCurrent(Widget w) {
    // encoding-agnostic empty string
    static char noneString[] = {'\0', '\0'};
    ListWidget lw = ( ListWidget ) w;
    XawListReturnStruct * ret_val;

    ret_val = (XawListReturnStruct *)
	          XtMalloc (sizeof (XawListReturnStruct));/* SPARE MALLOC OK */

    ret_val->list_index = lw->list.want_highlighted;
    if (ret_val->list_index == XAW_LIST_NONE)
      ret_val->string = noneString;
    else
      ret_val->string = lw->list.list[ ret_val->list_index ];

    return(ret_val);
}
