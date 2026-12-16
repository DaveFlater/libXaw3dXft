/*
  File browser widget, subclass of List

  Copyright © 2026 David Flater
  X11 license (as per the historical licenses that the package inherits)
*/

#pragma once

#include <X11/Xaw3dXft/List.h>

/* Resources (in addition to those inherited from List):

  Name               Class              RepType    Default Value
  ----               -----              -------    -------------
  directory          Directory          String     "/"
  directoryColor     DirectoryColor     Pixel      XtDefaultForeground
  targetFileColor    TargetFileColor    Pixel      XtDefaultForeground
  targetFileProc     TargetFileProc     Pointer    {return False;}

  The list itself is managed by FileBrowser and should not be touched by the
  application.
*/

extern WidgetClass fileBrowserWidgetClass;
typedef struct _FileBrowserClassRec *FileBrowserWidgetClass;
typedef struct _FileBrowserRec      *FileBrowserWidget;

// This is the type of function that the targetFileProc resource gets.
// Return True if the file named should be displayed with targetFileColor.
typedef Boolean (*_XawTargetFileProc) (String absolute_pathname);

/******************************************************************
 *
 * Exported Functions
 *
 *****************************************************************/

_XFUNCPROTOBEGIN

// Returns a static buffer containing the canonicalized absolute pathname
// corresponding to the currently selected file.  Returns NULL if nothing is
// highlighted or there is a problem with the file (e.g., it's a broken
// symlink).
extern String XawFileBrowserGetPath (FileBrowserWidget fb);

// Returns True if the currently selected file is a directory or a symlink to
// a directory.  Returns False if nothing is highlighted.
extern Boolean XawFileBrowserIsDirectory (FileBrowserWidget fb);

_XFUNCPROTOEND
