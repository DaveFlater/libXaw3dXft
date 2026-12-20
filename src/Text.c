/***********************************************************

Copyright (c) 1987, 1988, 1994  X Consortium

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


Copyright © 2026 David Flater
X11 license (as per the historical licenses that the package inherits)

******************************************************************/

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <assert.h>
#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>
#include <X11/IntrinsicP.h>
#include <X11/Shell.h>
#include <X11/StringDefs.h>
#include <X11/Xatom.h>
#include <X11/Xfuncs.h>
#include <X11/Xmu/Atoms.h>
#include <X11/Xmu/CharSet.h>
#include <X11/Xmu/Converters.h>
#include <X11/Xmu/Misc.h>
#include <X11/Xmu/StdSel.h>
#include <X11/Xutil.h>
#include <X11/Xaw3dXft/AnyStringP.h>
#include <X11/Xaw3dXft/AsciiSink.h>
#include <X11/Xaw3dXft/Cardinals.h>
#include <X11/Xaw3dXft/CommonP.h>
#include <X11/Xaw3dXft/MultiSinkP.h>
#include <X11/Xaw3dXft/Scrollbar.h>
#include <X11/Xaw3dXft/TextP.h>
#include <X11/Xaw3dXft/TextSinkP.h>
#include <X11/Xaw3dXft/TextSrc.h>
#include <X11/Xaw3dXft/ThreeDP.h>
#include <X11/Xaw3dXft/Xaw3dP.h>
#include <X11/Xaw3dXft/Xaw3dXftP.h>
#include <X11/Xaw3dXft/XawImP.h>
#include <X11/Xaw3dXft/XawInit.h>

// These are initialized in ClassInitialize (sans display)
XrmQuark XawFmt8Bit = 0, XawFmtWide = 0;
AtomPtr  _XAWA_UTF32_STRING = 0, _XAWA_8BIT_STRING = 0, _XAWA_C_STRING = 0;

#define SinkClearToBG          XawTextSinkClearToBackground

#define SrcScan                XawTextSourceScan
#define SrcRead                XawTextSourceRead
#define SrcReplace             XawTextSourceReplace
#define SrcSearch              XawTextSourceSearch
#define SrcCvtSel              XawTextSourceConvertSelection
#define SrcSetSelection        XawTextSourceSetSelection

#define BIGNUM ((Dimension)32023)
#define MULTI_CLICK_TIME 500L

#define IsValidLine(ctx, num) ( ((num) == 0) || \
			        ((ctx)->text.lt.info[(num)].position != 0) )

#define ScrollbarWidth(w)  ((w)->core.width  + 2*(w)->core.border_width)
#define ScrollbarHeight(w) ((w)->core.height + 2*(w)->core.border_width)

/*
 * Defined in TextAction.c
 */
extern void _XawTextZapSelection(TextWidget, XEvent *, Boolean);

/*
 * Defined in Text.c
 */
static XawTextPosition _BuildLineTable(TextWidget, XawTextPosition, XawTextPosition, int);
static Boolean ChangeSensitive(Widget w);
static void ClassInitialize(void);
static void ClearWindow(Widget);
static void DisplayTextWindow(Widget);
static XawTextPosition FindGoodPosition(TextWidget, XawTextPosition);
static void FlushUpdate(TextWidget);
static void GetValuesHook(Widget w, ArgList args, Cardinal * num_args);
static void HJump(Widget, XtPointer, XtPointer);
static void HScroll(Widget, XtPointer, XtPointer);
static void Initialize(Widget request, Widget new, ArgList args, Cardinal *num_args);
static Boolean LineAndXYForPosition(TextWidget, XawTextPosition, int *, Position *, Position *);
static void ModifySelection(TextWidget, XawTextPosition, XawTextPosition);
static void PopCopyQueue(TextWidget);
static void ProcessExposeRegion(Widget w, XEvent *event, Region region);
static void PushCopyQueue(TextWidget, int, int);
static void Realize(Widget w, Mask *valueMask, XSetWindowAttributes *attributes);
static void Resize(Widget w);
static Boolean SetValues(Widget current, Widget request, Widget new, ArgList args, Cardinal *num_args);
static void TextDestroy(Widget w);
static Boolean TranslateExposeRegion(TextWidget, XRectangle *);
static void UnrealizeScrollbars(Widget, XtPointer, XtPointer);
static void UpdateTextInLine(TextWidget, int, Position, Position);
static void UpdateTextInRectangle(TextWidget, XRectangle *);
static void VJump(Widget, XtPointer, XtPointer);
static void VScroll(Widget, XtPointer, XtPointer);

void _XawTextAlterSelection(TextWidget, XawTextSelectionMode,
                            XawTextSelectionAction, String *, Cardinal *);
void _XawTextCheckResize(TextWidget);
void _XawTextClearAndCenterDisplay(TextWidget);
void _XawTextExecuteUpdate(TextWidget);
char *_XawTextGetText(TextWidget, XawTextPosition, XawTextPosition);
void _XawTextNeedsUpdating(TextWidget, XawTextPosition, XawTextPosition);
Atom *_XawTextSelectionList(TextWidget, String *, Cardinal);
void _XawTextSetScrollBars(TextWidget);
void _XawTextSetSelection(TextWidget, XawTextPosition, XawTextPosition,
                          String *, Cardinal);
void _XawTextShowPosition(TextWidget);
void _XawTextPrepareToUpdate(TextWidget);
int  _XawTextReplace(TextWidget, XawTextPosition, XawTextPosition, XawTextBlock *);
void _XawTextVScroll(TextWidget, int);

static XawTextSelectType defaultSelectTypes[] = {
  XawselectPosition, XawselectWord, XawselectLine, XawselectParagraph,
  XawselectAll,      XawselectNull,
};

static XPointer defaultSelectTypesPtr = (XPointer)defaultSelectTypes;
extern char *_XawDefaultTextTranslations;
static Dimension defWidth = 100;
static Dimension defHeight = DEFAULT_TEXT_HEIGHT;

#define offset(field) XtOffsetOf(TextRec, field)
static XtResource resources[] = {
  {XtNborderWidth, XtCBorderWidth, XtRDimension, sizeof(Dimension),
     offset(core.border_width), XtRImmediate, (XtPointer)1},
  {XtNheight, XtCHeight, XtRDimension, sizeof(Dimension),
     offset(core.height), XtRDimension, (XtPointer)&defHeight},
  {XtNwidth, XtCWidth, XtRDimension, sizeof(Dimension),
     offset(core.width), XtRDimension, (XtPointer)&defWidth},
  {XtNcursor, XtCCursor, XtRCursor, sizeof(Cursor),
     offset(simple.cursor), XtRString, "xterm"},
  {XtNrelief, XtCRelief, XtRRelief, sizeof(XtRelief),
     offset(threeD.relief), XtRImmediate, (XtPointer)XtReliefSunken},
  {XtNdisplayPosition, XtCTextPosition, XtRInt, sizeof(XawTextPosition),
     offset(text.lt.top), XtRImmediate, (XtPointer)0},
  {XtNinsertPosition, XtCTextPosition, XtRInt, sizeof(XawTextPosition),
     offset(text.insertPos), XtRImmediate,(XtPointer)0},
  {XtNleftMargin, XtCMargin, XtRPosition, sizeof (Position),
     offset(text.res_margins.left), XtRImmediate, (XtPointer)2},
  {XtNrightMargin, XtCMargin, XtRPosition, sizeof (Position),
     offset(text.res_margins.right), XtRImmediate, (XtPointer)4},
  {XtNtopMargin, XtCMargin, XtRPosition, sizeof (Position),
     offset(text.res_margins.top), XtRImmediate, (XtPointer)2},
  {XtNbottomMargin, XtCMargin, XtRPosition, sizeof (Position),
     offset(text.res_margins.bottom), XtRImmediate, (XtPointer)2},
  {XtNselectTypes, XtCSelectTypes, XtRPointer,
     sizeof(XawTextSelectType*), offset(text.sarray),
     XtRPointer, (XtPointer)&defaultSelectTypesPtr},
  {XtNtextSource, XtCTextSource, XtRWidget, sizeof (Widget),
     offset(text.source), XtRImmediate, NULL},
  {XtNtextSink, XtCTextSink, XtRWidget, sizeof (Widget),
     offset(text.sink), XtRImmediate, NULL},
  {XtNdisplayCaret, XtCOutput, XtRBoolean, sizeof(Boolean),
     offset(text.display_caret), XtRImmediate, (XtPointer)True},
  {XtNscrollVertical, XtCScroll, XtRScrollMode, sizeof(XawTextScrollMode),
     offset(text.scroll_vert), XtRImmediate, (XtPointer) XawtextScrollNever},
  {XtNscrollHorizontal, XtCScroll, XtRScrollMode, sizeof(XawTextScrollMode),
     offset(text.scroll_horiz), XtRImmediate, (XtPointer) XawtextScrollNever},
  {XtNwrap, XtCWrap, XtRWrapMode, sizeof(XawTextWrapMode),
     offset(text.wrap), XtRImmediate, (XtPointer) XawtextWrapNever},
  {XtNresize, XtCResize, XtRResizeMode, sizeof(XawTextResizeMode),
     offset(text.resize), XtRImmediate, (XtPointer) XawtextResizeNever},
  {XtNautoFill, XtCAutoFill, XtRBoolean, sizeof(Boolean),
     offset(text.auto_fill), XtRImmediate, (XtPointer) FALSE},
  {XtNunrealizeCallback, XtCCallback, XtRCallback, sizeof(XtPointer),
     offset(text.unrealize_callbacks), XtRCallback, (XtPointer) NULL},
  {XtNuseRight, XtCBoolean, XtRBoolean, sizeof(Boolean),
     offset(text.useright), XtRImmediate, (XtPointer)False},
  {XtNeditSelect, XtCEditSelect, XtRUnsignedChar, sizeof(unsigned char),
     offset(text.editSelect), XtRImmediate, (XtPointer)3},
  {XtNmouseWheel, XtCMouseWheel, XtRInt, sizeof(int),
     offset(text.mouseWheel), XtRImmediate, (XtPointer)0}
};
#undef offset

/****************************************************************
 *
 * Full class record constant
 *
 ****************************************************************/

TextClassRec textClassRec = {
  { /* core fields */
    /* superclass       */      (WidgetClass) &threeDClassRec,
    /* class_name       */      "Text",
    /* widget_size      */      sizeof(TextRec),
    /* class_initialize */      ClassInitialize,
    /* class_part_init  */	NULL,
    /* class_inited     */      FALSE,
    /* initialize       */      Initialize,
    /* initialize_hook  */	NULL,
    /* realize          */      Realize,
    /* actions          */      _XawTextActionsTable,
    /* num_actions      */      0,       /* Set in ClassInitialize. */
    /* resources        */      resources,
    /* num_resource    */       XtNumber(resources),
    /* xrm_class        */      NULLQUARK,
    /* compress_motion  */      TRUE,
    /* compress_exposure*/      XtExposeGraphicsExpose | XtExposeNoExpose,
    /* compress_enterleave*/	TRUE,
    /* visible_interest */      FALSE,
    /* destroy          */      TextDestroy,
    /* resize           */      Resize,
    /* expose           */      ProcessExposeRegion,
    /* set_values       */      SetValues,
    /* set_values_hook  */	NULL,
    /* set_values_almost*/	XtInheritSetValuesAlmost,
    /* get_values_hook  */	GetValuesHook,
    /* accept_focus     */      NULL,
    /* version          */	XtVersion,
    /* callback_private */      NULL,
    /* tm_table         */      NULL,    /* set in ClassInitialize */
    /* query_geometry   */	XtInheritQueryGeometry,
    /* display_accelerator*/	XtInheritDisplayAccelerator,
    /* extension	*/	NULL
  },
  { /* Simple fields */
    /* change_sensitive	*/	ChangeSensitive
  },
  { /* ThreeD fields */
    /* shadowdraw       */      XtInheritXaw3dShadowDraw
  },
  { /* text fields */
    /* empty            */	0
  }
};

WidgetClass textWidgetClass = (WidgetClass)&textClassRec;

static void
CvtStringToScrollMode(XrmValuePtr args, Cardinal *num_args, XrmValuePtr fromVal,
                      XrmValuePtr toVal)
{
  static XawTextScrollMode scrollMode;
  static  XrmQuark  QScrollNever, QScrollAlways, QScrollWhenNeeded;
  XrmQuark    q;
  char        lowerName[40];
  static Boolean inited = FALSE;

  if ( !inited ) {
    QScrollNever      = XrmPermStringToQuark(XtEtextScrollNever);
    QScrollWhenNeeded = XrmPermStringToQuark(XtEtextScrollWhenNeeded);
    QScrollAlways     = XrmPermStringToQuark(XtEtextScrollAlways);
    inited = TRUE;
  }

  if (strlen ((char*) fromVal->addr) < sizeof lowerName) {
    XmuCopyISOLatin1Lowered (lowerName, (char *)fromVal->addr);
    q = XrmStringToQuark(lowerName);

    if      (q == QScrollNever)          scrollMode = XawtextScrollNever;
    else if (q == QScrollWhenNeeded)     scrollMode = XawtextScrollWhenNeeded;
    else if (q == QScrollAlways)         scrollMode = XawtextScrollAlways;
    else {
      toVal->size = 0;
      toVal->addr = NULL;
      return;
    }
    toVal->size = sizeof scrollMode;
    toVal->addr = (XPointer) &scrollMode;
    return;
  }
  toVal->size = 0;
  toVal->addr = NULL;
}

static void
CvtStringToWrapMode(XrmValuePtr args, Cardinal *num_args, XrmValuePtr fromVal,
                    XrmValuePtr toVal)
{
  static XawTextWrapMode wrapMode;
  static  XrmQuark QWrapNever, QWrapLine, QWrapWord;
  XrmQuark    q;
  char        lowerName[BUFSIZ];
  static Boolean inited = FALSE;

  if ( !inited ) {
    QWrapNever = XrmPermStringToQuark(XtEtextWrapNever);
    QWrapLine  = XrmPermStringToQuark(XtEtextWrapLine);
    QWrapWord  = XrmPermStringToQuark(XtEtextWrapWord);
    inited = TRUE;
  }

  if (strlen ((char*) fromVal->addr) < sizeof lowerName) {
    XmuCopyISOLatin1Lowered (lowerName, (char *)fromVal->addr);
    q = XrmStringToQuark(lowerName);

    if      (q == QWrapNever)     wrapMode = XawtextWrapNever;
    else if (q == QWrapLine)      wrapMode = XawtextWrapLine;
    else if (q == QWrapWord)      wrapMode = XawtextWrapWord;
    else {
      toVal->size = 0;
      toVal->addr = NULL;
      return;
    }
    toVal->size = sizeof wrapMode;
    toVal->addr = (XPointer) &wrapMode;
    return;
  }
  toVal->size = 0;
  toVal->addr = NULL;
}

static void
CvtStringToResizeMode(XrmValuePtr args, Cardinal *num_args, XrmValuePtr fromVal,
                      XrmValuePtr toVal)
{
  static XawTextResizeMode resizeMode;
  static  XrmQuark  QResizeNever, QResizeWidth, QResizeHeight, QResizeBoth;
  XrmQuark    q;
  char        lowerName[40];
  static Boolean inited = FALSE;

  if ( !inited ) {
    QResizeNever      = XrmPermStringToQuark(XtEtextResizeNever);
    QResizeWidth      = XrmPermStringToQuark(XtEtextResizeWidth);
    QResizeHeight     = XrmPermStringToQuark(XtEtextResizeHeight);
    QResizeBoth       = XrmPermStringToQuark(XtEtextResizeBoth);
    inited = TRUE;
  }

  if (strlen ((char*) fromVal->addr) < sizeof lowerName) {
    XmuCopyISOLatin1Lowered (lowerName, (char *)fromVal->addr);
    q = XrmStringToQuark(lowerName);

    if      (q == QResizeNever)          resizeMode = XawtextResizeNever;
    else if (q == QResizeWidth)          resizeMode = XawtextResizeWidth;
    else if (q == QResizeHeight)         resizeMode = XawtextResizeHeight;
    else if (q == QResizeBoth)           resizeMode = XawtextResizeBoth;
    else {
      toVal->size = 0;
      toVal->addr = NULL;
      return;
    }
    toVal->size = sizeof resizeMode;
    toVal->addr = (XPointer) &resizeMode;
    return;
  }
  toVal->size = 0;
  toVal->addr = NULL;
}

