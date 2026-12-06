//////////////////////////////////////////////////////////////////////
// WindowSize.h
// Ours (2026-12-05), not part of the IGC.dll dump: sets the game's window size from config.ini [Display] Width/Height.
// The S22 main takes its size from LauncherOption.if DevModeIndex through a list of its own and falls back to 800x600
// (2026-12-05: indexes 3, 19, 22 and 254 all gave 800x600). It calls AdjustWindowRect with its WindowWidth/Height
// (0x0205E604/0x0205E608) right before CreateWindowEx, so the hook writes the configured size there and into the rect.
#ifndef WINDOWSIZE_H
#define WINDOWSIZE_H

namespace WindowSize
{
	void Init();	// call from the Init export, before the main's WinMain; does nothing when Width/Height are 0
}

#endif
