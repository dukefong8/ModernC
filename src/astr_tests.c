#include "arena.h"
#include "test_fork.h"
#include "utest.h"

UTEST(astr, split_leading_sep) {
  int i = 0;
  for (astr_split(it, ",", astr(",,a,b"))) {
    i++;
  }
  ASSERT_EQ(i, 4);
}

UTEST(astr, split_trailing_sep) {
  int i = 0;
  for (astr_split(it, ",", astr("a,b,,"))) {
    i++;
  }
  ASSERT_EQ(i, 3);
}

UTEST(astr, split_all_sep) {
  int i = 0;
  for (astr_split(it, ",", astr(",,,"))) {
    i++;
  }
  ASSERT_EQ(i, 3);
}

UTEST(astr, split_no_sep) {
  int i = 0;
  for (astr_split(it, ",", astr("hello"))) {
    i++;
  }
  ASSERT_EQ(i, 1);
}

UTEST(astr, split_empty) {
  int i = 0;
  for (astr_split(it, ",", astr(""))) {
    i++;
  }
  ASSERT_EQ(i, 0);
}

UTEST(astr, split_empty_separator_returns_input) {
  int count = 0;
  for (astr_split(it, "", astr("hello"))) {
    count++;
    ASSERT_TRUE(astr_equals(it.token, astr("hello")));
    if (count > 1)
      break;
  }
  ASSERT_EQ(count, 1);
}

UTEST(astr, split_single_char) {
  int i = 0;
  for (astr_split(it, ",", astr("x"))) {
    i++;
  }
  ASSERT_EQ(i, 1);
}

UTEST(astr, split_multibyte_sep) {
  int i = 0;
  for (astr_split(it, "->", astr("a->b->->c"))) {
    i++;
  }
  ASSERT_EQ(i, 4);
}

UTEST(astr, split_by_char_leading_sep) {
  int i = 0;
  for (astr_split_by_char(it, ",", astr(",,a,b"))) {
    i++;
  }
  ASSERT_EQ(i, 2);
}

UTEST(astr, split_by_char_all_sep) {
  int i = 0;
  for (astr_split_by_char(it, ",", astr(",,,"))) {
    i++;
  }
  ASSERT_EQ(i, 0);
}

UTEST(astr, split_by_char_empty) {
  int i = 0;
  for (astr_split_by_char(it, ",", astr(""))) {
    i++;
  }
  ASSERT_EQ(i, 0);
}

UTEST(astr, split_by_char_trailing_sep) {
  int i = 0;
  for (astr_split_by_char(it, ",", astr("a,b,,"))) {
    i++;
  }
  ASSERT_EQ(i, 2);
}

UTEST(astr, split_by_char_no_sep) {
  int i = 0;
  for (astr_split_by_char(it, ",", astr("hello"))) {
    i++;
  }
  ASSERT_EQ(i, 1);
}

UTEST(astr, split_by_char_single_char) {
  int i = 0;
  for (astr_split_by_char(it, ",", astr("x"))) {
    i++;
  }
  ASSERT_EQ(i, 1);
}

UTEST(astr, split_by_char_multi_charset) {
  // Multiple separator characters
  int i = 0;
  astr tokens[5];
  for (astr_split_by_char(it, ",| $", astr("a,b|c d$e"))) {
    tokens[i++] = it.token;
  }
  ASSERT_EQ(i, 5);
  ASSERT_TRUE(astr_equals(tokens[0], astr("a")));
  ASSERT_TRUE(astr_equals(tokens[1], astr("b")));
  ASSERT_TRUE(astr_equals(tokens[2], astr("c")));
  ASSERT_TRUE(astr_equals(tokens[3], astr("d")));
  ASSERT_TRUE(astr_equals(tokens[4], astr("e")));
}

UTEST(astr, split_by_char_consecutive_sep) {
  // Consecutive mixed separators treated as one gap
  int i = 0;
  for (astr_split_by_char(it, ", ", astr("a,  ,b"))) {
    i++;
  }
  ASSERT_EQ(i, 2);
}

UTEST(astr, split_by_char_only_sep_single) {
  int i = 0;
  for (astr_split_by_char(it, ",", astr(","))) {
    i++;
  }
  ASSERT_EQ(i, 0);
}