static void ClassInitialize (void) {
  if (!XawFmt8Bit) XawFmt8Bit = XrmPermStringToQuark("FMT8BIT");
  if (!XawFmtWide) XawFmtWide = XrmPermStringToQuark("FMTWIDE");
  if (!_XAWA_UTF32_STRING) _XAWA_UTF32_STRING = XmuMakeAtom("UTF32_STRING");
  if (!_XAWA_8BIT_STRING)   _XAWA_8BIT_STRING = XmuMakeAtom("8BIT_STRING");
  if (!_XAWA_C_STRING)         _XAWA_C_STRING = XmuMakeAtom("C_STRING");

  XawInitializeWidgetSet();
  textClassRec.core_class.num_actions = _XawTextActionsTableCount;
  textWidgetClass->core_class.tm_table = _XawDefaultTextTranslations;

  XtAddConverter(XtRString, XtRScrollMode, CvtStringToScrollMode,
			(XtConvertArgList)NULL, (Cardinal)0 );
  XtAddConverter(XtRString, XtRWrapMode,   CvtStringToWrapMode,
			(XtConvertArgList)NULL, (Cardinal)0 );
  XtAddConverter(XtRString, XtRResizeMode, CvtStringToResizeMode,
			(XtConvertArgList)NULL, (Cardinal)0 );
}

// Preferred encoding for selections
Atom _XawTextInternalEncoding (Display *d, TextWidget ctx) {
  return (_XawTextFormat(ctx) == XawFmtWide ?
          XAWA_UTF32_STRING(d) : XAWA_8BIT_STRING(d));
}

/*	Function Name: PositionHScrollBar.
 *	Description: Positions the Horizontal scrollbar.
 *	Arguments: ctx - the text widget.
 *	Returns: none
 */

// If both vbar and hbar exist, vbar gets right of way in the corner.
// Otherwise, hbar spans the full width.
static void PositionHScrollBar (TextWidget ctx) {
  Widget vbar = ctx->text.vbar, hbar = ctx->text.hbar;
  const Dimension s = ctx->threeD.shadow_width;

  if (hbar == NULL) return;

  // Text core width, less Text shadows, less hbar borders
  Dimension width = ctx->core.width - 2*s - 2*hbar->core.border_width;
  if (vbar) // Less vbar width
    width -= ScrollbarWidth(vbar);
  // Changing width only
  XtResizeWidget(hbar, width, hbar->core.height, hbar->core.border_width);

  Position x = s,
           y = ctx->core.height - s - ScrollbarHeight(hbar);
  if (vbar && !ctx->text.useright)
    x += ScrollbarWidth(vbar);
  XtMoveWidget(hbar, x, y);
}

/*	Function Name: PositionVScrollBar.
 *	Description: Positions the Vertical scrollbar.
 *	Arguments: ctx - the text widget.
 *	Returns: none.
 */

static void PositionVScrollBar (TextWidget ctx) {
  Widget vbar = ctx->text.vbar;
  const Dimension s = ctx->threeD.shadow_width;

  if (vbar == NULL) return;

  // Text core height, less Text shadows, less vbar borders
  Dimension height = ctx->core.height - 2*s - 2*vbar->core.border_width;
  // Changing height only
  XtResizeWidget(vbar, vbar->core.width, height, vbar->core.border_width);

  Position x = s, y = s;
  if (ctx->text.useright)
    x = ctx->core.width - s - ScrollbarWidth(vbar);
  XtMoveWidget(vbar, x, y);
}

// The clearing that is done in the following functions is primarily because
// debris is left behind in the res_margins area.  Clearing the space
// occupied by the scrollbars themselves might be overkill.

static void CreateVScrollBar (TextWidget ctx) {
  Widget vbar;

  if (ctx->text.vbar != NULL) return;

  // When the widget is initialized with XawtextScrollAlways, we get here
  // before the sink is created.  The bogus scrollIncrement value is fixed in
  // AsciiText's initialize procedure.
  Dimension fontHeight = 12;
  if (ctx->text.sink)
    fontHeight = XawTextSinkMaxHeight(ctx->text.sink, 1);
  Arg args[3] = {
    {XtNorientation, XtorientVertical},
    {XtNmouseWheel, ctx->text.mouseWheel},
    {XtNscrollIncrement, fontHeight}
  };
  ctx->text.vbar = vbar =
    XtCreateWidget("vScrollbar", scrollbarWidgetClass, (Widget)ctx, args, 3);

  XtAddCallback(vbar, XtNscrollProc, VScroll, (XtPointer)ctx);
  XtAddCallback(vbar, XtNjumpProc, VJump, (XtPointer)ctx);
  if (ctx->text.hbar == NULL)
      XtAddCallback((Widget) ctx, XtNunrealizeCallback, UnrealizeScrollbars,
		    (XtPointer) NULL);

  // If an hbar exists, VMargins will account for it, so the clearing of the
  // res_margins space won't touch it.
  if (ctx->text.useright) {
    ctx->text.margins.right += ScrollbarWidth(vbar);
    const int clearwidth = (int)ScrollbarWidth(vbar) +
                           (int)ctx->text.res_margins.right;
    if (clearwidth > 0 && ctx->core.height > VMargins(ctx) && ctx->text.sink)
      SinkClearToBG(ctx->text.sink,
	(Position)ctx->core.width - ctx->text.margins.right,
	ctx->text.margins.top, clearwidth,
	ctx->core.height - VMargins(ctx));
  } else {
    ctx->text.margins.left += ScrollbarWidth(vbar);
    const int clearwidth = (int)ScrollbarWidth(vbar) +
                           (int)ctx->text.res_margins.left;
    if (clearwidth > 0 && ctx->core.height > VMargins(ctx) && ctx->text.sink)
      SinkClearToBG(ctx->text.sink,
	ctx->text.margins.left - clearwidth,
	ctx->text.margins.top, clearwidth,
	ctx->core.height - VMargins(ctx));
  }

  PositionVScrollBar(ctx); // Does not modify width or margins
  PositionHScrollBar(ctx); // Does not modify height or margins
  if (XtIsRealized((Widget)ctx)) {
    XtRealizeWidget(vbar);
    XtMapWidget(vbar);
  }
}

/*	Function Name: DestroyVScrollBar
 *	Description: Removes a vertical ScrollBar.
 *	Arguments: ctx - the parent text widget.
 *	Returns: none.
 */

static void DestroyVScrollBar (TextWidget ctx) {
  Widget vbar = ctx->text.vbar;

  if (vbar == NULL) return;

  // If an hbar exists, VMargins will account for it, so the clearing of the
  // res_margins space won't touch it.
  if (ctx->text.useright) {
    const int clearwidth = (int)ScrollbarWidth(vbar) +
                           (int)ctx->text.res_margins.right;
    if (clearwidth > 0 && ctx->core.height > VMargins(ctx) && ctx->text.sink)
      SinkClearToBG(ctx->text.sink,
	(Position)ctx->core.width - ctx->text.margins.right,
	ctx->text.margins.top, clearwidth,
	ctx->core.height - VMargins(ctx));
    ctx->text.margins.right -= ScrollbarWidth(vbar);
  } else {
    const int clearwidth = (int)ScrollbarWidth(vbar) +
                           (int)ctx->text.res_margins.left;
    if (clearwidth > 0 && ctx->core.height > VMargins(ctx) && ctx->text.sink)
      SinkClearToBG(ctx->text.sink,
	ctx->text.margins.left - clearwidth,
	ctx->text.margins.top, clearwidth,
	ctx->core.height - VMargins(ctx));
    ctx->text.margins.left -= ScrollbarWidth(vbar);
  }

  if (ctx->text.hbar == NULL)
      XtRemoveCallback((Widget) ctx, XtNunrealizeCallback, UnrealizeScrollbars,
		       (XtPointer) NULL);
  XtDestroyWidget(vbar);
  ctx->text.vbar = NULL;
  PositionHScrollBar(ctx); // Does not modify height or margins
}

static void CreateHScrollBar (TextWidget ctx) {
  Widget hbar;

  if (ctx->text.hbar != NULL) return;

  Arg args[2] = {
    {XtNorientation, XtorientHorizontal},
    {XtNmouseWheel, ctx->text.mouseWheel}
  };
  ctx->text.hbar = hbar =
    XtCreateWidget("hScrollbar", scrollbarWidgetClass, (Widget)ctx, args, TWO);

  XtAddCallback( hbar, XtNscrollProc, HScroll, (XtPointer)ctx );
  XtAddCallback( hbar, XtNjumpProc, HJump, (XtPointer)ctx );
  if (ctx->text.vbar == NULL)
      XtAddCallback((Widget) ctx, XtNunrealizeCallback, UnrealizeScrollbars,
		    (XtPointer) NULL);

  ctx->text.margins.bottom += ScrollbarHeight(hbar);
  PositionHScrollBar(ctx); // Get the correct position and width
  const Position clearx = hbar->core.x,
                 cleary = (Position)ctx->core.height -
                          ctx->text.margins.bottom;
  const int clearheight = (int)ScrollbarHeight(hbar) +
		 	  (int)ctx->text.res_margins.bottom;
  if (clearheight > 0 && ctx->core.width > HMargins(ctx) && ctx->text.sink)
    SinkClearToBG(ctx->text.sink, clearx, cleary, ScrollbarWidth(hbar),
      clearheight);

  if (XtIsRealized((Widget)ctx)) {
    XtRealizeWidget(hbar);
    XtMapWidget(hbar);
  }
}

/*	Function Name: DestroyHScrollBar
 *	Description: Removes a horizontal ScrollBar.
 *	Arguments: ctx - the parent text widget.
 *	Returns: none.
 */

static void
DestroyHScrollBar(TextWidget ctx)
{
  Widget hbar = ctx->text.hbar;

  if (hbar == NULL) return;

  const Position clearx = hbar->core.x,
                 cleary = (Position)ctx->core.height -
                          ctx->text.margins.bottom;
  const int clearheight = (int)ScrollbarHeight(hbar) +
		 	  (int)ctx->text.res_margins.bottom;
  if (clearheight > 0 && ctx->core.width > HMargins(ctx) && ctx->text.sink)
    SinkClearToBG(ctx->text.sink, clearx, cleary, ScrollbarWidth(hbar),
      clearheight);

  ctx->text.margins.bottom -= ScrollbarHeight(hbar);
  if (ctx->text.vbar == NULL)
      XtRemoveCallback((Widget) ctx, XtNunrealizeCallback, UnrealizeScrollbars,
		       (XtPointer) NULL);
  XtDestroyWidget(hbar);
  ctx->text.hbar = NULL;
}

static void
Initialize(Widget request, Widget new, ArgList args, Cardinal *num_args)
{
  TextWidget ctx = (TextWidget) new;
  char error_buf[BUFSIZ];

  const Dimension s = ctx->threeD.shadow_width;
  ctx->text.margins.left   = ctx->text.res_margins.left   + s;
  ctx->text.margins.right  = ctx->text.res_margins.right  + s;
  ctx->text.margins.top    = ctx->text.res_margins.top    + s;
  ctx->text.margins.bottom = ctx->text.res_margins.bottom + s;

  ctx->text.hscroll_offset = 0;
  ctx->text.lt.lines = 0;
  ctx->text.lt.info = NULL;
  memset(&(ctx->text.origSel), 0, sizeof(XawTextSelection));
  memset(&(ctx->text.s), 0, sizeof(XawTextSelection));
  ctx->text.s.type = XawselectPosition;
  ctx->text.salt = NULL;
  ctx->text.hbar = ctx->text.vbar = (Widget) None;
  ctx->text.lasttime = 0; /* ||| correct? */
  ctx->text.time = 0; /* ||| correct? */
  ctx->text.showposition = TRUE;
  ctx->text.lastPos = (ctx->text.source != NULL) ? GETLASTPOS : 0;
  ctx->text.file_insert = NULL;
  ctx->text.search = NULL;
  ctx->text.updateFrom = (XawTextPosition *) XtMalloc((unsigned) ONE);
  ctx->text.updateTo = (XawTextPosition *) XtMalloc((unsigned) ONE);
  ctx->text.numranges = ctx->text.maxranges = 0;
  ctx->text.hasfocus = FALSE;
  ctx->text.update_disabled = FALSE;
  ctx->text.old_insert = -1;
  ctx->text.mult = 1;
  ctx->text.single_char = FALSE;
  ctx->text.copy_area_offsets = NULL;
  ctx->text.salt2 = NULL;
  ctx->text.from_left = -1;

  // DefaultGCOfScreen produces BadMatch when a non-default visual is used.
  XGCValues values;
  values.graphics_exposures = True;
  ctx->text.CopyGC = XtGetGC(new, GCGraphicsExposures, &values);

  if (ctx->core.height == DEFAULT_TEXT_HEIGHT) {
    ctx->core.height = VMargins(ctx);
    if (ctx->text.sink != NULL)
      ctx->core.height += XawTextSinkMaxHeight(ctx->text.sink, 1);
  }

  if (ctx->text.scroll_vert != XawtextScrollNever) {
    if ( (ctx->text.resize == XawtextResizeHeight) ||
     	 (ctx->text.resize == XawtextResizeBoth) ) {
      (void) sprintf(error_buf, "Xaw Text Widget %s:\n %s %s.", ctx->core.name,
	      "Vertical scrolling not allowed with height resize.\n",
	      "Vertical scrolling has been DEACTIVATED.");
      XtAppWarning(XtWidgetToApplicationContext(new), error_buf);
      ctx->text.scroll_vert = XawtextScrollNever;
    }
    else if (ctx->text.scroll_vert == XawtextScrollAlways)
      CreateVScrollBar(ctx);
  }

  if (ctx->text.scroll_horiz != XawtextScrollNever) {
    if (ctx->text.wrap != XawtextWrapNever) {
      (void) sprintf(error_buf, "Xaw Text Widget %s:\n %s %s.", ctx->core.name,
	      "Horizontal scrolling not allowed with wrapping active.\n",
	      "Horizontal scrolling has been DEACTIVATED.");
      XtAppWarning(XtWidgetToApplicationContext(new), error_buf);
      ctx->text.scroll_horiz = XawtextScrollNever;
    }
    else if ( (ctx->text.resize == XawtextResizeWidth) ||
	      (ctx->text.resize == XawtextResizeBoth) ) {
      (void) sprintf(error_buf, "Xaw Text Widget %s:\n %s %s.", ctx->core.name,
	      "Horizontal scrolling not allowed with width resize.\n",
	      "Horizontal scrolling has been DEACTIVATED.");
      XtAppWarning(XtWidgetToApplicationContext(new), error_buf);
      ctx->text.scroll_horiz = XawtextScrollNever;
    }
    else if (ctx->text.scroll_horiz == XawtextScrollAlways)
      CreateHScrollBar(ctx);
  }
}

static void
Realize(Widget w, Mask *valueMask, XSetWindowAttributes *attributes)
{
  TextWidget ctx = (TextWidget)w;

  (*textClassRec.core_class.superclass->core_class.realize)
    (w, valueMask, attributes);

  if (ctx->text.hbar != NULL) {	        /* Put up Hbar -- Must be first. */
    XtRealizeWidget(ctx->text.hbar);    // Why?
    XtMapWidget(ctx->text.hbar);
  }

  if (ctx->text.vbar != NULL) {	        /* Put up Vbar. */
    XtRealizeWidget(ctx->text.vbar);
    XtMapWidget(ctx->text.vbar);
  }

  _XawTextBuildLineTable(ctx, ctx->text.lt.top, TRUE);
  _XawTextSetScrollBars(ctx);
  _XawTextCheckResize(ctx);
}

static void
UnrealizeScrollbars(Widget widget, XtPointer client, XtPointer call)
{
    TextWidget ctx = (TextWidget) widget;

    if (ctx->text.hbar)
	XtUnrealizeWidget(ctx->text.hbar);
    if (ctx->text.vbar)
	XtUnrealizeWidget(ctx->text.vbar);
}

/* Utility routines for support of Text */

static void _CreateCutBuffers (Display *d) {
  static struct _DisplayRec {
    struct _DisplayRec *next;
    Display *dpy;
  } *dpy_list = NULL;
  struct _DisplayRec *dpy_ptr;

  for (dpy_ptr = dpy_list; dpy_ptr != NULL; dpy_ptr = dpy_ptr->next)
    if (dpy_ptr->dpy == d) return;

  dpy_ptr = XtNew(struct _DisplayRec);
  dpy_ptr->next = dpy_list;
  dpy_ptr->dpy = d;
  dpy_list = dpy_ptr;

#define Create(buffer) \
  XChangeProperty(d, RootWindow(d, 0), buffer, XA_STRING, 8, \
		  PropModeAppend, NULL, 0 );
  Create( XA_CUT_BUFFER0 );
  Create( XA_CUT_BUFFER1 );
  Create( XA_CUT_BUFFER2 );
  Create( XA_CUT_BUFFER3 );
  Create( XA_CUT_BUFFER4 );
  Create( XA_CUT_BUFFER5 );
  Create( XA_CUT_BUFFER6 );
  Create( XA_CUT_BUFFER7 );
#undef Create
}

