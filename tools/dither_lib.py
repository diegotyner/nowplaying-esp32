"""Calls the C++ in src/dither.cpp. Run `make` first to build libdither.so."""
import ctypes
from pathlib import Path

import numpy as np

# Add new algorithms here, and the tests and preview pick them up.
ALGOS = [
    "dither_threshold",
    "dither_otsu",
    "dither_bayer",
    "dither_floyd",
    "dither_atkinson",
]

U8 = ctypes.POINTER(ctypes.c_uint8)
lib = ctypes.CDLL(str(Path(__file__).parent / "libdither.so"))
for name in ALGOS:
    fn = getattr(lib, name)
    fn.argtypes = [U8, U8, ctypes.c_int, ctypes.c_int]
    fn.restype = None  # void


def run(name, gray):
    """gray: 2D uint8 array. Returns a same-size array of 0s and 1s."""
    gray = np.ascontiguousarray(gray, dtype=np.uint8)
    out = np.zeros_like(gray)
    h, w = gray.shape
    getattr(lib, name)(gray.ctypes.data_as(U8), out.ctypes.data_as(U8), w, h)
    return out
