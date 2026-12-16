/*
  File browser widget, subclass of List

  Copyright © 2026 David Flater
  X11 license (as per the historical licenses that the package inherits)
*/

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <X11/Xaw3dXft/CommonP.h>
#include <X11/Xaw3dXft/Encoding.h>
#include <X11/Xaw3dXft/FileBrowserP.h>
#include <X11/Xaw3dXft/XawInit.h>

/****************************************************************
 *
 * Full class record constant
 *
 ****************************************************************/

#define offset(field) XtOffsetOf(FileBrowserRec, field)

static Boolean defaultTargetFileProc ([[maybe_unused]] String filename) {
  return False;
}

static XtResource resources[] = {
  {XtNdirectory,  XtCDirectory, XtRString, sizeof(String),
    offset(filebrowser.directory), XtRString, NULL},
  {XtNdirectoryColor, XtCDirectoryColor, XtRPixel, sizeof(Pixel),
    offset(filebrowser.directoryColor), XtRString, XtDefaultForeground},
  {XtNtargetFileColor, XtCTargetFileColor, XtRPixel, sizeof(Pixel),
    offset(filebrowser.targetFileColor), XtRString, XtDefaultForeground},
  {XtNtargetFileProc, XtCTargetFileProc, XtRPointer, sizeof(void *),
    offset(filebrowser.targetFileProc), XtRImmediate,
    (XtPointer)defaultTargetFileProc}
};

static void Initialize (Widget, Widget, ArgList, Cardinal *);
static Boolean SetValues (Widget, Widget, Widget, ArgList, Cardinal *);
static void Destroy (Widget);
static void ListGCSelectProc (Widget w, int item, GC *item_normal_GC,
  GC *item_xor_fgbg_GC, XftColor **item_xftfg);

FileBrowserClassRec fileBrowserClassRec = {
  {
/* core_class fields */
    /* superclass	  	*/	(WidgetClass)&listClassRec,
    /* class_name	  	*/	"FileBrowser",
    /* widget_size	  	*/	sizeof(FileBrowserRec),
    /* class_initialize   	*/	XawInitializeWidgetSet,
    /* class_part_initialize	*/	NULL,
    /* class_inited       	*/	FALSE,
    /* initialize	  	*/	Initialize,
    /* initialize_hook		*/	NULL,
    /* realize		  	*/	XtInheritRealize,
    /* actions		  	*/	NULL,
    /* num_actions	  	*/	0,
    /* resources	  	*/	resources,
    /* num_resources	  	*/	XtNumber(resources),
    /* xrm_class	  	*/	NULLQUARK,
    /* compress_motion	  	*/	TRUE,
    /* compress_exposure  	*/	FALSE,
    /* compress_enterleave	*/	TRUE,
    /* visible_interest	  	*/	FALSE,
    /* destroy		  	*/	Destroy,
    /* resize		  	*/	XtInheritResize,
    /* expose		  	*/	XtInheritExpose,
    /* set_values	  	*/	SetValues,
    /* set_values_hook		*/	NULL,
    /* set_values_almost	*/	XtInheritSetValuesAlmost,
    /* get_values_hook		*/	NULL,
    /* accept_focus	 	*/	NULL,
    /* version			*/	XtVersion,
    /* callback_private   	*/	NULL,
    /* tm_table		   	*/	XtInheritTranslations,
    /* query_geometry		*/      XtInheritQueryGeometry,
    /* display_accelerator	*/	XtInheritDisplayAccelerator,
    /* extension		*/	NULL
  },
/* Simple class fields initialization */
  {
    /* change_sensitive		*/	XtInheritChangeSensitive
  },
/* List class fields initialization */
  {
    /* GCSelectProc */                  ListGCSelectProc
  }
/* FileBrowser has no class fields */
};

WidgetClass fileBrowserWidgetClass = (WidgetClass)&fileBrowserClassRec;

/****************************************************************
 *
 * Procedures
 *
 ****************************************************************/

#define VisualOf(w) (w->list.visual)

