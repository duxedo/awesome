/*
 * util.h - useful functions header
 *
 * Copyright © 2007-2008 Julien Danjou <julien@danjou.info>
 * Copyright © 2006 Pierre Habouzit <madcoder@debian.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 *
 */
#pragma once

#include <array>
#include <fmt/core.h>
#include <source_location>
#include <type_traits>
#include <utility>
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <assert.h>
#include <cstdint>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/types.h>

#if !(defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__) || defined(__DragonFly__))
#include <alloca.h>
#endif

#include <cctype>
#include <fmt/format.h>

/** \brief replace \c NULL strings with empty strings */
#define NONULL(x) (x ? x : "")

#undef MAX
#undef MIN
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

template<typename T, typename U>
T unsigned_subtract(T a, U b)
{
    if(b > a) {
        return 0;
    }
    return a - b;
}

#define p_alloca(type, count) \
    ((type*)memset(alloca(sizeof(type) * (count)), 0, sizeof(type) * (count)))
#define span_alloca(type, count) \
    std::span<type> { p_alloca(type, count), count }

#define p_clear(p, count) ((void)memset((p), 0, sizeof(*(p)) * (count)))
#define p_dup(p, count) xmemdup((p), sizeof(*(p)) * (count))
#define p_grow(pp, goalnb, allocnb)                  \
    do {                                             \
        if ((goalnb) > *(allocnb)) {                 \
            if (p_alloc_nr(*(allocnb)) < (goalnb)) { \
                *(allocnb) = (goalnb);               \
            } else {                                 \
                *(allocnb) = p_alloc_nr(*(allocnb)); \
            }                                        \
            p_realloc(pp, *(allocnb));               \
        }                                            \
    } while (0)
#define p_growx(pp, goalnb, allocnb)                 \
    do {                                             \
        if ((goalnb) > *(allocnb)) {                 \
            *(allocnb) = (goalnb);                   \
            p_realloc(pp, *(allocnb));               \
        }                                            \
    } while (0)

template <typename PtrT>
requires(!std::is_const_v<PtrT>)
void p_delete(PtrT** ptr) {
    free(*ptr);
    *ptr = nullptr;
}

template <typename PtrT>
requires(std::is_const_v<PtrT>)
void p_delete(PtrT** ptr) {
    free(*const_cast<std::remove_const_t<PtrT>**>(ptr));
    *ptr = nullptr;
}

#ifdef __GNUC__
#define likely(expr) __builtin_expect(!!(expr), 1)
#define unlikely(expr) __builtin_expect((expr), 0)
#else
#define likely(expr) expr
#define unlikely(expr) expr
#endif

void log_messagev(char tag,
                  FILE* file,
                  const std::source_location loc,
                  std::string_view format,
                  fmt::format_args args);

template <typename... Args>
inline void log_message(
  char tag, FILE* file, const std::source_location loc, std::string_view format, Args&&... args) {
    log_messagev(tag, file, loc, format, fmt::make_format_args(args...));
}

#define log_fatal(string, ...) \
    log_message('E', stderr, std::source_location::current(), string, ##__VA_ARGS__)
#define log_warn(string, ...) \
    log_message('W', stderr, std::source_location::current(), string, ##__VA_ARGS__)

#define log_assert(expr, message) \
    if(!static_cast<bool>(expr)) { log_message('E', stderr, std::source_location::current(), "Assertion failed: \n {}" # expr, "" #message); }

#define log_assert_eq(exprA, exprB, message) \
    if((exprA) != (exprB)) { log_message('E', stderr, std::source_location::current(), "Assertion failed: " #exprA "({}) != " #exprB "({})\{}", (exprA), (exprB), "" #message); }

#define awsm_check(condition)                                   \
    do {                                                        \
        if (!(condition))                                       \
            log_warn("Checking assertion failed: " #condition); \
    } while (0)

const char* a_current_time_str(void);

void a_exec(const char*);

inline bool ichar_equals(char a, char b) {
    return std::tolower(static_cast<unsigned char>(a)) ==
           std::tolower(static_cast<unsigned char>(b));
}

namespace array {
template <typename T, std::size_t LL, std::size_t RL>
constexpr std::array<T, LL + RL> join(std::array<T, LL> rhs, std::array<T, RL> lhs) {
    std::array<T, LL + RL> ar;

    auto current = std::copy(rhs.begin(), rhs.end(), ar.begin());
    std::copy(lhs.begin(), lhs.end(), current);

    return ar;
}
template <typename T, std::size_t LL, std::size_t RL>
constexpr std::array<T, LL + RL> join(std::array<T, LL> rhs, T (&&lhs)[RL]) {
    std::array<T, std::size(rhs) + RL> ar;

    auto current = std::copy(rhs.begin(), rhs.end(), ar.begin());
    std::copy(std::begin(lhs), std::end(lhs), current);

    return ar;
}
}