UTEST(astr, split_by_char_embedded_nul) {
  // \0 in data should be treated as separator (not content)
  char data[] = "a\0b\0c";
  astr s = {data, 5};
  int i = 0;
  for (astr_split_by_char(it, ",", s)) {
    i++;
  }
  ASSERT_EQ(i, 3);
}

UTEST(astr, split_by_char_high_byte_charset) {
  // The single-char memchr fast path must compare bytes unsigned: a >0x7f
  // separator is a negative char and would never match after sign extension.
  char data[] = "a\xa9"
                "b\xa9"
                "c";
  astr s = {data, 5};
  int i = 0;
  astr tokens[3];
  for (astr_split_by_char(it, "\xa9", s)) {
    tokens[i++] = it.token;
  }
  ASSERT_EQ(i, 3);
  ASSERT_TRUE(astr_equals(tokens[0], astr("a")));
  ASSERT_TRUE(astr_equals(tokens[1], astr("b")));
  ASSERT_TRUE(astr_equals(tokens[2], astr("c")));
}

UTEST(astr, split_by_char_high_byte_charset_multi) {
  // Same, through the multi-byte table path.
  char data[] = "a\xa9"
                "b\xff"
                "c";
  astr s = {data, 5};
  int i = 0;
  astr tokens[3];
  for (astr_split_by_char(it, "\xa9\xff", s)) {
    tokens[i++] = it.token;
  }
  ASSERT_EQ(i, 3);
  ASSERT_TRUE(astr_equals(tokens[0], astr("a")));
  ASSERT_TRUE(astr_equals(tokens[1], astr("b")));
  ASSERT_TRUE(astr_equals(tokens[2], astr("c")));
}

UTEST(astr, split_false_first_byte_candidate) {
  // "aabab" / "ab": the candidate at 0 is a false positive (followed by 'a',
  // not 'b'); the search must keep going to the pair at 1, then the trailing
  // empty token at 3 ("ab" at the end, with pos == len after consuming it).
  int i = 0;
  astr tokens[3];
  for (astr_split(it, "ab", astr("aabab"))) {
    tokens[i++] = it.token;
  }
  ASSERT_EQ(i, 2);
  ASSERT_TRUE(astr_equals(tokens[0], astr("a")));
  ASSERT_EQ(tokens[1].len, 0);
}

UTEST(astr, split_three_byte_separator) {
  int i = 0;
  astr tokens[3];
  for (astr_split(it, "...", astr("a...b...c"))) {
    tokens[i++] = it.token;
  }
  ASSERT_EQ(i, 3);
  ASSERT_TRUE(astr_equals(tokens[0], astr("a")));
  ASSERT_TRUE(astr_equals(tokens[1], astr("b")));
  ASSERT_TRUE(astr_equals(tokens[2], astr("c")));
}

UTEST(astr, split_separator_at_end) {
  // Match ending exactly at the string end: no trailing empty token.
  int i = 0;
  astr tokens[3];
  for (astr_split(it, "->", astr("a->"))) {
    tokens[i++] = it.token;
  }
  ASSERT_EQ(i, 1);
  ASSERT_TRUE(astr_equals(tokens[0], astr("a")));
}

UTEST(astr, trim_ascii) {
  astr s = astr_trim(astr("  hello  "));
  ASSERT_TRUE(astr_equals(s, astr("hello")));
}

UTEST(astr, trim_tabs_newlines) {
  astr s = astr_trim(astr("\t\nhello\r\n"));
  ASSERT_TRUE(astr_equals(s, astr("hello")));
}

UTEST(astr, trim_all_whitespace) {
  astr s = astr_trim(astr("   "));
  ASSERT_EQ(s.len, 0);
}

UTEST(astr, trim_empty) {
  astr s = astr_trim(astr(""));
  ASSERT_EQ(s.len, 0);
}

UTEST(astr, trim_no_whitespace) {
  astr s = astr_trim(astr("hello"));
  ASSERT_TRUE(astr_equals(s, astr("hello")));
}

UTEST(astr, trim_preserves_high_bytes) {
  // UTF-8: "é" = \xc3\xa9 — must NOT be trimmed
  astr s = astr_trim_left(astr("\xc3\xa9tail"));
  ASSERT_TRUE(astr_equals(s, astr("\xc3\xa9tail")));

  s = astr_trim_right(astr("head\xc3\xa9"));
  ASSERT_TRUE(astr_equals(s, astr("head\xc3\xa9")));
}