/*
 * Procedure to manage insert cursor visibility for editable text.  It uses
 * the value of ctx->insertPos and an implicit argument.  In the event that
 * the position is immediately preceded by an EOL, the insert cursor is
 * displayed at the beginning of the next line.
*/
static void InsertCursor (Widget w, XawTextInsertState state) {
  TextWidget ctx = (TextWidget)w;
  Position x, y;
  int line;

  if (ctx->text.lt.lines < 1) return;

  if (LineAndXYForPosition(ctx, ctx->text.insertPos, &line, &x, &y)) {
    if (line < ctx->text.lt.lines)
      y = ctx->text.lt.info[line + 1].y;
    else
      y += ctx->text.lt.info[line].y - ctx->text.lt.info[line - 1].y;
    if (ctx->text.display_caret)
      XawTextSinkInsertCursor(ctx->text.sink, x, y, state);
  }
  ctx->text.ev_x = x;
  ctx->text.ev_y = y;

  Arg list[1] = {{XtNinsertPosition, ctx->text.insertPos}};
  _XawImSetValues (w, list, 1);
}

/*
 * Procedure to register a span of text that is no longer valid on the display
 * It is used to avoid a number of small, and potentially overlapping, screen
 * updates.
*/

void
_XawTextNeedsUpdating(TextWidget ctx, XawTextPosition left, XawTextPosition right)
{
  int i;
  if (left < right) {
    for (i = 0; i < ctx->text.numranges; i++) {
      if (left <= ctx->text.updateTo[i] && right >= ctx->text.updateFrom[i]) {
	ctx->text.updateFrom[i] = Min(left, ctx->text.updateFrom[i]);
	ctx->text.updateTo[i] = Max(right, ctx->text.updateTo[i]);
	return;
      }
    }
    ctx->text.numranges++;
    if (ctx->text.numranges > ctx->text.maxranges) {
      ctx->text.maxranges = ctx->text.numranges;
      i = ctx->text.maxranges * sizeof(XawTextPosition);
      ctx->text.updateFrom = (XawTextPosition *)
	XtRealloc((char *)ctx->text.updateFrom, (unsigned) i);
      ctx->text.updateTo = (XawTextPosition *)
	XtRealloc((char *)ctx->text.updateTo, (unsigned) i);
    }
    ctx->text.updateFrom[ctx->text.numranges - 1] = left;
    ctx->text.updateTo[ctx->text.numranges - 1] = right;
  }
}

/*
 * Procedure to read a span of text in string form. This is purely a hack and
 * we probably need to add a function to sources to provide this functionality.
 * [note: this is really a private procedure but is used in multiple modules].
 */

char *
_XawTextGetText(TextWidget ctx, XawTextPosition left, XawTextPosition right)
{
  char *result, *tempResult;
  XawTextBlock text;
  const int bytes = (_XawTextFormat(ctx) == XawFmtWide ? sizeof(wchar_t) : 1);

  /* leave space for ZERO */
  tempResult=result=XtMalloc( (unsigned)(((Cardinal)(right-left))+ONE )* bytes);
  while (left < right) {
    left = SrcRead(ctx->text.source, left, &text, (int)(right - left));
    if (!text.length)
	break;
    memmove(tempResult, text.ptr, text.length * bytes);
    tempResult += text.length * bytes;
  }

  if (bytes == sizeof(wchar_t))
      *((wchar_t*)tempResult) = (wchar_t)0;
  else
      *tempResult = '\0';
  return(result);
}

/*
 * This routine maps an x and y position in a window that is displaying text
 * into the corresponding position in the source.
 *
 * NOTE: it is illegal to call this routine unless there is a valid line table!
 */

static XawTextPosition PositionForXY (TextWidget ctx, Position x, Position y,
				      int *line_out) {
  int fromx, line, width, height;
  XawTextPosition position;

  if (line_out) *line_out = 0;
  if (ctx->text.lt.lines == 0) return 0;

  for (line = 0; line < ctx->text.lt.lines - 1; line++) {
    if (y <= ctx->text.lt.info[line + 1].y)
      break;
  }
  if (line_out) *line_out = line;
  position = ctx->text.lt.info[line].position;
  if (position >= ctx->text.lastPos)
    return ctx->text.lastPos;
  fromx = (int)ctx->text.margins.left - (int)ctx->text.hscroll_offset;
  XawTextSinkFindPosition(ctx->text.sink, position, fromx, x - fromx,
			  False, &position, &width, &height);
  if (position > ctx->text.lastPos)
    return ctx->text.lastPos;

  // FindPosition is oblivious to the line wrapping that appears only in the
  // line table, so a position past the end of a wrapped line can come back
  // somewhere in the next line or, theoretically, an arbitrary subsequent
  // line.  In that case, we want the end of the original line.  Returning
  // line_out avoids ambiguity with that position canonically belonging to
  // the next line.
  const XawTextPosition startNextLine = ctx->text.lt.info[line + 1].position;
  if (position > startNextLine)
    position = startNextLine;
  return position;
}

/*
 * This routine maps a source position in to the corresponding line number
 * of the text that is displayed in the window.
 *
 * NOTE: It is illegal to call this routine unless there is a valid line table!
 */

static int
LineForPosition (TextWidget ctx, XawTextPosition position)
{
  int line;

  for (line = 0; line < ctx->text.lt.lines; line++)
    if (position < ctx->text.lt.info[line + 1].position)
      break;
  return(line);
}

/*
 * This routine maps a source position into the corresponding line number
 * and the x, y coordinates of the text that is displayed in the window.
 *
 * NOTE: It is illegal to call this routine unless there is a valid line table!
 */

static Boolean LineAndXYForPosition (TextWidget ctx, XawTextPosition pos,
int *line, Position *x, Position *y) {
  XawTextPosition linePos, endPos;
  Boolean visible;
  int realW, realH;

  // These initial values will be returned if the position isn't visible.
  *line = 0;
  *x = ctx->text.margins.left - (Position)ctx->text.hscroll_offset;
  *y = ctx->text.margins.top;

  if ((visible = IsPositionVisible(ctx, pos))) {
    *line = LineForPosition(ctx, pos);
    *y = ctx->text.lt.info[*line].y;
    linePos = ctx->text.lt.info[*line].position;
    XawTextSinkFindDistance(ctx->text.sink, linePos, *x, pos, &realW, &endPos,
      &realH);
    *x += realW;
  }
  return visible;
}

/*
 * This routine builds a line table. It does this by starting at the
 * specified position and measuring text to determine the staring position
 * of each line to be displayed. It also determines and saves in the
 * linetable all the required metrics for displaying a given line (e.g.
 * x offset, y offset, line length, etc.).
 */

void
_XawTextBuildLineTable (
    TextWidget ctx,
    XawTextPosition position,
    _XtBoolean force_rebuild)
{
  int lines = 0;
  Cardinal size;

  if ((int)ctx->core.height > VMargins(ctx)) {
    const Dimension height = ctx->core.height - VMargins(ctx);
    lines = XawTextSinkMaxLines(ctx->text.sink, height);
  }
  size = sizeof(XawTextLineTableEntry) * (lines + 1);

  if ( (lines != ctx->text.lt.lines) || (ctx->text.lt.info == NULL) ) {
    ctx->text.lt.info = (XawTextLineTableEntry *) XtRealloc((char *) ctx->text.
							    lt.info, size);
    ctx->text.lt.lines = lines;
    force_rebuild = TRUE;
  }

  if ( force_rebuild || (position != ctx->text.lt.top) ) {
    memset(ctx->text.lt.info, 0, size);
    (void) _BuildLineTable(ctx, ctx->text.lt.top = position, zeroPosition, 0);
  }
}

/*
 * This assumes that the line table does not change size.
 */

static XawTextPosition
_BuildLineTable(TextWidget ctx, XawTextPosition position,
                XawTextPosition min_pos, int line)
{
  XawTextLineTableEntry * lt = ctx->text.lt.info + line;
  XawTextPosition endPos;
  Position y;
  int count, width, realW, realH;
  Widget src = ctx->text.source;

  if ( ((ctx->text.resize == XawtextResizeWidth) ||
	(ctx->text.resize == XawtextResizeBoth)    ) ||
       (ctx->text.wrap == XawtextWrapNever) )
    width = BIGNUM;
  else
    width = Max(0, ((int)ctx->core.width - (int)HMarginsOffset(ctx)));

  y = ( (line == 0) ? ctx->text.margins.top : lt->y );

  while ( TRUE ) {
    lt->y = y;
    lt->position = position;

    // Line widths are based on the inflated width resulting from the
    // horizontal scrolling offset
    XawTextSinkFindPosition(ctx->text.sink, position, ctx->text.margins.left,
			    width, ctx->text.wrap == XawtextWrapWord,
			    &endPos, &realW, &realH);
    lt->textWidth = realW;
    y += realH;

    if (ctx->text.wrap == XawtextWrapNever)
      endPos = SrcScan(src, position, XawstEOL, XawsdRight, 1, TRUE);

    if ( endPos == ctx->text.lastPos) { /* We have reached the end. */
      if(SrcScan(src, position, XawstEOL, XawsdRight, 1, FALSE) == endPos)
	break;
    }

    ++lt;
    ++line;
    if ( (line > ctx->text.lt.lines) ||
	 ((lt->position == (position = endPos)) && (position > min_pos)) )
      return(position);
  }

  /*
   * If we are at the end of the buffer put two special lines in the table.
   *
   * a) Both have position > text.lastPos and lt->textWidth = 0.
   * b) The first has a real height, and the second has a height that
   *    is the rest of the screen.
   *
   * I could fill in the rest of the table with valid heights and a large
   * lastPos, but this method keeps the number of fill regions down to a
   * minimum.
   *
   * One valid entry is needed at the end of the table so that the cursor
   * does not jump off the bottom of the window.
   */

  for ( count = 0; count < 2 ; count++)
    if (line++ < ctx->text.lt.lines) { /* make sure not to run off the end. */
      (++lt)->y = (count == 0) ? y : ctx->core.height - ctx->text.margins.bottom;
      lt->textWidth = 0;
      lt->position = ctx->text.lastPos + 100;
    }

  if (line < ctx->text.lt.lines) /* Clear out rest of table. */
    memset((lt + 1), 0,
	  (ctx->text.lt.lines - line) * sizeof(XawTextLineTableEntry) );

  ctx->text.lt.info[ctx->text.lt.lines].position = lt->position;

  return(endPos);
}

/*	Function Name: GetWidestLine
 *	Description: Returns the width (in pixels) of the widest line that
 *                   is currently visible.
 *	Arguments: ctx - the text widget.
 *	Returns: the width of the widest line.
 *
 * NOTE: This function requires a valid line table.
 */

static Dimension GetWidestLine (TextWidget ctx) {
  int i;
  Dimension widest;
  XawTextLineTablePtr lt = &(ctx->text.lt);

  // Phony minimum width of 1 px prevents divide by zero elsewhere
  for (i = 0, widest = 1 ; i < lt->lines ; i++)
    if (widest < lt->info[i].textWidth)
      widest = lt->info[i].textWidth;

  return(widest);
}

static void CheckVBarScrolling (TextWidget ctx) {
  float first, last;
  const Boolean previousVbar = (ctx->text.vbar != NULL);

  if (ctx->text.scroll_vert == XawtextScrollNever) return;

  if ( (ctx->text.lastPos > 0) && (ctx->text.lt.lines > 0)) {
    first = ctx->text.lt.top;
    first /= (float) ctx->text.lastPos;
    last = ctx->text.lt.info[ctx->text.lt.lines].position;
    if ( ctx->text.lt.info[ctx->text.lt.lines].position < ctx->text.lastPos )
      last /= (float) ctx->text.lastPos;
    else
      last = 1.0;

    if (ctx->text.scroll_vert == XawtextScrollWhenNeeded) {
      int line;
      XawTextPosition last_pos;
      Position y = ctx->core.height - ctx->text.margins.bottom;

      last_pos = PositionForXY(ctx, (Position)ctx->core.width, y, &line);
      // line may be less than LineForPosition(ctx, last_pos); see comments
      // in PositionForXY.

      if (y < ctx->text.lt.info[line + 1].y || last - first < 1.0)
	CreateVScrollBar(ctx);
      else
	DestroyVScrollBar(ctx);
    }

    if (ctx->text.vbar != NULL)
      XawScrollbarSetThumb(ctx->text.vbar, first, last - first);

    if ((ctx->text.vbar != NULL) != previousVbar) {
      // Width has changed.  Everything needs redrawing.
      _XawTextNeedsUpdating(ctx, zeroPosition, ctx->text.lastPos);
      // If vbar went away, it all fits on one screen, so warp to the top.
      // Force rebuild if wrapping is enabled because width changed.
      if (ctx->text.vbar == NULL)
	_XawTextBuildLineTable(ctx, zeroPosition,
	  ctx->text.wrap != XawtextWrapNever);
      // Else vbar was added.  If wrapping is on, we don't want to warp
      // anywhere, but the line breaks may shift.  Note that starting at
      // lt.top prevents us from seeing the effect of changes that ought to
      // have happened on preceding lines.
      else if (ctx->text.wrap != XawtextWrapNever)
	_XawTextBuildLineTable(ctx, ctx->text.lt.top, True);
    }
  }
  else if (ctx->text.vbar != NULL) {
    if (ctx->text.scroll_vert == XawtextScrollWhenNeeded)
      DestroyVScrollBar(ctx);
    else if (ctx->text.scroll_vert == XawtextScrollAlways)
      XawScrollbarSetThumb(ctx->text.vbar, 0.0, 1.0);
  }
}

/*
 * This routine is used by Text to notify an associated scrollbar of the
 * correct metrics (position and shown fraction) for the text being currently
 * displayed in the window.
 */

void _XawTextSetScrollBars(TextWidget ctx) {
  const Boolean previousHbar = (ctx->text.hbar != NULL),
                previousVbar = (ctx->text.vbar != NULL);

  CheckVBarScrolling(ctx);

  if (ctx->text.scroll_horiz == XawtextScrollNever) return;

  /*
    Catch-22

    - If the only long line is the last one above the hbar and you scroll up
      by one line, the hbar is destroyed, which makes room for the long line
      to reappear with no hbar.

    - If the only long line is one that just scrolled on from below, the hbar
      appears on top of it, so then there is an hbar with no long line.
  */
  if (ctx->text.scroll_horiz == XawtextScrollWhenNeeded) {
    // These values may change after the next line table rebuild.
    const float widestLinePx = GetWidestLine(ctx),
      viewportWidthProportion = (ctx->core.width - HMargins(ctx))/widestLinePx;
    if (viewportWidthProportion < 1.0)
      CreateHScrollBar(ctx);
    else
      DestroyHScrollBar(ctx);
  }
  if ((ctx->text.hbar != NULL) != previousHbar) {
    _XawTextBuildLineTable (ctx, ctx->text.lt.top, TRUE);
    CheckVBarScrolling(ctx);	/* Recheck need for vbar, now that we added
				   or removed the hbar.*/
  }

  Boolean updateText = False;
  if (!ctx->text.hbar && ctx->text.hscroll_offset) {
    // If hbar went away, warp hscroll offset to 0
    ctx->text.hscroll_offset = 0;
    updateText = True;
  } else if ((ctx->text.vbar != NULL) != previousVbar)
    updateText = True;
  if (ctx->text.hbar) {
    // Reposition the hbar thumb
    const float widestLinePx = GetWidestLine(ctx),
      viewportWidthProportion = (ctx->core.width - HMargins(ctx))/widestLinePx,
      first = (float)ctx->text.hscroll_offset / widestLinePx;
    XawScrollbarSetThumb(ctx->text.hbar, first, viewportWidthProportion);
  }
  if (updateText) {
    _XawTextNeedsUpdating(ctx, zeroPosition, ctx->text.lastPos);
    FlushUpdate(ctx);
  }
}

/*
 * The routine will scroll the displayed text by lines.  If the arg is
 * positive, move up; otherwise, move down. [note: this is really a private
 * procedure but is used in multiple modules].
 */
