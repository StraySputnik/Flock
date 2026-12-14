#include "graphics/graphics.hpp"

namespace Flock::Graphics {
  Image Image::generate_mipmap(u8 level) const {
    if (level == 0 || width == 0 || height == 0) {
      return *this;
    }

    Image result;
    auto  src = this;

    for (u8 i = 0; i < level; ++i) {
      const u32 w = Math::max(1u, src->width / 2);
      const u32 h = Math::max(1u, src->height / 2);

      Image dst;
      dst.width  = w;
      dst.height = h;
      dst.pixels.resize(static_cast<size_t>(w) * h);

      for (u32 y = 0; y < h; ++y) {
        const u32 y0 = Math::min(y * 2, src->height - 1);
        const u32 y1 = Math::min(y * 2 + 1, src->height - 1);

        for (u32 x = 0; x < w; ++x) {
          const u32 x0 = Math::min(x * 2, src->width - 1);
          const u32 x1 = Math::min(x * 2 + 1, src->width - 1);

          const Color4u8 &p00 = src->get_pixel(x0, y0);
          const Color4u8 &p10 = src->get_pixel(x1, y0);
          const Color4u8 &p01 = src->get_pixel(x0, y1);
          const Color4u8 &p11 = src->get_pixel(x1, y1);

          // +2 for rounding to nearest when dividing by 4
          auto &[r, g, b, a] = dst.get_pixel(x, y);
          r                  = u8((u32(p00.r) + p10.r + p01.r + p11.r + 2) / 4);
          g                  = u8((u32(p00.g) + p10.g + p01.g + p11.g + 2) / 4);
          b                  = u8((u32(p00.b) + p10.b + p01.b + p11.b + 2) / 4);
          a                  = u8((u32(p00.a) + p10.a + p01.a + p11.a + 2) / 4);
        }
      }

      result = std::move(dst);
      src    = &result;
      if (w == 1 && h == 1) {
        break;
      }
    }

    return result;
  }

  bool Sampler::operator==(const Sampler &other) const { return memcmp(this, &other, sizeof(Sampler)) == 0; }

  bool Sampler::operator!=(const Sampler &other) const { return !(*this == other); }
} // namespace Flock::Graphics
