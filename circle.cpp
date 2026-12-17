#include "shapes.hpp"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace paint
{

  Circle::Circle(p_t center, int r) : center{center}, r{r}
  {
    if (r < 0 || static_cast<long long>(center.x) - r < std::numeric_limits<int>::min() ||
        static_cast<long long>(center.y) - r < std::numeric_limits<int>::min() ||
        static_cast<long long>(center.x) + r > std::numeric_limits<int>::max() ||
        static_cast<long long>(center.y) + r > std::numeric_limits<int>::max())
    {
      throw std::invalid_argument("invalid circle radius or coordinates");
    }
  }

  p_t Circle::begin() const
  {
    return {center.x, center.y - r};
  }

  p_t Circle::next(p_t curr) const
  {
    if (curr.x < center.x + half_width(curr.y))
    {
      return {curr.x + 1, curr.y};
    }
    if (curr.y == center.y + r)
    {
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
    if (1LL * width * width > width_squared)
    {
      return width - 1;
    }
    return width;
  }

} // namespace paint
