/*******************************************************************************
 * tests/test-lce.cpp
 *
 * Copyright (C) 2022 Alexander Herlez <alexander.herlez@tu-dortmund.de>
 *
 * Published under the MIT license in the LICENSE file.
 ******************************************************************************/

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <random>
#include <utility>
#include <vector>

#include "ds/lce_classic.hpp"
#include "ds/lce_naive_wordwise_xor.hpp"
#include "ds/lce_sss.hpp"
#include <misc/packed_integers.hpp>
#include "ds/lce_sss_noss.hpp"

#include "test-progress.hpp"
#include "test-strings.hpp"

thread_local std::mt19937_64 gen(std::random_device{}());

using u128 = __uint128_t;
using i128 = __int128_t;

// the queries of the LCE data structures, answered symbol by symbol
template <typename char_t>
struct naive_reference {
  char_t const* text;
  size_t size;

  size_t lce(size_t i, size_t j) const {
    size_t lce = 0;
    while (std::max(i, j) + lce < size && text[i + lce] == text[j + lce]) ++lce;
    return lce;
  }

  size_t lce_lr(size_t l, size_t r) const { return lce(l, r); }

  std::pair<bool, size_t> lce_mismatch(size_t i, size_t j) const {
    const size_t len = lce(i, j);
    return {std::max(i, j) + len != size, len};
  }

  bool is_leq_suffix(size_t i, size_t j) const {
    return !std::lexicographical_compare(text + j, text + size, text + i, text + size);
  }
};

template <typename ds_t, typename ref_char_t, typename gen_t>
static void run_lce_checks(ds_t& ds, const naive_reference<ref_char_t>& ref, size_t n,
                           size_t num_queries, gen_t& g) {
  if (n == 0) return;
  std::uniform_int_distribution<size_t> pos_distrib(0, n - 1);

  for (size_t q = 0; q < num_queries; ++q) {
    size_t i = pos_distrib(g);
    size_t j = q % 16 == 0 ? i : pos_distrib(g);

    if constexpr (requires { ds.lce(i, j); }) {
      EXPECT_EQ(ds.lce(i, j), ref.lce(i, j)) << "lce(" << i << "," << j << ") n=" << n;
    }
    if constexpr (requires { ds.lce_up_to(i, j, size_t{0}); }) {
      size_t up_to = std::uniform_int_distribution<size_t>(0, n)(g);
      EXPECT_EQ(ds.lce_up_to(i, j, up_to), std::min(ref.lce(i, j), up_to))
          << "lce_up_to(" << i << "," << j << "," << up_to << ") n=" << n;
    }

    if (i != j) {
      size_t l = std::min(i, j);
      size_t r = std::max(i, j);
      if constexpr (requires { ds.lce_lr(l, r); }) {
        EXPECT_EQ(ds.lce_lr(l, r), ref.lce_lr(l, r)) << "lce_lr(" << l << "," << r << ") n=" << n;
      }
      if constexpr (requires { ds.lce_mismatch(i, j); }) {
        EXPECT_EQ(ds.lce_mismatch(i, j), ref.lce_mismatch(i, j))
            << "lce_mismatch(" << i << "," << j << ") n=" << n;
      }
      if constexpr (requires { ds.is_leq_suffix(i, j); }) {
        EXPECT_EQ(ds.is_leq_suffix(i, j), ref.is_leq_suffix(i, j))
            << "is_leq_suffix(" << i << "," << j << ") n=" << n;
      }
    }
  }
}

template <typename char_t, typename gen_t>
static void verify_naive_wordwise_xor(gen_t& g, uint64_t max_size, size_t num_queries) {
  std::vector<char_t> text = random_repetitive_input<std::vector<char_t>>(g, 1, max_size);
  size_t n = text.size();
  naive_reference<char_t> ref{text.data(), n};
  lce::ds::lce_naive_wordwise_xor<char_t> ds(text.data(), n);
  fuzz_timer tq(fuzz_query_ns());
  run_lce_checks(ds, ref, n, num_queries, g);
}

