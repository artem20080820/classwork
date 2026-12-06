#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace paint {

using std::size_t;

struct p_t { int x, y; };

struct IDraw {
  virtual p_t begin() const = 0;
  virtual p_t next(p_t curr) const = 0;
  virtual ~IDraw() = default;
};

bool operator==(p_t a, p_t b) {
  return a.x == b.x && a.y == b.y;
}

bool operator!=(p_t a, p_t b) {
  return !(a == b);
}

template<class T>
T* extend(const T* a, size_t sz, size_t d) {
  if (d > std::numeric_limits<size_t>::max() - sz) {
    throw std::length_error("too many points");
  }
  T* res = new T[sz + d];
  try {
    for (size_t i = 0; i < sz; ++i) {
      res[i] = a[i];
    }
  } catch (...) {
    delete [] res;
    throw;
  }
  return res;
}

void clear(IDraw** shps, size_t size) {
  for (size_t i = 0; i < size; ++i) {
    delete shps[i];
  }
}

// next() возвращает начальную точку после последней.
// Вызывающий код освобождает массив *pts через delete[].
void points(const IDraw* const* shps, size_t sz_shps, p_t** pts, size_t& sz) {
  p_t* res = nullptr;
  size_t capacity = 0;
  size_t count = 0;

  try {
    for (size_t i = 0; i < sz_shps; ++i) {
      if (shps[i] == nullptr) {
        continue;
      }

      const IDraw& shp = *shps[i];
      const p_t first = shp.begin();
      p_t curr = first;
      do {
        if (count == capacity) {
          const size_t extra = capacity == 0 ? 1 : capacity;
          p_t* tmp = extend(res, count, extra);
          delete [] res;
          res = tmp;
          capacity += extra;
        }
        res[count++] = curr;
        curr = shp.next(curr);
      } while (curr != first);
    }
  } catch (...) {
    delete [] res;
    throw;
  }

  *pts = res;
  sz = count;
}

void points(const IDraw& shp, p_t** pts, size_t& sz) {
  const IDraw* shps[] = {&shp};
  points(shps, 1, pts, sz);
}

struct Pt: IDraw {
  explicit Pt(p_t t);
  p_t begin() const override;
  p_t next(p_t) const override;
 private:
  p_t a;
};

struct Circle: IDraw {
  Circle(p_t center, int r);
  p_t begin() const override;
  p_t next(p_t curr) const override;
 private:
  int half_width(int y) const;

  p_t center;
  int r;
};

struct Rectangle: IDraw {
  Rectangle(p_t a, p_t b);
  p_t begin() const override;
  p_t next(p_t curr) const override;
 private:
  p_t lower_left;
  p_t upper_right;
};

Pt::Pt(p_t t):
 a{t}
{}

p_t Pt::begin() const
{
  return a;
}

p_t Pt::next(p_t) const
{
  return a;
}

Circle::Circle(p_t center, int r):
 center{center}, r{r}
{
  if (r < 0 ||
      static_cast<long long>(center.x) - r < std::numeric_limits<int>::min() ||
      static_cast<long long>(center.y) - r < std::numeric_limits<int>::min() ||
      static_cast<long long>(center.x) + r > std::numeric_limits<int>::max() ||
      static_cast<long long>(center.y) + r > std::numeric_limits<int>::max()) {
    throw std::invalid_argument("invalid circle radius or coordinates");
  }
}

p_t Circle::begin() const
{
  return {center.x, center.y - r};
}

p_t Circle::next(p_t curr) const
{
  if (curr.x < center.x + half_width(curr.y)) {
    return {curr.x + 1, curr.y};
  }
  if (curr.y == center.y + r) {
    return begin();
  }

  const int y = curr.y + 1;
  return {center.x - half_width(y), y};
}

int Circle::half_width(int y) const
{
  const long long dy = static_cast<long long>(y) - center.y;
  const long long width_squared = 1LL * r * r - dy * dy;
  const int width = static_cast<int>(std::sqrt(static_cast<long double>(width_squared)));
  if (1LL * width * width > width_squared) {
    return width - 1;
  }
  return width;
}

