file(GLOB mohex_SRC *.cpp *.hpp)
if (EMSCRIPTEN)
    # MoHexWasm.cpp (an Emscripten-only entry point exposing
    # mohex_command()/mohex_init() to JS, see that file) supplies its
    # own main(); drop the stdin/stdout-GTP-loop main() from
    # MoHexMain.cpp to avoid a duplicate symbol.
    list(FILTER mohex_SRC EXCLUDE REGEX ".*MoHexMain\\.cpp$")
else()
    list(FILTER mohex_SRC EXCLUDE REGEX ".*MoHexWasm\\.cpp$")
endif()
include_directories(${Boost_INCLUDE_DIRS})
include_directories(${top_srcdir}/src
        ${top_srcdir}/src/book
        ${top_srcdir}/src/hex
        ${top_srcdir}/src/util
        ${top_srcdir}/src/commonengine
        ${top_srcdir}/src/simpleplayers
        ${top_srcdir}/src/solver
        ${top_srcdir}/src/smartgame
        ${top_srcdir}/src/gtpengine)
#link_directories(/usr/local/Cellar/berkeley-db/6.2.23/lib/)
add_executable(mohex ${mohex_SRC})
target_link_libraries(mohex
        hex
        util
        book
        fuego_smartgame
        fuego_gtpengine
        solver
        commonengine
        simpleplayers
        ${Boost_LIBRARIES}
        #boost_system boost_filesystem boost_program_options boost_thread boost_date_time
        db)

if (EMSCRIPTEN)
    # PoC target: pthreads (mohex's MCTS search spawns a real
    # boost::thread even at num_threads=1, see SgUctSearch.cpp), a
    # 1GB hard memory ceiling, and the ~7MB share/ pattern-data
    # directory preloaded into the in-VFS path "/share" that
    # ABS_TOP_SRCDIR/DATADIR are redefined to point at (see top-level
    # CMakeLists.txt). mohex_command()/mohex_init() (MoHexWasm.cpp) are
    # exported for JS to call after the module loads.
    #
    # The 1GB ceiling was set empirically, not chosen up front: a 512MB
    # target (the original goal) was not reachable even after shrinking
    # the solver transposition tables (see DFS_HASHTABLE_BITS/
    # DFPN_HASHTABLE_BITS in src/commonengine/CommonHtpEngine.cpp, which
    # alone cut ~700MB of memory mohex allocated unconditionally at
    # startup but never uses during normal MCTS play). What's left --
    # pattern-gamma tables, board structures, and the MCTS search tree
    # itself -- still needs ~900MB-1GB total for a single board-size
    # session up to at least 11x11. Tested working: construct once at a
    # given board size, then genmove with max_memory up to 256MB. NOT
    # tested as supported: switching board size live mid-session (its
    # extra memory adds on top of, rather than replacing, the previous
    # size's footprint) -- a deployed app should pick a board size once
    # per session rather than resizing live.
    target_link_options(mohex PRIVATE
            -sNO_DISABLE_EXCEPTION_CATCHING
            # Deliberately NOT -sPROXY_TO_PTHREAD: that flag exists for
            # apps with a blocking main() that must be kept off the
            # browser's main thread. This module is a library --
            # mohex_command() is meant to be called from whatever
            # thread the embedder already chose (a Web Worker, so its
            # blocking MCTS search doesn't freeze the page; see the
            # plan's forward-path notes). mohex's own search
            # (SgUctSearch) spawns its own boost::thread workers via
            # plain -pthread regardless of which thread calls in.
            -pthread
            -sPTHREAD_POOL_SIZE=8
            -sALLOW_MEMORY_GROWTH=1
            -sINITIAL_MEMORY=67108864
            -sMAXIMUM_MEMORY=1073741824
            -sMODULARIZE=1
            -sEXPORT_ES6=1
            -sEXPORT_NAME=MoHexModule
            # "node" is included alongside web/worker so this module can
            # be smoke-tested headlessly via Node's worker_threads
            # (same PROXY_TO_PTHREAD mechanism browsers drive via Web
            # Workers) without needing a real browser + COOP/COEP
            # headers in this environment.
            -sENVIRONMENT=web,worker,node
            -sFORCE_FILESYSTEM=1
            -sEXIT_RUNTIME=0
            -sEXPORTED_FUNCTIONS=_mohex_command,_mohex_init,_main
            -sEXPORTED_RUNTIME_METHODS=ccall,cwrap
            --preload-file ${top_srcdir}/share@/share
            )
endif()
