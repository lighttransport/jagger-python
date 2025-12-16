// Jagger -- C++ implementation of Pattern-based Japanese Morphological Analyzer
//  $Id: jagger.h 2070 2024-03-14 07:54:57Z ynaga $
// Copyright (c) 2022 Naoki Yoshinaga <ynaga@iis.u-tokyo.ac.jp>
#ifndef JAGGER_H
#define JAGGER_H

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <io.h>
#include <stdio.h>
#include <windows.h>
#endif

#if !defined(_WIN32)
#include <unistd.h>
#endif

#if defined(JAGGER_USE_MMAP_IO)
#if !defined(_WIN32)
#include <sys/stat.h>
#include <sys/mman.h>
//#include <err.h>
#endif
#endif

#include <stdint.h>
#include <fcntl.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cassert>
#include <iterator>
#include <vector>
#include <string>
#include <map>
#include <algorithm>

//
#include "ccedar_core.h"

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifndef JAGGER_DEFAULT_MODEL
#define JAGGER_DEFAULT_MODEL "model/kwdlc"
#endif

#ifndef NUM_POS_FIELD
// mecab style
#define NUM_POS_FIELD 4
#endif



static void my_errx(int retcode, const char *fmt, const char *s)
{
  fprintf(stderr, "jagger: ");
  fprintf(stderr, fmt, s);
  fprintf(stderr, "\n");
  exit(retcode);
}

#if 0
static const size_t BUF_SIZE = 1 << 18;
static const size_t CP_MAX   = 0x10ffff;
static const size_t MAX_PLEN = 1 << 6;

static const char* FEAT_UNK = "\x09\xE5\x90\x8D\xE8\xA9\x9E\x2C\xE6\x99\xAE\xE9\x80\x9A\xE5\x90\x8D\xE8\xA9\x9E\x2C\x2A\x2C\x2A";

// compute length of UTF8 character *p
static inline int u8_len (const char *p) {
  static const uint8_t u8bytes[256] = { // must be static to tame compilers
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3, 4,4,4,4,4,4,4,4,5,5,5,5,6,6,6,6
  };
  return u8bytes[static_cast <uint8_t> (*p)];
}

// examine UTF8 sequence p consist of only num / alpha / kana characters
static inline int char_type (const char* p, const char* end, const ccedar::da <char, int>& chars) {
  int b (u8_len (p)), n (chars.exactMatchSearch <int> (p, b));
  if (n == -1) return 3;
  while ((p += b) != end)
    if (chars.exactMatchSearch <int> (p, b = u8_len (p)) != n) return 3;
  return n;
}

// convert UTF-8 char to code point
static inline int unicode (const char* p, int& b) {
  const unsigned char *p_ = reinterpret_cast <const unsigned char*> (p);
  const int p0 (p_[0]), p1 (p_[1]), p2 (p_[2]), p3 (p_[3]);
  switch (b = u8_len (p)) {
    case 1: return   p0 & 0x7f;
    case 2: return ((p0 & 0x1f) << 6)  |  (p1 & 0x3f);
    case 3: return ((p0 & 0xf)  << 12) | ((p1 & 0x3f) << 6)  |  (p2 & 0x3f);
    case 4: return ((p0 & 0x7)  << 18) | ((p1 & 0x3f) << 12) | ((p2 & 0x3f) << 6)  | (p3 & 0x3f);
    default: my_errx (1, "UTF-8 decode error: %s", p);
  }
  return 0;
}

static const char* skip_to (const char* p, const size_t n, const char c) {
  for (size_t i = 0; i < n; ++i, ++p)
    while (*p != c && *p != '\n') ++p;
  return p;
}

class sbag_t {
private:
  ccedar::da <char, int>    _str2id;
  std::vector <std::string> _id2str;
public:
  sbag_t () : _str2id (), _id2str () {}
  sbag_t (const char *f) : _str2id (), _id2str () { to_i (f, std::strlen (f)); }
  ~sbag_t () {}
  const std::string& to_s (const size_t fi) const { return _id2str[fi]; }
  size_t to_i (const std::string& f) { return to_i (f.c_str (), f.size ()); }
  size_t to_i (const char *f, const size_t len) {
    int &n = _str2id.update (f, len);
    if (n) return n - 1;
    _id2str.push_back (std::string (f, len));
    return static_cast <size_t> ((n = static_cast <int> (_id2str.size ())) - 1);
  }
  int find (const char* f, const size_t len) const
  { return _str2id.exactMatchSearch <int> (f, len); }
  size_t size () const { return _id2str.size (); }
  void serialize (std::vector <char>& ret, std::vector <size_t>& offsets) {
    for (std::vector <std::string>::const_iterator it = _id2str.begin ();
         it != _id2str.end (); ++it) {
      const uint16_t len = static_cast <uint16_t> (it->size ());
      size_t offset = ret.size ();
      offsets.push_back (offset);
#ifdef USE_COMPACT_DICT
      ret.resize (offset + sizeof (uint16_t) + len);
      std::memcpy (&ret[offset], &len, sizeof (uint16_t));
      offset += sizeof (uint16_t);
#else
      ret.resize (offset + len);
#endif
      std::memcpy (&ret[offset], it->c_str (), len);
    }
  }
};

