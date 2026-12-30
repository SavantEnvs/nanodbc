// Shared by the nanodbc fuzz harnesses: a hermetic, DSN-less in-memory SQLite ODBC connection.
#pragma once
#include "nanodbc/nanodbc.h"

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <stdexcept>
#include <string>

#include <unistd.h>

// Opens a fresh private :memory: database through the unixODBC driver manager, so each input starts
// from an empty database and no state survives between inputs.
inline nanodbc::connection make_connection()
{
    return nanodbc::connection(NANODBC_TEXT(
        "Driver=/usr/lib/x86_64-linux-gnu/odbc/libsqlite3odbc.so;Database=:memory:;"));
}

// Runs one input inside a private scratch directory that is the working directory for its lifetime
// and is deleted afterwards. The input is raw SQL for SQLite, so ATTACH DATABASE '<relative path>',
// VACUUM INTO and the like create their files here instead of in the Mayhem working directory, and
// nothing they create survives into the next input. (SQLite cannot be made to refuse ATTACH through
// ODBC: the driver exposes no sqlite3_db_config()/authorizer hook.) Absolute paths are not
// redirected; the fuzz process runs in a throwaway container.
class scratch_cwd
{
public:
    scratch_cwd()
    {
        char const* tmp = std::getenv("TMPDIR");
        std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/nanodbc-fuzz-XXXXXX";
        if (!mkdtemp(tmpl.data()))
            throw std::runtime_error("mkdtemp failed");
        dir_ = tmpl;
        std::error_code ec;
        old_ = std::filesystem::current_path(ec);
        if (chdir(dir_.c_str()) != 0)
            throw std::runtime_error("chdir failed");
    }
    ~scratch_cwd()
    {
        if (!old_.empty() && chdir(old_.c_str()) != 0)
            (void)chdir("/");
        std::error_code ec;
        std::filesystem::remove_all(dir_, ec);
    }
    scratch_cwd(scratch_cwd const&) = delete;
    scratch_cwd& operator=(scratch_cwd const&) = delete;

private:
    std::string dir_;
    std::filesystem::path old_;
};
