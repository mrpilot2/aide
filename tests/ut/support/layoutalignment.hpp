#ifndef AIDE_LAYOUT_ALIGNMENT_HPP
#define AIDE_LAYOUT_ALIGNMENT_HPP

#include <cstdlib>

namespace aide::test
{
    /// How far apart two edges may be and still line up: styles round sizes
    /// differently, the Windows style by a pixel.
    constexpr int ALIGNMENT_TOLERANCE_PX{1};

    /// Whether two coordinates line up on screen, see
    /// ALIGNMENT_TOLERANCE_PX.
    [[nodiscard]] inline bool isAligned(int first, int second)
    {
        return std::abs(first - second) <= ALIGNMENT_TOLERANCE_PX;
    }
} // namespace aide::test

#endif // AIDE_LAYOUT_ALIGNMENT_HPP