/*
  This function is asymmetrical when wrapping is enabled.  For n > 0 it moves
  by lines in the line table (as wrapped).  For n < 0 it moves by
  LF-delimited lines.
*/
void _XawTextVScroll (TextWidget ctx, int n) {
  XawTextPosition top;
  XawTextLineTable *lt = &(ctx->text.lt);

  if (n == 0) return;
  if (abs(n) > ctx->text.lt.lines)
    n = (n > 0) ? ctx->text.lt.lines : -ctx->text.lt.lines;

  const Dimension corewidth = ctx->core.width,
                 coreheight = ctx->core.height;
  // Get rid of degenerate cases.
  if (corewidth <= HMargins(ctx) || coreheight <= VMargins(ctx))
    return;

  // If there's a background pixmap, XCopyArea will cause carnage.
  const Boolean haveBgPixmap =
    (ctx->core.background_pixmap != XtUnspecifiedPixmap);

  // The scrolling area includes the overflow markers that are drawn in the
  // right margin.
  Dimension scrollWidth = corewidth - HMargins(ctx);
  if (ctx->text.res_margins.right > 0)
    scrollWidth += ctx->text.res_margins.right;

  const Boolean haveOuterTransaction = (ctx->text.old_insert >= 0);
  if (!haveOuterTransaction)
    _XawTextPrepareToUpdate(ctx);
  if (n > 0) {
    if ( IsValidLine(ctx, n) )
      top = Min(lt->info[n].position, ctx->text.lastPos);
    else
      top = ctx->text.lastPos;

    // y is relative to the window, includes the top margin
    const Position y = IsValidLine(ctx, n) ? lt->info[n].y :
      coreheight - ctx->text.margins.bottom;
    _XawTextBuildLineTable(ctx, top, FALSE);

    if (top >= ctx->text.lastPos || haveBgPixmap)
      DisplayTextWindow((Widget)ctx);
    else {
      // Move old stuff up
      XCopyArea(XtDisplay(ctx), XtWindow(ctx), XtWindow(ctx), ctx->text.CopyGC,
	ctx->text.margins.left, y,                       // src x and y
	scrollWidth,                                     // width
	coreheight - ctx->text.margins.bottom - y,       // height
	ctx->text.margins.left, ctx->text.margins.top);  // dest x and y
      PushCopyQueue(ctx, 0, (int) -y);
      // Clear new space at bottom
      const Dimension spaceHeight = y - ctx->text.margins.top;
      SinkClearToBG(ctx->text.sink,
	ctx->text.margins.left,
	coreheight - ctx->text.margins.bottom - spaceHeight,
	scrollWidth,
	spaceHeight);
      if (n < lt->lines) n++; /* update descenders at bottom */
      _XawTextNeedsUpdating(ctx, lt->info[lt->lines - n].position,
			    ctx->text.lastPos);
      _XawTextSetScrollBars(ctx);
    }
  } else { // n < 0
    n = -n;
    const XawTextPosition old_top = lt->top;
    // Scan back n LF-delimited lines to find the new top.
    top = SrcScan(ctx->text.source, old_top, XawstEOL,
		  XawsdLeft, n+1, FALSE);
    _XawTextBuildLineTable(ctx, top, FALSE);

    // Since we built the line table starting from n lines back, the
    // previously existing text would now be on line n of the new table
    // unless line wrapping intervened or n exceeded the number of lines
    // remaining.
    const Position y = IsValidLine(ctx, n) ? lt->info[n].y :
      coreheight - ctx->text.margins.bottom;
    const XawTextPosition updateTo = IsValidLine(ctx, n) ?
      lt->info[n].position : ctx->text.lastPos;

    if (updateTo == old_top && !haveBgPixmap) { // If the old top line was found
      // Move old stuff down
      XCopyArea(XtDisplay(ctx), XtWindow(ctx), XtWindow(ctx), ctx->text.CopyGC,
	ctx->text.margins.left, ctx->text.margins.top,  // src x and y
	scrollWidth,                                    // width
	coreheight - ctx->text.margins.bottom - y,      // height
	ctx->text.margins.left, y);                     // dest x and y
      PushCopyQueue(ctx, 0, (int) y);
      // Clear new space at top
      SinkClearToBG(ctx->text.sink,
	ctx->text.margins.left,
	ctx->text.margins.top,
	scrollWidth,
	y - ctx->text.margins.top);
      _XawTextNeedsUpdating(ctx, lt->info[0].position, updateTo);
      _XawTextSetScrollBars(ctx);
    }
    else if (lt->top != old_top)       // Unless it's a no-op,
      DisplayTextWindow((Widget)ctx);  // redraw everything
  }
  if (!haveOuterTransaction)
    _XawTextExecuteUpdate(ctx);

  // FIXME this text position makes no sense:
  Arg list[1] = {{XtNinsertPosition, ctx->text.lt.top+ctx->text.lt.lines}};
  _XawImSetValues((Widget)ctx, list, 1);
}

// This is hooked to scrollProc of hbar and also called by HJump.
static void HScroll (Widget w, XtPointer closure, XtPointer callData) {
  TextWidget ctx = (TextWidget)closure;
  w = (Widget)ctx; // Prevent accidental use of the wrong widget pointer
  const Dimension textWidth = GetWidestLine(ctx);
  Position pixels = (intptr_t)callData;
  XRectangle rect;

  // FIXME handle scroll by more than viewport width

  if (pixels == 0 ||
      pixels < 0 && ctx->text.hscroll_offset == 0 ||
      pixels > 0 && ctx->text.hscroll_offset >= textWidth)
    return;

  _XawTextPrepareToUpdate(ctx);
  if (pixels < -(Position)ctx->text.hscroll_offset)
    pixels = -(Position)ctx->text.hscroll_offset;
  else if (pixels > textWidth - ctx->text.hscroll_offset)
    pixels = textWidth - ctx->text.hscroll_offset;
  ctx->text.hscroll_offset += pixels;

  // If there's a background pixmap, XCopyArea will cause carnage.
  if (ctx->core.background_pixmap == XtUnspecifiedPixmap) {
    // rect must be set to the area being cleared out
    rect.y = ctx->text.margins.top;
    rect.height = ctx->core.height - VMargins(ctx);
    if (pixels > 0) {
      rect.x = ctx->core.width - ctx->text.margins.right - pixels;
      rect.width = pixels;
      // Move old stuff left
      XCopyArea(XtDisplay(w), XtWindow(w), XtWindow(w), ctx->text.CopyGC,
	ctx->text.margins.left + pixels, ctx->text.margins.top, // src x and y
	ctx->core.width - HMargins(ctx) - pixels,               // width
	ctx->core.height - VMargins(ctx),                       // height
	ctx->text.margins.left, ctx->text.margins.top);         // dest x and y
      PushCopyQueue(ctx, -pixels, 0);
      // Clear space on the right
      SinkClearToBG(ctx->text.sink, (Position)rect.x, (Position)rect.y,
		    (Dimension)rect.width, (Dimension)rect.height);
    } else { // pixels < 0
      rect.x = ctx->text.margins.left;
      rect.width = -pixels;
      // Move old stuff right
      XCopyArea(XtDisplay(w), XtWindow(w), XtWindow(w), ctx->text.CopyGC,
	ctx->text.margins.left, ctx->text.margins.top,           // src x and y
	ctx->core.width - HMargins(ctx) + pixels,                // width
	ctx->core.height - VMargins(ctx),                        // height
	ctx->text.margins.left - pixels, ctx->text.margins.top); // dest x and y
      PushCopyQueue(ctx, -pixels, 0);
      // All debris on the left should get overwritten by PaintText since it
      // was part of a longer line.
    }
    // Put in the text that just became visible.
    UpdateTextInRectangle(ctx, &rect);
    _XawTextSetScrollBars(ctx);
  } else
    DisplayTextWindow(w);

  _XawTextExecuteUpdate(ctx);
}

// Warp the horizontal scroll position to the proportion that is passed in
// callData.  If the difference is less than the viewport width, it is
// converted into a scroll so that XCopyArea can happen.
static void HJump (Widget w, XtPointer closure, XtPointer callData) {
  TextWidget ctx = (TextWidget)closure;
  const Dimension prev_offset = ctx->text.hscroll_offset;
  const float widestLine = GetWidestLine(ctx);
  float proportion = *(float *)callData;
  if (proportion < 0)
    proportion = 0;
  else if (proportion > 1)
    proportion = 1;
  const Dimension new_offset = proportion * widestLine;
  const Position delta_px = (Position)new_offset - (Position)prev_offset;
  if (abs(delta_px) < ctx->core.width - HMargins(ctx))
    // It's literally giving me a 'cast to pointer from integer of different
    // size' warning on (XtPointer)delta_px
    HScroll(w, (XtPointer)ctx, (XtPointer)(intptr_t)delta_px);
  else {
    ctx->text.hscroll_offset = new_offset;
    _XawTextPrepareToUpdate(ctx);
    if (XtIsRealized((Widget)ctx)) DisplayTextWindow((Widget)ctx);
    _XawTextExecuteUpdate(ctx);
  }
}

/*	Function Name: UpdateTextInLine
 *	Description: Updates some text in a given line.
 *	Arguments: ctx - the text widget.
 *                 line - the line number (in the line table) of this line.
 *                 left, right - left and right pixel offsets of the
 *                               area to update.  These are real x coords
 *                               relative to the window.
 *	Returns: none.
 */

static void UpdateTextInLine (TextWidget ctx, int line, Position left,
Position right) {
  XawTextPosition pos1, pos2;
  int width, height, local_left, local_width;
  XawTextLineTableEntry *lt = ctx->text.lt.info + line;
  const Position leftAdj = ctx->text.margins.left -
                           (Position)ctx->text.hscroll_offset;

  if (leftAdj + (Position)lt->textWidth < left || leftAdj > right)
    return;			/* no need to update. */

  local_width = left - leftAdj;
  XawTextSinkFindPosition(ctx->text.sink, lt->position, leftAdj,
			  local_width, FALSE, &pos1, &width, &height);

  if (right >= (Position)lt->textWidth - leftAdj)
    // _BuildLineTable "special lines" have position > text.lastPos.
    if (IsValidLine(ctx, line + 1) && (lt + 1)->position <= ctx->text.lastPos)
      pos2 = (lt + 1)->position;
    else
      pos2 = ctx->text.lastPos;
  else {
    local_left = leftAdj + width;
    local_width = right  - local_left;
    XawTextSinkFindPosition(ctx->text.sink, pos1, local_left,
			    local_width, False, &pos2, &width, &height);
    // stopAtWordBreak is False, so FindPosition returns either the position
    // before the target or the position after a LF.  In the first case, we
    // need to advance so that the last char will be updated.
    if (!IsValidLine(ctx, line + 1) || (lt + 1)->position > pos2)
      pos2 = SrcScan(ctx->text.source, pos2, XawstPositions, XawsdRight, 1,
	True);
  }

  _XawTextNeedsUpdating(ctx, pos1, pos2);
}

/*
 * The routine will scroll the displayed text by lines.  If the calldata is
 * positive, move up; otherwise, move down.
 */
/*
  The ScrollProc interface specifies pixels not lines.  We have "fixed" this
  by setting the scrollIncrement on the scrollbar to agree with the font
  height.  Although we know what the result should be based on our own
  mouseWheel resource, we have to deal with the possibility that an
  application will directly invoke the ScrollProc callback with an arbitrary
  number of pixels.
*/
static void VScroll (Widget w, XtPointer closure, XtPointer callData) {
  TextWidget ctx = (TextWidget)closure;
  const intptr_t scrollPixels = (intptr_t)callData;
  if (scrollPixels) {
    assert(ctx->text.sink);
    const float fontHeight = XawTextSinkMaxHeight(ctx->text.sink, 1);
    int lines = (int)roundf(scrollPixels/fontHeight);
    if (lines == 0)
      lines = (scrollPixels < 0 ? -1 : 1);
    _XawTextPrepareToUpdate(ctx);
    _XawTextVScroll(ctx, lines);
    _XawTextExecuteUpdate(ctx);
  }
}

/*
 * The routine "thumbs" the displayed text. Thumbing means reposition the
 * displayed view of the source to a new position determined by a fraction
 * of the way from beginning to end. Ideally, this should be determined by
 * the number of displayable lines in the source. This routine does it as a
 * fraction of the first position and last position and then normalizes to
 * the start of the line containing the position.
 *
 * BUG/deficiency: The normalize to line portion of this routine will
 * cause thumbing to always position to the start of the source.
 */

static void
VJump(Widget w, XtPointer closure, XtPointer callData)
{
  float * percent = (float *) callData;
  TextWidget ctx = (TextWidget)closure;
  XawTextPosition position, old_top, old_bot;
  XawTextLineTable * lt = &(ctx->text.lt);

  _XawTextPrepareToUpdate(ctx);
  old_top = lt->top;
  if ( (lt->lines > 0) && (IsValidLine(ctx, lt->lines - 1)) )
    old_bot = lt->info[lt->lines - 1].position;
  else
    old_bot = ctx->text.lastPos;

  position = (long) (*percent * (float) ctx->text.lastPos);
  position= SrcScan(ctx->text.source, position, XawstEOL, XawsdLeft, 1, FALSE);
  if ( (position >= old_top) && (position <= old_bot) ) {
    int line = 0;
    for (;(line < lt->lines) && (position > lt->info[line].position) ; line++);
    _XawTextVScroll(ctx, line);
  }
  else {
    XawTextPosition new_bot;
    _XawTextBuildLineTable(ctx, position, FALSE);
    new_bot = IsValidLine(ctx, lt->lines-1) ? lt->info[lt->lines-1].position
                                            : ctx->text.lastPos;

    if ((old_top >= lt->top) && (old_top <= new_bot)) {
      int line = 0;
      for (;(line < lt->lines) && (old_top > lt->info[line].position); line++);
      _XawTextBuildLineTable(ctx, old_top, FALSE);
      _XawTextVScroll(ctx, -line);
    }
    else
      DisplayTextWindow( (Widget) ctx);
  }
  _XawTextExecuteUpdate(ctx);
}

static Boolean MatchSelection (Atom selection, XawTextSelection *s) {
  Atom *match;
  int  count;
  for (count = 0, match = s->selections; count < s->atom_count; match++, count++)
    if (*match == selection)
      return True;
  return False;
}

