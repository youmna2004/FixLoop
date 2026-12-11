#pragma once
#include <mutex>
#include <stdexcept>
#include <string>
#include <mysql.h>
#include "json.hpp"

using json = nlohmann::json;

class Db
{
    MYSQL* c;
    std::recursive_mutex m;

public:
    Db()
    {
        c = mysql_init(nullptr);

        if (c == nullptr)
            throw std::runtime_error("Failed to initialize MySQL.");

        if (!mysql_real_connect(
            c,
            "127.0.0.1",
            "fixloop",
            "fixloop_pw",
            "fixloop",
            3306,
            nullptr,
            0))
        {
            std::string error = mysql_error(c);
            mysql_close(c);
            c = nullptr;
            throw std::runtime_error(error);
        }

        if (mysql_set_character_set(c, "utf8mb4") != 0)
            throw std::runtime_error(mysql_error(c));
    }

    ~Db()
    {
        if (c != nullptr)
            mysql_close(c);
    }

    std::string esc(const std::string& s)
    {
        std::lock_guard<std::recursive_mutex> g(m);
        std::string o(s.size() * 2 + 1, '\0');

        o.resize(mysql_real_escape_string(
            c,
            o.data(),
            s.c_str(),
            static_cast<unsigned long>(s.size())
        ));

        return o;
    }

    json query(const std::string& sql)
    {
        std::lock_guard<std::recursive_mutex> g(m);

        if (mysql_query(c, sql.c_str()))
            throw std::runtime_error(mysql_error(c));

        MYSQL_RES* r = mysql_store_result(c);

        if (!r && mysql_field_count(c) != 0)
            throw std::runtime_error(mysql_error(c));

        json rows = json::array();

        if (!r)
            return rows;

        unsigned n = mysql_num_fields(r);
        MYSQL_FIELD* f = mysql_fetch_fields(r);

        while (MYSQL_ROW row = mysql_fetch_row(r))
        {
            json o;
            for (unsigned i = 0; i < n; i++)
            {
                o[f[i].name] = row[i] ? json(row[i]) : json(nullptr);
            }
            rows.push_back(o);
        }

        mysql_free_result(r);
        return rows;
    }

    long long exec(const std::string& sql)
    {
        std::lock_guard<std::recursive_mutex> g(m);

        if (mysql_query(c, sql.c_str()))
            throw std::runtime_error(mysql_error(c));

        return static_cast<long long>(mysql_insert_id(c));
    }
};

inline Db* db = nullptr;