static void get_or_change_GCs (FileBrowserWidget fb) {
  Display *display = XtDisplay(fb);
  Visual *visual = VisualOf(fb);
  Colormap cmap = fb->core.colormap;
  const Pixel bg = fb->core.background_pixel;
  XGCValues values;
  values.graphics_exposures = False;
  values.function = GXxor;

  // directory
  {
    const Pixel fg = fb->filebrowser.directoryColor;

    // normal_GC
    if (fb->filebrowser.directory_GC)
      XtReleaseGC((Widget)fb, fb->filebrowser.directory_GC);
    fb->filebrowser.directory_GC = Xaw3dXftGetTextGC((Widget)fb, fg,
      fb->list.font, fb->simple.international);

    // xor_fgbg_GC
    values.foreground = fg ^ bg;
    if (fb->filebrowser.xor_directorybg_GC)
      XtReleaseGC((Widget)fb, fb->filebrowser.xor_directorybg_GC);
    fb->filebrowser.xor_directorybg_GC = XtGetGC((Widget)fb,
      GCForeground|GCFunction|GCGraphicsExposures, &values);

    // XftColor
    Xaw3dXftGetXftColor(display, visual, cmap, fg,
      &fb->filebrowser.xftdirectory);
  }

  // target file
  {
    const Pixel fg = fb->filebrowser.targetFileColor;

    // normal_GC
    if (fb->filebrowser.targetFile_GC)
      XtReleaseGC((Widget)fb, fb->filebrowser.targetFile_GC);
    fb->filebrowser.targetFile_GC = Xaw3dXftGetTextGC((Widget)fb, fg,
      fb->list.font, fb->simple.international);

    // xor_fgbg_GC
    values.foreground = fg ^ bg;
    if (fb->filebrowser.xor_targetFilebg_GC)
      XtReleaseGC((Widget)fb, fb->filebrowser.xor_targetFilebg_GC);
    fb->filebrowser.xor_targetFilebg_GC = XtGetGC((Widget)fb,
      GCForeground|GCFunction|GCGraphicsExposures, &values);

    // XftColor
    Xaw3dXftGetXftColor(display, visual, cmap, fg,
      &fb->filebrowser.xfttargetFile);
  }
}

// Call this to update the shadowed directory name and length whenever the
// directory resource changes.
static void changeDir (FileBrowserWidget fb) {
  String name_raw = fb->filebrowser.directory;
  assert(name_raw);
  // The man page for realpath is extremely clear that if you don't give it a
  // buffer of size PATH_MAX it will allocate one of size PATH_MAX.  There is
  // no other size for these buffers.
  char rpath[PATH_MAX];
  if (!realpath(name_raw, rpath)) {
    perror(name_raw);
    XtError("libXaw3dXft: FileBrowser directory is invalid");
  }
  size_t namelen = strlen(rpath);
  if (fb->filebrowser.dir_shadow)
    free(fb->filebrowser.dir_shadow);
  fb->filebrowser.dir_shadow = XtMalloc(namelen+2);
  strcpy(fb->filebrowser.dir_shadow, rpath);
  if (namelen == 0 || rpath[namelen-1] != '/')
    strcpy(fb->filebrowser.dir_shadow + namelen++, "/");
  fb->filebrowser.dir_shadow_len = namelen;
}

// Return static buffer containing directory + filename.
// No canonicalization is done here.
static String fullPath (FileBrowserWidget fb, String filename) {
  // See previous comments about realpath and PATH_MAX.  There's no
  // convincing case that these buffers should be dynamically sized.
  static char fpath[PATH_MAX];
  assert(filename);
  const size_t dirlen = fb->filebrowser.dir_shadow_len,
          filenamelen = strlen(filename);
  assert(dirlen + filenamelen < PATH_MAX);
  strcpy(fpath, fb->filebrowser.dir_shadow);
  strcpy(fpath + dirlen, filename);
  return fpath;
}

// Return static buffer containing the canonicalized absolute pathname or
// NULL if there is a problem with it (e.g., broken symlink).  Trailing
// slashes on directories are not provided.
static String realPath (FileBrowserWidget fb, String filename) {
  static char rpath[PATH_MAX];
  if (filename) {
    String fpath = fullPath(fb, filename);
    // realpath fails constantly, so do not print errors.
    return realpath(fpath, rpath);
  }
  return NULL;
}