Boolean _XawTextConvertSelection (Widget w, Atom *selection,
Atom *target, Atom *type, XtPointer *value, unsigned long *length,
int *format, Boolean SelectionSelect) {
  Display *d = XtDisplay(w);
  TextWidget ctx = (TextWidget)w;
  Widget src = ctx->text.source;
  XawTextEditType edit_mode;
  XawTextSelectionSalt *salt = NULL;
  XawTextSelection *s = NULL;

  assert(target);

  // Unless someone subclasses TextSrc, this always returns False.
  if (SrcCvtSel(src, selection, target, type, value, length, format))
    return True;

  Arg args[1] = {{XtNeditType, (XtArgVal)&edit_mode}};
  XtGetValues(src, args, ONE);

  if (*target == XA_TARGETS(d)) {
    Atom *targetP, *std_targets;
    unsigned long std_length;

    XmuConvertStandardSelection(w, ctx->text.time, selection,
				target, type, (XPointer*)&std_targets,
				&std_length, format);

    *length = 9 + (unsigned long)(edit_mode == XawtextEdit) + std_length;
    *value = XtMalloc((Cardinal)(sizeof(Atom)*(*length)));
    targetP = *(Atom**)value;
    *targetP++ = XAWA_UTF32_STRING(d);
    *targetP++ = XAWA_8BIT_STRING(d);
    *targetP++ = XAWA_C_STRING(d);
    *targetP++ = XA_UTF8_STRING(d);
    *targetP++ = XA_STRING;
    *targetP++ = XA_TEXT(d);
    *targetP++ = XA_LENGTH(d);
    *targetP++ = XA_LIST_LENGTH(d);
    *targetP++ = XA_CHARACTER_POSITION(d);
    if (edit_mode == XawtextEdit)
      *targetP++ = XA_DELETE(d);
    (void)memmove((char*)targetP, (char*)std_targets,
		  sizeof(Atom) * std_length);
    XtFree((char*)std_targets);
    *type = XA_ATOM;
    *format = 32;
    return True;
  }

  if (SelectionSelect) {
    // Text version
    if (MatchSelection(*selection, &ctx->text.s))
      s = &ctx->text.s;
    else {
      for (salt = ctx->text.salt; salt; salt = salt->next)
	if (MatchSelection(*selection, &salt->s))
	  break;
      if (!salt)
	return False;
      s = &salt->s;
    }
  } else {
    // TextAction version
    for (salt = ctx->text.salt2; salt; salt = salt->next)
      if (MatchSelection (*selection, &salt->s))
	break;
    if (!salt)
      return False;
    s = &salt->s;
  }

  if (*target == XAWA_UTF32_STRING(d) ||
      *target == XAWA_8BIT_STRING(d) ||
      *target == XAWA_C_STRING(d) ||
      *target == XA_UTF8_STRING(d) ||
      *target == XA_STRING ||
      *target == XA_TEXT(d)) {

    // TEXT asks for "text in the owner's choice of encoding" as if.  This
    // nonspecific request doesn't come from Xaw3dXft.  For external
    // requests, the default will be UTF-8.
    if (*target == XA_TEXT(d))
      *type = XA_UTF8_STRING(d);
    else
      *type = *target;
    target = NULL; // prevent using wrong variable below
    // *type now holds the disambiguated target encoding.

    // Now get the source text, which will be in our internal encoding.
    const XawTextEncoding srcEncoding = (_XawTextFormat(ctx) == XawFmtWide ?
      XawTextEncodingWc : XawTextEncoding8bit);
    void *srcText;
    Cardinal num_bytes;
    if (salt) {
      num_bytes = Xaw3dXftAnyStrlen(srcEncoding, salt->contents);
      srcText = Xaw3dXftAnyStrdupN(srcEncoding, salt->contents, num_bytes);
    } else {
      srcText = _XawTextGetText(ctx, s->left, s->right);
      num_bytes = Xaw3dXftAnyStrlen(srcEncoding, srcText);
    }
    // srcText and num_bytes now hold the source text in srcEncoding.

    // We need to return a new string in *value (it is Xt's problem to free
    // that) and set *length and *format to the number of elements and the
    // size in bits of the elements respectively.
    if (*type == XAWA_UTF32_STRING(d)) {
      if (srcEncoding != XawTextEncodingWc) {
	wchar_t *wcs = Xaw3dXftAnyToWcN(srcEncoding, srcText, &num_bytes);
	free(srcText);
	srcText = wcs;
      }
      *value = srcText;
      *format = 32;
      *length = num_bytes/sizeof(wchar_t);
      return True;
    } else if (*type == XAWA_8BIT_STRING(d)) {
      if (srcEncoding == XawTextEncodingWc) {
	char *cs = Xaw3dXftWcToAnyN(srcText, &num_bytes, XawTextEncoding8bit);
	free(srcText);
	srcText = cs;
      }
    } else if (*type == XA_STRING) {
      char *cs = Xaw3dXftAnyToSTRINGN(srcEncoding, srcText, &num_bytes);
      free(srcText);
      srcText = cs;
    } else { // XA_UTF8_STRING(d) or XAWA_C_STRING(d)
      char *ucs = Xaw3dXftAnyToUTF8N(srcEncoding, srcText, &num_bytes);
      free(srcText);
      srcText = ucs;
    }
    *value = srcText;
    *format = 8;
    *length = num_bytes;
    return True;

  // ------------- end of text targets -------------
  } else if (*target == XA_LIST_LENGTH(d) ||
             *target == XA_LENGTH(d)) {
    /* LIST_LENGTH:  number of disjoint parts of the selection
       LENGTH:  number of bytes in the selection
      * This definition is ambiguous, as the selection may be converted into
      any of several targets that may return differing amounts of data.  The
      requestor has no way of knowing which, if any, of these targets
      corresponds to the result of LENGTH.  Clients are advised that no
      guarantees can be made about the result of a conversion to LENGTH; its
      use is thus deprecated.
    */
    uint32_t *temp = (uint32_t *)XtMalloc(sizeof(uint32_t));
    if (*target == XA_LIST_LENGTH(d))
      *temp = 1;
    else {
      // right and left are XawTextPositions, not bytes.
      *temp = s->right - s->left;
      if (_XawTextFormat(ctx) == XawFmtWide)
	*temp *= sizeof(wchar_t);
    }
    *value = (XPointer)temp;
    *type = XA_INTEGER; // specified as 32 bits
    *length = 1;
    *format = 32;
    return True;

  } else if (*target == XA_CHARACTER_POSITION(d)) {
    // start and end of the selection in bytes
    /*
      Properties with type SPAN contain a list of cardinal-pairs with the
      length of the cardinals determined by the format.  The first
      specifies the starting position, and the second specifies the ending
      position plus one.  The base is zero.  If they are the same, the span
      is zero-length and is before the specified position.  The units are
      implied by the target atom, such as LINE_NUMBER or
      CHARACTER_POSITION.
    */
    uint32_t *temp = (uint32_t *)XtMalloc(2 * sizeof(uint32_t));
    temp[0] = s->left;
    temp[1] = s->right;
    *value = (XPointer)temp;
    *type = XA_SPAN(d);
    *length = 2;
    *format = 32;
    return True;

  } else if (*target == XA_DELETE(d)) {
    /*
      When the owner of a selection receives a request to convert it to
      DELETE, it should delete the corresponding selection (whatever doing
      so means for its internal data structures) and return a zero-length
      property of type NULL if the deletion was successful.
    */
    if (edit_mode == XawtextEdit) {
      if (!salt)
	_XawTextZapSelection(ctx, NULL, True);
      // I guess if it's in salt then it has already been deleted so okay?
      *value = NULL;
      *type = XA_NULL(d);
      *length = 0;
      *format = 32;
      return True;
    }
    return False;

  } else
    return XmuConvertStandardSelection(w, ctx->text.time, selection, target,
      type, (XPointer *)value, length, format);
}

// Wrapper to route the XtOwnSelection callback to merged code
static Boolean
ConvertSelection(Widget w, Atom *selection, Atom *target, Atom *type,
                 XtPointer *value, unsigned long *length, int *format) {
  return _XawTextConvertSelection(w, selection, target, type, value, length,
    format, True);
}

/*	Function Name: GetCutBufferNumber
 *	Description: Returns the number of the cut buffer.
 *	Arguments: atom - the atom to check.
 *	Returns: the number of the cut buffer representing this atom or
 *               NOT_A_CUT_BUFFER.
 */

#define NOT_A_CUT_BUFFER -1

static int
GetCutBufferNumber(Atom atom)
{
  if (atom == XA_CUT_BUFFER0) return(0);
  if (atom == XA_CUT_BUFFER1) return(1);
  if (atom == XA_CUT_BUFFER2) return(2);
  if (atom == XA_CUT_BUFFER3) return(3);
  if (atom == XA_CUT_BUFFER4) return(4);
  if (atom == XA_CUT_BUFFER5) return(5);
  if (atom == XA_CUT_BUFFER6) return(6);
  if (atom == XA_CUT_BUFFER7) return(7);
  return(NOT_A_CUT_BUFFER);
}

static void
LoseSelection(Widget w, Atom *selection)
{
  TextWidget ctx = (TextWidget) w;
  Atom* atomP;
  int i;
  XawTextSelectionSalt	*salt, *prevSalt, *nextSalt;

  const Boolean haveOuterTransaction = (ctx->text.old_insert >= 0);
  if (!haveOuterTransaction)
    _XawTextPrepareToUpdate(ctx);

  atomP = ctx->text.s.selections;
  for (i = 0 ; i < ctx->text.s.atom_count; i++, atomP++)
    if ( (*selection == *atomP) ||
	(GetCutBufferNumber(*atomP) != NOT_A_CUT_BUFFER) )/* is a cut buffer */
      *atomP = (Atom)0;

  while (ctx->text.s.atom_count &&
	 ctx->text.s.selections[ctx->text.s.atom_count-1] == 0)
    ctx->text.s.atom_count--;

  /*
   * Must walk the selection list in opposite order from UnsetSelection.
   */

  atomP = ctx->text.s.selections;
  for (i = 0 ; i < ctx->text.s.atom_count; i++, atomP++)
    if (*atomP == (Atom)0) {
      *atomP = ctx->text.s.selections[--ctx->text.s.atom_count];
      while (ctx->text.s.atom_count &&
	     ctx->text.s.selections[ctx->text.s.atom_count-1] == 0)
	ctx->text.s.atom_count--;
    }

  if (ctx->text.s.atom_count == 0)
    ModifySelection(ctx, ctx->text.insertPos, ctx->text.insertPos);

  if (!haveOuterTransaction)
    _XawTextExecuteUpdate(ctx);

  prevSalt = 0;
  for (salt = ctx->text.salt; salt; salt = nextSalt)
  {
      atomP = salt->s.selections;
      nextSalt = salt->next;
      for (i = 0 ; i < salt->s.atom_count; i++, atomP++)
	  if (*selection == *atomP)
	      *atomP = (Atom)0;

      while (salt->s.atom_count &&
	     salt->s.selections[salt->s.atom_count-1] == 0)
      {
	  salt->s.atom_count--;
      }

      /*
       * Must walk the selection list in opposite order from UnsetSelection.
       */

      atomP = salt->s.selections;
      for (i = 0 ; i < salt->s.atom_count; i++, atomP++)
	  if (*atomP == (Atom)0)
	  {
	    *atomP = salt->s.selections[--salt->s.atom_count];
	    while (salt->s.atom_count &&
		   salt->s.selections[salt->s.atom_count-1] == 0)
	      salt->s.atom_count--;
	  }
      if (salt->s.atom_count == 0)
      {
	  XtFree ((char *) salt->s.selections);
	  XtFree (salt->contents);
	  if (prevSalt)
	      prevSalt->next = nextSalt;
	  else
	      ctx->text.salt = nextSalt;
	  XtFree ((char *) salt);
      }
      else
	  prevSalt = salt;
  }
}

void _XawTextSaltAwaySelection (TextWidget ctx, Atom *selections, int num_atoms)
{
    XawTextSelectionSalt    *salt;
    int			    i, j;

    for (i = 0; i < num_atoms; i++)
	LoseSelection ((Widget) ctx, selections + i);
    if (num_atoms == 0)
	return;
    salt = (XawTextSelectionSalt *)
		XtMalloc( (unsigned) sizeof(XawTextSelectionSalt) );
    if (!salt)
	return;
    salt->s.selections = (Atom *)
	 XtMalloc( (unsigned) ( num_atoms * sizeof (Atom) ) );
    if (!salt->s.selections)
    {
	XtFree ((char *) salt);
	return;
    }
    salt->s.left = ctx->text.s.left;
    salt->s.right = ctx->text.s.right;
    salt->s.type = ctx->text.s.type;
    salt->contents = _XawTextGetText(ctx, ctx->text.s.left, ctx->text.s.right);
    salt->next = ctx->text.salt;
    ctx->text.salt = salt;
    j = 0;
    for (i = 0; i < num_atoms; i++)
    {
	if (GetCutBufferNumber (selections[i]) == NOT_A_CUT_BUFFER)
	{
	    salt->s.selections[j++] = selections[i];
	    XtOwnSelection ((Widget) ctx, selections[i], ctx->text.time,
		    ConvertSelection, LoseSelection, (XtSelectionDoneProc)NULL);
	}
    }
    salt->s.atom_count = j;
}

static void
_SetSelection(TextWidget ctx, XawTextPosition left, XawTextPosition right,
              Atom *selections, Cardinal count)
{
  XawTextPosition pos;

  if (left < ctx->text.s.left) {
    pos = Min(right, ctx->text.s.left);
    _XawTextNeedsUpdating(ctx, left, pos);
  }
  if (left > ctx->text.s.left) {
    pos = Min(left, ctx->text.s.right);
    _XawTextNeedsUpdating(ctx, ctx->text.s.left, pos);
  }
  if (right < ctx->text.s.right) {
    pos = Max(right, ctx->text.s.left);
    _XawTextNeedsUpdating(ctx, pos, ctx->text.s.right);
  }
  if (right > ctx->text.s.right) {
    pos = Max(left, ctx->text.s.right);
    _XawTextNeedsUpdating(ctx, pos, right);
  }

  ctx->text.s.left = left;
  ctx->text.s.right = right;

  SrcSetSelection(ctx->text.source, left, right,
		  (count == 0) ? None : selections[0]);

  if (left < right) {
    Widget w = (Widget) ctx;
    Display *d = XtDisplay(w);
    int buffer;

    while (count) {
      Atom selection = selections[--count];

      if ((buffer = GetCutBufferNumber(selection)) != NOT_A_CUT_BUFFER) {
	// "The buffers can only contain text, in the STRING encoding."
	const XawTextEncoding srcEncoding = (_XawTextFormat(ctx) == XawFmtWide
	  ? XawTextEncodingWc : XawTextEncoding8bit);
	void *srcText = _XawTextGetText(ctx, ctx->text.s.left,
	  ctx->text.s.right);
	Cardinal num_bytes = Xaw3dXftAnyStrlen(srcEncoding, srcText);
	{
	  char *cs = Xaw3dXftAnyToSTRINGN(srcEncoding, srcText, &num_bytes);
	  free(srcText);
	  srcText = cs;
	}

	//     max_len = MAX_CUT_LEN(XtDisplay(w));
	//     #define MAX_CUT_LEN(dpy) (XMaxRequestSize(dpy) - 64)
	// - The result of XMaxRequestSize is in 4-byte units
	// - 64 was the estimated overhead of the Change Property request
	// The protocol guarantees the size to be no smaller than 4096 units
	// = 16384 bytes.
	const Cardinal max_len = XMaxRequestSize(d)*4 - 128;
	unsigned char *ptr = srcText;
	Cardinal len;

	// FIXME validate use of RootWindow(d, 0)

	if (buffer == 0) {
	  _CreateCutBuffers(d);
	  XRotateBuffers(d, 1);
	}
	unsigned amount = Min((len = num_bytes), max_len);
	XChangeProperty(d, RootWindow(d, 0), selection, XA_STRING, 8,
	  PropModeReplace, ptr, amount);

	while (len > max_len) {
	  len -= max_len;
	  ptr += max_len;
	  amount = Min(len, max_len);
	  XChangeProperty(d, RootWindow(d, 0), selection, XA_STRING, 8,
	    PropModeAppend, ptr, amount);
	}
	free(srcText);
      }
      else			/* This is a real selection */
      XtOwnSelection(w, selection, ctx->text.time, ConvertSelection,
		     LoseSelection, (XtSelectionDoneProc)NULL);
    }
  }
  else
    XawTextUnsetSelection((Widget)ctx);
}

/*
 * This internal routine deletes the text from pos1 to pos2 in a source and
 * then inserts, at pos1, the text that was passed. As a side effect it
 * "invalidates" that portion of the displayed text (if any).
 *
 * NOTE: It is illegal to call this routine unless there is a valid line table!
 */

int
_XawTextReplace (TextWidget ctx, XawTextPosition pos1, XawTextPosition pos2,
                 XawTextBlock *text)
{
  int i, line1, delta, error;
  XawTextPosition updateFrom, updateTo;
  Widget src = ctx->text.source;
  XawTextEditType edit_mode;
  Arg args[1];
  Boolean tmp = ctx->text.update_disabled;

  ctx->text.update_disabled = True; /* No redisplay during replacement. */

/*
 * The insertPos may not always be set to the right spot in XawtextAppend
 */

  XtSetArg(args[0], XtNeditType, &edit_mode);
  XtGetValues(src, args, ONE);

  if ((pos1 == ctx->text.insertPos) && (edit_mode == XawtextAppend)) {
    ctx->text.insertPos = ctx->text.lastPos;
    pos2 = SrcScan(src, ctx->text.insertPos, XawstPositions, XawsdRight,
		   (int)(ctx->text.insertPos - pos1), (Boolean)TRUE);
    pos1 = ctx->text.insertPos;
    if ( (pos1 == pos2) && (text->length == 0) ) {
      ctx->text.update_disabled = FALSE; /* rearm redisplay. */
      return( XawEditError );
    }
  }

  updateFrom = SrcScan(src, pos1, XawstWhiteSpace, XawsdLeft, 1, FALSE);
  updateFrom = Max(updateFrom, ctx->text.lt.top);

  line1 = LineForPosition(ctx, updateFrom);
  if ( (error = SrcReplace(src, pos1, pos2, text)) != 0) {
    ctx->text.update_disabled = tmp; /* restore redisplay */
    return(error);
  }

  XawTextUnsetSelection((Widget)ctx);

  ctx->text.lastPos = GETLASTPOS;
  if (ctx->text.lt.top >= ctx->text.lastPos) {
    _XawTextBuildLineTable(ctx, ctx->text.lastPos, FALSE);
    ClearWindow( (Widget) ctx);
    ctx->text.update_disabled = tmp; /* restore redisplay */
    return(0);			/* Things are fine. */
  }

  ctx->text.single_char = (text->length <= 1 && pos2 - pos1 <= 1);

  delta = text->length - (pos2 - pos1);

  if (delta < ctx->text.lastPos) {
    for (pos2 += delta, i = 0; i < ctx->text.numranges; i++) {
      if (ctx->text.updateFrom[i] > pos1)
	ctx->text.updateFrom[i] += delta;
      if (ctx->text.updateTo[i] >= pos1)
	ctx->text.updateTo[i] += delta;
    }
  }

  /*
   * fixup all current line table entries to reflect edit.
   * %%% it is not legal to do arithmetic on positions.
   * using Scan would be more proper.
   */
  if (delta != 0) {
    XawTextLineTableEntry *lineP;
    i = LineForPosition(ctx, pos1) + 1;
    for (lineP = ctx->text.lt.info + i; i <= ctx->text.lt.lines; i++, lineP++)
      lineP->position += delta;
  }

  /*
   * Now process the line table and fixup in case edits caused changes in
   * line breaks.  If we are breaking on word boundaries, this code checks
   * for moving words to and from lines.
   */
  if (IsPositionVisible(ctx, updateFrom)) {
    // updateFrom is the start of the word that pos1 was in.
    // line1 is the original line of updateFrom.
    // Because this line table rebuild is starting at the beginning of the
    // original line, it will never unwrap a shortened word back to the
    // previous line.  But scroll down and come back, and you find that it
    // happened while you weren't looking.
    updateTo = _BuildLineTable(ctx, ctx->text.lt.info[line1].position, pos1,
      line1);
    // If updateFrom got wrapped to the next line, the end of the previous
    // line still needs to be cleared.
    const int line2 = LineForPosition(ctx, updateFrom);
    if (line1 < line2)
      updateFrom = SrcScan(src, ctx->text.lt.info[line2].position,
	XawstPositions, XawsdLeft, 1, True);
    _XawTextNeedsUpdating(ctx, updateFrom, updateTo);
  }

  ctx->text.update_disabled = tmp; /* restore redisplay */
  return(0);			/* Things are fine. */
}

