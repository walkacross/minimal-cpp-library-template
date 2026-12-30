from collections.abc import Sequence
from typing import overload

def add(a: int, b: int) -> int: ...
def check_anormaly(a: int, b: int) -> bool:
    """Return True if a equals b."""

def try_ouptut_is_tuple(a: int, b: int) -> tuple[int, int]:
    """Return (a + b, a - b)."""

class NaiveClass:
    @overload
    def __init__(self) -> None: ...
    @overload
    def __init__(self, a_double_vector: Sequence[float], a_int_var: int) -> None:
        """Raises ValueError if a_double_vector has fewer than 3 elements."""

    def show(self) -> None: ...