class simple_reader {
private:
  const int _fd;
  char*  _buf;
  size_t _start, _end, _size, _capacity; // ..._start..._end..._size..._capacity
public:
  simple_reader (const char* fn = 0, size_t size = BUF_SIZE) : _fd (fn ? ::open (fn, O_RDONLY) : 0), _buf (static_cast <char*> (std::malloc (sizeof (char) * size))), _start (0), _end (0), _size (::read (_fd, _buf, size)), _capacity (size)
  { if (_fd == -1) std::free (_buf), my_errx (1, "no such file: %s", fn); }
  ~simple_reader () { std::free (_buf); }
  size_t gets (char** line) {
    if (! _size) return 0;
    do { // search '\n' in the buffer
      if (void *p = std::memchr (_buf + _end, '\n', _size - _end)) {
        *line = _buf + _start;
        _start = _end = static_cast <char*> (p) - _buf + 1;
        return _buf + _end - *line;
      }
      _end = _size - _start;
      if (_start) { // prepare space for loading more data
        std::memmove (_buf, _buf + _start, _size - _start);
        _size -= _start; _start = 0;
      } else // buffer is too short to read a single line
        _buf = static_cast <char*> (std::realloc (_buf, _capacity <<= 1));
      if (size_t size = ::read (_fd, _buf + _size, _capacity - _size)) {
        _size += size; // read some data
      } else { // EOF or premature INPUT
        *line = _buf + _start;
        _size = 0; // end loop
        return _end - _start;
      }
    } while (1);
  }
};
#endif

// compute length of UTF8 character from its first byte
// find UTF8 length from its first byte
static inline int8_t u8_len (const char *p)
{ return "\1\1\1\1\1\1\1\1\1\1\1\1\2\2\3\4"[(*p & 0xff) >> 4]; }

// convert UTF-8 character to code point
static inline int unicode (const char* p, int& b) { // decode
  const int p0 (*p & 0xff);
  if ((p0 & 0xf0) == 0xe0) { b = 3; return ((p0 & 0xf) << 12) | ((p[1] & 0x3f) << 6) | (p[2] & 0x3f); }
  if (p0 < 0x80)           { b = 1; return p0; }
  if ((p0 & 0xe0) == 0xc0) { b = 2; return ((p0 & 0x1f) << 6) | (p[1] & 0x3f); }
  b = 4;
  return ((p0 & 0x7) << 18) | ((p[1] & 0x3f) << 12) | ((p[2] & 0x3f) << 6) | (p[3] & 0x3f);
}

#define ERR_IF(condition, format, ...) \
  if (condition) my_errx (1, __FILE__ " [%d]: " format, __LINE__, __VA_ARGS__)

#ifdef USE_COMPACT_DICT
#define IF_COMPACT(e) e
#define IF_NOT_COMPACT(e)
#else
#define IF_COMPACT(e)
#define IF_NOT_COMPACT(e) e
#endif

static const size_t MAX_KEY_BITS     = 14; // also max POS ID