Rectangle::Rectangle(p_t a, p_t b):
 lower_left{std::min(a.x, b.x), std::min(a.y, b.y)},
 upper_right{std::max(a.x, b.x), std::max(a.y, b.y)}
{}

p_t Rectangle::begin() const
{
  return lower_left;
}

p_t Rectangle::next(p_t curr) const
{
  if (curr.x < upper_right.x) {
    return {curr.x + 1, curr.y};
  }
  if (curr.y < upper_right.y) {
    return {lower_left.x, curr.y + 1};
  }
  return begin();
}

struct frame_t { p_t aa, bb; };
frame_t frame(const p_t* pts, size_t sz)
{
  assert(sz > 0 && "frame needs at least one point");
  int minx = pts[0].x, maxx = minx;
  int miny = pts[0].y, maxy = miny;
  for (size_t i = 1; i < sz; ++i) {
    minx = std::min(minx, pts[i].x);
    maxx = std::max(maxx, pts[i].x);
    miny = std::min(miny, pts[i].y);
    maxy = std::max(maxy, pts[i].y);
  }
  return {{minx, miny}, {maxx, maxy}};
}

static size_t span(int first, int last)
{
  assert(first <= last && "invalid frame");
  const long long count = 1LL + last - first;
  if (static_cast<unsigned long long>(count) > std::numeric_limits<size_t>::max()) {
    throw std::length_error("frame dimension is too large");
  }
  return static_cast<size_t>(count);
}

size_t cols(frame_t fr)
{
  return span(fr.aa.x, fr.bb.x);
}

size_t rows(frame_t fr)
{
  return span(fr.aa.y, fr.bb.y);
}

char* canvas(frame_t fr)
{
  const size_t width = cols(fr);
  const size_t height = rows(fr);
  if (height > std::numeric_limits<size_t>::max() / width) {
    throw std::length_error("canvas is too large");
  }
  return new char[width * height];
}

void draw(frame_t fr, char* cnv, const p_t* pts, size_t size)
{
  const size_t width = cols(fr);
  std::fill_n(cnv, width * rows(fr), ' ');

  for (size_t i = 0; i < size; ++i) {
    const size_t col = static_cast<size_t>(static_cast<long long>(pts[i].x) - fr.aa.x);
    const size_t row = static_cast<size_t>(static_cast<long long>(fr.bb.y) - pts[i].y);
    cnv[row * width + col] = '*';
  }
}

void out(std::ostream& os, frame_t fr, const char* cnv)
{
  const size_t width = cols(fr);
  const size_t height = rows(fr);
  for (size_t i = 0; i < height; ++i) {
    for (size_t j = 0; j < width; ++j) {
      os << cnv[i * width + j];
    }
    os << '\n';
  }
}

} // namespace paint

int main() {
  using namespace paint;

  constexpr size_t SIZE = 3;
  IDraw* shps[SIZE] = {};
  p_t* dots = nullptr;
  size_t sz = 0;
  char* cnv = nullptr;

  try {
    shps[0] = new Pt(p_t{1, 2});
    points(*shps[0], &dots, sz);
    assert(sz == 1 && "bad points extraction");
    assert((dots[0] == p_t{1, 2}) && "bad point inside");
    delete [] dots;
    dots = nullptr;

    shps[1] = new Circle(p_t{1, 2}, 2);
    points(*shps[1], &dots, sz);
    assert(sz == 13 && "bad circle points extraction");
    assert((dots[0] == p_t{1, 0}) && "bad first circle point");
    assert((dots[sz - 1] == p_t{1, 4}) && "bad last circle point");
    delete [] dots;
    dots = nullptr;

    shps[2] = new Rectangle(p_t{-5, -1}, p_t{-2, 1});
    points(shps, SIZE, &dots, sz);
    assert(sz == 26 && "bad points extraction");

    const frame_t fr = frame(dots, sz);
    cnv = canvas(fr);
    draw(fr, cnv, dots, sz);
    out(std::cout, fr, cnv);
  } catch (...) {
    delete [] cnv;
    delete [] dots;
    clear(shps, SIZE);
    return 1;
  }

  delete [] cnv;
  delete [] dots;
  clear(shps, SIZE);
  return 0;
}