UTEST(astr, trim_left_only) {
  astr s = astr_trim_left(astr("  hello  "));
  ASSERT_TRUE(astr_equals(s, astr("hello  ")));
}

UTEST(astr, trim_right_only) {
  astr s = astr_trim_right(astr("  hello  "));
  ASSERT_TRUE(astr_equals(s, astr("  hello")));
}

UTEST(astr, concat_self_at_tip) {
  // Place a string at the arena tip, then concat with itself
  enum { size = KB(4) };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  astr s = astr_format(arena, "hello");  // s is at arena tip
  astr doubled = astr_concat(arena, s, s);
  ASSERT_EQ(doubled.len, 10);
  ASSERT_TRUE(astr_equals(doubled, astr("hellohello")));
}

UTEST(astr, concat_normal) {
  enum { size = KB(4) };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  astr a = astr_format(arena, "hello");
  astr b = astr_format(arena, "world");
  astr c = astr_concat(arena, a, b);
  ASSERT_EQ(c.len, 10);
  ASSERT_TRUE(astr_equals(c, astr("helloworld")));
}

UTEST(astr, concat_empty_head) {
  enum { size = KB(4) };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  astr a = astr("");
  astr b = astr_format(arena, "world");
  astr c = astr_concat(arena, a, b);
  ASSERT_TRUE(astr_equals(c, astr("world")));
}

UTEST(astr, concat_chain_in_place) {
  // The codegen shape: out = astr_concat(out, astr_format(...)) in a loop.
  // Once out is in the arena, every append extends it in place: the data
  // pointer never moves and the arena grows linearly with the output.
  enum { size = KB(4), steps = 64 };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  astr out = astr("v = ");  // literal head, adopted by the first append
  isize used = arena->cur - mem;
  char want[256];
  isize want_len = 0;
  memcpy(want, out.data, (size_t)out.len);
  want_len += out.len;

  for (int i = 0; i < steps; i++) {
    astr piece = astr_format(arena, "x%d", i);
    want_len += snprintf(want + want_len, sizeof want - (size_t)want_len, "x%d", i);
    out = astr_concat(arena, out, piece);
  }

  ASSERT_TRUE(astr_equals(out, (astr){want, want_len}));

  // Linear arena use: out + the one abandoned copy of "x0" from the first
  // append, when the literal head was adopted.
  ASSERT_EQ(arena->cur - mem, used + out.len + 2);

  // In place: re-running the first append's shape would move data otherwise.
  char* data = out.data;
  out = astr_concat(arena, out, astr_format(arena, "!"));
  ASSERT_TRUE(out.data == data);
  ASSERT_TRUE(out.data + out.len == (char*)arena->cur);
}

UTEST(astr, format_long_and_empty) {
  enum { size = KB(4) };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  char fill[257];
  memset(fill, 'a', 256);
  fill[256] = 0;
  astr want255 = {fill, 255};
  astr want256 = {fill, 256};

  // 255 bytes: stack-buffer fast path; 256: exactly the buffer size, second pass
  astr a = astr_format(arena, "%.255s", fill);
  ASSERT_TRUE(astr_equals(a, want255));
  ASSERT_TRUE(a.data + a.len == (char*)arena->cur);
  ASSERT_EQ(a.data[a.len], '\0');

  astr b = astr_format(arena, "%.256s", fill);
  ASSERT_TRUE(astr_equals(b, want256));
  ASSERT_TRUE(b.data + b.len == (char*)arena->cur);
  ASSERT_EQ(b.data[b.len], '\0');

  // Both paths drop the null terminator from the allocation: concat still
  // extends in place and the next allocation reclaims that byte.
  astr c = astr_concat(arena, b, astr("!"));
  ASSERT_EQ(c.len, 257);
  ASSERT_TRUE(c.data == b.data);
  ASSERT_EQ(c.data[c.len - 1], '!');
  ASSERT_TRUE(c.data + c.len == (char*)arena->cur);

  astr empty = astr_format(arena, "");
  ASSERT_EQ(empty.len, 0);
  ASSERT_TRUE(empty.data == (char*)arena->cur);
}

