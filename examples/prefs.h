// User preferences for examples

#include "config.h"

#ifndef favoriteCoreFont
// This classic font is missing a lot of characters
#define favoriteCoreFont "-adobe-helvetica-bold-r-normal-*-34-*-*-*-*-*-iso10646-1"
// This TTF font has more characters but is rendered poorly
// #define favoriteCoreFont "-*-liberation sans-bold-r-normal-*-34-*-*-*-*-*-iso10646-1"
#endif

// If Libertinus isn't installed, you'll get some sans font
#ifndef favoriteXftFont
#define favoriteXftFont "Libertinus Sans-18"
#endif

#if WIDGETS == 2
#define favoriteFontResource "*xftFont: " favoriteXftFont
#else
#define favoriteFontResource "*font: " favoriteCoreFont
#endif
