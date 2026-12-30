// Fuzzes nanodbc's catalog API and connection info calls with fuzzer-chosen table, column, schema and
// catalog names against an in-memory SQLite ODBC database that holds a few tables.
#include "harness_common.h"

#include <fuzzer/FuzzedDataProvider.h>

#include <cstdint>
#include <cstddef>
#include <exception>
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    FuzzedDataProvider fdp(data, size);
    std::string const table = fdp.ConsumeRandomLengthString(16);
    std::string const column = fdp.ConsumeRandomLengthString(16);
    std::string const schema = fdp.ConsumeRandomLengthString(16);
    std::string const cat_name = fdp.ConsumeRandomLengthString(16);
    std::string const type = fdp.ConsumeRandomLengthString(16);
    try
    {
        nanodbc::connection conn = make_connection();
        nanodbc::execute(conn, "create table a (id integer primary key, name text, v blob)");
        nanodbc::execute(conn, "create table b (x integer, y real, primary key (x, y))");
        nanodbc::execute(conn, "create view vw as select * from a");
        (void)conn.dbms_name();
        (void)conn.dbms_version();
        (void)conn.driver_name();
        (void)conn.database_name();
        (void)conn.catalog_name();

        nanodbc::catalog cat(conn);
        (void)cat.list_catalogs();
        (void)cat.list_schemas();
        {
            nanodbc::catalog::tables t = cat.find_tables(table, type, schema, cat_name);
            while (t.next())
            {
                (void)t.table_name();
                (void)t.table_type();
                (void)t.table_remarks();
                (void)t.table_catalog();
                (void)t.table_schema();
            }
        }
        {
            nanodbc::catalog::columns c = cat.find_columns(column, table, schema, cat_name);
            while (c.next())
            {
                (void)c.column_name();
                (void)c.data_type();
                (void)c.type_name();
                (void)c.column_size();
                (void)c.nullable();
                (void)c.ordinal_position();
                (void)c.is_nullable();
            }
        }
        {
            nanodbc::catalog::primary_keys p = cat.find_primary_keys(table, schema, cat_name);
            while (p.next())
            {
                (void)p.column_name();
                (void)p.column_number();
                (void)p.primary_key_name();
            }
        }
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
