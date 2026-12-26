import numpy as np
import pytest
from dither_lib import ALGOS, U8, lib, run

each_algo = pytest.mark.parametrize("algo", ALGOS)


def flat(value):
    return np.full((64, 64), value, dtype=np.uint8)


@each_algo
def test_black_and_white_stay_put(algo):
    assert (run(algo, flat(0)) == 0).all()
    assert (run(algo, flat(255)) == 1).all()


@each_algo
@pytest.mark.parametrize("w,h", [(64, 64), (1, 1), (5, 3), (1, 7), (7, 1)])
def test_binary_and_in_bounds(algo, w, h):
    gray = np.random.default_rng(0).integers(0, 256, w * h, dtype=np.uint8)
    pad = 256
    buf = np.full(w * h + 2 * pad, 99, dtype=np.uint8)  # 99 = must not change
    out = buf[pad : pad + w * h]
    getattr(lib, algo)(gray.ctypes.data_as(U8), out.ctypes.data_as(U8), w, h)
    assert (out <= 1).all()
    assert (buf[:pad] == 99).all() and (buf[-pad:] == 99).all()


def test_threshold_is_exact():
    gray = np.arange(256, dtype=np.uint8).reshape(16, 16)
    assert (run("dither_threshold", gray) == (gray > 127)).all()


# Not for Atkinson: it drops 1/4 of the error on purpose.
@pytest.mark.parametrize("value", [64, 128, 192])
def test_floyd_keeps_average_brightness(value):
    assert run("dither_floyd", flat(value)).mean() == pytest.approx(value / 255, abs=0.04)


# Both shades are on the same side of 127, so a fixed cutoff can't split them.
@pytest.mark.parametrize("dark,light", [(40, 90), (160, 220)])
def test_otsu_separates_two_shades(dark, light):
    gray = flat(dark)
    gray[:, 40:] = light
    assert (run("dither_otsu", gray) == (gray == light)).all()
