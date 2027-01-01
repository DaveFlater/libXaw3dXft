# libXaw3dXft: Athena Widgets + 3D + FreeType font support

🚨 libXaw3dXft is currently in the midst of a major revision.  Features that
previously worked through a global control structure have been transitioned
to use "normal" Xt widget resources.

- [Overview](#overview)
- [Building a release](#building)
- [Building git sources](#gitsrc)
- [Configure options](#configopt)
- [Linking with libXaw3dXft](#linking)
- [Version identification](#version)
- [Old documentation](#olddocs)
- [Generalities](#generalities)
- [Classes not present in Athena Widgets](#newclasses)
- [Alterations to Athena Widgets classes](#alterations)
- [Notes on known difficulties](#difficulties)
- [Version 1.x to 2.0 migration](#migration)
- [Rationale for features removed in 2.0](#rationale)
- [Oddities](#oddities)
- [History](#history)
- [To do](#todo)


## <a name="overview"></a>Overview

libXaw3dXft is an extension of
[libXaw3d](https://gitlab.freedesktop.org/xorg/lib/libxaw3d) that adds
[FreeType](https://gitlab.freedesktop.org/xorg/lib/libxft) font support.
libXaw3d, in turn, is an extension of
[libXaw](https://gitlab.freedesktop.org/xorg/lib/libxaw) that adds 3D relief
visual effects.  libXaw is X.Org's Athena toolkit, a.k.a. Athena Widgets, the
venerable X11 GUI framework that has provided the most stability over the
years.  The contents of libXaw3dXft, libXaw3d, and libXaw may be referred to
as Xaw3dXft, Xaw3d, and Xaw, respectively.


## <a name="building"></a>Building a release

    ./configure
    make -j 4
    make install

See the INSTALL file for general help on using configure.


## <a name="gitsrc"></a>Building git sources

First,

    autoreconf --install

Then proceed as for building a release.


## <a name="configopt"></a>Configure options

Effective in version 2.0, the two options below are enabled by default, and
the options to disable internationalization and XPM support have been
removed.  For version 1.6.4 and prior versions, only internationalization was
enabled by default.

### --enable-arrow-scrollbars

Does just what it says.  See pics.  The Scrollbar widget's translations and
actions change accordingly.

Enabled:  ![Scrollbar with arrows at the top and bottom in addition to a slider control](README_pics/arrow_enabled.png)

Disabled:  ![Scrollbar with only a slider](README_pics/arrow_disabled.png)

### --enable-gray-stipples

This option affects the rendering of stippled 3D shadows.  See the
explanation under the [ThreeD widget](#threed) about stippled versus solid
color shadows.

--enable-gray-stipples makes libXaw3dXft allocate a gray colorcell and use it
in stippled shadows when widgets have black or white backgrounds and the
display allows it.  This improves the appearance of stippled shadows at the
cost of using up another slot in the colormap.

Enabled:  ![Scrollbar stippled with black, white, and gray pixels](README_pics/gray_enabled.png)

Disabled:  ![Scrollbar stippled with only black and white pixels](README_pics/gray_disabled.png)


## <a name="linking"></a>Linking with libXaw3dXft

To link with libXaw3dXft, an application using the GNU autotools build system
would include at least this in configure.ac:

    PKG_CHECK_MODULES(XAW3DXFT, [xaw3dxft])

And this in Makefile.am:

    AM_CFLAGS = $(XAW3DXFT_CFLAGS)
    LDADD     = $(XAW3DXFT_LIBS)

Add more dependencies to PKG_CHECK_MODULES if the application needs them:

    PKG_CHECK_MODULES(XAW3DXFT, [xaw3dxft xpm xft])


## <a name="version"></a>Version identification

Starting with version 2.0, libXaw3dXft implements
[libversiontemplate](https://github.com/DaveFlater/libversiontemplate) to
expose its semantic version number at configuration, preprocessing, compile,
link, and run times.

The pkg-config file xaw3dxft.pc supplies a version number that can be used by
the PKG_CHECK_MODULES macro in configure.ac; e.g.,
`PKG_CHECK_MODULES(XAW3DXFT, [xaw3dxft = 2])`.

The header file Xaw3dXft.h defines preprocessor macros and declares
constants:

    #define LIBXAW3DXFT_VERSION_MAJOR 2
    #define LIBXAW3DXFT_VERSION_MINOR 0
    #define LIBXAW3DXFT_VERSION_PATCH 0
    #define LIBXAW3DXFT_VERSION       2.0.0
    #define LIBXAW3DXFT_VERSION_STR   "2.0.0"

    extern const uint16_t libXaw3dXft_version_major,
                          libXaw3dXft_version_minor,
                          libXaw3dXft_version_patch;
    extern const char     libXaw3dXft_version[];

The built library libXaw3dXft.a or libXaw3dXft.so provides some linkable
functions that can be used by the AC_CHECK_LIB macro in configure.ac:

    void libXaw3dXft_version_major_2 () {}
    void libXaw3dXft_version_minor_0 () {}
    void libXaw3dXft_version_patch_0 () {}

Finally, the built library provides a grep-friendly version string that can
be retrieved from the command line:

    bash$ strings libXaw3dXft.so | grep -F 'libXaw3dXft version'
    libXaw3dXft version 2.0.0

Versions 1.3.3 through 1.6.4 exposed the version number only in the
pkg-config file, which was then called libxaw3dxft.pc rather than
xaw3dxft.pc.


## <a name="olddocs"></a>Old documentation

The following old documentation is provided under the [Docs_old
subdirectory](Docs_old) to fill in the gaps left by this README:

- [Athena Widget Set—C Language Interface](Docs_old/Xaw_R6.3), X Version 11,
  Release 6.3.  This is the full documentation for the version of Xaw from
  which Xaw3d and Xaw3dXft were mostly forked.
- [READMEs](Docs_old/READMEs) from relevant old versions of Xaw3d and
  Xaw3dXft.  While not as thorough as the Xaw documentation, these READMEs
  summarize the changes that were made in the respective forks.  Beware that
  some details are no longer accurate for the current incarnation of Xaw3dXft.
- A conference paper, presentation, and code examples for the [Layout
  widget](Docs_old/Layout) by Keith Packard.  A modernized version of the
  code examples is maintained on
  [github](https://github.com/keith-packard/kgames/).

Also relevant but not included here is the documentation of the [X Toolkit
Intrinsics
(Xt)](https://xorg.freedesktop.org/archive/X11R7.7/doc/libXt/intrinsics.html)
upon which Xaw is built.  The Core, Composite, Constraint, Shell, Object, and
Rectangle classes all come from Xt.

The following sections assume familiarity with Xaw R6.3 and Xt and
incorporate material from the Xaw3d and Xaw3dXft READMEs.


## <a name="generalities"></a>Generalities

### <a name="encodings"></a>Encodings

The encoding specifies how character strings are to be interpreted.  The
encodings understood by Xaw3dXft are enumerated in the Encoding.h header
file:

    typedef enum {
      XawTextEncoding8bit   = 0, // char [α]
      XawTextEncodingChar2b = 1, // XChar2b [α]
      XawTextEncodingUTF8   = 2, // char, char8_t, FcChar8, UTF-8
      XawTextEncodingUCS2   = 3, // char16_t, FcChar16, UCS-2 [β]
      XawTextEncodingUTF32  = 4, // char32_t, FcChar32, UTF-32, UCS-4
      XawTextEncodingMb     = 5, // char, narrow multibyte, locale's codeset [γ]
      XawTextEncodingWc     = 6  // wchar_t, wide string [δ]
    } XawTextEncoding;

When the encoding must be specified as a string, such as in resource files,
the identifiers are "8bit", "Char2b", etc.  The numeric values are also
accepted.

Notes:

\[α\] 8bit and Char2b are the encodings supported by XDrawString and
XDrawString16 respectively.  Ultimately, the interpretation of 8bit and
Char2b strings is determined by the font that is supplied in the graphics
context (GC) that is used to render them.  That font can be changed at the
discretion of the application; thus, 8bit and Char2b strings by themselves
have no interpretation.  If Xaw3dXft needs to translate an 8bit or Char2b
string to or from a different encoding, it assumes a Unicode mapping.  This
results in an interpretation of
[ISO 8859-1](https://en.wikipedia.org/wiki/ISO/IEC_8859-1) for 8bit and
big-endian
[UCS-2](https://en.wikipedia.org/wiki/Universal_Coded_Character_Set) \[β\]
for Char2b.  The fonts for which this assumption is valid are those whose [X
Logical Font
Description](https://xorg.freedesktop.org/archive/X11R7.7/doc/xorg-docs/xlfd/xlfd.html#FontName_Syntax)
(XLFD) font name ends with -iso10646-1 (for the entire Unicode [Basic
Multilingual
Plane](https://en.wikipedia.org/wiki/Plane_(Unicode)#Basic_Multilingual_Plane))
or -iso8859-1 (for Latin-1 characters only).

\[β\] UCS-2 is the Unicode Basic Multilingual Plane represented with 16-bit
values.  Microsoft encodes higher Unicode code points using surrogate pairs,
which are defined in UTF-16 but not in UCS-2.  Surrogate pairs are not
supported by Xaw3dXft.

\[γ\] The interpretation of narrow multibyte strings is determined by the
codeset from the currently active [C locale](#locales); e.g., UTF-8 from
en_US.UTF-8, ISO 8859-7 from el_GR.ISO8859-7, or ASCII from the default "C"
locale.

\[δ\] As of the C23 standard, everything about wide strings remains
implementation-defined and there is [no reliable translation between wchar_t
and
UTF-anything](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3366.htm).
Xaw3dXft assumes that wchar_t is UTF-32, which is true under normal
circumstances for all mainstream Unix/Linux distributions but not for strong
proprietary flavors.

### <a name="locales"></a>Locales

Locales matter to Xaw3dXft for three reasons:

- Narrow multibyte strings ("Mb" encoding) are interpreted according to the
  locale's codeset;
- Rendering using [font sets](#fontset) (described below) is limited to the
  character repertoire of the active locale regardless of the encoding used;
- The X Input Method (XIM) eats characters that are not in the repertoire of
  the active locale.

Every application starts in the default "C" locale, which allows only ASCII
characters.  To activate another locale, the application must call
[setlocale](https://en.cppreference.com/c/locale/setlocale).  It should also
call XSupportsLocale() to verify that X supports it and
XSetLocaleModifiers("") to initialize Xlib's state.

Rather than calling those functions directly, an application may use [Xt's
language
infrastructure](https://xorg.freedesktop.org/archive/X11R7.7/doc/libXt/intrinsics.html#Establishing_the_Locale).
If the application calls `XtSetLanguageProc(NULL, NULL, NULL)` before
XtToolkitInitialize(), Xt will automatically activate the locale specified by
(1) the -xnllanguage command line switch, (2) the xnlLanguage resource, or
(3) the LANG environment variable.

### <a name="fontsys"></a>Font systems

#### Original core X11 fonts system (plain old X fonts)

The standard set of core X11 fonts consists mainly of bitmap fonts available
in limited sizes and with limited character repertoires.  Newer fonts with
wide character repertoires can be used via the FreeType backend; however, the
rendering quality is limited by the core X11 fonts system.

Core fonts are identified using [X Logical Font
Description](https://xorg.freedesktop.org/archive/X11R7.7/doc/xorg-docs/xlfd/xlfd.html#FontName_Syntax)
(XLFD) syntax; for example:
`-adobe-courier-*-r-*-*-34-*-*-*-*-*-iso10646-1`.  The CHARSET_REGISTRY and
CHARSET_ENCODING fields should be set to `iso10646-1` (Unicode) as they are
in the preceding example whenever the font supports it.  If the registry is
left unspecified, e.g., `-adobe-courier-*-r-*-*-34-*-*-*-*-*-*-*`, the system
may select a limited character set such as `iso8859-1` (Latin-1), resulting in
a lot of characters being dropped needlessly.

When a plain old X font is used, Xaw3dXft calls the Xlib function XDrawString
or XDrawString16 to render text.  XDrawString and XDrawString16 are fixed on
the 8bit and Char2b encodings respectively.  If another encoding is provided,
Xaw3dXft translates it to Char2b, and characters outside of the [Basic
Multilingual
Plane](https://en.wikipedia.org/wiki/Plane_(Unicode)#Basic_Multilingual_Plane)
are replaced with ?.

#### <a name="fontset"></a>X font sets

An X font set is basically an ordered list of plain old X fonts that allows a
wide character repertoire to be cobbled together from several fonts that
support different pieces of it.  The rendering is done by the same core X11
fonts system.

When building a font set, it is better to leave CHARSET_REGISTRY and
CHARSET_ENCODING unspecified, as in the example
`-adobe-courier-*-r-*-*-34-*-*-*-*-*-*-*`, because the system will then
attempt to load every charset that it needs for the locale.

When a font set is used, Xaw3dXft calls the Xlib function XmbDrawString or
XwcDrawString to render text.  The latter function, unfortunately, converts
the input to Mb; thus, *all rendering using font sets is limited to the
character repertoire of the locale*.  Characters that do not exist in the
locale's codeset are silently dropped.  For best results, [set a UTF-8
locale](#locales).

If 8bit, Char2b, UCS-2, UTF-8, or UTF-32 is provided, Xaw3dXft translates it
to Wc, which is then reduced to Mb by Xlib.

While attractive in principle, the implementation of font sets left much to
be desired.  The process of choosing a font for a particular character goes
through an arbitrary encoding assignment that results in a lot of characters
being mistranslated or dropped unnecessarily (see [oddities](#fontsetfail)).
In the best case, it is difficult to assemble a set of fonts that do not
clash with one another's style or metrics.

#### <a name="freetype"></a>FreeType

FreeType is an improved font rendering system that circumvents the
limitations of the original core X11 fonts system.  Newer fonts can be scaled
and rendered at higher quality, and anti-aliasing is supported.

The Xft font name syntax is described in [this
tutorial](https://keithp.com/~keithp/render/Xft.tutorial); e.g., `times-24`
for 24 point Times, `times:pixelsize=34` for 34 pixel Times, or
`times-24:foundry=adobe` to match Adobe Times only.

Xft point sizes are adjusted by the display scaling factors of desktop
environments like KDE and Gnome.  For example, if your display scaling factor
is set to 175%, a 14-point font rendered by FreeType will be close in size to
a 24-point font rendered by the core fonts system.

libXft supports the 8bit, UTF-8, UCS-2, and UTF-32 encodings.  If Char2b is
provided, Xaw3dXft translates it to UCS-2.  If any other encoding is
provided, Xaw3dXft translates it to UTF-32.

### <a name="resources"></a>Resources

A widget accepting text (e.g., Label or its subclasses) will offer the
following resources related to fonts and encodings:

Name          | Class         | RepType      | Default value
:---          | :----         | :---         | :---
encoding      | Encoding      | XtEnum | XawTextEncoding8bit (XawTextEncodingMb if international)
font          | Font          | XFontStruct\* | XtDefaultFont
fontSet       | FontSet       | XFontSet     | XtDefaultFontSet
international | International | Boolean      | False
xftFont       | XftFont       | String       | NULL

The font system that Xaw3dXft will use to render the text is decided as
follows:

1. If xftFont is not null, use it (FreeType).
2. Else, if international is true, use fontSet.
3. Otherwise, use font (plain old X font).

The string value for xftFont is the font name.  Normally, it should be given
in the syntax described in the [previous section](#freetype), but to use XLFD
syntax instead, prefix it with "core:"  e.g.,
`core:-adobe-times-medium-r-*-*-*-240-*-*-*-*-iso10646-1`.  Note that this
change is purely syntactic:  rendering is still done by FreeType using only
the fonts that are known to Fontconfig.

If a named xftFont fails to load, another font will be substituted without
warning.  🤷

To make Xaw3dXft default to using 16 point Libertinus Serif font and UTF-8
encoding for everything, you would put the following in your .Xresources file
that is loaded by xrdb or in the application defaults file for a particular
application:

    *xftFont: Libertinus Serif-16
    *encoding: UTF8

To achieve the same global effect in application code, you could supply the
resource strings as fallback resources to Xt[Va]AppInitialize or
XtAppSetFallbackResources:

    String fallbackResources[] = {
      "*xftFont: Libertinus Serif-16",
      "*encoding: UTF8",
      NULL
    };
    Widget appShell = XtVaAppInitialize(&appContext, "Example", NULL, 0,
      &argc, argv, fallbackResources, NULL);

Or, you could do this after initializing:

    XrmDatabase database = XrmGetDatabase(display);
    XrmPutStringResource(&database, "*xftFont", "Libertinus Serif-16");
    XtEnum encoding = XawTextEncodingUTF8;
    XrmValue rmval = {sizeof(XtEnum), &encoding};
    XrmPutResource(&database, "*encoding", XtREnum, &rmval);

The resources can also be set on an individual basis when widgets are created
using Xt[Va]CreateManagedWidget.


## <a name="newclasses"></a>Classes not present in Athena Widgets

### <a name="filebrowser"></a>FileBrowser

The FileBrowser widget class is new in Xaw3dXft 2.0.  It is a subclass of
List where the list is filled with a file system directory listing.  It has
the following resources in addition to those that it inherits from Core,
Simple, and List:

Name   | Class   | RepType | Default value
:---   | :---    | :---    | :---
directory       | Directory       | String  | "/"
directoryColor  | DirectoryColor  | Pixel   | XtDefaultForeground
targetFileColor | TargetFileColor | Pixel   | XtDefaultForeground
targetFileProc  | TargetFileProc  | Pointer | {return False;}

A "target file" is a file that is of the kind that the application wants the
user to select.

The directory resource gives the path of the directory whose contents are
listed.

The directoryColor and targetFileColor resources give the foreground colors
that are used to display the names of directories and target files,
respectively.  A directory that is also a target file will be shown in
targetFileColor.  All other file names will be displayed in the regular List
foreground color.

The targetFileProc resource takes a function of type Boolean
(*_XawTargetFileProc) (String absolute_pathname).  This function receives a
canonicalized absolute pathname and returns True if the named file is of the
target kind, False if not.  The default function always returns False.

Notes on usage of inherited List resources:

- Encoding should match what you are using for file names.  The plausible
  choices are UTF8, 8bit, or Mb.  C library functions treat file names as
  normal C strings, so encodings where a 0 byte is not a terminator are
  unusable.
- The application gets notified of user selections by adding a callback as one
  does with a List; e.g.,
  `XtAddCallback(fileBrowser, XtNcallback, listCallback, &data)`.
  FileBrowser does not limit these selections to target files.  It is on the
  application to change directories (or not) when the user selects a directory
  and to respond as it sees fit to the selection of both target and non-target
  files.
- The list content is managed by FileBrowser and should not be touched by the
  application.

The following convenience functions are declared in FileBrowser.h:

Function               | Description
--- | ---
XawFileBrowserGetPath | Returns a static buffer containing the canonicalized absolute pathname corresponding to the currently selected file.  Returns NULL if nothing is highlighted or there is a problem with the file (e.g., it's a broken symlink).
XawFileBrowserIsDirectory | Returns True if the currently selected file is a directory or a symlink to a directory.  Returns False if nothing is highlighted.

See the [FileBrowser example](examples/FileBrowser.c.in) for a typical use
that targets image files.


### Layout

The Layout widget class was created out-of-tree by Keith Packard.  It was
merged into Xaw3d but not Xaw.

Layout is an alternative to Form that defines the layout with hierarchical,
TeX-style constraints.  It has the following resources in addition to those
that it inherits from Core, Composite, and Constraint:

Name   | Class   | RepType | Default value
:---   | :---    | :---    | :---
debug  | Boolean | Boolean | False
layout | Layout  | Layout  | NULL
resize | Resize  | Boolean | False

The layout process consists of arranging "boxes."  A box can contain either a
widget or empty space, which is called "glue."  In each dimension (horizontal
and vertical), a box has a natural size, an amount that it can stretch, and
an amount that it can shrink.  An omitted stretch or shrink parameter is
equal to zero.  A mostly\* complete description of the algorithm is provided
in Keith Packard, The Layout widget:  A hierarchical constraint based widget,
Seventh Annual X Technical Conference, 1993.  A copy of this paper is
included in [XConf93_Layout.tar.xz](Docs_old/Layout/XConf93_Layout.tar.xz) as
layout.ps.

The layout resource is most easily set by automatic conversion from a
resource string as demonstrated in the [Layout1
example](examples/Layout1.c.in).  The resource string is parsed according to
the grammar provided below.  Details have been simplified and omitted for
readability; see laygram.y in the sources for the complete definition.

    layout:
        orientation { boxes }

    orientation:
        vertical | horizontal | overlay

    box:
        widgetName [twoPair]                // contained widget
      | expression [onePair]                // glue for dimension implied by orientation (cannot be overlay)
      | expression, expression [twoPair]    // glue for horizontal, vertical
      | variableName = expression           // assign value to a variable
      | layout                              // nested layout

    onePair:
        < [stretch] [shrink] >              // for dimension implied by orientation (cannot be overlay)

    twoPair:
        < [stretch] [shrink] * [stretch] [shrink] >  // for horizontal * vertical

    stretch:
        +length

    shrink:
        -length

    length:                                 // value expressed in pixels
        expression [infiniteNumber]
      | infiniteNumber

    expression:
        number                              // integer ≥ 0
      | $variableName                       // substitute value of the variable
      | width widgetName                    // substitute natural width of the widget
      | height widgetName                   // substitute natural height of the widget
      | (expression)
      | -expression
      | +expression
      | expression + expression
      | expression - expression
      | expression * expression
      | expression / expression
      | expression % of expression
      | expression %                        // of natural size
      | min(expression, ...)
      | max(expression, ...)

    infiniteNumber:
        infinity                            // ℵ₀
      | inf                                 // alternate syntax for ℵ₀
      | inff                                // ℵ₁
      | infff...                            // ℵ₂ or greater (count the f's)

\* The older version of Layout that is described in \[Packard 1993\], was
present in Xaw3dXft 1.x, and still is in Xaw3d does not support the overlay
orientation, min, max, or the two-dimensional "expression, expression" syntax
for glue.


### SmeThreeD

(Sme = simple menu entry; BSB = bitmap-string-bitmap style)

The SmeThreeD object class does not exist in Xaw.  It is a clone-and-hack of
[ThreeD](#threed) that is inherited only by SmeBSB.  It has the following
public resources in addition to those that it inherits from RectObj and Sme:

Name                 | Class                | RepType   | Default value
:---                 | :---                 | :---      | :---
shadowWidth          | ShadowWidth          | Dimension | 2
topShadowPixel       | TopShadowPixel       | Pixel     | dynamic
bottomShadowPixel    | BottomShadowPixel    | Pixel     | dynamic
topShadowContrast    | TopShadowContrast    | Int       | 20
bottomShadowContrast | BottomShadowContrast | Int       | 40
userData             | UserData             | XtPointer | NULL
beNiceToColormap     | BeNiceToColormap     | Boolean   | True

The 3D shadows on an SmeThreeD object appear only when the mouse is over it
and only if the SmeBSB.highlightStyle resource is set to MenuHighlightShadow.
The outer shadow that is always present belongs to the menu.

3D shadows can be drawn either as solid colors or as a stippled pattern.
SmeThreeD decides which way to do it as follows:

1. If the visual depth is greater than 8 bits and the visual has an immutable
   colormap (i.e., the visual class is TrueColor, StaticColor, or
   StaticGray), always use solid colors.  (This condition was added in
   Xaw3dXft version 2.)
2. If the visual depth is 1 bit (monochrome, 2-color black and white), always
   stipple.
3. Otherwise, stipple if and only if the beNiceToColormap resource is true.

If the application provides different colors via the topShadowPixel and
bottomShadowPixel resources, those are used for solid shadows.  Otherwise,
the colors for solid shadows are calculated as a function of
topShadowContrast, bottomShadowContrast, and the background color.  The
contrast values range from 0 to 100.

The userData resource may be used by applications to store
application-specific data on a widget.  It is not touched by Xaw3dXft code.


### <a name="threed"></a>ThreeD

The ThreeD widget class does not exist in Xaw.  It is inherited by many other
widget classes to add 3D shadows to them.  Those widgets thus acquire the
resources of ThreeD in addition to those listed in the Xaw documentation.

ThreeD is inherited by Command, Grip, Label, MenuButton, Repeater, Scrollbar,
StripChart, Text, and Toggle.  Command widgets receive the ThreeD shadowing
treatment only if their shapeStyle is set to XawShapeRectangle =
XmuShapeRectangle = 1.  SimpleMenu and Viewport each create and use a ThreeD
widget internally, but they do not inherit from the class.

ThreeD has the following public resources in addition to those that it
inherits from Core and Simple:

Name                 | Class                | RepType   | Default value
:---                 | :---                 | :---      | :---
shadowWidth          | ShadowWidth          | Dimension | 2
topShadowPixel       | TopShadowPixel       | Pixel     | dynamic
bottomShadowPixel    | BottomShadowPixel    | Pixel     | dynamic
topShadowContrast    | TopShadowContrast    | Int       | 20
bottomShadowContrast | BottomShadowContrast | Int       | 40
userData             | UserData             | XtPointer | NULL
beNiceToColormap     | BeNiceToColormap     | Boolean   | True
relief               | Relief               | XtRelief  | XtReliefRaised

3D shadows can be drawn either as solid colors or as a stippled pattern.
ThreeD decides which way to do it as follows:

1. If the visual depth is greater than 8 bits and the visual has an immutable
   colormap (i.e., the visual class is TrueColor, StaticColor, or
   StaticGray), always use solid colors.  (This condition was added in
   Xaw3dXft version 2.)
2. If the visual depth is 1 bit (monochrome, 2-color black and white), always
   stipple.
3. Otherwise, stipple if and only if the beNiceToColormap resource is true.

If the application provides different colors via the topShadowPixel and
bottomShadowPixel resources, those are used for solid shadows.  Otherwise,
the colors for solid shadows are calculated as a function of
topShadowContrast, bottomShadowContrast, and the background color.  The
contrast values range from 0 to 100.

The userData resource may be used by applications to store
application-specific data on a widget.  It is not touched by Xaw3dXft code.

The relief resource specifies the relief style of the shadows.  XtRelief is
an enum {XtReliefNone, XtReliefRaised, XtReliefSunken, XtReliefRidge, and
XtReliefGroove} defined in ThreeD.h.  The Scrollbar, SimpleMenu, and Viewport
widgets ignore this resource and display only raised or sunken shadows.


## <a name="alterations"></a>Alterations to Athena Widgets classes

Notable differences between the classes that exist in Xaw R6.3 and their
analogs in Xaw3dXft are detailed in the following subsections.

### AsciiSink, AsciiSrc, AsciiText

See [Text](#TextWidget).

### Command

Added resource:

Name    | Class   | RepType | Default value
:---    | :----   | :---    | :---
highlightDashed | Boolean | Boolean | False

When the mouse cursor is over a Command button, a line is drawn around the
inside of the button's border.  The highlightDashed resource controls the
line style used:  true = dashed line; false = solid line.  Width is specified
by the highlightThickness resource.

The highlight appears within the margin created by the internalHeight and
internalWidth resources inherited from Label.  If highlightThickness exceeds
internalHeight or internalWidth, the highlight and the label contents will
draw over one another.

Button presses are acknowledged with a color transformation that switches the
foreground and background colors.  It is applied via an exclusive-or function
of Pixel values.  The effect on pixmaps, including the background pixmap, is
colormap-dependent but generally sufficient to show contrast with the unset
state.

When a Command button's shape is changed from the default rectangle, Xaw3dXft
adjusts some dimensions automatically:

- Shadow width is changed to 0.  (Shadow drawing is implemented only for
  rectangles.)
- If border width is 0, it is set to 1.  (Without this, the shape would have
  no outline.)
- Highlight thickness is changed to 0 unless a value was explicitly set.
  (Highlights are cropped by the shape, so they might look odd or be
  invisible.)

### Label

Added resource:

Name    | Class   | RepType | Default value
:---    | :----   | :---    | :---
xftFont | XftFont | String  | NULL

Resources related to fonts, encodings, and text rendering are as described
under [Generalities](#generalities).  Multi-line text is allowed.

The bitmap and leftBitmap resources will take either 2-color bitmaps or
full-color pixmaps.  If a 2-color bitmap is supplied, its background will
be rendered as transparent.

The default size of Label widgets (which includes subclasses like Command
buttons) has increased by 2×shadowWidth in both dimensions.

The Label widget has some other modifications ("bug fixes") with respect
to geometry and positioning.  First, the internalHeight and internalWidth
resources are used to enforce a minimum size when the resize resource is
true.  Second, the Label widget and its subclasses respond "properly" to
changes in label parts and internal margins (subject to any constraints
placed on the widgets).

As in Xaw, Label will use its core name as the label text if XtNlabel is not
supplied.  In this case, the encoding must be 8bit, UTF8, or mb because the
core name is handled by Xt as a regular C string.

### <a name="listwidget"></a>List

Added resources:

Name        | Class       | RepType | Default value
:---        | :---        | :---    | :---
encoding  | Encoding  | XtEnum | XawTextEncoding8bit (XawTextEncodingMb if international)
highlight | Background | Pixel | XtDefaultBackground
highlightStyle | ListHighlightStyle | XtEnum | ListHighlightReverse
xftFont | XftFont | String  | NULL

Resources related to fonts, encodings, and text rendering are as described
under [Generalities](#generalities).  Multi-line text is allowed.

The values of the highlightStyle resource are as follows:

    typedef enum {
      ListHighlightReverse=0,    // Reverse foreground and background colors
      ListHighlightBackground=1  // Paint background with highlight color
    } ListHighlightStyle;

When the highlight style must be specified as a string, such as in resource
files, the identifiers are "Reverse" and "Background".  The numeric values
are also accepted.

The highlight resource gives the alternate background color that is used
when highlightStyle is ListHighlightBackground.

Reverse and background highlighting are applied via an exclusive-or function
of Pixel values.  Their effect on a background pixmap is colormap-dependent
but generally sufficient to show contrast with the unhighlighted state.

### MultiSink, MultiSrc

See [Text](#TextWidget).

### Repeater

The flash feature of the Repeater widget is disabled.  It does not work in
Xaw and it has no reasonable implementation that works on a modern X server.

### <a name="ScrollbarWidget"></a>Scrollbar

Added resources:

Name    | Class   | RepType | Default value
:---    | :---    | :---    | :---
mouseWheel | MouseWheel | int | 0
pickTop | PickTop | Boolean | False
scrollIncrement | ScrollIncrement | Dimension | 0

The scrollbar arrows and mouse wheel operate in units of "increments."
Clicking on the scrollbar arrows scrolls by one increment; the mouse wheel
scrolls by the number of increments specified by the mouseWheel resource.
Mouse wheel scrolling is off by default to avoid conflict with Xaw apps that
bring their own mouse wheel handlers.

The default increment is max(5 px, scrollbar length / 20).  If the
scrollIncrement resource is set to a nonzero value, the increment will
instead be that number of pixels.

The Text and Viewport widgets forward the values of their own mouseWheel
resources to the scrollbars that they own.  Text furthermore overrides
scrollIncrement on its vertical scrollbar so that it agrees with the font
height.

The pickTop resource tweaks the interaction in which you grab the thumb of a
scrollbar.  When true, the thumb warps to the position where its top aligns
with the mouse pointer (like in Xaw).  When false, you can grab onto the
thumb anywhere along its length, and the act of grabbing it does not cause it
to move.

The Scrollbar widget does not adjust its size to accommodate 3D shadows.  The
shadows "grow inward" and crowd the scrollbar's contents.  To make room for
wider shadows, increase the thickness resource (default 14 pixels).

The following convenience functions are declared in Scrollbar.h:

Function               | Description
--- | ---
XawScrollbarSetThumb   | Warp the scrollbar to the given location
XawScrollbarMouseWheel | Forward a mouse wheel event to the scrollbar

### Simple

Simple contains the international resource that is inherited by most other
widgets.  In Xaw, international is settable only at widget creation time and
may not be modified with XtSetValues.  That restriction has been removed.

### SimpleMenu

Added resources:

Name            | Class                              | RepType | Default value
:---            | :---                                      | :---      | :---
leftWhitespace  | LeftWhitespace (or HorizontalWhitespace)  | Dimension | 0
rightWhitespace | RightWhitespace (or HorizontalWhitespace) | Dimension | 0
jumpScroll      | JumpScroll                                | Int       | 1
multiColumn     | MultiColumn                               | Boolean   | True
scrollArrowSize | ScrollArrowSize                           | Dimension | 8

The use of these resources is explained in the following subsections.

#### Layout of long menus

SimpleMenu supports two separate ways of dealing with menus that are too long
to fit on the screen.  If the multiColumn resource is True, SimpleMenu
expands the layout to include additional columns.  Otherwise, SimpleMenu
allows scrolling through entries in a single long column, the scrollArrowSize
resource determines the height in pixels of the scroll arrows, and the
jumpScroll resource determines the number of entries to scroll by at one
time.

The scroll arrows react to mouse movement.  To scroll a long time, you have
to wiggle the mouse over the arrow.

#### Margins / whitespace

The leftWhitespace and rightWhitespace resources have been added to the
SimpleMenu widget for margin management.

Each SmeBSB menu item has leftMargin and rightMargin resources, both of which
default to 4 pixels.  SmeBSB by default sizes itself for the width of the
text label, plus those margins, plus the shadow widths.  It does not
automatically make room for the optional left or right bitmaps if they are
provided; it expects someone to increase the margins to make room for them.

If leftWhitespace or rightWhitespace is set to a nonzero value on the
SimpleMenu widget, SimpleMenu will set the corresponding margins of all
SmeBSB children as follows:

- If none of the children has a bitmap, set all of their margins to the
  whitespace value.
- Otherwise, set all of their margins to the width of the widest bitmap
  plus twice the whitespace value.

By default, leftWhitespace and rightWhitespace are both 0, and each SmeBSB
will be laid out according to its own leftMargin and rightMargin resources.

Space is allowed for 3D shadows to be used as a highlighting mechanism on
menu items.  Extra vertical space comes from the vertSpace resource (from
Xaw) and from xaw3dxft_data->menu_spacing.

#### <a name="submenus"></a>Sub-menus

Support for sub-menus was added to Xaw3d after its fork from Xaw.  Compatible
functionality was added to Xaw in X11R6.7, but it still is not mentioned in
the X11R7.7 Xaw documentation.

SmeBSB has a resource menuName that defaults to NULL.  When this resource is
set to a menu name, the parent SimpleMenu widget will use the SmeBSB widget
as the entry point to a child SimpleMenu widget, managing its visibility and
location.  No constraints are placed on focus or the pointer.  Consider this
code fragment:

    /* create a menu button */
    opsbutton = XtCreateManagedWidget("ops", menuButtonWidgetClass,
                                      parent, NULL, 0);

    /* create a menu for the button */
    opsmenu = XtCreatePopupShell("opsMenu", simpleMenuWidgetClass,
                                 opsbutton, NULL, 0);
    XtSetArg(args[0], XtNmenuName, "fileMenu");
    XtSetArg(args[1], XtNrightBitmap, rightArrow);
    filebutton = XtCreateManagedWidget("file", smeBSBObjectClass,
                                       opsmenu, args, 2);
    XtSetArg(args[0], XtNmenuName, "pageMenu");
    XtSetArg(args[1], XtNrightBitmap, rightArrow);
    pagebutton = XtCreateManagedWidget("page", smeBSBObjectClass,
                                       opsmenu, args, 2);
    quitbutton = XtCreateManagedWidget("quit", smeBSBObjectClass,
                                       opsmenu, NULL, 0);

    /* create a sub-menu for the first menu item */
    filemenu = XtCreatePopupShell("fileMenu", simpleMenuWidgetClass,
                                  opsmenu, NULL, 0);
    openbutton = XtCreateManagedWidget("open", smeBSBObjectClass,
                                       filemenu, NULL, 0);
    printbutton = XtCreateManagedWidget("print", smeBSBObjectClass,
                                        filemenu, NULL, 0);

    /* create a sub-menu for the second menu item */
    pagemenu = XtCreatePopupShell("pageMenu", simpleMenuWidgetClass,
                                  opsmenu, NULL, 0);
    prevbutton = XtCreateManagedWidget("prev", smeBSBObjectClass,
                                       pagemenu, NULL, 0);
    nextbutton = XtCreateManagedWidget("next", smeBSBObjectClass,
                                       pagemenu, NULL, 0);

The SimpleMenu widget named "opsMenu" will inherit the SimpleMenu widgets
named "fileMenu" and "pageMenu" as children sub-menus.  It will position the
first sub-menu next to the SmeBSB widget named "file", and the second next to
the SmeBSB widget named "page".  A sub-menu will be mapped (or unmapped) when
the pointer enters (or leaves) the superior SmeBSB widget.  Note that a
sub-menu's parent must be the superior SimpleMenu widget, not the superior
SmeBSB widget.

#### Other notes on SimpleMenu

The border width of SimpleMenu widgets is permanently fixed at 0 in Xaw3dXft
to prevent a blurry text glitch from affecting the pop-up window.  (The
glitch can be reproduced with Xaw and Xaw3d.)

The label and labelClass resources were inherited from Xaw:

Name      | Class     | RepType | Default value
:---      | :---      | :---    | :---
label | Label | String | NULL
labelClass | LabelClass | Pointer | NULL

If label is set and labelClass is left alone, SimpleMenu will add a
non-selectable SmeBSB with the label provided at the top of the menu.
However, the only resources that SimpleMenu sets are label and justify (=
XtJustifyCenter).  The global defaults for encoding, international, fonts,
colors, etc. will apply.

If labelClass is set, SimpleMenu will attempt to create the label with that
class; however, it must be a subclass of SmeBSB.

### SmeBSB

Added resources:

Name      | Class     | RepType | Default value
:---      | :---      | :---    | :---
encoding  | Encoding  | XtEnum | XawTextEncoding8bit (XawTextEncodingMb if international)
highlight | Background | Pixel | XtDefaultBackground
highlightStyle | MenuHighlightStyle | XtEnum | MenuHighlightReverse
menuName  | MenuName  | String  | NULL
underline | Underline | Int     | -1
xftFont | XftFont | String  | NULL

Resources related to fonts, encodings, and text rendering are as described
under [Generalities](#generalities).  Multi-line text is allowed.

The values of the highlightStyle resource are as follows:

    typedef enum {
      MenuHighlightReverse=0,    // Reverse foreground and background colors
      MenuHighlightBackground=1, // Paint background with highlight color
      MenuHighlightShadow=2      // Add shadows, do not change colors
    } MenuHighlightStyle;

When the highlight style must be specified as a string, such as in resource
files, the identifiers are "Reverse", "Background", and "Shadow".  The
numeric values are also accepted.

The highlight resource gives the alternate background color that is used
when highlightStyle is MenuHighlightBackground.

Reverse and background highlighting are applied via an exclusive-or function
of Pixel values.  Their effect on pixmaps, including the background pixmap,
is colormap-dependent but generally sufficient to show contrast with the
unhighlighted state.

The menuName resource is used to specify the name of a sub-menu.  The use of
sub-menus was explained above under SimpleMenu [Sub-menus](#submenus).

The underline resource is used to specify a character to underline in the
label.  The integer value is the index of the character.  A value less than
zero inhibits underlining.

The leftBitmap and rightBitmap resources will take either 2-color bitmaps or
full-color pixmaps.  If a 2-color bitmap is supplied, its background will be
rendered as transparent.

Being a non-widget Object, SmeBSB does not have a window of its own, so the
borderWidth resource that it inherits from Rectangle is inoperative.

### <a name="TextWidget"></a>Text, TextSink, TextSrc

The Text widget and its associated objects and subclasses are a complex
assembly.  Among them, the only one that an application should create is
AsciiText.

Layers of legacy have resulted in an inconsistent naming convention for
"Ascii."  When it stands in contrast to "Multi," "Ascii" means specifically
8bit text.  Otherwise, it just means text.  The AsciiText widget is just
text; it accepts all encodings.

Added resources:

Name    | Class   | RepType | Default value
:---    | :----   | :---    | :---
editSelect | EditSelect | unsigned char | 3
encoding           | Encoding           | XtEnum | XawTextEncoding8bit (XawTextEncodingMb if international)
highlight          | Background         | Pixel         | XtDefaultBackground
highlightStyle     | TextHighlightStyle | XtEnum | TextHighlightReverse
mouseWheel         | MouseWheel         | int | 0
useRight | Boolean | Boolean | False
xftFont            | XftFont            | String        | NULL

Resources related to fonts, encodings, and text rendering are as described
under [Generalities](#generalities).  Multi-line text is allowed.

The editSelect resource determines what happens when Delete or another key is
pressed while editable text is selected:

editSelect | Delete action | Other key action
:---: | :--- | :---
0 | Backward delete 1 char | Insert char
1 | Delete selected text   | Insert char
2 | Backward delete 1 char | Replace selected text with char
3 | Delete selected text   | Replace selected text with char

The values of the highlightStyle resource are as follows:

    typedef enum {
      TextHighlightReverse=0,    // Reverse foreground and background colors
      TextHighlightBackground=1  // Paint background with highlight color
    } TextHighlightStyle;

When the highlight style must be specified as a string, such as in resource
files, the identifiers are "Reverse" and "Background".  The numeric values
are also accepted.

The highlight resource gives the alternate background color that is used
when highlightStyle is TextHighlightBackground.

Reverse and background highlighting are applied via an exclusive-or function
of Pixel values.  Their effect on a background pixmap is colormap-dependent
but generally sufficient to show contrast with the unhighlighted state.

The mouseWheel resource specifies the number of lines of text to scroll by
vertically and the number of [scrollbar increments](#ScrollbarWidget) to
scroll by horizontally for each mouse wheel event.  It is off by default to
avoid conflict with Xaw apps that bring their own mouse wheel handlers.

By default, the vertical scrollbar will be placed on the left side.  If the
useRight resource is True, the vertical scrollbar will instead be placed on
the right side.

The length resource (unchanged from Xaw) is misleading.  Its only function is
to provide the size of the buffer when useStringInPlace is True so that the
string can grow from its initial length.

The following new convenience functions are declared in Text.h (adding to the
many that are provided by Xaw):

Function               | Description
--- | ---
XawTextGetVbar | Get the vertical scrollbar
XawTextGetHbar | Get the horizontal scrollbar

Other quirks and differences to be aware of:

Xaw | Xaw3dXft
:-- | :---
The encoding of the string or file supplied as input is assumed to be Mb if international is true and 8bit otherwise. | The encoding resource of the Text widget specifies the encoding of the input.
The encoding of a file inserted by the insert-file() action is assumed to be Mb if international is true and 8bit if not. | The encoding resource specifies the encoding of the file.
The encoding of the string parameters to the search and insert-string actions is assumed to be Mb if international is true and 8bit otherwise. | The encoding of these parameters is assumed to be 8bit if the encoding resource is 8bit and UTF-8 otherwise.
Setting useStringInPlace and international to true at the same time invokes broken code. | Setting useStringInPlace to true is allowed only when encoding is XawTextEncoding8bit and type is XawAsciiString.
Input methods can be used only if international is true. | Input methods can always be used.
Text exports the selection types COMPOUND_TEXT, STRING, and TEXT.  (UTF8_STRING was added after the fork.)  It responds to a TEXT request with COMPOUND_TEXT or STRING. | Text exports the standard selection types UTF8_STRING, C_STRING, STRING, and TEXT and the nonstandard types UTF32_STRING and 8BIT_STRING.  It responds to a TEXT request with UTF8_STRING.  C_STRING content is UTF-8 encoded.
All selections discard control characters. | Only the STRING type discards control characters.
Characters that are not in the character repertoire of the active locale are lost in selection conversions. | Selection conversions bypass the locale.  8bit is assumed to be ISO 8859-1.
The class of the type resource is documented as Type but implemented as AsciiType and MultiType in AsciiSrc and MultiSrc respectively. | These definitions have been merged, and the class is TextType.
TextSrc and TextSink are vacuous superclasses. | TextSrc and TextSink contain resources and code that are shared by their subclasses.
The nominal character width used for setting tabs is (1) the FIGURE_WIDTH font property, if present, (2) the width of the '$' character, if present, or (3) max_bounds.width. | The nominal character width used for setting tabs is the width of the '$' character, if present, and otherwise whatever the font system returns for a missing character.
ThreeD resources are inaccessible except through global resource manager settings. | Text is a subclass of ThreeD.  ThreeD resources can be set on the Text widget.

### <a name="Tip"></a>Tip

The Tip widget was added to Xaw in version R6.7.0, after the original Xaw3d
fork.  Subsequently, Xaw and Xaw3d each had a Tip widget, but their usages
were incompatible.  Xaw3dXft 1.x inherited the Xaw3d usage, but Xaw3dXft 2.x
then broke with both precedents.  All three usages are provided below to
assist with migration.

Xaw usage:

    /*
      For widgets inheriting from Simple, the tip is enabled automatically when
      the tip resource is set.  The tip, encoding, and international resources
      are copied from the widget to the Tip.  Other resources for the Tip can
      be set only through global defaults.
    */
    Widget label = XtVaCreateManagedWidget("Label", labelWidgetClass, formWidget,
      XtNlabel, "Label text", XtNtip, "Tip text", NULL);

Xaw3d usage:

    /*
      The tip is not enabled until XawTipEnable is called with the tip text.
      The encoding and international resources are copied from the widget to
      the Tip.  Other resources for the Tip can be set only through global
      defaults.
    */
    Widget label = XtVaCreateManagedWidget("Label", labelWidgetClass, formWidget,
      XtNlabel, "Label text", NULL);
    XawTipEnable(label, "Tip text");

Xaw3dXft 2.x usage:

    /* Set resources directly on the Tip widget. */
    Widget label = XtVaCreateManagedWidget("Label", labelWidgetClass, formWidget,
      XtNlabel, "Label text", NULL);
    Widget tip = XtVaCreateWidget("Tip", tipWidgetClass, label,
      XtNlabel, "Tip text", NULL);

Tip has the following resources in addition to those that it inherits from
Core:

Name           | Class         | RepType      | Default value
:---           | :----         | :---         | :---
backingStore   | BackingStore  | BackingStore | Always + WhenMapped + NotUseful
enable         | Enable        | Boolean      | True
encoding       | Encoding      | XtEnum | XawTextEncoding8bit (XawTextEncodingMb if international)
font           | Font          | XFontStruct* | XtDefaultFont
fontSet        | FontSet       | XFontSet     | XtDefaultFontSet
foreground     | Foreground    | Pixel        | XtDefaultForeground
grab           | Grab          | Boolean      | True
internalHeight | Height        | Dimension    | 2
internalWidth  | Width         | Dimension    | 2
international  | International | Boolean      | False
label          | Label         | String       | NULL
timeout        | Timeout       | Int          | 1200
xftFont        | XftFont       | String       | NULL

Resources related to fonts, encodings, and text rendering are as described
under [Generalities](#generalities).  Multi-line text is allowed.

The enable resource enables or disables the displaying of a particular tip
when the mouse pointer hovers over its parent widget.  To inhibit the
displaying of *all* tips, set the global Boolean Xaw3dXftShowTips to False.
(The latter does not force any currently displayed tips to pop down; it
merely stops any new ones from popping up.)

The grab resource determines whether a Tip will attempt an exclusive grab
when it is raised.

The internalHeight and internalWidth resources control the margins like they
do for the Label widget.  Note that Xaw's Tip widget has topMargin,
bottomMargin, leftMargin, and rightMargin resources instead.

The border width of Tip widgets is permanently fixed at 0 in Xaw3dXft to
prevent a blurry text glitch from affecting the pop-up window.  (The glitch
can be reproduced with Xaw and Xaw3d.)

### <a name="VendorShell"></a>VendorShell

Xaw overrides the VendorShell class of Xt with its own version to integrate
input method support.

VendorShell has the following resources in addition to those inherited:

Name      | Class    | RepType  | Default value
:---      | :---     | :---     | :---
inputMethod | InputMethod | String | NULL
preeditType | PreeditType | String | "OverTheSpot,OverSpot2,OffTheSpot,OffSpot2,Root"
openIm | OpenIm | Boolean | True
sharedIc | SharedIc | Boolean | False

The inputMethod resource is a comma-separated list of input method names to
attempt to use; e.g., "ibus,fcitx,scim,uim".  These names are passed one at a
time to `XSetLocaleModifiers("@im=%s")` and tried in the order given.  When
the inputMethod resource is null or if the list was exhausted without
success, an attempt is made with `XSetLocaleModifiers("")`, which allows an
input method specified using the environment variable XMODIFIERS a chance to
work.  If that too fails, a final attempt is made with `@im=none`.

VendorShell is inherited by the ApplicationShell class that is normally
created at the start of an Xaw application.  The way to enable an input
method is thus:

    Widget appShell = XtVaAppCreateShell("Example", "Example",
      applicationShellWidgetClass, display,
      XtNinputMethod, "ibus", NULL);

The preeditType resource is a comma-separated list of input method styles to
attempt to use.  As each input method is tried, these styles are tried in the
order given.  If no listed style is supported by a particular input method,
it is declared unusable and the next input method is tried.  The input method
styles and their meanings are as follows:

IM style    | XIMStyle flags
:---        | :---
OverTheSpot | XIMPreeditPosition \| XIMStatusArea
OverSpot2   | XIMPreeditPosition \| XIMStatusNothing
OffTheSpot  | XIMPreeditArea     \| XIMStatusArea
OffSpot2    | XIMPreeditArea     \| XIMStatusNothing
Root        | XIMPreeditNothing  \| XIMStatusNothing

The openIm resource enables or disables input methods entirely.  When it is
false, no attempt is made to connect to any input method, and keyboard input
is processed as 8bit (Latin-1 plus ASCII control characters).

The sharedIc resource controls whether a shared input context (IC) is used.
The benefit of a shared IC is that extra resources for the input method need
to be provided on only the first Text widget.  The cost is that the shared
resources might be inappropriate for the other Text widgets.

See [Input method troubleshooting](#improblems) for more information on
using input methods.

In Xaw, the macros for the VendorShell resources are defined in the "private"
header file XawImP.h.  In Xaw3dXft, they are defined in StringDefs.h.

### Viewport

Added resources:

Name      | Class    | RepType  | Default value
:---      | :---     | :---     | :---
mouseWheel | MouseWheel | int | 0
sbShiftX1 | Position | Position | 0
sbShiftX2 | Position | Position | 0
sbShiftY1 | Position | Position | 0
sbShiftY2 | Position | Position | 0

The mouseWheel resource specifies the number of [scrollbar
increments](#ScrollbarWidget) to scroll by for each mouse wheel event.  It is
off by default to avoid conflict with Xaw apps that bring their own mouse
wheel handlers.

The sbShift* resources are fudge factors for the positions and dimensions of
the scrollbars.  They appeared in Xaw3dXft 1.3.1 without documentation and
were probably used for debugging.

## <a name="difficulties"></a>Notes on known difficulties

### <a name="fontmetrics"></a>Text sizing

There are at least three different ways to determine the height of text, none
of which is satisfactory for the sizing of widgets in Xaw3dXft:

1. The nominal or logical height of a font is the distance from one baseline
to the next that would be used when typesetting a proper document.  In a
document, it is okay if the glyphs in one line of text occasionally overlap
with the preceding or next line or protrude into the page margins.  This
metric yields nice, normal, consistent-looking text if you can draw it that
way.  The problem for Xaw3dXft is that each widget is its own "page" with a
hard boundary.  If you use the logical height, labels get chopped off all the
time.  If you ignore cell boundaries when rendering text, highlighting a
single list item becomes infinitely complex.

2. The maximum height of a font is the actual height of its tallest glyph.
This metric avoids chopping off text, but it wastes a lot of vertical space.
Adjacent lines of text are consistent, but the line spacing is too wide.  A
further complication is that the maximum height is not unique to a font but
depends on the character repertoire too:  a core font that is loaded as
...-iso8859-1 will have tighter spacing than if it is loaded as
...-iso10646-1.

3. One can determine the exact height of a *specific text string*.  If you do
this for every string, there will be no wasted space and no chopped-off text,
but the vertical alignment of text in adjacent widgets will be inconsistent
and random.

Xaw3dXft attempts to use option 2, but it relies on the font system to give
an honest answer.  That is not necessarily the answer that one gets from a
brute-force inspection of every glyph in the font.

For text width, there are basically two ways to go:

1. Each code point has a single, fixed glyph.  The glyphs might differ in
width, but you can always determine the width of a string by summing the
predetermined widths of the separate characters.  Monospace fonts are a
special case in which every character has the same width.

2. The text rendering engine does contextual glyph substitution, positioning,
kerning, etc.  You cannot determine the width of a string by summing the
nominal widths of the separate characters; you can only determine the width
of a *specific text string*.

Xft and Xaw3dXft are limited to option 1.  Option 2 would be a huge problem
for the Text widget.

### <a name="improblems"></a>Input method troubleshooting

Input methods are associated with Text widgets and with the VendorShell.

The X Input Method (XIM) protocol involves both Xlib and separate input
method software.  Misbehavior of either one prevents it from working.

If the XMODIFIERS environment variable is set to a value that is not in the
expected form `@im=name`, Xlib will not open *any* input method.

Characters that are not in the repertoire of the currently active [C
locale](#locales) are silently eaten.

Using default values for everything unfortunately does something stupid:  it
opens a builtin default input method provided by Xlib with the default "C"
locale.  Since the "C" locale is limited to ASCII, it is better to set openIm
to False (see [VendorShell](#VendorShell)) and have no input method at all,
because then at least Latin-1 accented characters from an international
keyboard will work.

For any input method style other than Root, Xlib requires a font set.  It
does not matter that the input method is not going to use it.  The default
font set suffices if Xt actually loaded one.  The problem happens when Xt
says this:

    Warning: Missing charsets in String to FontSet conversion
    Warning: Unable to load any usable fontset

Then the default font set is null and XCreateIC will always fail, disabling
the input method.  To get around this, provide a font set with XtNfontSet
when creating a Text widget.  It is not necessary to set international to
true—the Text widget can go on using a FreeType or core font rather than the
font set.  It is not even necessary for the font set to cover all of the
charsets.  It just has to exist.

Proof of concept with IBus 1.5.25:

- Launch:  `ibus-daemon --xim &`
- Configuration:  IBus Preferences; Emoji tab, Unicode code point = &lt;Control&gt;&lt;Shift&gt;u
- Compatible styles are OverSpot2 and Root.
- Control-Shift-u brings up a preedit window.  Enter a hex value and hit Enter
  or Space.  The corresponding Unicode character is inserted.
- With style OverSpot2, the preedit window appears in the wrong place and
  moves to the insert point on the next keypress.
- With style Root, the preedit window appears in the wrong place and moves to
  the bottom of the Text window on the next keypress.

Proof of concept with Fcitx 4.2.9.8:

- Launch:  `fcitx -u fcitx-kimpanel-ui`
- Configuration:
    - Input Method tab:  + at bottom, add unicode (M17N)
    - Global Config tab:  Show Advanced Options; Program tab, Default Input Method State = Active
    - Don't know where the hotkey for Unicode entry is configured
- Compatible styles are OverTheSpot, OverSpot2, and Root.
- Control-u brings up a preedit window.  Enter exactly four hex digits and the
  corresponding Unicode character is inserted.
- The preedit window appears at the insert point for OverTheSpot and OverSpot2
  and at the bottom of the Text window for Root.  The initial position glitch
  that IBus has does not occur.
- There is no visible difference between OverTheSpot and OverSpot2; no status
  area appears.
- In the default "C" locale, no characters get through—not even ASCII.

### <a name="subwidgetproblem"></a>Access to contained sub-widgets

The good ways of configuring widgets are:

- Setting global resource defaults in the X resource manager when the
  configuration should apply to all instances
- Providing arguments to Xt[Va]CreateManagedWidget when the configuration is
  intended for specific instances
- Using Xt[Va]SetValues when needed to make changes after widget creation

The complication happens when a widget automatically creates some contained
sub-widgets.  Apart from global resource defaults, there isn't a standard way
for the application to configure those sub-widgets at creation time or
afterward.  Access to sub-widgets can occur in one of four ways:

1. The parent can forward resource settings to the sub-widgets.
2. The parent can let the application retrieve the sub-widgets through a
   resource or arbitrary exported function.
3. If the parent is a subclass of Composite (from Xt), a child can be
   retrieved by name using `XtNameToWidget(parent, "name")`.
4. The application can include the "private" header file for the parent
   widget and get the widget directly from a private variable.

AsciiText, which is *not* a subclass of Composite, creates a TextSrc, a
TextSink, and 0 to 2 Scrollbars that are named "textSource", "textSink",
"hScrollbar", and "vScrollbar" respectively.  It forwards all resources to
the TextSrc and TextSink, but only mouseWheel to the scrollbars.  The
sub-widgets can be retrieved using the functions XawTextGetSource,
XawTextGetSink, XawTextGetVbar, and XawTextGetHbar.

Viewport (Composite) creates a ThreeD, 0 to 2 Scrollbars, and a generic
widget that are named "threeD", "horizontal", "vertical", and "clip"
respectively.  The only resource forwarded is mouseWheel (to the scrollbars).
The sub-widgets can be retrieved by name using XtNameToWidget.

SimpleMenu (Composite) creates a ThreeD named "threeD" and optionally an
smeBSB object named "menuLabel".  No resources are forwarded to the ThreeD.
The menu label receives only the label text and a hardcoded justify (=
XtJustifyCenter).  They can be retrieved by name using XtNameToWidget.

Dialog (Composite) creates a text Label, an optional icon Label, and an
optional AsciiText named "label", "icon", and "value" respectively.  The
label, icon, and value resources are forwarded as applicable, but other
resources are not.  Command widgets that are added using XawDialogAddButton
are created with application-provided names but null resource lists.  The
sub-widgets can be retrieved by name using XtNameToWidget.

Paned (Composite) creates any number of Grip widgets, all with the name
"grip".  It only makes sense to configure them with global defaults.

### <a name="noconvert"></a>String conversion does not work in ArgLists

If you specify a color name in a resource string that is loaded by xrdb or
provided in fallback resources given to Xt[Va]AppInitialize, like this:

    *List.highlight: yellow

It is automatically converted to a Pixel, as you would expect.  But if you
try to do the analogous thing in an ArgList given to Xt[Va]CreateWidget, like
this:

    XtNhighlight, "yellow"

It doesn't work.  Instead, the string pointer is cast directly to a Pixel,
resulting in a weird shade of green every time.  The same calamity befalls
the font and layout resources, generally leading to a crash as the pointer
does not point to what the code expects.  No warning is given because
everything is cast to XtArgVal (long).

To specify these resources in an ArgList, you need to get an instance of the
type that the resource requires (Pixel, XFontStruct, or LayoutPtr) or
explicitly call the string-to-X converter function, which is also a pain;
e.g.:

    Pixel getPixel (Widget w, String colorname) {
      Pixel pixel;
      XrmValue from = {strlen(colorname), (XtPointer)colorname},
                 to = {sizeof(pixel), (XtPointer)&pixel};
      if (!XtConvertAndStore(w, XtRString, &from, XtRPixel, &to)) {
        fprintf(stderr, "Conversion of %s to Pixel failed\n", colorname);
        exit(0);
      }
      return pixel;
    }

This problem was *avoided* for xftFont by explicitly making the resource a
string instead of an XftFont pointer.


## <a name="migration"></a>Version 1.x to 2.0 migration

Summary of backward-incompatible changes:

**Improved naming consistency**

In general, the name is styled as [lib]Xaw3dXft.  The pkg-config file is an
exception:  for consistency with Xaw and Xaw3d, which use xaw7.pc and
xaw3d.pc respectively, it's xaw3dxft.pc.  The following table shows the
resulting changes.

Context                 | 1.x                   | 2.x
:---                    | :---                  | :---
pkg-config package name | libxaw3dxft           | xaw3dxft
include path            | X11/Xaw3dxft          | X11/Xaw3dXft
docs path               | share/doc/libxaw3dxft | share/doc/libXaw3dXft
library file name       | libXaw3dxft (.a, .so) | libXaw3dXft (.a, .so)

Those name changes fortuitously allow versions 1.x and 2.x of the library
to coexist without conflict.  However, all references to the old names must
be updated to use the new library:

Context                 | Where relevant
:---                    | :---
pkg-config package name | configure.ac PKG_CHECK_MODULES
include path            | Source code #includes; CPPFLAGS
docs path               | Doesn't matter
library file name       | If not using pkg-config, Makefile LIBS

**Deleted the --enable-internationalization and --enable-multiplane-bitmaps configure options**

They are now permanently enabled.

**Retired global struct Xaw3dXftData**

Applications no longer do GET_XAW3DXFT_DATA and modify a global struct.
Most features are now accessed through normal Xt widget resources.

1.x struct Xaw3dXftData field  | 2.x replacement
:----------------------------  | :--------------
border_hack                    | deleted (necessary workaround always on)
button_dashed                  | Command.highlightDashed resource
button_inverse                 | deleted (button presses always get inverse)
default_font, default_fontname | xftFont resource
edit_delete_alternative        | Text.editSelect resource
encoding                       | encoding resource
hilit_color                    | highlight resource
insensitive_twist              | deleted (all insensitive widgets are stippled)
menu_spacing                   | SmeBSB.vertSpace resource
multi_column_menu              | SimpleMenu.multiColumn resource
no_hilit_reverse               | highlightStyle resource
proc                           | See below
show_tips                      | global Boolean Xaw3dXftShowTips
string_hilight                 | N/A, internal state variable
string_use_pixmap              | deleted (workaround not needed anymore)
text_bg_hilight                | highlightStyle resource
text_bg_hilight_color          | highlight resource
text_fg_alternate_color        | N/A, internal state variable
text_sb_right                  | Text.useRight resource
tip_background_color           | Tip.background resource
tip_do_grab                    | Tip.grab resource

The global functions that were available through the Xaw3dXftProc struct in
the proc field or the private header Xaw3dXftP.h have been moved or
replaced as follows.

Xaw3dXftProc | Xaw3dXftP.h | 2.x replacement
:--- | :--- | :---
set_default_hilit_color | Xaw3dXftSetDefaultHilitColor | highlight resource
set_hilit_color         | Xaw3dXftSetHilitColor        | highlight resource
set_default_fontname    | Xaw3dXftSetDefaultFontName   | xftFont resource
set_insensitive_twist   | Xaw3dXftSetInsensitiveTwist  | deleted (all insensitive widgets are stippled)
get_font                | Xaw3dXftGetFont              | Xaw3dXftGetFont in CommonP.h
text_width              | Xaw3dXftTextWidth            | Xaw3dXftSizeAnyString in AnyStringP.h
draw_string             | Xaw3dXftDrawString           | Xaw3dXftDrawAnyString in AnyStringP.h
get_scrollbar           | Xaw3dXftGetScrollbar         | XawTextGetVbar and XawTextGetHbar in Text.h; for Viewport, XtNameToWidget with names "vertical" and "horizontal"
handle_mousewheel       | Xaw3dXftHandleMouseWheel     | mouseWheel resource
set_mousewheel_handler  | Xaw3dXftSetMouseWheelHandler | mouseWheel resource
set_mousewheel_steps    | Xaw3dXftSetMouseWheelSteps   | mouseWheel resource

The signature of Xaw3dXftGetFont changed:  replace display with object.  The
AnyString functions are significantly different than the functions they
replaced.

**Changed implementation of tips**

See [Tip](#Tip) for new usage.  (N.B., the Tip widget in Xaw remains
undocumented, and the implementations in Xaw and Xaw3d were already
incompatible.)

**Changed default size of Label widgets**

The default size of Label widgets (which includes subclasses like Command
buttons) has increased by 2×shadowWidth in both dimensions.  The shadow
widths were previously unaccounted for, causing display glitches.

**Eliminated header include cycles**

Applications that include Text.h might now need to add includes for
TextSrc.h, TextSink.h, AsciiSrc.h, and/or AsciiSink.h, which are no longer
included by Text.h.

**Replaced List.colorSwitch with new FileBrowser widget**

The undocumented colorSwitch resource of List was used in the file browser of
XPaint to apply different foreground colors depending on file type.  The new
[FileBrowser](#filebrowser) widget is a more complete solution to that
particular use case.

## <a name="rationale"></a>Rationale for features removed in 2.0

### no_hilit_reverse extra highlighting behaviors

In Xaw3dXft 1.x, the global variable no_hilit_reverse had the following
context-dependent effects on List and SmeBSB:

font system | no_hilit_reverse | List item click | Menu item mouseover
:---: | :---: | :--- | :---
core | 0 | Reverse fg/bg colors       | Shadows
core | 1 | fg = bg; bg ^= hilit_color | Reverse fg/bg colors
Xft  | 0 | Black outline              | Shadows
Xft  | 1 | bg ^= hilit_color          | fg and bg ^= hilit_color

It was not obvious which behaviors were intended.  I made an opinionated
decision to reduce the options to Xaw-style reversal, Xaw3d-style shadows,
and changing the background color only.

### insensitive_twist

The remarkably complex insensitive_twist feature of Xaw3dXft 1.x seemed in
totality to be a poor substitute for the stippling that was done with core
fonts.  Since stippling was successfully implemented for Xft text, there was
no reason to keep insensitive_twist.

### button_inverse

In Xaw3dXft 1.x, the global variable button_inverse had the following
effects:

font system | button_reverse | Command button click
:---: | :---: | :---
core | 0 | Label text vanishes
core | 1 | Reverse fg/bg colors
Xft  | 0 | Nothing
Xft  | 1 | Nothing

In other words, it was a completely broken feature, so nothing was lost by
deleting it.  The original Xaw-style color reversal now works for Xft.

### menu_spacing

The menu_spacing variable of Xaw3dXft 1.x did two different things.  First,
the vertical pitch of menu items was padded by menu_spacing pixels.  That was
redundant with and cumulative with the relative vertSpace adjustment already
provided by Xaw.  Second, the line spacing of multi-line Tip text was padded
by 3×menu_spacing pixels.  That was both unexpected and annoying.  If a line
spacing adjustment is needed, it should be implemented in the standard way as
a relative line spacing multiplier that is applicable to any multi-line text.
It's not clear that it's needed.

### proc structure

The Xaw3dXftProc struct may have been inspired by the Xt idiom in which the
equivalent of a C++ protected function is implemented by giving subclasses
access to function pointers.  For functions in the global namespace that an
application might use, it's just extra indirection.

### Repeater flash

The flash feature of the Repeater widget does not work in Xaw and has no
reasonable implementation that works on a modern X server.  It needs
immediate, synchronous updating of the display.


## <a name="oddities"></a>Oddities

Xaw3dXft oddities:

- The second X in Xaw3dXft is extra, but renaming the whole library at this
  point would only cause more people to lose track of it.
- There are a lot of different ways for a character to fail.  Depending on
  the mode of failure, the font system in use, and the selected font, the
  character might be replaced by any of '?', '�', '□', a box drawn with
  dotted lines, or a space, or it might disappear entirely, becoming a
  zero-width character.
- In a Text widget, if scrollHorizontal is set to XawtextScrollWhenNeeded,
  there is only one long line, and the long line is occupying the space where
  the horizontal scrollbar goes, it's a catch-22.  Either you need a
  horizontal scrollbar and don't have it or you have it and don't need it.

Xaw/Xaw3d oddities inherited by Xaw3dXft:

- Label and SmeBSB have different options for pixmaps and text for no reason.
  Label can have a left pixmap but not a right one.  SmeBSB can have both
  left and right pixmaps but not a primary one that replaces the text.
- The layout of lists and menus is completely different.
- The international resource and callbacks list that logically belong to
  SmeBSB are instead placed in a vacuous superclass, Sme.  The SmeLine
  subclass has no use for them.
- The search/replace/insert file actions of Text can be used recursively
  within the blanks of the pop-up dialogs that they launch.
- Xaw implemented conversions between Mb and Wc using the esoteric Xlib
  functions XwcTextListToTextProperty, XmbTextListToTextProperty, and
  XwcTextPropertyToTextList.  Xaw3dXft uses the C library for these
  conversions.

"Internationalized" text support in Xlib:

- XCreateFontSet is frustratingly choosy about which fonts it will work with
  and frequently fails for no apparent reason, even in cases where the plain
  old XDrawString16 does quite well at covering the Basic Multilingual Plane.
- The font set functions Xutf8TextEscapement, Xutf8Draw[Image]String, and the
  corresponding Xwc\* functions are all implemented using a translation to Mb
  (see libx11/modules/om/generic/omDefault.c).  They fail if the locale's
  codeset doesn't support the Unicode character repertoire and are useless
  for circumventing the locale dependency.
- <a name="fontsetfail"></a>The font set functions don't just use the first
  font that contains the needed character.  Instead, they first assign a font
  encoding by going down the list in /usr/share/X11/locale/\*/XLC_LOCALE.
  They choose the first encoding on the list that contains the needed
  character without regard to which encodings are covered by the font set.
  Then, they won't use any font unless it has *that* encoding.  For example,
  if the font set contains one big ISO10646-1 Unicode font, they'll fail on
  *plain ASCII* because they decided that ISO8859-1 is the one true encoding
  for those characters.  The issue and a PoC patch to fix it were [posted in
  2016](https://gitlab.freedesktop.org/xorg/lib/libx11/-/work_items/51) but
  there has been no response.
- The UTF-8 conversions implemented in libx11/src/xlibi18n/lcUniConv/utf8.h
  translate code points up to 0x7fffffff and generate up to 6 bytes per
  character.

Xlib and libXt have global disagreements about the plain old data types of
common parameters (like positions and dimensions) and about Bool/Boolean
(neither of which is C99 stdbool.h let alone C23 bool).

In Xt, there are Widgets that inherit from Core and there are non-widget
Objects that don't.  Arbitrary bad things happen if you use widget functions
on a non-widget Object, so to avoid confusion, both kinds are passed as type
Widget.


## <a name="history"></a>History

Kaleb Keithley originated libXaw3d in 1992 as a general replacement for the
[Athena Widgets (Xaw)](https://gitlab.freedesktop.org/xorg/lib/libxaw) of
X11.  libXaw3d 1.5, released 1998-05-14, was "based on the R6.1/R6.3/R6.4
Athena Widget set."

D. J. Hawkey Jr. took over as maintainer for libXaw3d 1.5E, released
2003-03-08.  "This release of Xaw3d is based on X.Org's X11R6.3 Athena
toolkit, with bits and pieces thrown in from other sources."  "There were no
public releases of 1.5A through 1.5D."

[X.Org took over maintenance for libXaw3d
1.6](https://gitlab.freedesktop.org/xorg/lib/libxaw3d), released 2012-01-21.
At that point, libXaw3d was effectively forked from libXaw R6.3 (ish).

Meanwhile, [Jean-Pierre Demailly originated
libXaw3dXft](https://sourceforge.net/projects/sf-xpaint/files/libxaw3dxft/)
in 2009-09 as a general replacement for libXaw3d.  libXaw3dXft 1.6.2,
released 2012-03-04, was based on a 2012-02-29 libXaw3d development snapshot.
The remaining changes from the final libXaw3d 1.6.2 release were merged in
libXaw3dXft 1.6.2b, released 2013-01-26.  At that point, libXaw3dXft was
effectively forked from libXaw3d.

Jean-Pierre Demailly released libXaw3dXft-1.6.2h on 2020-07-02.  [He passed
away on 2022-03-17](https://en.wikipedia.org/wiki/Jean-Pierre_Demailly).

[Dave Flater took over maintenance of
libXaw3dXft](https://github.com/DaveFlater/libXaw3dXft) on 2025-02-16.  The
previous [SourceForge
repo](https://sourceforge.net/projects/sf-xpaint/files/libxaw3dxft/), which
has libXaw3dXft as a subdirectory of the XPaint project, appears to be
[abandoned and
unrecoverable](https://sourceforge.net/p/forge/documentation/Abandoned%20Projects/).
The new repo is at
[https://github.com/DaveFlater/libXaw3dXft](https://github.com/DaveFlater/libXaw3dXft).


## <a name="todo"></a>To do

For planned changes, see the [Issues tab](https://github.com/DaveFlater/libXaw3dXft/issues) of the GitHub repo.
