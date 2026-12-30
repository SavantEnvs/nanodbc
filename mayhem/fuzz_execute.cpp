// Fuzzes nanodbc's query/result path: the input is executed as SQL on an in-memory SQLite ODBC
// database, then every row and column of every result is read through each typed accessor.
#include "harness_common.h"

#include <cstdint>
#include <cstddef>
#include <optional>
#include <exception>
#include <string>
#include <vector>

static void read_all(nanodbc::result& r)
{
    short const cols = r.columns();
    for (short c = 0; c < cols; ++c)
    {
        (void)r.column_name(c);
        (void)r.column_datatype(c);
        (void)r.column_size(c);
        (void)r.column_decimal_digits(c);
    }
    int rows = 0;
    while (r.next() && rows++ < 64)
    {
        for (short c = 0; c < cols; ++c)
        {
            try
            {
                (void)r.is_null(c);
                (void)r.get<std::string>(c, "");
                (void)r.get<std::optional<std::string>>(c);
                (void)r.get<std::optional<long long>>(c);
                (void)r.get<std::optional<double>>(c);
                (void)r.get<std::optional<nanodbc::date>>(c);
                (void)r.get<std::optional<nanodbc::timestamp>>(c);
                (void)r.get<std::optional<std::vector<std::uint8_t>>>(c);
            }
            catch (std::exception const&)
            {
            }
            try { (void)r.get<long long>(c, 0); } catch (std::exception const&) {}
            try { (void)r.get<double>(c, 0); } catch (std::exception const&) {}
            try { (void)r.get<nanodbc::date>(c); } catch (std::exception const&) {}
            try { (void)r.get<nanodbc::time>(c); } catch (std::exception const&) {}
            try { (void)r.get<nanodbc::timestamp>(c); } catch (std::exception const&) {}
            try { (void)r.get<std::vector<std::uint8_t>>(c); } catch (std::exception const&) {}
            try { (void)r.get<int>(c); } catch (std::exception const&) {}
            try { (void)r.get<bool>(c); } catch (std::exception const&) {}
        }
    }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::string sql(reinterpret_cast<const char*>(data), size);
    try
    {
        scratch_cwd scratch; // contain files SQLite creates from the input (ATTACH, VACUUM INTO)
        nanodbc::connection conn = make_connection();
        nanodbc::result r = nanodbc::execute(conn, sql);
        read_all(r);
        while (r.next_result())
            read_all(r);
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
