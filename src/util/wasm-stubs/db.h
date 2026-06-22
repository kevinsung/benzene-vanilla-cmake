//----------------------------------------------------------------------------
/** @file db.h

    Minimal stand-in for Berkeley DB's <db.h>, used only when building
    mohex for Emscripten/WASM, where linking real libdb is impractical.

    src/util/HashDB.hpp is the only file in this codebase that touches the
    Berkeley DB API. mohex's opening book (src/book/Book.hpp) wraps a
    HashDB and is held behind a null boost::scoped_ptr<Book> in
    MoHexEngine, opened only on an explicit "book-open" HTP command -- it
    is never constructed during normal play. However, because
    scoped_ptr<Book>'s destructor must be able to `delete` a Book*, the
    compiler still implicitly instantiates Book's (and therefore
    HashDB<HexBookNode>'s) destructor and constructor bodies even though
    they're never executed. So this header has to be type- and
    link-complete enough to compile HashDB.hpp's template bodies, but it
    does not need to be functionally complete: every operation here
    reports failure, so any accidental real use (e.g. "book-open" in a
    WASM session) fails cleanly with a BenzeneException instead of
    linking against/calling into a real database.
*/
//----------------------------------------------------------------------------

#ifndef BENZENE_WASM_DB_STUB_H
#define BENZENE_WASM_DB_STUB_H

struct DB;
struct DBC;

/** Stand-in for Berkeley DB's DBT (data/key buffer descriptor). */
typedef struct {
    void* data;
    unsigned int size;
} DBT;

/** Stand-in for Berkeley DB's DB_HASH_STAT. */
typedef struct {
    unsigned int hash_magic;
    unsigned int hash_version;
    unsigned int hash_metaflags;
    unsigned int hash_nkeys;
    unsigned int hash_ndata;
    unsigned int hash_pagesize;
    unsigned int hash_ffactor;
    unsigned int hash_buckets;
    unsigned int hash_free;
    unsigned int hash_bfree;
    unsigned int hash_bigpages;
    unsigned int hash_big_bfree;
    unsigned int hash_overflows;
    unsigned int hash_ovfl_free;
    unsigned int hash_dup;
    unsigned int hash_dup_free;
} DB_HASH_STAT;

/** Stand-in for Berkeley DB's cursor handle. */
struct DBC
{
    int (*c_get)(DBC*, DBT*, DBT*, unsigned int);
    int (*c_close)(DBC*);
};

/** Stand-in for Berkeley DB's database handle. */
struct DB
{
    int (*open)(DB*, void* txnid, const char* file, const char* database,
                int type, unsigned int flags, int mode);
    int (*close)(DB*, unsigned int flags);
    int (*get)(DB*, void* txnid, DBT* key, DBT* data, unsigned int flags);
    int (*put)(DB*, void* txnid, DBT* key, DBT* data, unsigned int flags);
    int (*sync)(DB*, unsigned int flags);
    int (*cursor)(DB*, void* txnid, DBC**, unsigned int flags);
    /** Real signature takes a `void *sp` that's actually a `T**` out
        param; callers here pass `&someStatPointer`, which converts to
        void* implicitly. */
    int (*stat)(DB*, void* txnid, void* sp, unsigned int flags);
    void (*err)(DB*, int, const char* fmt, ...);
};

enum { DB_HASH = 8 };
enum { DB_CREATE = 0x00000001 };
enum { DB_NOOVERWRITE = 0x00000002 };
enum { DB_NEXT = 0x00000010 };
enum { DB_NOTFOUND = -30989 };
enum { DB_KEYEXIST = -30996 };

#ifdef __cplusplus
extern "C" {
#endif

int db_create(DB** dbp, void* dbenv, unsigned int flags);
const char* db_strerror(int error);

#ifdef __cplusplus
}
#endif

#endif // BENZENE_WASM_DB_STUB_H