String XawFileBrowserGetPath (FileBrowserWidget fb) {
  const int item = fb->list.is_highlighted;
  if (item < 0)
    return NULL;
  return realPath(fb, fb->list.list[item]);
}

// Return true if the thing is a directory.
static Boolean path_isDir (FileBrowserWidget fb, String path) {
  if (path) {
    struct stat st;
    if (stat(path, &st) < 0)
      return False;
    return S_ISDIR(st.st_mode);
  }
  return False;
}

// Return true if the thing is a directory.
static Boolean name_isDir (FileBrowserWidget fb, String filename) {
  return path_isDir(fb, realPath(fb, filename));
}

// Return true if the thing is a directory.
static Boolean dirent_isDir (FileBrowserWidget fb, struct dirent *d) {
  if (d->d_type == DT_UNKNOWN || d->d_type == DT_LNK)
    return name_isDir(fb, d->d_name);
  return d->d_type == DT_DIR;
}

Boolean XawFileBrowserIsDirectory (FileBrowserWidget fb) {
  const int item = fb->list.is_highlighted;
  if (item < 0)
    return False;
  String filename = fb->list.list[item];
  assert(filename);
  const size_t len = strlen(filename);
  assert(len);
  return filename[len-1] == '/';
}

static void ListGCSelectProc (Widget w, int item, GC *item_normal_GC,
GC *item_xor_fgbg_GC, XftColor **item_xftfg) {
  FileBrowserWidget fb = (FileBrowserWidget)w;
  String filename = fb->list.list[item];
  assert(filename);
  String rpath = realPath(fb, filename); // Can return NULL
  if (rpath && (*(_XawTargetFileProc)fb->filebrowser.targetFileProc)(rpath)) {
    *item_normal_GC = fb->filebrowser.targetFile_GC;
    *item_xor_fgbg_GC = fb->filebrowser.xor_targetFilebg_GC;
    *item_xftfg = &fb->filebrowser.xfttargetFile;
  } else {
    const size_t len = strlen(filename);
    assert(len);
    if (filename[len-1] == '/') {
      *item_normal_GC = fb->filebrowser.directory_GC;
      *item_xor_fgbg_GC = fb->filebrowser.xor_directorybg_GC;
      *item_xftfg = &fb->filebrowser.xftdirectory;
    }
  }
  // else leave them alone and List uses its usual color.
}

static int scandirFilter (const struct dirent *d) {
  return strcmp(d->d_name, ".");
}

static void scanDirectoryIntoList (Widget w) {
  FileBrowserWidget fb = (FileBrowserWidget)w;
  String dirPath = fb->filebrowser.directory;
  assert(dirPath);
  if (fb->filebrowser.list_shadow) {
    String *s = fb->filebrowser.list_shadow;
    for (Cardinal i=0; i<fb->filebrowser.nitems_shadow; ++i)
      free(s[i]);
    free(s);
  }
  struct dirent **namelist;
  int n = scandir(dirPath, &namelist, scandirFilter, alphasort);
  if (n < 0) {
    // Awkward!  There's no way out.  Add a fake ../ that they can use to
    // escape.
    fb->filebrowser.nitems_shadow = fb->list.nitems = 2;
    fb->filebrowser.list_shadow = fb->list.list = calloc(2, sizeof(String *));
    assert(fb->list.list);
    fb->list.list[0] = strdup("../");
    fb->list.list[1] = strdup(strerror(errno));
    assert(fb->list.list[0] && fb->list.list[1]);
  } else {
    assert(n); // I hope no file system deprives us of ..
    fb->filebrowser.nitems_shadow = fb->list.nitems = n;
    fb->filebrowser.list_shadow = fb->list.list = calloc(n, sizeof(String *));
    String *s = fb->list.list;
    assert(s);
    for (Cardinal i=0; i<n; ++i) {
      // Directories are displayed with a trailing slash.
      String name = namelist[i]->d_name;
      assert(name);
      const size_t namelen = strlen(name);
      assert(namelen);
      if (dirent_isDir(fb, namelist[i])) {
	s[i] = XtMalloc(namelen+2);
	strcpy(s[i], name);
	strcpy(s[i] + namelen, "/");
      } else {
	s[i] = XtMalloc(namelen+1);
	strcpy(s[i], name);
      }
      free(namelist[i]);
    }
    free(namelist);
  }
}

