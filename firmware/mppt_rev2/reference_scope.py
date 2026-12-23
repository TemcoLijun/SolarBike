"""Offline logic trace only. No GPIO, timer or power-stage commands."""
from fractions import Fraction

# Time in ns, relative to U9 LIN rising. The enlarged capture supersedes
# the earlier width for U9. U8 width is from a separate acquisition.
period = Fraction(50000, 3)
yellow_end = 9600
for lead in (1600, 1700, 1800):
    blue_end = yellow_end - lead
    blue_next = blue_end + period - 15200
    overlap = blue_end + max(0, yellow_end - blue_next)
    assert 0 < blue_end < blue_next < period
    skew = blue_next - yellow_end
    print(f"U8 fall {blue_end} ns, U9 fall {yellow_end} ns, "
          f"inferred U8 rise relative to U9 fall {float(skew):+.0f} ns, "
          f"total shared high {float(overlap):.0f} ns")
    assert skew < 0  # merged captures predict rise BEFORE yellow falls
    assert 8100 < overlap < 8200
print("Merged captures conflict with apparent edge order. Do not use as PWM settings.")