namespace jagger {
  static const size_t BUF_SIZE = 1 << 17;
  static const size_t CP_MAX   = 0x10ffff;  // limit of unicode code point
  static const size_t MAX_PATTERN_BITS = 7; // bits of pattern length (surface)
  static const size_t MAX_FEATURE_BITS = 9; // bits of feature string
  enum { NUM = 1 << 0, ALPHA = 1 << 1, KANA = 1 << 2, OTHER = 0, ANY = 7 };
  struct feat_info_t { // feature infomation retrieved via value id
    uint32_t ti            : MAX_KEY_BITS;     // 14
    uint32_t core_feat_len : MAX_FEATURE_BITS; //  9 (anyway needed for unk word)
    uint32_t feat_len      : MAX_FEATURE_BITS; //  9 (lex only for compact)
    IF_COMPACT (uint32_t core_feat_offset : 18);
    uint32_t feat_offset   : 28; // (lex only for compact)
  };
  struct pat_info_t {
    std::string surf; // surface
    int ti_prev;      // prev pos id
    int count;
    union { int r; struct { uint32_t shift : 8, ctype : 4, fi : 20; }; };
    pat_info_t (const std::string &surf_, int ti_prev_, int count_, int shift_, int ctype_, int fi_) : surf (surf_), ti_prev (ti_prev_), count (count_), r (0) { shift = shift_, ctype = ctype_, fi = fi_; }
    bool operator< (const pat_info_t& a) const
    { return count < a.count || (count == a.count && surf < a.surf); }
    template <typename T>
    void print (FILE* writer, const T& tbag, const T& fbag) const
    { std::fprintf (writer, "%d\t%s%s\t%d\t%d%s", count, surf.c_str (), ti_prev == -1 ? "\t" : tbag.to_s (ti_prev).c_str (), shift, ctype, fbag.to_s (fi).c_str ()); }
  };
  template <typename T>
  class bag_t { // assign unique id to key
  public:
    typedef typename std::map <T, int>::iterator iter;
    bag_t () : _key2id (), _id2key () {}
    ~bag_t () {}
    size_t size () const { return _id2key.size (); }
    size_t to_i (const char* f, size_t len) { return to_i (T (f, len)); } // string
    size_t to_i (const T& f) {
      std::pair <iter, bool> itb = _key2id.insert (std::make_pair (f, _id2key.size ()));
      if (itb.second) _id2key.push_back (&itb.first->first);
      return static_cast <size_t> (itb.first->second);
    }
    const T& to_s (const size_t fi) const { return *_id2key[fi]; }
    iter begin () { return _key2id.begin (); }
    iter end   () { return _key2id.end (); }
    iter find (const T& s) { return _key2id.find (s); }
    size_t serialize (FILE* fp, std::vector <size_t>& offsets, size_t size = 0) const {
      for (typename std::vector <const T*>::const_iterator it = _id2key.begin (); it != _id2key.end (); ++it) {
        offsets.push_back (size);
        size += std::fwrite ((*it)->c_str (), sizeof (char), (*it)->size(), fp);
      }
      return size;
    }
  private:
    std::map <T, int>      _key2id;
    std::vector <const T*> _id2key;
  };
  class simple_reader {
  private:
    char _buf[BUF_SIZE], *_p, *_q, * const _end;
  public:
    simple_reader () : _buf (), _p (_buf), _q (_p), _end (_buf + BUF_SIZE) { read (); }
    void read () {
      std::memmove (_buf, _p, _q - _p);
      _q -= _p - _buf;
      _p = _buf;
      _q += ::read (0, _q, _end - _q);
    }
    const char* ptr () const { return _p; }
    const char* const end () const { return _q; }
    bool eob () const { return _p == _q; }
    void advance (const int shift) { _p += shift; }
    bool readable (const size_t min) const { return _p + min <= _q; }
  };
  class simple_writer {
  private:
    char _buf[BUF_SIZE], *_p, * const _end;
  public:
    simple_writer () : _buf (), _p (_buf), _end (_buf + BUF_SIZE) {}
    ~simple_writer () { flush (); }
    bool writable (const size_t min) const { return _p + min <= _end; }
    void flush () { _p -= ::write (1, _buf, static_cast <size_t> (_p - _buf)); }
    void write (const char* s, const size_t len) {
      std::memcpy (_p, s, len);
      _p += len;
    }
  };
}

namespace ccedar {
  class da_ : public ccedar::da <int, int, MAX_KEY_BITS> {
  public:
    struct u8_feeder { // feed one UTF-8 character by one while mapping codes
      const char *p, * const p_end;
      u8_feeder (const char *p_, const char *p_end_) : p (p_), p_end (p_end_) {}
      int  read (int &b) const { return p == p_end ? 0 : unicode (p, b); }
      void advance (const int b) { p += b; }
    };
    __attribute__((always_inline))
    int longestPatternSearch (const char* key, const char* const end, int fi_prev, const uint16_t* const c2i, size_t from = 0) const {
      size_t from_ (0), pos (0);
      int n (0), i (0), b (0);
      for (u8_feeder f (key, end); (i = c2i[f.read (b)]); f.advance (b)) {
        const int n_ = traverse (&i, from, pos = 0, 1);
        if (n_ == NO_VALUE) continue;
        if (n_ == NO_PATH)  break;
        from_ = from;
        n = n_;
      }
      // ad-hock matching at the moment; it prefers POS-ending patterns
      if (! fi_prev) return n;
      const node* const array_ = array ();
      for (size_t from__ (0); ; from = array_[from].check) { // hopefully, in the cache
        const int n_ = traverse (&fi_prev, from__ = from, pos = 0, 1);
        if (n_ != NO_VALUE && n_ != NO_PATH) return n_;
        if (from == from_)  return n;
      }
    }
  };
}
#endif
