//----------------------------------------------------------------------------
/** @file MoHexWasm.cpp

    Emscripten-only entry point for driving mohex from JavaScript.

    MoHexMain.cpp's main() blocks forever in GtpEngine::MainLoop(),
    reading HTP commands from std::cin. That's the right shape for a
    command-line program but not for a WASM module embedded in a
    browser, where there's no real stdin and JS needs to call in one
    command at a time and get a response back. Since mohex_command()'s
    MCTS search blocks the calling thread, the embedder is expected to
    call it from a Web Worker it already controls, not the page's main
    thread (see src/mohex/CMakeLists.txt for why this module doesn't
    use -sPROXY_TO_PTHREAD itself).

    This file mirrors MoHexMain.cpp's one-time setup, then exposes a
    single exported function -- mohex_command() -- that runs one HTP
    command through the existing GtpEngine::ExecuteCommand() and hands
    the response back as a C string. -sEXIT_RUNTIME=0 (see
    src/mohex/CMakeLists.txt) keeps the engine alive after main()
    returns so later calls to mohex_command() still work.
*/
//----------------------------------------------------------------------------

#include <emscripten.h>

#include "SgSystem.h"

#include "config.h"
#include "Misc.hpp"
#include "MoHexEngine.hpp"
#include "MoHexPlayer.hpp"
#include "MoHexProgram.hpp"

using namespace benzene;

//----------------------------------------------------------------------------

namespace {

const char* build_date = __DATE__;

MoHexEngine* g_engine = 0;

} // namespace

//----------------------------------------------------------------------------

extern "C" {

EMSCRIPTEN_KEEPALIVE
int mohex_init()
{
    if (g_engine)
        return 1;
    try
    {
        // Default to a small board rather than CommonProgram's
        // --boardsize default of 13: board-size-dependent setup
        // (HexBoard/ICEngine tables) scales with board size, so
        // starting smaller leaves a bit more of the memory ceiling
        // free for the actual search. (The bulk of mohex's WASM
        // memory footprint is board-size-independent -- see the
        // DFS/DFPN transposition table comment in
        // src/commonengine/CommonHtpEngine.cpp -- this just trims
        // what's left.) HTP "boardsize" can still switch sizes later,
        // but doing so live adds to, rather than replaces, this
        // construction-time footprint; pick a size once per session.
        char progname[] = "mohex";
        char boardsizeFlag[] = "--boardsize";
        char boardsizeValue[] = "7";
        char* argv[] = { progname, boardsizeFlag, boardsizeValue };
        int argc = 3;
        MiscUtil::FindProgramDir(argc, argv);
        static MoHexProgram program(VERSION, build_date);
        BenzeneEnvironment::Get().RegisterProgram(program);
        program.Initialize(argc, argv);
        static MoHexPlayer player;
        g_engine = new MoHexEngine(program.BoardSize(), player);
    }
    catch (const std::exception& e)
    {
        fprintf(stderr, "mohex_init failed: %s\n", e.what());
        return 0;
    }
    return 1;
}

/** Runs a single HTP command line and returns its response.
    Mirrors GTP wire-style framing (a leading "= " on success, "? " on
    failure) without the id/blank-line bookkeeping MainLoop() would add
    -- callers only need to call this one at a time and read the string
    back; concurrent calls aren't supported (there is one shared
    response buffer). */
EMSCRIPTEN_KEEPALIVE
const char* mohex_command(const char* line)
{
    static std::string response;
    if (! g_engine)
    {
        response = "? engine not initialized; call mohex_init() first";
        return response.c_str();
    }
    try
    {
        response = "= " + g_engine->ExecuteCommand(line);
    }
    catch (const GtpFailure& f)
    {
        response = "? " + f.Response();
    }
    catch (const std::exception& e)
    {
        response = std::string("? ") + e.what();
    }
    return response.c_str();
}

} // extern "C"

//----------------------------------------------------------------------------

int main()
{
    mohex_init();
    return 0;
}