// Widget instance initialization (called after superclass init)
static void Initialize (Widget request, Widget new, ArgList args,
Cardinal *num_args) {
  FileBrowserWidget fb = (FileBrowserWidget)new;

  if (fb->list.encoding != XawTextEncoding8bit &&
      fb->list.encoding != XawTextEncodingUTF8 &&
      fb->list.encoding != XawTextEncodingMb)
    XtError("libXaw3dXft: FileBrowser encoding should match what you are using for\nfile names.  Plausible choices are UTF8, 8bit, or Mb.");

  // As in Label:  avoid surprises; always dup the string.
  fb->filebrowser.directory = strdup(fb->filebrowser.directory ?
    fb->filebrowser.directory : "/");
  assert(fb->filebrowser.directory);

  fb->filebrowser.directory_GC =
    fb->filebrowser.xor_directorybg_GC =
    fb->filebrowser.targetFile_GC =
    fb->filebrowser.xor_targetFilebg_GC =
    NULL;
  get_or_change_GCs(fb);
  fb->filebrowser.list_shadow = NULL;
  fb->filebrowser.nitems_shadow = 0;
  fb->filebrowser.dir_shadow = NULL;
  fb->filebrowser.dir_shadow_len = 0;

  changeDir(fb);
  scanDirectoryIntoList(new);
  _XawProtectedListChange(new, False);
}

/*
 * Set specified arguments into widget
 */

static Boolean SetValues (Widget current, Widget request, Widget new,
ArgList args, Cardinal *num_args) {
  FileBrowserWidget curfb = (FileBrowserWidget)current;
  FileBrowserWidget newfb = (FileBrowserWidget)new;
  Boolean redraw = False;

  // Notice if the colors or plain old font changed.  We need
  // get_or_change_GCs when international changes because the GCs need to
  // be writable if true and they need to have their font set if false.
  // Xaw does not allow international to change.
  if (curfb->filebrowser.directoryColor != newfb->filebrowser.directoryColor ||
      curfb->filebrowser.targetFileColor != newfb->filebrowser.targetFileColor ||
      curfb->core.background_pixel != newfb->core.background_pixel ||
      curfb->list.font->fid        != newfb->list.font->fid        ||
      curfb->simple.international  != newfb->simple.international) {
    get_or_change_GCs(newfb);
    redraw = True;
  }

  // Notice if the directory changed.
  if (curfb->filebrowser.directory != newfb->filebrowser.directory) {
    // Always dup the string.
    if (curfb->filebrowser.directory)
      free(curfb->filebrowser.directory);
    newfb->filebrowser.directory = strdup(newfb->filebrowser.directory ?
      newfb->filebrowser.directory : "/");
    assert(newfb->filebrowser.directory);
    changeDir(newfb);
    scanDirectoryIntoList(new);
    _XawProtectedListChange(new, True);
    newfb->list.is_highlighted = newfb->list.want_highlighted = NO_HIGHLIGHT;
    redraw = True;
  }

  if (!XtIsRealized(current))
    return False;

  return redraw;
}

static void Destroy (Widget w) {
  FileBrowserWidget fb = (FileBrowserWidget)w;
  if (fb->filebrowser.directory_GC)
    XtReleaseGC(w, fb->filebrowser.directory_GC);
  if (fb->filebrowser.xor_directorybg_GC)
    XtReleaseGC(w, fb->filebrowser.xor_directorybg_GC);
  if (fb->filebrowser.targetFile_GC)
    XtReleaseGC(w, fb->filebrowser.targetFile_GC);
  if (fb->filebrowser.xor_targetFilebg_GC)
    XtReleaseGC(w, fb->filebrowser.xor_targetFilebg_GC);
  if (fb->filebrowser.directory)
    free(fb->filebrowser.directory);
  if (fb->filebrowser.dir_shadow)
    free(fb->filebrowser.dir_shadow);
}
