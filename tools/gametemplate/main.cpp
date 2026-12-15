#include <aether/api/aetherapi.h>

#include <SDL.h>

// The application, its first screen and the window title come from the
// aether_create_app / aether_boot_screen / get_window_name hooks in
// ##GAMENAME##App.cpp.
int main( int argc, char** argv )
{
    return aether_run_app(argc, argv);
}
