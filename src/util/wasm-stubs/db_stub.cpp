//----------------------------------------------------------------------------
/** @file db_stub.cpp

    Implementation backing db.h -- see that file for why this exists.
    Every database operation fails; only db_create()/db_strerror() and the
    function-pointer table itself need to actually work so that the
    opening-book code paths in src/util/HashDB.hpp compile and link, and
    so that an explicit "book-open" command fails with a clear message
    rather than crashing.
*/
//----------------------------------------------------------------------------

#include "db.h"

#include <cstdlib>

namespace {

int StubOpen(DB*, void*, const char*, const char*, int, unsigned int, int)
{
    return -1;
}

int StubClose(DB* db, unsigned int)
{
    std::free(db);
    return 0;
}

int StubGet(DB*, void*, DBT*, DBT*, unsigned int)
{
    return DB_NOTFOUND;
}

int StubPut(DB*, void*, DBT*, DBT*, unsigned int)
{
    return -1;
}

int StubSync(DB*, unsigned int)
{
    return 0;
}

int StubCursor(DB*, void*, DBC**, unsigned int)
{
    return -1;
}

int StubStat(DB*, void*, void*, unsigned int)
{
    return -1;
}

void StubErr(DB*, int, const char*, ...)
{
    // No-op: there is nothing to report against.
}

} // namespace

extern "C" int db_create(DB** dbp, void* /* dbenv */, unsigned int /* flags */)
{
    DB* db = static_cast<DB*>(std::malloc(sizeof(DB)));
    if (! db)
        return -1;
    db->open = &StubOpen;
    db->close = &StubClose;
    db->get = &StubGet;
    db->put = &StubPut;
    db->sync = &StubSync;
    db->cursor = &StubCursor;
    db->stat = &StubStat;
    db->err = &StubErr;
    *dbp = db;
    return 0;
}

extern "C" const char* db_strerror(int /* error */)
{
    return "Berkeley DB is not available in this WASM build "
           "(opening book is unsupported)";
}
