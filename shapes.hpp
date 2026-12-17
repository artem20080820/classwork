#ifndef SHAPES_HPP
#define SHAPES_HPP

namespace paint
{

  struct p_t
  {
    int x, y;
  };

  struct IDraw
  {
    virtual p_t begin() const = 0;
    virtual p_t next(p_t curr) const = 0;
    virtual ~IDraw() = default;
  };

  struct Pt: IDraw
  {
    explicit Pt(p_t t);
    p_t begin() const override;
    p_t next(p_t) const override;

  private:
    p_t a;
  };

  struct Circle: IDraw
  {
    Circle(p_t center, int r);
    p_t begin() const override;
    p_t next(p_t curr) const override;

  private:
    int half_width(int y) const;

    p_t center;
    int r;
  };

  struct Rectangle: IDraw
  {
    Rectangle(p_t a, p_t b);
    p_t begin() const override;
    p_t next(p_t curr) const override;

  private:
    p_t lower_left;
    p_t upper_right;
  };

} // namespace paint

#endif
