// Fuzzes nanodbc's parameter-binding path: the input is split into a batch of strings, integers and
// binary values (some absent, some equal to a null sentry), bound to a prepared INSERT, executed,
// and read back.
#include "harness_common.h"

#include <fuzzer/FuzzedDataProvider.h>

#include <cstdint>
#include <cstddef>
#include <optional>
#include <exception>
#include <string>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    FuzzedDataProvider fdp(data, size);
    std::size_t const batch = fdp.ConsumeIntegralInRange<std::size_t>(1, 8);
    std::size_t const maxlen = 24;
    std::vector<std::optional<std::string>> strs;
    std::vector<std::string> plain;
    std::vector<std::vector<std::uint8_t>> bins;
    std::vector<int> ints;
    std::vector<bool> null_flags_v;
    for (std::size_t i = 0; i < batch; ++i)
    {
        std::string s = fdp.ConsumeRandomLengthString(maxlen);
        if (fdp.ConsumeBool())
            strs.push_back(s);
        else
            strs.push_back(std::nullopt);
        plain.push_back(s);
        bins.push_back(fdp.ConsumeBytes<std::uint8_t>(fdp.ConsumeIntegralInRange<std::size_t>(0, maxlen)));
        ints.push_back(fdp.ConsumeIntegral<int>());
    }
    std::vector<std::uint8_t> sentry = fdp.ConsumeBytes<std::uint8_t>(fdp.ConsumeIntegralInRange<std::size_t>(0, maxlen));
    std::string str_sentry = fdp.ConsumeRandomLengthString(maxlen);
    bool const use_bool_nulls = fdp.ConsumeBool();

    try
    {
        nanodbc::connection conn = make_connection();
        nanodbc::execute(conn, "create table t (i integer, s text, b blob, o text)");
        nanodbc::statement stmt(conn);
        nanodbc::prepare(stmt, "insert into t (i, s, b, o) values (?, ?, ?, ?)");
        stmt.bind(0, ints.data(), batch);
        if (use_bool_nulls)
        {
            // optional-based overload: absent values bind null.
            stmt.bind_strings(1, strs);
        }
        else
        {
            stmt.bind_strings(1, plain, str_sentry.c_str());
        }
        stmt.bind(2, bins, sentry);
        stmt.bind_strings(3, strs);
        nanodbc::execute(stmt, batch);

        nanodbc::result r = nanodbc::execute(conn, "select i, s, b, o, s is null from t");
        while (r.next())
        {
            (void)r.get<int>(0, 0);
            (void)r.get<std::optional<std::string>>(1);
            (void)r.get<std::optional<std::vector<std::uint8_t>>>(2);
            (void)r.get<std::optional<std::string>>(3);
            (void)r.is_null(2);
        }
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
