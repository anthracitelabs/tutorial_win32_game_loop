#!/bin/bash
mkdir -p ./build
pushd ./build
c++  ../code/sdl3_game_loop.cpp -o sdl_game -DENABLE_DEBUG_OVERLAY=1 -lGL `pkg-config --cflags --libs sdl3`
popd



#cl %CommonCompilerFlags% /I "%SDL_HOME%/include" ..\code\sdl3_game_loop.cpp "%SDL_HOME%/lib/x64/sdl3.lib" opengl32.lib /link %link%

