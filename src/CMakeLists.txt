add_subdirectory( book/ )
add_subdirectory( hex/ )
add_subdirectory( util/ )
add_subdirectory( solver/ )
add_subdirectory( commonengine/ )
add_subdirectory( simpleplayers/ )
add_subdirectory( mohex/ )
add_subdirectory( gtpengine/ )
add_subdirectory( smartgame/ )
if (NOT EMSCRIPTEN)
    # wolve, jingyang, and pattern_precomputation are separate
    # executables mohex doesn't link against; skip them for the
    # Emscripten/WASM build to keep it focused on mohex.
    add_subdirectory( precomputation/ )
    add_subdirectory( wolve/ )
    add_subdirectory( jingyang/ )
endif()
