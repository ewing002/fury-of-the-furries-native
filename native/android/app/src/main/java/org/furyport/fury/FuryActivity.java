package org.furyport.fury;

import org.libsdl.app.SDLActivity;

/* SDL2 runs the native port (libmain.so: src/main.cpp main()) in its own thread. */
public class FuryActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "main" };
    }
}