/*
 * This routine will display text between two arbitrary source positions.
 * In the event that this span contains highlighted text for the selection,
 * only that portion will be displayed highlighted.
 *
 * NOTE: it is illegal to call this routine unless there is a valid line table!
 */

static void DisplayText (Widget w, XawTextPosition pos1, XawTextPosition pos2) {
  TextWidget ctx = (TextWidget)w;
  Position x, y;
  int line, i, lastPos = ctx->text.lastPos;
  XawTextPosition startPos, endPos;
  Boolean clear_eol, done_painting;
  const Position leftAdj = ctx->text.margins.left -
                           (Position)ctx->text.hscroll_offset,
	          bottom = ctx->core.height - ctx->text.margins.bottom;
  GC gc = ((TextSinkObject)ctx->text.sink)->text_sink.normal_GC; // yoink

  pos1 = (pos1 < ctx->text.lt.top) ? ctx->text.lt.top : pos1;
  pos2 = FindGoodPosition(ctx, pos2);
  if (pos1 >= pos2 ||
      !LineAndXYForPosition(ctx, pos1, &line, &x, &y) ||
      y >= bottom)
    return; /* line not visible or pos1 >= pos2 */

  for (startPos = pos1, i = line; IsValidLine(ctx, i) &&
	 i < ctx->text.lt.lines; ++i) {

    if ((endPos = ctx->text.lt.info[i + 1].position) > pos2) {
      // Our stopping point is somewhere in the current line.
      // clear_eol only if the stopping point is end of text.
      clear_eol = ((endPos = pos2) >= lastPos);
      done_painting = True;
    } else {
      // This is not the last line.  clear_eol yes, done no.
      clear_eol = True;
      done_painting = False;
    }

    if (endPos > startPos) {
      // text.s is a selection
      if (startPos >= ctx->text.s.right || endPos <= ctx->text.s.left)
	// All non-highlighted
	XawTextSinkDisplayText(ctx->text.sink, x, y, startPos, endPos, FALSE);
      else if (startPos >= ctx->text.s.left && endPos <= ctx->text.s.right)
	// All highlighted
	XawTextSinkDisplayText(ctx->text.sink, x, y, startPos, endPos, TRUE);
      else {
	// Separate the highlighted from the non-highlighted and recurse
	DisplayText(w, startPos, ctx->text.s.left);
	DisplayText(w, Max(startPos, ctx->text.s.left),
		    Min(endPos, ctx->text.s.right));
	DisplayText(w, ctx->text.s.right, endPos);
      }
    }

    Position endx = (Position)ctx->text.lt.info[i].textWidth + leftAdj,
            margx = (Position)ctx->core.width - ctx->text.margins.right;
    Position y2 = ctx->text.lt.info[i + 1].y;
    if (y2 > bottom) y2 = bottom;
    Dimension height = y2 - y;
    assert(height > 0);

    // Optimized drawing/clearing of overflow marks had too many modes of
    // failure.  Just fix them every time a line is touched.
    if (ctx->text.res_margins.right > 0) {
      if (endx > margx)
	XFillRectangle(XtDisplay(ctx), XtWindow(ctx), gc, margx, y,
	  ctx->text.res_margins.right, height);
      else
	SinkClearToBG(ctx->text.sink, margx, y, ctx->text.res_margins.right,
	  height);
    }

    if (clear_eol) {
      if (endx < ctx->text.margins.left)
	endx = ctx->text.margins.left;
      if (endx < margx)
	SinkClearToBG(ctx->text.sink, endx, y, margx - endx, height);

      /*
       * We only get here if single character is true, and we need
       * to clear to the end of the screen.  We know that since there
       * was only one character deleted that this is the same
       * as clearing an extra line, so we do this, and are done.
       *
       * This a performance hack, and a pretty gross one, but it works.
       *
       * Chris Peterson 11/13/89.
       */
      if (done_painting) {
	y = ctx->text.lt.info[i + 1].y;
	if (y < bottom) {
	  if (i+2 <= ctx->text.lt.lines) {
	    y2 = ctx->text.lt.info[i + 2].y;
	    if (y2 > bottom) y2 = bottom;
	  } else y2 = bottom;
	  height = y2 - y;
	  Dimension clearWidth = w->core.width - HMargins(ctx);
	  if (ctx->text.res_margins.right > 0)
	    clearWidth += ctx->text.res_margins.right;
	  SinkClearToBG(ctx->text.sink, ctx->text.margins.left, y,
	    clearWidth, height);
	}
	break; /* set single_char to False and return. */
      }
    }

    y = ctx->text.lt.info[i + 1].y;
    if (done_painting || y >= (int)bottom)
      break;
    startPos = endPos;
    x = leftAdj;
  }
  ctx->text.single_char = False;
}

/*
 * This routine implements multi-click selection in a hardwired manner.
 * It supports multi-click entity cycling (char, word, line, file) and mouse
 * motion adjustment of the selected entity (i.e. select a word then, with
 * button still down, adjust which word you really meant by moving the mouse).
 * [NOTE: This routine is to be replaced by a set of procedures that
 * will allows clients to implements a wide class of draw through and
 * multi-click selection user interfaces.]
 */

static void
DoSelection (TextWidget ctx, XawTextPosition pos, Time time, Boolean motion)
{
  XawTextPosition newLeft, newRight;
  XawTextSelectType newType, *sarray;
  Widget src = ctx->text.source;

  if (motion)
    newType = ctx->text.s.type;
  else {
    if ( (labs((long) time - (long) ctx->text.lasttime) < MULTI_CLICK_TIME) &&
	 ((pos >= ctx->text.s.left) && (pos <= ctx->text.s.right))) {
      sarray = ctx->text.sarray;
      for (;*sarray != XawselectNull && *sarray != ctx->text.s.type; sarray++);

      if (*sarray == XawselectNull)
	newType = *(ctx->text.sarray);
      else {
	newType = *(sarray + 1);
	if (newType == XawselectNull)
	  newType = *(ctx->text.sarray);
      }
    }
    else 			                      /* single-click event */
      newType = *(ctx->text.sarray);

    ctx->text.lasttime = time;
  }
  switch (newType) {
  case XawselectPosition:
    newLeft = newRight = pos;
    break;
  case XawselectChar:
    newLeft = pos;
    newRight = SrcScan(src, pos, XawstPositions, XawsdRight, 1, FALSE);
    break;
  case XawselectWord:
  case XawselectParagraph:
    {
      XawTextScanType stype;

      if (newType == XawselectWord)
        stype = XawstWhiteSpace;
      else
	stype = XawstParagraph;

      /*
       * Somewhat complicated, but basically I treat the space between
       * two objects as another object.  The object that I am currently
       * in then becomes the end of the selection.
       *
       * Chris Peterson - 4/19/90.
       */

      newRight = SrcScan(ctx->text.source, pos, stype, XawsdRight, 1, FALSE);
      newRight =SrcScan(ctx->text.source, newRight,stype,XawsdLeft,1, FALSE);

      if (pos != newRight)
	newLeft = SrcScan(ctx->text.source, pos, stype, XawsdLeft, 1, FALSE);
      else
	newLeft = pos;

      newLeft =SrcScan(ctx->text.source, newLeft, stype, XawsdRight,1,FALSE);

      if (newLeft > newRight) {
	  XawTextPosition temp = newLeft;
	  newLeft = newRight;
	  newRight = temp;
      }
    }
    break;
  case XawselectLine:
    newLeft = SrcScan(src, pos, XawstEOL, XawsdLeft, 1, FALSE);
    newRight = SrcScan(src, pos, XawstEOL, XawsdRight, 1, FALSE);
    break;
  case XawselectAll:
    newLeft = SrcScan(src, pos, XawstAll, XawsdLeft, 1, FALSE);
    newRight = SrcScan(src, pos, XawstAll, XawsdRight, 1, FALSE);
    break;
  default:
    XtAppWarning(XtWidgetToApplicationContext((Widget) ctx),
	       "Text Widget: empty selection array.");
    return;
  }

  if ( (newLeft != ctx->text.s.left) || (newRight != ctx->text.s.right)
      || (newType != ctx->text.s.type)) {
    ModifySelection(ctx, newLeft, newRight);
    if (pos - ctx->text.s.left < ctx->text.s.right - pos)
      ctx->text.insertPos = newLeft;
    else
      ctx->text.insertPos = newRight;
    ctx->text.s.type = newType;
  }
  if (!motion) { /* setup so we can freely mix select extend calls*/
    ctx->text.origSel.type = ctx->text.s.type;
    ctx->text.origSel.left = ctx->text.s.left;
    ctx->text.origSel.right = ctx->text.s.right;

    if (pos >= ctx->text.s.left + ((ctx->text.s.right - ctx->text.s.left) / 2))
      ctx->text.extendDir = XawsdRight;
    else
      ctx->text.extendDir = XawsdLeft;
  }
}

/*
 * This routine implements extension of the currently selected text in
 * the "current" mode (i.e. char word, line, etc.). It worries about
 * extending from either end of the selection and handles the case when you
 * cross through the "center" of the current selection (e.g. switch which
 * end you are extending!).
 */

static void
ExtendSelection (TextWidget ctx, XawTextPosition pos, Boolean motion)
{
  XawTextScanDirection dir;

  if (!motion) {		/* setup for extending selection */
    if (ctx->text.s.left == ctx->text.s.right) /* no current selection. */
      ctx->text.s.left = ctx->text.s.right = ctx->text.insertPos;
    else {
      ctx->text.origSel.left = ctx->text.s.left;
      ctx->text.origSel.right = ctx->text.s.right;
    }

    ctx->text.origSel.type = ctx->text.s.type;

    if (pos >= ctx->text.s.left + ((ctx->text.s.right - ctx->text.s.left) / 2))
	ctx->text.extendDir = XawsdRight;
    else
	ctx->text.extendDir = XawsdLeft;
  }
  else /* check for change in extend direction */
    if ((ctx->text.extendDir == XawsdRight && pos <= ctx->text.origSel.left) ||
	(ctx->text.extendDir == XawsdLeft && pos >= ctx->text.origSel.right)) {
      ctx->text.extendDir = (ctx->text.extendDir == XawsdRight) ?
	                                            XawsdLeft : XawsdRight;
      ModifySelection(ctx, ctx->text.origSel.left, ctx->text.origSel.right);
    }

  dir = ctx->text.extendDir;
  switch (ctx->text.s.type) {
  case XawselectWord:
  case XawselectParagraph:
    {
      XawTextPosition left_pos, right_pos;
      XawTextScanType stype;

      if (ctx->text.s.type == XawselectWord)
        stype = XawstWhiteSpace;
      else
	stype = XawstParagraph;

      /*
       * Somewhat complicated, but basically I treat the space between
       * two objects as another object.  The object that I am currently
       * in then becomes the end of the selection.
       *
       * Chris Peterson - 4/19/90.
       */

      right_pos = SrcScan(ctx->text.source, pos, stype, XawsdRight, 1, FALSE);
      right_pos =SrcScan(ctx->text.source, right_pos,stype,XawsdLeft,1, FALSE);

      if (pos != right_pos)
	left_pos = SrcScan(ctx->text.source, pos, stype, XawsdLeft, 1, FALSE);
      else
	left_pos = pos;

      left_pos =SrcScan(ctx->text.source, left_pos, stype, XawsdRight,1,FALSE);

      if (dir == XawsdLeft)
	pos = Min(left_pos, right_pos);
      else /* dir == XawsdRight */
	pos = Max(left_pos, right_pos);
    }
    break;
  case XawselectLine:
    pos = SrcScan(ctx->text.source, pos, XawstEOL, dir, 1, dir == XawsdRight);
    break;
  case XawselectAll:
    pos = ctx->text.insertPos;
  case XawselectPosition:	/* fall through. */
  default:
    break;
  }

  if (dir == XawsdRight)
    ModifySelection(ctx, ctx->text.s.left, pos);
  else
    ModifySelection(ctx, pos, ctx->text.s.right);

  ctx->text.insertPos = pos;
}

/*
 * Clear the window to background color.
 */

static void ClearWindow (Widget w) {
  TextWidget ctx = (TextWidget)w;
  assert(ctx->text.old_insert >= 0); // Not outside a transaction
  int s = ctx->threeD.shadow_width;
  if (XtIsRealized(w)) {
    // This is clearing everything except the shadows.
    // Scrollbars gone.
    SinkClearToBG(ctx->text.sink,
		  (Position) s, (Position) s,
		  w->core.width - 2 * s, w->core.height - 2 * s);
  }
}

/*	Function Name: _XawTextClearAndCenterDisplay
 *	Description: Redraws the display with the cursor in insert point
 *                   centered vertically.
 *	Arguments: ctx - the text widget.
 *	Returns: none.
 */

void _XawTextClearAndCenterDisplay(TextWidget ctx) {
  int insert_line = LineForPosition(ctx, ctx->text.insertPos);
  int scroll_by = insert_line - ctx->text.lt.lines/2;
  _XawTextVScroll(ctx, scroll_by);
  DisplayTextWindow( (Widget) ctx);
}

/*
 * Internal redisplay entire window.
 * Legal to call only if widget is realized.
 */

static void DisplayTextWindow (Widget w) {
  TextWidget ctx = (TextWidget)w;
  assert(ctx->text.old_insert >= 0); // Not outside a transaction
  ClearWindow(w);
  _XawTextBuildLineTable(ctx, ctx->text.lt.top, FALSE);
  _XawTextNeedsUpdating(ctx, zeroPosition, ctx->text.lastPos);
  _XawTextSetScrollBars(ctx);
}

/*
 * This routine checks to see if the window should be resized (grown or
 * shrunk) when text to be painted overflows to the right or
 * the bottom of the window. It is used by the keyboard input routine.
 */

void _XawTextCheckResize (TextWidget ctx) {
  Widget w = (Widget) ctx;
  int line = 0, old_height;
  XtWidgetGeometry rbox, return_geom;
  const Position leftAdj = ctx->text.margins.left -
                           (Position)ctx->text.hscroll_offset;

  if ( (ctx->text.resize == XawtextResizeWidth) ||
       (ctx->text.resize == XawtextResizeBoth) ) {
    XawTextLineTableEntry *lt;
    rbox.width = 0;
    for (lt = ctx->text.lt.info;
	 IsValidLine(ctx, line) && (line < ctx->text.lt.lines);
	 line++, lt++) {
      if ((Position)lt->textWidth + leftAdj > rbox.width)
	rbox.width = lt->textWidth + leftAdj;
    }

    rbox.width += ctx->text.margins.right;
    if (rbox.width > ctx->core.width) { /* Only get wider. */
      rbox.request_mode = CWWidth;
      if (XtMakeGeometryRequest(w, &rbox, &return_geom) == XtGeometryAlmost)
	(void) XtMakeGeometryRequest(w, &return_geom, (XtWidgetGeometry*) NULL);
    }
  }

  if ( !((ctx->text.resize == XawtextResizeHeight) ||
	 (ctx->text.resize == XawtextResizeBoth)) )
      return;

  if (IsPositionVisible(ctx, ctx->text.lastPos))
    line = LineForPosition(ctx, ctx->text.lastPos);
  else
    line = ctx->text.lt.lines;

  if ( (line + 1) == ctx->text.lt.lines ) return;

  old_height = ctx->core.height;
  rbox.request_mode = CWHeight;
  rbox.height = XawTextSinkMaxHeight(ctx->text.sink, line + 1) + VMargins(ctx);

  if ((int)rbox.height < old_height) return; /* It will only get taller. */

  if (XtMakeGeometryRequest(w, &rbox, &return_geom) == XtGeometryAlmost)
    if (XtMakeGeometryRequest(w, &return_geom, (XtWidgetGeometry*)NULL) != XtGeometryYes)
      return;

  _XawTextBuildLineTable(ctx, ctx->text.lt.top, TRUE);
}

