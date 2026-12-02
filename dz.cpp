#include <cassert>
#include <cmath>
#include <cstddef>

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

template< class T >
T* extend(const T* a, size_t sz, size_t d) {
  T* r = new T[sz + d];
  for (size_t i = 0; i < sz; ++i) {
    try {
      r[i] = a[i];
    } catch (...) {
      delete [] r;
      throw;
    }
  }
  return r;
}

void points(const IDraw& shp, p_t** pts, size_t& sz) {
  p_t first = shp.begin();
  p_t curr = first;
  size_t cap_res = 1, sz_res = 0;
  p_t* res = new p_t[cap_res];

  try {
    do {
      if (sz_res == cap_res) {
        p_t* tmp = extend(res, sz_res, sz_res);
        delete [] res;
        res = tmp;
        cap_res *= 2;
      }
      res[sz_res++] = curr;
      curr = shp.next(curr);
    } while (curr != first);
  } catch (...) {
    delete [] res;
    throw;
  }

  sz = sz_res;
  *pts = res;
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
  assert(r >= 0);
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

  int y = curr.y + 1;
  return {center.x - half_width(y), y};
}

int Circle::half_width(int y) const
{
  long long dy = static_cast<long long>(y) - center.y;
  long long width_squared = 1LL * r * r - dy * dy;
  return static_cast<int>(std::sqrt(static_cast<long double>(width_squared)));
}

} // namespace paint

int main() {
  using namespace paint;

  p_t* dots = nullptr;
  size_t sz = 0;

  try {
    Pt pt(p_t{1, 2});
    points(pt, &dots, sz);
    assert(sz == 1 && "bad points extraction");
    assert((dots[0] == p_t{1, 2}) && "bad point inside");
    delete [] dots;

    Circle circle(p_t{1, 2}, 2);
    points(circle, &dots, sz);
    assert(sz == 13 && "bad circle points extraction");
    assert((dots[0] == p_t{1, 0}) && "bad first circle point");
    assert((dots[sz - 1] == p_t{1, 4}) && "bad last circle point");
    delete [] dots;
  } catch (...) {
    return 1;
  }

  return 0;
}