UTEST(astr, concat_format_slow_tail) {
  // A slow-path format chains exactly like a short one: an
  // adjacent slow tail extends the head in place with no stray NUL.
  enum { size = KB(4) };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  char big[301];
  memset(big, 'x', 300);
  big[300] = 0;

  astr h = astr_format(arena, "AB");
  astr r = astr_concat(arena, h, astr_format(arena, "%.300s", big));
  ASSERT_EQ(r.len, 302);
  ASSERT_TRUE(r.data == h.data);
  ASSERT_TRUE(memcmp(r.data + 2, big, 300) == 0);
  ASSERT_TRUE(r.data + r.len == (char*)arena->cur);

  // The dropped NUL stays outside the string; appending reclaims that byte.
  r = astr_concat(arena, r, astr_format(arena, "!"));
  ASSERT_EQ(r.len, 303);
  ASSERT_EQ(r.data[302], '!');
  ASSERT_TRUE(r.data + r.len == (char*)arena->cur);
}

UTEST(astr, concat_format_slow_head) {
  // Slow-path format as head with an adjacent short tail: still in place,
  // and the C-string view has no stray NULs.
  enum { size = KB(4) };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  char big[301];
  memset(big, 'x', 300);
  big[300] = 0;

  astr h = astr_format(arena, "%.300s", big);
  astr r = astr_concat(arena, h, astr_format(arena, "-%d", 7));
  ASSERT_EQ(r.len, 302);
  ASSERT_TRUE(r.data == h.data);
  ASSERT_TRUE(memcmp(r.data, big, 300) == 0);
  ASSERT_TRUE(astr_equals(astr_substr(r, 300, 2), astr("-7")));

  const char* cs = astr_to_cstr(arena, r);
  ASSERT_EQ(strlen(cs), (size_t)r.len);
}

UTEST(astr, to_cstr_at_tip_rewinds) {
  enum { size = KB(4) };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  astr s = astr_format(arena, "hello");
  byte* before = arena->cur;
  const char* cs = astr_to_cstr(arena, s);

  // An at-tip string gets its NUL in the unused tail; cur is rewound after.
  ASSERT_TRUE(cs == s.data);
  ASSERT_EQ(strcmp(cs, "hello"), 0);
  ASSERT_TRUE(arena->cur == before);
}

UTEST(astr, to_cstr_off_tip_reuses_temp_slot) {
  enum { size = KB(4) };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  astr s = astr_format(arena, "hello");
  New(arena, byte, 1, NO_INIT);  // push the tip past s
  byte* before = arena->cur;

  const char* first = astr_to_cstr(arena, s);
  ASSERT_EQ(strcmp(first, "hello"), 0);
  ASSERT_TRUE(first == (const char*)before);
  ASSERT_TRUE(arena->cur == before);

  // Another call lands on the same temporary slot; only the last survives.
  const char* second = astr_to_cstr(arena, astr("world"));
  ASSERT_TRUE(second == first);
  ASSERT_EQ(strcmp(second, "world"), 0);
  ASSERT_TRUE(arena->cur == before);
}

UTEST(astr, to_cstr_empty) {
  enum { size = KB(4) };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  byte* before = arena->cur;
  const char* cs = astr_to_cstr(arena, astr(""));
  ASSERT_EQ(strlen(cs), 0);
  ASSERT_TRUE(arena->cur == before);
}

UTEST(astr, to_cstr_publishes_committed_end) {
#ifdef OOM_COMMIT
  Arena arena[] = {arena_init(NULL, MB(8))};
  byte* end_before = arena->end;

  // Leave less room than the temporary needs so it must commit new pages.
  New(arena, byte, (isize)(end_before - arena->cur) - 16, NO_INIT);
  byte* tip = arena->cur;
  ASSERT_LT(end_before - tip, 64);

  char data[64];
  memset(data, 'x', sizeof data);
  const char* cs = astr_to_cstr(arena, (astr){data, (isize)sizeof data});

  ASSERT_GT(arena->end, end_before);
  ASSERT_TRUE(arena->cur == tip);
  ASSERT_EQ(strlen(cs), sizeof data);
  ASSERT_TRUE(memcmp(cs, data, sizeof data) == 0);

  arena_release(arena);
#else
  UTEST_SKIP("OOM_COMMIT is not enabled");
#endif
}

UTEST(astr, concat_empty_tail) {
  enum { size = KB(4) };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  astr a = astr_format(arena, "hello");
  astr b = astr("");
  astr c = astr_concat(arena, a, b);
  ASSERT_TRUE(astr_equals(c, astr("hello")));
}

UTEST(astr, contains_match) {
  ASSERT_TRUE(astr_contains(astr("hello world"), astr("world")));
}

