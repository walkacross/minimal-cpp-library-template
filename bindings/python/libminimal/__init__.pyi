from typing import ClassVar

from . import basics as basics
from . import external as external
from . import finance as finance
from . import intermediate as intermediate
from . import utility as utility

__all__ = ["basics", "external", "finance", "global_", "intermediate", "utility"]
__version__: str

class global_:
    """The C++ namespace libminimal::global (`global` is a Python keyword)."""

    clock_rate: ClassVar[int]