/*
 * Converts (params, num_params) to a list of atoms & caches the
 * list in the TextWidget instance.
 */

Atom*
_XawTextSelectionList(TextWidget ctx, String *list, Cardinal nelems)
{
  Atom * sel = ctx->text.s.selections;
  Display *dpy = XtDisplay((Widget) ctx);

  if (nelems > ctx->text.s.array_size) {
    sel = (Atom *) XtRealloc((char *) sel, sizeof(Atom) * nelems);
    ctx->text.s.array_size = nelems;
    ctx->text.s.selections = sel;
  }
  XInternAtoms(dpy, (char **)list, nelems, False, sel);

  ctx->text.s.atom_count = nelems;
  return ctx->text.s.selections;
}

/*	Function Name: SetSelection
 *	Description: Sets the current selection.
 *	Arguments: ctx - the text widget.
 *                 defaultSel - the default selection.
 *                 l, r - the left and right ends of the selection.
 *                 list, nelems - the selection list (as strings).
 *	Returns: none.
 *
 *  NOTE: if (ctx->text.s.left >= ctx->text.s.right) then the selection
 *        is unset.
 */

void
_XawTextSetSelection(TextWidget ctx, XawTextPosition l, XawTextPosition r,
                     String *list, Cardinal nelems)
{
  if (nelems == 1 && !strcmp (list[0], "none"))
    return;
  if (nelems == 0) {
    static String defaultSel = "PRIMARY";
    list = &defaultSel;
    nelems = 1;
  }
  _SetSelection(ctx, l, r, _XawTextSelectionList(ctx, list, nelems), nelems);
}


/*	Function Name: ModifySelection
 *	Description: Modifies the current selection.
 *	Arguments: ctx - the text widget.
 *                 left, right - the left and right ends of the selection.
 *	Returns: none.
 *
 *  NOTE: if (ctx->text.s.left >= ctx->text.s.right) then the selection
 *        is unset.
 */

static void
ModifySelection(TextWidget ctx, XawTextPosition left, XawTextPosition right)
{
  if (left == right)
    ctx->text.insertPos = left;
  _SetSelection( ctx, left, right, (Atom*) NULL, ZERO );
}

/*
 * This routine is used to perform various selection functions. The goal is
 * to be able to specify all the more popular forms of draw-through and
 * multi-click selection user interfaces from the outside.
 */

void
_XawTextAlterSelection (TextWidget ctx, XawTextSelectionMode mode,
                        XawTextSelectionAction action, String *params, Cardinal *num_params)
{
  XawTextPosition position;
  Boolean flag;

/*
 * This flag is used by TextPop.c:DoReplace() to determine if the selection
 * is okay to use, or if it has been modified.
 */

  if (ctx->text.search != NULL)
    ctx->text.search->selection_changed = TRUE;

  position = PositionForXY(ctx, (int)ctx->text.ev_x, (int)ctx->text.ev_y, NULL);

  flag = (action != XawactionStart);
  if (mode == XawsmTextSelect)
    DoSelection(ctx, position, ctx->text.time, flag);
  else			/* mode == XawsmTextExtend */
    ExtendSelection(ctx, position, flag);

  if (action == XawactionEnd)
    _XawTextSetSelection(ctx, ctx->text.s.left, ctx->text.s.right,
			 params, *num_params);
}

/*	Function Name: UpdateTextInRectangle.
 *	Description: Updates the text in a rectangle.
 *	Arguments: ctx - the text widget.
 *                 rect - the rectangle to update.
 *	Returns: none.
 */

static void
UpdateTextInRectangle(TextWidget ctx, XRectangle * rect)
{
  XawTextLineTableEntry *info = ctx->text.lt.info;
  int line, x = rect->x, y = rect->y;
  int right = rect->width + x, bottom = rect->height + y;

  for (line = 0;( (line < ctx->text.lt.lines) &&
		 IsValidLine(ctx, line) && (info->y < bottom)); line++, info++)
    if ( (info + 1)->y >= y )
      UpdateTextInLine(ctx, line, x, right);
}

/*
 * This routine processes all "expose region" XEvents.  In general, its job
 * is to do the minimum sufficient repaint.
 */

static void ProcessExposeRegion (Widget w, XEvent *event, Region region) {
  TextWidget ctx = (TextWidget)w;
  XRectangle expose, cursor;
  Boolean need_to_draw;

  if (event->type == Expose) {
    expose.x = event->xexpose.x;
    expose.y = event->xexpose.y;
    expose.width = event->xexpose.width;
    expose.height = event->xexpose.height;
  }
  else if (event->type == GraphicsExpose) {
    expose.x = event->xgraphicsexpose.x;
    expose.y = event->xgraphicsexpose.y;
    expose.width = event->xgraphicsexpose.width;
    expose.height = event->xgraphicsexpose.height;
  }
  else { /* No Expose */
    PopCopyQueue(ctx);
    return;			/* no more processing necessary. */
  }

  need_to_draw = TranslateExposeRegion(ctx, &expose);
  if (event->type == GraphicsExpose && event->xgraphicsexpose.count == 0)
    PopCopyQueue(ctx);

  if (!need_to_draw)
    return;			/* don't draw if we don't need to. */

  // - If the cursor was off or is outside of the exposed region, nothing
  //   needs doing.
  // - If the cursor was on and is inside of the exposed region, it is now
  //   off.  The state must be fixed.
  // - If the cursor was on and otherwise overlaps the exposed region, clear
  //   the site and redraw the text therein.
  Boolean worstcase = False;
  TextSinkObject sink = (TextSinkObject)ctx->text.sink;
  if (sink->text_sink.laststate == XawisOn) {
    XawTextSinkGetCursorBounds((Widget)sink, &cursor);
    const int8_t situation = Xaw3dXftCompareRectangles(&cursor, &expose);
    switch (situation) {
    case 0: // Cursor crosses the expose boundary
    case 2: // Expose area is fully contained in the cursor
      worstcase = True;
      // Fall through because there's no point in having PrepareToUpdate
      // toggle the cursor.
    case 1: // Cursor is fully contained in the expose area
    case 3: // Or they're the same
      sink->text_sink.laststate = XawisOff;
    }
  }

  _XawTextPrepareToUpdate(ctx);
  UpdateTextInRectangle(ctx, &expose);
  if (worstcase) {
    SinkClearToBG((Widget)sink, cursor.x, cursor.y, cursor.width,
      cursor.height);
    UpdateTextInRectangle(ctx, &cursor);
  }
  // Draw the shadows, which can be overlapped by the cursor if margins are
  // zero.  The vbar stays on top of the cursor.
  TextWidgetClass twclass = (TextWidgetClass)XtClass(ctx);
  (*twclass->threeD_class.shadowdraw)(w, event, region, ctx->threeD.relief,
    True);
  _XawTextExecuteUpdate(ctx);
}

/*
 * This routine does all setup required to synchronize batched screen updates
 */

void _XawTextPrepareToUpdate (TextWidget ctx) {
  // Every attempt at a nested transaction is a fault.
  assert(ctx->text.old_insert < 0);
  InsertCursor((Widget)ctx, XawisOff);
  ctx->text.numranges = 0;
  ctx->text.showposition = False;
  ctx->text.old_insert = ctx->text.insertPos;
}

/*
 * This is a private utility routine used by _XawTextExecuteUpdate. It
 * processes all the outstanding update requests and merges update
 * ranges where possible.
 */

static void FlushUpdate (TextWidget ctx) {
  int i, w;
  XawTextPosition updateFrom, updateTo;
  if (!XtIsRealized((Widget)ctx)) {
    ctx->text.numranges = 0;
    return;
  }
  while (ctx->text.numranges > 0) {
    updateFrom = ctx->text.updateFrom[0];
    w = 0;
    for (i = 1 ; i < ctx->text.numranges ; i++) {
      if (ctx->text.updateFrom[i] < updateFrom) {
	updateFrom = ctx->text.updateFrom[i];
	w = i;
      }
    }
    updateTo = ctx->text.updateTo[w];
    ctx->text.numranges--;
    ctx->text.updateFrom[w] = ctx->text.updateFrom[ctx->text.numranges];
    ctx->text.updateTo[w] = ctx->text.updateTo[ctx->text.numranges];
    for (i = ctx->text.numranges - 1 ; i >= 0 ; i--) {
      while (ctx->text.updateFrom[i] <= updateTo && i < ctx->text.numranges) {
	updateTo = ctx->text.updateTo[i];
	ctx->text.numranges--;
	ctx->text.updateFrom[i] = ctx->text.updateFrom[ctx->text.numranges];
	ctx->text.updateTo[i] = ctx->text.updateTo[ctx->text.numranges];
      }
    }
    DisplayText((Widget)ctx, updateFrom, updateTo);
  }
}

/*
 * This is a private utility routine used by _XawTextExecuteUpdate. This
 * routine worries about edits causing new data or the insertion point becoming
 * invisible (off the screen, or under the horiz. scrollbar). Currently
 * it always makes it visible by scrolling. It probably needs
 * generalization to allow more options.
 */

void _XawTextShowPosition (TextWidget ctx) {
  int lines;
  XawTextPosition max_pos, top;
  Widget src = ctx->text.source;
  XawTextLineTableEntry *lt = ctx->text.lt.info;

  if (!XtIsRealized((Widget)ctx) ||
      ctx->text.lt.lines <= 0 ||
      ctx->core.height < VMargins(ctx))
    return;

  // Count the number of fully visible lines.  The cursor won't show if the
  // bottom of the line is cropped.
  const Position bottom = ctx->core.height - ctx->text.margins.bottom;
  for (lines = ctx->text.lt.lines; lines > 0 && lt[lines].y > bottom;
       --lines);
  max_pos = SrcScan(src, lt[lines].position, XawstPositions, XawsdLeft, 1,
    True);

  if (ctx->text.insertPos >= ctx->text.lt.top &&
      ctx->text.insertPos <= max_pos)
    return;

  XawTextPosition first = ctx->text.lt.top;
  Boolean no_scroll = False;

  if (ctx->text.insertPos < first) {
    /* We need to move up in the document. */

    /* In this direction, _XawTextVScroll moves by LFs; it is oblivious to
       wrapping.  This code is not guaranteed to make the insertPos visible
       if a single wrapped LF-delimited line fills the entire window. */

    // New top = start of LF-delimited line that contains insertPos.
    top = SrcScan(src, ctx->text.insertPos, XawstEOL, XawsdLeft, 1, False);

    // Count LFs back from the current top of the line table till we get to
    // the new top.
    int number = 0;
    while (first > top && -number < lines) {
      first = SrcScan(src, first, XawstEOL, XawsdLeft, 1, True);
      --number;
    }

    if (first <= top) {
      // first is positioned to the left of a LF or is at position 0.
      if (first < top) // insertPos was in the following line.
	++number;
      lines = number;
      // We already established that the cursor is not visible.  An answer of
      // 0 lines at this point, therefore, is bogus (except in the broken
      // case where a single wrapped LF-delimited line fills the entire
      // window).
      if (lines > -1) lines = -1;
    } else
      no_scroll = True;

  } else {
    /* We need to move down in the document. */

    // LineForPosition returns ctx->text.lt.lines when the position is not
    // found.
    const Cardinal lineForInsertPos = LineForPosition(ctx,
      ctx->text.insertPos);
    if (lineForInsertPos < ctx->text.lt.lines) {
      // Best case:  insertPos is in our table (probably in the extra half
      // line at the bottom).
      const Cardinal lineForMaxPos = LineForPosition(ctx, max_pos);
      lines = lineForInsertPos - lineForMaxPos;
      assert(lines > 0);

    // The following condition is duplicated from _BuildLineTable
    // (circumstances under which lines are not wrapped).
    } else if (ctx->text.wrap == XawtextWrapNever ||
	       ctx->text.resize == XawtextResizeWidth ||
	       ctx->text.resize == XawtextResizeBoth) {
      // Normal case:  in the absence of wrapping, we can figure out the
      // number of lines to scroll by counting newlines backward from
      // insertPos and making that the new top.
      top = SrcScan(src, ctx->text.insertPos, XawstEOL, XawsdLeft, lines,
	False);
      if (top < max_pos) {
	lines = LineForPosition(ctx, top);
	// We already established that the cursor is not visible.  An answer
	// of 0 lines at this point, therefore, is bogus.
	if (lines < 1) lines = 1;
      } else // insertPos is too far down.  Jump to the new top.
	no_scroll = True;

    } else {
      // Worst case:  we need to duplicate the line wrapping that
      // _BuildLineTable will do to figure out how many lines to scroll.
      if (lines > 0) {
	// Copying from _BuildLineTable:  seems like 0 width can't end well.
	const int width = Max(0, (int)ctx->core.width -
	                         (int)HMarginsOffset(ctx));
	// Start with the last fully visible line.
	XawTextPosition linePos = lt[lines - 1].position;
	Cardinal addLines;
	for (addLines = 0; addLines < lines; ++addLines) {
	  int ignored_width;
	  XawTextSinkFindPosition(ctx->text.sink, linePos,
	    ctx->text.margins.left, width, ctx->text.wrap == XawtextWrapWord,
	    &linePos, &ignored_width, NULL);
	  if (linePos > ctx->text.insertPos)
	    break;
	  if (linePos >= ctx->text.lastPos) {
	    ++addLines;
	    break;
	  }
	}
	if (addLines < lines)
	  lines = addLines;
	else {
	  // We still don't have an answer.  The following heuristic may fail
	  // if a single wrapped LF-delimited line fills the entire window.
	  top = SrcScan(src, ctx->text.insertPos, XawstEOL, XawsdLeft, 1,
	    False);
	  if (top == ctx->text.insertPos)
	    top = SrcScan(src, ctx->text.insertPos, XawstEOL, XawsdLeft, 2,
	      False);
	  no_scroll = True;
	}
      } else {
	// There are 0 fully visible lines.
	top = ctx->text.insertPos;
	no_scroll = True;
      }
    }
  }

  if (no_scroll) {
    _XawTextBuildLineTable(ctx, top, False);
    DisplayTextWindow((Widget)ctx);
  } else
    _XawTextVScroll(ctx, lines);

  _XawTextSetScrollBars(ctx);
}

/*
 * This routine causes all batched screen updates to be performed
 */

void _XawTextExecuteUpdate (TextWidget ctx) {
  // Every attempt at a nested transaction is a fault.
  assert(ctx->text.old_insert >= 0);
  if (!ctx->text.update_disabled) {
    if (ctx->text.old_insert != ctx->text.insertPos ||
        ctx->text.showposition)
      _XawTextShowPosition(ctx);
    FlushUpdate(ctx);
    InsertCursor((Widget)ctx, XawisOn);
  }
  ctx->text.old_insert = -1;
}

static void TextDestroy (Widget w) {
  TextWidget ctx = (TextWidget)w;

  DestroyHScrollBar(ctx);
  DestroyVScrollBar(ctx);

  XtFree((char *)ctx->text.s.selections);
  XtFree((char *)ctx->text.lt.info);
  XtFree((char *)ctx->text.search);
  XtFree((char *)ctx->text.updateFrom);
  XtFree((char *)ctx->text.updateTo);
  XtReleaseGC(w, ctx->text.CopyGC);
}

/*
 * by the time we are managed (and get this far) we had better
 * have both a source and a sink
 */

static void Resize (Widget w) {
  TextWidget ctx = (TextWidget) w;
  PositionVScrollBar(ctx);
  PositionHScrollBar(ctx);
  _XawTextBuildLineTable(ctx, ctx->text.lt.top, TRUE);
  _XawTextSetScrollBars(ctx);
}

