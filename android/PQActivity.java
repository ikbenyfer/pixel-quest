package nl.yf.pixelquest;

import org.libsdl.app.SDLActivity;

/* The SDL activity of Pixel Quest: the whole game is in libmain.so (src/main.c). */
public class PQActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL2", "main"};
    }
}
