package org.furyport.fury;

import org.libsdl.app.SDLActivity;

/* Az SDL2 a natív portot (libmain.so: src/main.cpp main()) saját szálon futtatja. */
public class FuryActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "main" };
    }
}
