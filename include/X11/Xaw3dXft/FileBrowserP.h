/*
  File browser widget, subclass of List

  Copyright © 2026 David Flater
  X11 license (as per the historical licenses that the package inherits)
*/

#pragma once

#include <limits.h>
#include <X11/Xaw3dXft/FileBrowser.h>
#include <X11/Xaw3dXft/ListP.h>

// Nothing new in the class record (same as List)
typedef struct _FileBrowserClassRec {
  CoreClassPart        core_class;
  SimpleClassPart      simple_class;
  ListClassPart        list_class;
} FileBrowserClassRec;

extern FileBrowserClassRec fileBrowserClassRec;

// New fields for the FileBrowser instance record
typedef struct {
  // Resources
  Pixel directoryColor, targetFileColor;
  String directory;
  void *targetFileProc;

  // Private state
  GC directory_GC, targetFile_GC,
     xor_directorybg_GC, xor_targetFilebg_GC;
  XftColor xftdirectory, xfttargetFile;
  // Shadow list and nitems so that I only free memory that belongs to me
  String *list_shadow;
  Cardinal nitems_shadow;
  // Shadow directory resource to detect changes
  char raw_dir_shadow[PATH_MAX];
  // Normalized directory name and its length (which will never be 0)
  char dir_shadow[PATH_MAX];
  size_t dir_shadow_len;
} FileBrowserPart;

// Instance record
typedef struct _FileBrowserRec {
  CorePart        core;
  SimplePart      simple;
  ListPart        list;
  FileBrowserPart filebrowser;
} FileBrowserRec;