UTEST(astr, contains_no_match) {
  ASSERT_FALSE(astr_contains(astr("hello world"), astr("xyz")));
}

UTEST(astr, contains_empty_needle) {
  ASSERT_TRUE(astr_contains(astr("hello"), astr("")));
}

UTEST(astr, contains_empty_haystack) {
  ASSERT_FALSE(astr_contains(astr(""), astr("a")));
}

UTEST(astr, find_found) {
  ASSERT_EQ(6, astr_find(astr("hello world"), astr("world")));
}

UTEST(astr, find_not_found) {
  ASSERT_EQ(-1, astr_find(astr("hello world"), astr("xyz")));
}

UTEST(astr, find_empty_needle) {
  ASSERT_EQ(0, astr_find(astr("hello"), astr("")));
}

UTEST(astr, find_first_of_multiple) {
  ASSERT_EQ(0, astr_find(astr("abab"), astr("ab")));
}

UTEST(astr, compare_equal) {
  ASSERT_EQ(0, astr_compare(astr("abc"), astr("abc")));
}

UTEST(astr, compare_less) {
  ASSERT_TRUE(astr_compare(astr("abc"), astr("abd")) < 0);
}

UTEST(astr, compare_greater) {
  ASSERT_TRUE(astr_compare(astr("abd"), astr("abc")) > 0);
}

UTEST(astr, compare_prefix_ordering) {
  ASSERT_TRUE(astr_compare(astr("ab"), astr("abc")) < 0);
  ASSERT_TRUE(astr_compare(astr("abc"), astr("ab")) > 0);
}

UTEST(astr, substr_huge_len_clamps) {
  // `pos + len` overflows isize for a huge len, which used to skip the clamp and
  // hand back a view with .len == INT64_MAX. Hashing it reads out of bounds.
  astr s = astr("hello");
  astr sub = astr_substr(s, 1, INT64_MAX);
  ASSERT_EQ(sub.len, 4);
  ASSERT_TRUE(sub.data == s.data + 1);
  ASSERT_EQ(astr_hash(sub), astr_hash(astr("ello")));

  // the ordinary clamp must behave exactly as before
  ASSERT_EQ(astr_substr(s, 2, 100).len, 3);
  ASSERT_EQ(astr_substr(s, 0, 5).len, 5);
  ASSERT_EQ(astr_substr(s, 5, 0).len, 0);
}

UTEST(astr, slice_clamps_end) {
  astr s = astr("hello");
  astr sub = astr_slice(s, 1, 100);
  ASSERT_EQ(sub.len, 4);
  ASSERT_TRUE(sub.data == s.data + 1);
  ASSERT_EQ(astr_slice(s, 5, 5).len, 0);
}

UTEST(astr, substr_negative_bounds_trap) {
#if defined(TEST_HAVE_FORK)
  astr s = astr("hello");
  for (int i = 0; i < 3; i++) {
    pid_t pid = fork();
    ASSERT_NE(pid, (pid_t)-1);
    if (pid == 0) {
      (void)freopen("/dev/null", "w", stderr);  // keep the assertion log quiet
      if (i == 0)
        (void)astr_substr(s, -1, 2);
      else if (i == 1)
        (void)astr_substr(s, 1, -1);
      else
        (void)astr_substr(s, 6, 1);
      _exit(0);
    }
    int status = 0;
    ASSERT_EQ(waitpid(pid, &status, 0), pid);
    ASSERT_TRUE(WIFSIGNALED(status));
  }
#else
  UTEST_SKIP("fork is unavailable on this platform");
#endif
}

UTEST(astr, slice_negative_bounds_trap) {
#if defined(TEST_HAVE_FORK)
  astr s = astr("hello");
  for (int i = 0; i < 3; i++) {
    pid_t pid = fork();
    ASSERT_NE(pid, (pid_t)-1);
    if (pid == 0) {
      (void)freopen("/dev/null", "w", stderr);  // keep the assertion log quiet
      if (i == 0)
        (void)astr_slice(s, 0, -1);
      else if (i == 1)
        (void)astr_slice(s, 2, -5);
      else
        (void)astr_slice(s, -1, 2);
      _exit(0);
    }
    int status = 0;
    ASSERT_EQ(waitpid(pid, &status, 0), pid);
    ASSERT_TRUE(WIFSIGNALED(status));
  }
#else
  UTEST_SKIP("fork is unavailable on this platform");
#endif
}
