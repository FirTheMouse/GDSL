#pragma once
#include <iostream>
#include <random>
#include <chrono>
#include <algorithm>
#include <cfloat>

template<typename... Args>
void print(Args&&... args) {
  (std::cout << ... << args) << std::endl;
}

template<typename... Args>
void printnl(Args&&... args) {
  (std::cout << ... << args);
}


static inline std::string lime(const std::string& text) {
  return "\x1b[92m"+text+"\x1b[0m";
}
static inline std::string green(const std::string& text) {
  return "\x1b[32m"+text+"\x1b[0m";
}
static inline std::string pine(const std::string& text) {
  return "\x1b[2;32m"+text+"\x1b[0m";
}
static inline std::string yellow(const std::string& text) {
  return "\x1b[33m"+text+"\x1b[0m";
}
static inline std::string red(const std::string& text) {
  return "\x1b[31m"+text+"\x1b[0m";
}
static inline std::string blue(const std::string& text) {
  return "\x1b[34m"+text+"\x1b[0m";
}
static inline std::string navy(const std::string& text) {
  return "\x1b[38;5;18m"+text+"\x1b[0m";
}
static inline std::string magenta(const std::string& text) {
  return "\x1b[35m"+text+"\x1b[0m";
}
static inline std::string cyan(const std::string& text) {
  return "\x1b[36m"+text+"\x1b[0m";
}
static inline std::string white(const std::string& text) {
  return "\x1b[37m"+text+"\x1b[0m";
}
static inline std::string gray(const std::string& text) {
  return "\x1b[90m"+text+"\x1b[0m";
}

static inline std::string bold_str(const std::string& text) {
  return "\x1b[1m"+text+"\x1b[0m";
}
static inline std::string dim_str(const std::string& text) {
  return "\x1b[2m"+text+"\x1b[0m";
}
static inline std::string underline_str(const std::string& text) {
  return "\x1b[4m"+text+"\x1b[0m";
}

static inline std::string italic_str(const std::string& s) {
  return "\033[3m" + s + "\033[23m";
}


static inline std::string rgb(const std::string& text, int r, int g, int b) {
  return "\x1b[38;2;"+std::to_string(r)+";"+std::to_string(g)+";"+std::to_string(b)+"m"+text+"\x1b[0m";
}
static inline std::string bg(const std::string& text, int r, int g, int b) {
  return "\x1b[48;2;"+std::to_string(r)+";"+std::to_string(g)+";"+std::to_string(b)+"m"+text+"\x1b[0m";
}


static inline std::string to_bin(uint32_t n) {
  std::string s = "";
  for(int i = 31; i >= 0; i--) {
      s += ((n >> i) & 1) ? '1' : '0';
  }
  return s;
}

static inline std::string to_bin(const void* data, uint32_t len) {
  const uint8_t* bytes = (const uint8_t*)data;
  std::string s;
  s.reserve(len * 9);
  for(int i = len-1; i >=0; i--) {
      for(int b = 7; b >= 0; b--) {
          s += ((bytes[i] >> b) & 1) ? '1' : '0';
      }
      if(i + 1 < len) s += ' ';
  }
  return s;
}

static inline  std::string to_hex(uint32_t n) {
  const char digits[] = "0123456789ABCDEF";
  std::string s = "0x";
  for(int i = 28; i >= 0; i -= 4) {
      s += digits[(n >> i) & 0b1111];
  }
  return s;
}

static std::string ftime(double t) 
{
  if(t < 1000) {
      return pine(std::to_string(t)+"ns");
  } else if(t < 1000000) {
      return green(std::to_string(t/1000.0)+"us");
  } else if(t < 100000000) {
      return yellow(std::to_string(t/1000000.0)+"ms");
  } else if(t < 60000000000.0) {
      return red(std::to_string(t/1000000000.0)+"s");
  } else if(t < 3600000000000.0) {
      return red(std::to_string(t/60000000000.0)+"min");
  } else if(t < 86400000000000.0) {
      return yellow(std::to_string(t/3600000000000.0)+"h");
  } else {
      return green(std::to_string(t/86400000000000.0)+"d");
  } 
}

static std::string fmem(uint64_t m) 
{
    auto trim = [](double d) {
        int whole = (int)d;
        int frac = (int)((d - whole) * 100);
        return std::to_string(whole) + "." + (frac < 10 ? "0" : "") + std::to_string(frac);
    };
    if(m >= 1 * 1024 * 1024) {
        return red(trim(m / (1024.0 * 1024.0)) + "mb");
    } else if(m >= 1 * 1024) {
        return yellow(trim(m / 1024.0) + "kb");
    } else { 
        return green(std::to_string(m) + "b");
    } 
}

namespace Log {
  class Line {
      public:
      Line() {}
  
      ~Line() {}

      std::string label_;
      std::chrono::steady_clock::time_point start_;
      double total_time_ = 0.0;

      void start() {
          start_ = std::chrono::steady_clock::now();
      }

    double time_ns() {
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start_).count();
        return (double)duration;
    }

    double time_s() {
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration<double>(end - start_).count();
        return duration;
    }

      double end() {
          auto end = std::chrono::steady_clock::now();
          auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start_).count();
          total_time_ += duration;
          return (double)duration;
      }
      
  };
}

inline float randf(float min, float max)
{
    // One engine per thread; seeded once from real entropy.
    static thread_local std::mt19937 rng{ std::random_device{}() };
    std::uniform_real_distribution<float> dist(min, max);
    return dist(rng);                  // [min, max) – max exclusive by default
}

inline int randi(int min, int max)
{
    static thread_local std::mt19937 rng{ std::random_device{}() };
    std::uniform_int_distribution<int> dist(min, max); // inclusive both ends
    return dist(rng);
}

inline void clamp(float& value, float min, float max) {
  value = std::max(min,std::min(max,value));
}