TEST(test_lce, naive_wordwise_xor) {
  run_fuzz("lce-naive-wordwise-xor", {
    {"verify", [](uint64_t it) {
       switch (it % 10) {
         case 0: verify_naive_wordwise_xor<uint8_t>(gen, 1000000, 1000); break;
         case 1: verify_naive_wordwise_xor<int8_t>(gen, 1000000, 1000); break;
         case 2: verify_naive_wordwise_xor<uint16_t>(gen, 1000000, 1000); break;
         case 3: verify_naive_wordwise_xor<int16_t>(gen, 1000000, 1000); break;
         case 4: verify_naive_wordwise_xor<uint32_t>(gen, 1000000, 1000); break;
         case 5: verify_naive_wordwise_xor<int32_t>(gen, 1000000, 1000); break;
         case 6: verify_naive_wordwise_xor<uint64_t>(gen, 1000000, 1000); break;
         case 7: verify_naive_wordwise_xor<int64_t>(gen, 1000000, 1000); break;
         case 8: verify_naive_wordwise_xor<u128>(gen, 1000000, 1000); break;
         case 9: verify_naive_wordwise_xor<i128>(gen, 1000000, 1000); break;
       }
     }, true},
  }, fuzz_iterations(2000));
}

template <typename char_t, typename gen_t>
static void verify_classic(gen_t& g, uint64_t max_size, size_t num_queries) {
  std::vector<char_t> text = random_repetitive_input<std::vector<char_t>>(g, 2, max_size);
  size_t n = text.size();
  naive_reference<char_t> ref{text.data(), n};
  scoped_num_threads threads(random_num_threads(g));
  fuzz_timer tb(fuzz_construct_ns());
  lce::ds::lce_classic<char_t, uint32_t> ds(text.data(), n);
  tb.stop();
  fuzz_timer tq(fuzz_query_ns());
  run_lce_checks(ds, ref, n, num_queries, g);
}

TEST(test_lce, classic) {
  run_fuzz("lce-classic", {
    {"verify", [](uint64_t it) {
       switch (it % 5) {
         case 0: verify_classic<uint8_t>(gen, 200000, 400); break;
         case 1: verify_classic<uint16_t>(gen, 200000, 400); break;
         case 2: verify_classic<uint32_t>(gen, 200000, 400); break;
         case 3: verify_classic<uint64_t>(gen, 200000, 400); break;
         case 4: verify_classic<u128>(gen, 200000, 400); break;
       }
     }, false},
  }, fuzz_iterations(1000));
}

template <template <typename, typename, bool> class sss_ds_t, typename char_t, typename index_t,
          bool prefer_long, typename gen_t>
static void verify_sss(gen_t& g, uint64_t max_size, size_t num_queries) {
  const uint64_t tau = uint64_t{1} << std::uniform_int_distribution<uint64_t>(2, 6)(g);
  std::vector<char_t> text = random_repetitive_input<std::vector<char_t>>(g, 1, max_size);
  size_t n = text.size();
  naive_reference<char_t> ref{text.data(), n};
  scoped_num_threads threads(random_num_threads(g));
  fuzz_timer tb(fuzz_construct_ns());
  sss_ds_t<char_t, index_t, prefer_long> ds(text.data(), n, tau);
  tb.stop();
  fuzz_timer tq(fuzz_query_ns());
  run_lce_checks(ds, ref, n, num_queries, g);
}

TEST(test_lce, sss) {
  run_fuzz("lce-sss", {
    {"verify", [](uint64_t it) {
       switch (it % 6) {
         case 0: verify_sss<lce::ds::lce_sss, uint8_t, uint32_t, false>(gen, 500000, 400); break;
         case 1: verify_sss<lce::ds::lce_sss, int8_t, uint32_t, false>(gen, 500000, 400); break;
         case 2: verify_sss<lce::ds::lce_sss, uint8_t, uint32_t, true>(gen, 500000, 400); break;
         case 3: verify_sss<lce::ds::lce_sss, int8_t, uint32_t, true>(gen, 500000, 400); break;
         case 4: verify_sss<lce::ds::lce_sss, uint8_t, uint40_t, false>(gen, 500000, 400); break;
         case 5: verify_sss<lce::ds::lce_sss, int8_t, uint40_t, true>(gen, 500000, 400); break;
       }
     }, false},
  }, fuzz_iterations(1200));
}

TEST(test_lce, sss_noss) {
  run_fuzz("lce-sss-noss", {
    {"verify", [](uint64_t it) {
       switch (it % 4) {
         case 0: verify_sss<lce::ds::lce_sss_noss, uint8_t, uint32_t, false>(gen, 500000, 400); break;
         case 1: verify_sss<lce::ds::lce_sss_noss, int8_t, uint32_t, false>(gen, 500000, 400); break;
         case 2: verify_sss<lce::ds::lce_sss_noss, uint8_t, uint32_t, true>(gen, 500000, 400); break;
         case 3: verify_sss<lce::ds::lce_sss_noss, int8_t, uint32_t, true>(gen, 500000, 400); break;
       }
     }, false},
  }, fuzz_iterations(1200));
}
