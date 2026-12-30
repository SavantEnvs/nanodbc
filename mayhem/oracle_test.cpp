// Known-answer test for nanodbc against an in-memory SQLite ODBC database. Prints one line per
// observation; mayhem/test.sh diffs the output against mayhem/oracle_expected.txt.
#include "nanodbc/nanodbc.h"

#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

int main()
{
    try
    {
        nanodbc::connection conn(NANODBC_TEXT(
            "Driver=/usr/lib/x86_64-linux-gnu/odbc/libsqlite3odbc.so;Database=:memory:;"));
        nanodbc::execute(conn, "create table t (i integer, s text, b blob, d double)");
        nanodbc::statement stmt(conn);
        nanodbc::prepare(stmt, "insert into t (i, s, b, d) values (?, ?, ?, ?)");
        int ints[3] = {1, 2, 3};
        std::vector<std::optional<std::string>> strs{"alpha", std::nullopt, "gamma"};
        std::vector<std::vector<std::uint8_t>> bins{{1, 2}, {0, 0}, {0, 0, 0}};
        std::vector<std::uint8_t> sentry{0, 0};
        double ds[3] = {1.5, 2.25, -3.0};
        stmt.bind(0, ints, 3);
        stmt.bind_strings(1, strs);
        stmt.bind(2, bins, sentry); // {0,0} is null; {0,0,0} is a different length, so not null
        stmt.bind(3, ds, 3);
        nanodbc::execute(stmt, 3);

        nanodbc::result r = nanodbc::execute(conn, "select i, s, b, d from t order by i");
        std::cout << "columns=" << r.columns() << "\n";
        while (r.next())
        {
            auto s = r.get<std::optional<std::string>>(1);
            auto b = r.get<std::optional<std::vector<std::uint8_t>>>(2);
            std::cout << "row i=" << r.get<int>(0) << " s=" << (s ? *s : "NULL")
                      << " b=" << (b ? std::to_string(b->size()) : "NULL")
                      << " d=" << r.get<double>(3) << "\n";
        }
        nanodbc::result sum = nanodbc::execute(conn, "select sum(i), count(s), 'x' || 'y' from t");
        sum.next();
        std::cout << "sum=" << sum.get<long long>(0) << " count=" << sum.get<int>(1)
                  << " cat=" << sum.get<std::string>(2) << "\n";
        nanodbc::result n = nanodbc::execute(conn, "select null, 7");
        n.next();
        std::cout << "null=" << n.is_null(0) << " fallback=" << n.get<int>(0, 42)
                  << " seven=" << n.get<int>(1) << "\n";
        try
        {
            nanodbc::execute(conn, "this is not sql");
            std::cout << "bad-sql=accepted\n";
        }
        catch (nanodbc::database_error const&)
        {
            std::cout << "bad-sql=error\n";
        }
    }
    catch (std::exception const& e)
    {
        std::cout << "FATAL " << e.what() << "\n";
        return 1;
    }
    return 0;
}