static Boolean SetValues (Widget current, Widget request, Widget new,
ArgList args, Cardinal *num_args) {
  TextWidget oldtw = (TextWidget)current,
             newtw = (TextWidget)new;
  Boolean    redisplay = False,
         display_caret = newtw->text.display_caret;

  newtw->text.display_caret = oldtw->text.display_caret;
  _XawTextPrepareToUpdate(newtw);
  newtw->text.display_caret = display_caret;

  // Add or remove scrollbars.  There is some catch-22 with recomputed
  // margins below.
  if (oldtw->text.scroll_vert != newtw->text.scroll_vert) {
    if (newtw->text.scroll_vert == XawtextScrollNever)
      DestroyVScrollBar(newtw);
    else if (newtw->text.scroll_vert == XawtextScrollAlways)
      CreateVScrollBar(newtw);
    redisplay = True;
  }
  if (oldtw->text.scroll_horiz != newtw->text.scroll_horiz) {
    if (newtw->text.scroll_horiz == XawtextScrollNever)
      DestroyHScrollBar(newtw);
    else if (newtw->text.scroll_horiz == XawtextScrollAlways)
      CreateHScrollBar(newtw);
    redisplay = True;
  }

  // Recompute adjusted margins when necessary.
  if (oldtw->threeD.shadow_width != newtw->threeD.shadow_width ||
      oldtw->text.res_margins.left != newtw->text.res_margins.left ||
      oldtw->text.res_margins.right != newtw->text.res_margins.right ||
      oldtw->text.res_margins.top != newtw->text.res_margins.top ||
      oldtw->text.res_margins.bottom != newtw->text.res_margins.bottom ||
      oldtw->text.useright != newtw->text.useright) {
    const Dimension s = newtw->threeD.shadow_width;
    newtw->text.margins.left = newtw->text.res_margins.left + s;
    newtw->text.margins.right = newtw->text.res_margins.right + s;
    newtw->text.margins.top = newtw->text.res_margins.top + s;
    newtw->text.margins.bottom = newtw->text.res_margins.bottom + s;
    if (newtw->text.hbar)
      newtw->text.margins.bottom += ScrollbarHeight(newtw->text.hbar);
    if (newtw->text.vbar) {
      if (newtw->text.useright)
	newtw->text.margins.right += ScrollbarWidth(newtw->text.vbar);
      else
	newtw->text.margins.left += ScrollbarWidth(newtw->text.vbar);
    }
    redisplay = True;
  }

  if (oldtw->text.source != newtw->text.source)
    XawTextSetSource((Widget)newtw, newtw->text.source, newtw->text.lt.top);

  // Propagate changes to source and sink
  newtw->text.redisplay_needed = False;
  XtSetValues((Widget)newtw->text.source, args, *num_args);
  XtSetValues((Widget)newtw->text.sink, args, *num_args);

  // The SetValues functions of the source and sink always return False, but
  // they set text.redisplay_needed, which triggers this.
  if (oldtw->text.wrap != newtw->text.wrap ||
      oldtw->text.lt.top != newtw->text.lt.top ||
      oldtw->text.sink != newtw->text.sink ||
      newtw->text.redisplay_needed)
    redisplay = True;

  // Propagate changes to scrollbars
  if (oldtw->text.mouseWheel != newtw->text.mouseWheel) {
    if (newtw->text.vbar)
      XtVaSetValues((Widget)newtw->text.vbar, XtNmouseWheel,
	newtw->text.mouseWheel, NULL);
    if (newtw->text.hbar)
      XtVaSetValues((Widget)newtw->text.hbar, XtNmouseWheel,
	newtw->text.mouseWheel, NULL);
  }
  if (newtw->text.vbar && redisplay)
    XtVaSetValues((Widget)newtw->text.vbar, XtNscrollIncrement,
      XawTextSinkMaxHeight(newtw->text.sink, 1), NULL);

  if (oldtw->text.insertPos != newtw->text.insertPos) {
    newtw->text.showposition = True;
    redisplay = True;
  }

  _XawTextExecuteUpdate(newtw);

  // I escalated this to Resize, making some less serious steps above
  // redundant, because the scrollbars need to be resized and repositioned
  // when the shadow width changes (which doesn't count as a "resize" as Xt
  // sees it).  Prepare/Execute happens again in some paths below Resize.
  if (redisplay)
    Resize(new);

  return redisplay;
}

/* invoked by the Simple widget's SetValues */
static Boolean
ChangeSensitive(Widget w)
{
    Arg args[1];
    TextWidget tw = (TextWidget) w;

    (*(&simpleClassRec)->simple_class.change_sensitive)(w);

    XtSetArg(args[0], XtNancestorSensitive,
	       (tw->core.ancestor_sensitive && tw->core.sensitive));
    if (tw->text.vbar)
	XtSetValues(tw->text.vbar, args, ONE);
    if (tw->text.hbar)
	XtSetValues(tw->text.hbar, args, ONE);
    return False;
}

/*	Function Name: GetValuesHook
 *	Description: This is a get values hook routine that gets the
 *                   values in the text source and sink.
 *	Arguments: w - the Text Widget.
 *                 args - the argument list.
 *                 num_args - the number of args.
 *	Returns: none.
 */

static void GetValuesHook (Widget w, ArgList args, Cardinal * num_args) {
  TextWidget tw = (TextWidget)w;
  if (tw->text.source)
    XtGetValues(tw->text.source, args, *num_args);
  if (tw->text.sink)
    XtGetValues(tw->text.sink, args, *num_args);
}

/*	Function Name: FindGoodPosition
 *	Description: Returns a valid position given any position
 *	Arguments: pos - any position.
 *	Returns: a position between (0 and lastPos);
 */

static XawTextPosition
FindGoodPosition(TextWidget ctx, XawTextPosition pos)
{
  if (pos < 0) return(0);
  return ( ((pos > ctx->text.lastPos) ? ctx->text.lastPos : pos) );
}

/************************************************************
 *
 * Routines for handling the copy area expose queue.
 *
 ************************************************************/

/*	Function Name: PushCopyQueue
 *	Description: Pushes a value onto the copy queue.
 *	Arguments: ctx - the text widget.
 *                 h, v - amount of offset in the horiz and vert directions.
 *	Returns: none
 */

static void
PushCopyQueue(TextWidget ctx, int h, int v)
{
    struct text_move * offsets = XtNew(struct text_move);

    offsets->h = h;
    offsets->v = v;
    offsets->next = NULL;

    if (ctx->text.copy_area_offsets == NULL)
	ctx->text.copy_area_offsets = offsets;
    else {
	struct text_move * end = ctx->text.copy_area_offsets;
	for ( ; end->next != NULL; end = end->next) {}
	end->next = offsets;
    }
}

/*	Function Name: PopCopyQueue
 *	Description: Pops the top value off of the copy queue.
 *	Arguments: ctx - the text widget.
 *	Returns: none.
 */

static void
PopCopyQueue(TextWidget ctx)
{
    struct text_move * offsets = ctx->text.copy_area_offsets;

    if (offsets == NULL)
	(void) printf( "Xaw Text widget %s: empty copy queue\n",
		       XtName( (Widget) ctx ) );
    else {
	ctx->text.copy_area_offsets = offsets->next;
	XtFree((char *) offsets);	/* free what you allocate. */
    }
}

/*	Function Name:  TranslateExposeRegion
 *	Description: Translates the expose that came into
 *                   the coordinates that now exist in the Text widget.
 *	Arguments: ctx - the text widget.
 *                 expose - a Rectangle, who's region currently
 *                          contains the expose event location.
 *                          this region will be returned containing
 *                          the new rectangle.
 *	Returns: True if there is drawing that needs to be done.
 */

static Boolean
TranslateExposeRegion(TextWidget ctx, XRectangle *expose)
{
    struct text_move * offsets = ctx->text.copy_area_offsets;
    int value;
    int x, y, width, height;

    /*
     * Skip over the first one, this has already been taken into account.
     */

    if (!offsets || !(offsets = offsets->next))
	return(TRUE);

    x = expose->x;
    y = expose->y;
    width = expose->width;
    height = expose->height;

    while (offsets) {
	x += offsets->h;
	y += offsets->v;
	offsets = offsets->next;
    }

    /*
     * remove that area of the region that is now outside the window.
     */

    if (y < 0) {
	height += y;
	y = 0;
    }

    value = y + height - ctx->core.height;
    if (value > 0)
	height -= value;

    if (height <= 0)
	return(FALSE);		/* no need to draw outside the window. */

    /*
     * and now in the horiz direction...
     */

    if (x < 0) {
	width += x;
	x = 0;
    }

    value = x + width - ctx->core.width;
    if (value > 0)
	width -= value;

    if (width <= 0)
	return(FALSE);		/* no need to draw outside the window. */

    expose->x = x;
    expose->y = y;
    expose->width = width;
    expose->height = height;
    return(TRUE);
}

/* Li wrote this so the IM can find a given text position's screen position. */

void
_XawTextPosToXY(
    Widget w,
    XawTextPosition pos,
    Position* x,
    Position* y )
{
    int line;
    LineAndXYForPosition( (TextWidget)w, pos, &line, x, y );
}

/*******************************************************************
The following routines provide procedural interfaces to Text window state
setting and getting. They need to be redone so than the args code can use
them. I suggest we create a complete set that takes the context as an
argument and then have the public version lookup the context and call the
internal one. The major value of this set is that they have actual application
clients and therefore the functionality provided is required for any future
version of Text.
********************************************************************/

void
XawTextDisplay (Widget w)
{
  if (!XtIsRealized(w)) return;

  _XawTextPrepareToUpdate( (TextWidget) w);
  DisplayTextWindow(w);
  _XawTextExecuteUpdate( (TextWidget) w);
}

void
XawTextSetSelectionArray(Widget w, XawTextSelectType *sarray)
{
  ((TextWidget)w)->text.sarray = sarray;
}

void
XawTextGetSelectionPos(Widget w, XawTextPosition *left, XawTextPosition *right)
{
  *left = ((TextWidget) w)->text.s.left;
  *right = ((TextWidget) w)->text.s.right;
}


void
XawTextSetSource(Widget w, Widget source, XawTextPosition startPos)
{
  TextWidget ctx = (TextWidget) w;

  ctx->text.source = source;
  ctx->text.lt.top = startPos;
  ctx->text.s.left = ctx->text.s.right = 0;
  ctx->text.insertPos = startPos;
  ctx->text.lastPos = GETLASTPOS;

  _XawTextBuildLineTable(ctx, ctx->text.lt.top, TRUE);
  XawTextDisplay(w);
}

/*
 * This public routine deletes the text from startPos to endPos in a source and
 * then inserts, at startPos, the text that was passed. As a side effect it
 * "invalidates" that portion of the displayed text (if any), so that things
 * will be repainted properly.
 */

int
XawTextReplace(Widget w, XawTextPosition startPos, XawTextPosition endPos,
               XawTextBlock *text)
{
  TextWidget ctx = (TextWidget) w;
  int result;

  _XawTextPrepareToUpdate(ctx);
  endPos = FindGoodPosition(ctx, endPos);
  startPos = FindGoodPosition(ctx, startPos);
  if ((result = _XawTextReplace(ctx, startPos, endPos, text)) == XawEditDone) {
    int delta = text->length - (endPos - startPos);
    if (ctx->text.insertPos >= (endPos + delta)) {
      XawTextScanDirection sd = (delta < 0) ? XawsdLeft : XawsdRight;
      ctx->text.insertPos = SrcScan(ctx->text.source, ctx->text.insertPos,
				    XawstPositions, sd, abs(delta), TRUE);
    }
  }

  _XawTextCheckResize(ctx);
  _XawTextExecuteUpdate(ctx);
  _XawTextSetScrollBars(ctx);

  return result;
}

XawTextPosition
XawTextTopPosition(Widget w)
{
  return( ((TextWidget) w)->text.lt.top );
}

void
XawTextSetInsertionPoint(Widget w, XawTextPosition position)
{
  TextWidget ctx = (TextWidget) w;

  _XawTextPrepareToUpdate(ctx);
  ctx->text.insertPos = FindGoodPosition(ctx, position);
  ctx->text.from_left = -1;
  ctx->text.showposition = TRUE;

  _XawTextExecuteUpdate(ctx);
}

XawTextPosition
XawTextGetInsertionPoint(Widget w)
{
  return( ((TextWidget) w)->text.insertPos);
}

/*
 * NOTE: Must walk the selection list in opposite order from LoseSelection.
 */

void
XawTextUnsetSelection(Widget w)
{
  TextWidget ctx = (TextWidget)w;

  while (ctx->text.s.atom_count != 0) {
    Atom sel = ctx->text.s.selections[ctx->text.s.atom_count - 1];
    if ( sel != (Atom) 0 ) {
/*
 * As selections are lost the atom_count will decrement.
 */
      if (GetCutBufferNumber(sel) == NOT_A_CUT_BUFFER)
	XtDisownSelection(w, sel, ctx->text.time);
      LoseSelection(w, &sel); /* In case this is a cut buffer, or
				 XtDisownSelection failed to call us. */
    }
  }
}

void
XawTextSetSelection (Widget w, XawTextPosition left, XawTextPosition right)
{
  TextWidget ctx = (TextWidget) w;

  _XawTextPrepareToUpdate(ctx);
  _XawTextSetSelection(ctx, FindGoodPosition(ctx, left),
		       FindGoodPosition(ctx, right), (String*)NULL, ZERO);
  _XawTextExecuteUpdate(ctx);
}

void
XawTextInvalidate(Widget w, XawTextPosition from, XawTextPosition to)
{
  TextWidget ctx = (TextWidget) w;

  from = FindGoodPosition(ctx, from);
  to = FindGoodPosition(ctx, to);
  ctx->text.lastPos = GETLASTPOS;
  _XawTextPrepareToUpdate(ctx);
  _XawTextNeedsUpdating(ctx, from, to);
  _XawTextBuildLineTable(ctx, ctx->text.lt.top, TRUE);
  _XawTextExecuteUpdate(ctx);
}

// This is never called outside of AsciiText Initialize, but it is in the
// documented API.
void XawTextDisableRedisplay (Widget w) {
  ((TextWidget)w)->text.update_disabled = True;
  _XawTextPrepareToUpdate((TextWidget)w);
}

// This is never called outside of AsciiText Initialize, but it is in the
// documented API.
void XawTextEnableRedisplay (Widget w) {
  TextWidget ctx = (TextWidget)w;
  XawTextPosition lastPos;

  if (!ctx->text.update_disabled) return;

  ctx->text.update_disabled = False;
  lastPos = ctx->text.lastPos = GETLASTPOS;
  ctx->text.lt.top = FindGoodPosition(ctx, ctx->text.lt.top);
  ctx->text.insertPos = FindGoodPosition(ctx, ctx->text.insertPos);
  if ( (ctx->text.s.left > lastPos) || (ctx->text.s.right > lastPos) )
    ctx->text.s.left = ctx->text.s.right = 0;

  _XawTextBuildLineTable(ctx, ctx->text.lt.top, TRUE);
  if (XtIsRealized(w)) // Not applicable to AsciiText Initialize
    DisplayTextWindow(w);
  _XawTextExecuteUpdate(ctx);
}

Widget
XawTextGetSource(Widget w)
{
  return ((TextWidget)w)->text.source;
}

Widget
XawTextGetSink(Widget w)
{
  return (((TextWidget)w)->text.sink);
}

Widget XawTextGetVbar (Widget w) {
  return ((TextWidget)w)->text.vbar;
}

Widget XawTextGetHbar (Widget w) {
  return ((TextWidget)w)->text.hbar;
}

void
XawTextDisplayCaret (Widget w,
		    Boolean display_caret)
{
  TextWidget ctx = (TextWidget) w;

  if (ctx->text.display_caret == display_caret) return;

  if (XtIsRealized(w)) {
    _XawTextPrepareToUpdate(ctx);
    ctx->text.display_caret = display_caret;
    _XawTextExecuteUpdate(ctx);
  }
  else
    ctx->text.display_caret = display_caret;
}

/*	Function Name: XawTextSearch(w, dir, text).
 *	Description: searches for the given text block.
 *	Arguments: w - The text widget.
 *                 dir - The direction to search.
 *                 text - The text block containing info about the string
 *                        to search for.
 *	Returns: The position of the text found, or XawTextSearchError on
 *               an error.
 */

XawTextPosition
XawTextSearch(Widget w,
	    XawTextScanDirection dir,
	    XawTextBlock *text)
{
  TextWidget ctx = (TextWidget) w;

  return(SrcSearch(ctx->text.source, ctx->text.insertPos, dir, text));
}
