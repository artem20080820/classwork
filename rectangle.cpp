#include "shapes.hpp"
#include <algorithm>

namespace paint
{

  Rectangle::Rectangle(p_t a, p_t b)
      : lower_left{std::min(a.x, b.x), std::min(a.y, b.y)},
        upper_right{std::max(a.x, b.x), std::max(a.y, b.y)}
  {
  }

  p_t Rectangle::begin() const
  {
    return lower_left;
  }

  p_t Rectangle::next(p_t curr) const
  {
    if (curr.x < upper_right.x)
    {
      return {curr.x + 1, curr.y};
    }
    if (curr.y < upper_right.y)
    {
      return {lower_left.x, curr.y + 1};
    }
    return begin();
  }

} // namespace paint
