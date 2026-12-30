personal project, not related to Valve.

how it work:
simple external read-only bunnyhop test tool for cs2 written in c++.
it open the game process with PROCESS_VM_READ, read m_fFlags from dwLocalPlayerPawn via ReadProcessMemory.
when cs2 window is focused and spacebar is held while on ground (flag bit 0), it send a quick 'P' key press with keybd_event (bind jump to P in game).

important:
the dumped Cs2 headers are not included in this repo because the code dont use them.
u need to manually update the offsets (dwLocalPlayerPawn and m_fFlags) inside `cs2autobunnyhop/offsets.h` after cs2 updates.
