#include "shapes.hpp"

namespace paint
{

  Pt::Pt(p_t t) : a{t}
  {
  }

  p_t Pt::begin() const
  {
    return a;
  }

  p_t Pt::next(p_t) const
  {
    return a;
  }

} // namespace paint
