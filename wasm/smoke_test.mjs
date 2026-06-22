// Smoke test for the mohex WASM build (see wasm/README.md).
//
// Loads build_wasm/src/mohex/mohex.js, initializes the engine, and runs
// a genmove on a fresh 7x7 board and (in a separate session) on an
// 11x11 board, asserting a legal-looking move comes back each time.
//
// Usage:
//   node wasm/smoke_test.mjs <path-to-mohex.js>

import path from "node:path";
import { pathToFileURL } from "node:url";

const mohexJsPath = process.argv[2];
if (!mohexJsPath) {
    console.error("usage: node smoke_test.mjs <path-to-mohex.js>");
    process.exit(1);
}

const MoHexModule = (await import(pathToFileURL(path.resolve(mohexJsPath)).href)).default;

function run(mod, line) {
    const cmd = mod.cwrap("mohex_command", "string", ["string"]);
    const resp = cmd(line);
    console.log(`>>> ${line}\n${resp}`);
    return resp;
}

function isLegalMoveResponse(resp) {
    return /^= [a-z][0-9]+\s*$/i.test(resp.trim());
}

async function playOneMove(boardsize, color, maxTime, maxMemoryBytes) {
    // Each session gets a fresh module instance: mohex's per-process
    // setup (transposition tables, board structures) is sized once at
    // construction and isn't freed on a live "boardsize" change, so a
    // single session should pick one board size (see the memory-ceiling
    // comment in src/mohex/CMakeLists.txt).
    const mod = await MoHexModule({ printErr: (s) => console.error("[mohex]", s) });
    const init = mod.cwrap("mohex_init", "number", []);
    if (init() !== 1)
        throw new Error("mohex_init() failed");

    run(mod, `boardsize ${boardsize}`);
    run(mod, "param_mohex num_threads 1");
    run(mod, `param_mohex max_memory ${maxMemoryBytes}`);
    run(mod, `param_mohex max_time ${maxTime}`);
    const move = run(mod, `genmove ${color}`);
    if (!isLegalMoveResponse(move))
        throw new Error(`genmove did not return a legal move: ${move}`);
    return move;
}

const QUARTER_GB = 256 * 1024 * 1024;

await playOneMove(7, "black", 2, QUARTER_GB);
console.log("=== 7x7 genmove: PASS ===");

await playOneMove(11, "white", 3, QUARTER_GB);
console.log("=== 11x11 genmove: PASS ===");

console.log("ALL CHECKS PASSED");
