#include "shapes.hpp"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace paint
{

  using std::size_t;

  bool operator==(p_t a, p_t b)
  {
    return a.x == b.x && a.y == b.y;
  }

  bool operator!=(p_t a, p_t b)
  {
    return !(a == b);
  }

  p_t* extend(const p_t* a, size_t sz, size_t d)
  {
    if (d > std::numeric_limits<size_t>::max() - sz)
    {
      throw std::length_error("too many points");
    }
    p_t* res = new p_t[sz + d];
    for (size_t i = 0; i < sz; ++i)
    {
      res[i] = a[i];
    }
    return res;
  }

  void clear(IDraw** shps, size_t size)
  {
    for (size_t i = 0; i < size; ++i)
    {
      delete shps[i];
    }
  }

  // next() возвращает начальную точку после последней.
  // Вызывающий код освобождает массив *pts через delete[].
  void points(const IDraw* const* shps, size_t sz_shps, p_t** pts, size_t& sz)
  {
    p_t* res = nullptr;
    size_t capacity = 0;
    size_t count = 0;

    try
    {
      for (size_t i = 0; i < sz_shps; ++i)
      {
        if (shps[i] == nullptr)
        {
          continue;
        }

        const IDraw& shp = *shps[i];
        const p_t first = shp.begin();
        p_t curr = first;
        do
        {
          if (count == capacity)
          {
            size_t extra = capacity;
            if (capacity == 0)
            {
              extra = 1;
            }
            p_t* tmp = extend(res, count, extra);
            delete[] res;
            res = tmp;
            capacity += extra;
          }
          res[count++] = curr;
          curr = shp.next(curr);
        } while (curr != first);
      }
    }
    catch (...)
    {
      delete[] res;
      throw;
    }

    *pts = res;
    sz = count;
  }

  void points(const IDraw& shp, p_t** pts, size_t& sz)
  {
    const IDraw* shps[] = {&shp};
    points(shps, 1, pts, sz);
  }

  struct frame_t
  {
    p_t aa, bb;
  };
  frame_t frame(const p_t* pts, size_t sz)
  {
    assert(sz > 0 && "frame needs at least one point");
    int minx = pts[0].x, maxx = minx;
    int miny = pts[0].y, maxy = miny;
    for (size_t i = 1; i < sz; ++i)
    {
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
    if (static_cast<unsigned long long>(count) > std::numeric_limits<size_t>::max())
    {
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
    if (height > std::numeric_limits<size_t>::max() / width)
    {
      throw std::length_error("canvas is too large");
    }
    return new char[width * height];
  }

  void draw(frame_t fr, char* cnv, const IDraw& shape, char glyph)
  {
    const size_t width = cols(fr);
    const p_t first = shape.begin();
    p_t curr = first;
    do
    {
      const size_t col = static_cast<size_t>(static_cast<long long>(curr.x) - fr.aa.x);
      const size_t row = static_cast<size_t>(static_cast<long long>(fr.bb.y) - curr.y);
      cnv[row * width + col] = glyph;
      curr = shape.next(curr);
    } while (curr != first);
  }

  void out(std::ostream& os, frame_t fr, const char* cnv)
  {
    const size_t width = cols(fr);
    const size_t height = rows(fr);
    for (size_t i = 0; i < height; ++i)
    {
      for (size_t j = 0; j < width; ++j)
      {
        os << cnv[i * width + j];
      }
      os << '\n';
    }
  }

} // namespace paint

int main()
{
  using namespace paint;

  const size_t SIZE = 3;
  IDraw* shps[SIZE] = {};
  p_t* dots = nullptr;
  size_t sz = 0;
  char* cnv = nullptr;

  try
  {
    shps[0] = new Pt(p_t{1, 2});
    points(*shps[0], &dots, sz);
    assert(sz == 1 && "bad points extraction");
    assert((dots[0] == p_t{1, 2}) && "bad point inside");
    delete[] dots;
    dots = nullptr;

    shps[1] = new Circle(p_t{1, 2}, 2);
    points(*shps[1], &dots, sz);
    assert(sz == 13 && "bad circle points extraction");
    assert((dots[0] == p_t{1, 0}) && "bad first circle point");
    assert((dots[sz - 1] == p_t{1, 4}) && "bad last circle point");
    delete[] dots;
    dots = nullptr;

    shps[2] = new Rectangle(p_t{-5, -1}, p_t{-2, 1});
    points(shps, SIZE, &dots, sz);
    assert(sz == 26 && "bad points extraction");

    const frame_t fr = frame(dots, sz);
    cnv = canvas(fr);
    const size_t cells = cols(fr) * rows(fr);
    for (size_t i = 0; i < cells; ++i)
    {
      cnv[i] = ' ';
    }
    draw(fr, cnv, *shps[2], '#');
    draw(fr, cnv, *shps[1], 'o');
    // Точка находится в центре круга, поэтому рисуем её последней.
    draw(fr, cnv, *shps[0], '@');
    out(std::cout, fr, cnv);
  }
  catch (...)
  {
    delete[] cnv;
    delete[] dots;
    clear(shps, SIZE);
    return 1;
  }

  delete[] cnv;
  delete[] dots;
  clear(shps, SIZE);
  return 0;
}